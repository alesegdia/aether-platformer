#include "DemuxWorld.h"
#include "DemuxEcs.h"
#include "DemuxFactory.h"
#include "DemuxConfig.h"

#include "demux/core/DemuxLog.h"
#include "demux/core/GameConfig.h"
#include "demux/core/InputBindings.h"
#include "demux/core/Notifications.h"
#include "demux/core/Tuning.h"
#include "demux/debug/RoomDebugDraw.h"
#include "demux/ecs/Components.h"
#include "demux/ecs/systems/TriggerSystem.h"
#include "demux/physics/RoomCollision.h"
#include "demux/ui/Hud.h"
#include "demux/worldgen/RoomLinks.h"
#include "demux/worldgen/WorldGenerator.h"

#include <aether/scene/ITilemapNode.h>

#include <algorithm>
#include <cstddef>
#include <iterator>


namespace Demux {

	namespace {

		constexpr const char* kMapsFolder = "assets/demux/maps";

		std::size_t CountShapes(const RoomObjectLayer& layer)
		{
			return layer.rects.size() + layer.ellipses.size() + layer.polylines.size() + layer.polygons.size();
		}

	}

	DemuxWorld::DemuxWorld() = default;

	DemuxWorld::~DemuxWorld() = default;

	int DemuxWorld::Init()
	{
		if (!m_assets.Load())
		{
			AETHER_LOG(LogDemux, Error, "Could not load the game textures.");
			return -1;
		}

		if (!m_catalog.Load(kMapsFolder))
		{
			AETHER_LOG(LogDemux, Error, "Could not load the room maps from '{}'.", kMapsFolder);
			return -1;
		}
		LogCatalog();

		// The world view is 168x126 art pixels at an integer scale (boot.lua).
		const auto& demuxConfig = DemuxConfig::instance();
		const int scale = demuxConfig.GetOrthoScale();
		if (scale <= 0
			|| demuxConfig.GetWindowWidth() != config::kViewWidthPx * scale
			|| demuxConfig.GetWindowHeight() != config::kViewHeightPx * scale)
		{
			AETHER_LOG(LogDemux, Warning, "boot.lua: a {}x{} window at orthoScale {} does not show the original {}x{} px view.",
				demuxConfig.GetWindowWidth(), demuxConfig.GetWindowHeight(), scale, config::kViewWidthPx, config::kViewHeightPx);
		}
		aether::GEngine->GetCamera(aether::render::CameraFlags::Default)->SetOrthographicSize(float(std::max(scale, 1)));

		// MapGameplayScreen cleared to black every frame; rooms smaller than the view show it.
		aether::GEngine->GetRenderModuleAccessor()->SetClearColor({ 0.f, 0.f, 0.f, 1.f });

		// A new run reads the tuning again, so tuning.ini can be changed between runs.
		Tuning::Load();

		// RestartGameScreen.show: the layout, the doors, the start room and the pickups.
		m_generated = GenerateWorld(m_catalog, demuxConfig.GetSeed());
		if (m_generated == nullptr)
		{
			return -1;
		}

		m_ecs = std::make_unique<DemuxECS>(m_assets);

		m_layout = UiLayout::FromConfig();
		m_hud = std::make_unique<Hud>(m_assets, m_layout);

		m_playerState = PlayerState{};
		m_gameOver = false;
		EnterRoom(*m_generated->startRoom, std::nullopt);
		return 0;
	}

	void DemuxWorld::Dispose()
	{
		m_menu = nullptr;
		m_hud = nullptr;

		if (m_ecs != nullptr)
		{
			m_ecs->SetRoomCollision(nullptr);
			m_ecs->Clear();
		}
		m_player = secs::Entity();

		aether::GEngine->RemoveNode(m_tilemapNode);
		m_tilemapNode = nullptr;
		m_roomCollision = nullptr;
		m_room = nullptr;
		m_currentRoom = nullptr;
	}

	void DemuxWorld::Render()
	{
	}

	void DemuxWorld::Update(double delta)
	{
		if (m_ecs == nullptr || m_room == nullptr || m_gameOver)
		{
			return;
		}

		++m_frameId;

		// MenuScreen replaced the gameplay screen: the game does not run meanwhile.
		if (m_menu != nullptr)
		{
			if (!m_menu->Update(m_ecs->GetEngine(), m_player, m_currentRoom, m_frameId))
			{
				CloseMenu();
			}
			return;
		}

		HandleDebugKeys();

		// MapGameplayScreen changed rooms after drawing the frame in which the player touched a
		// door; the port draws after Update, so the change happens at the start of the next one.
		ChangeRoomIfRequested();

		// Engine time is in microseconds; the original's times are in seconds.
		const double seconds = delta / 1000000.0;
		m_ecs->Step(seconds);

		if (IsPlayerAlive() && m_ecs->GetEngine().GetComponent<HealthComponent>(m_player).currentHP <= 0.f)
		{
			// Port's: the run ends, GameplayScreen shows the game over screen. (The original
			// removed the player and froze.)
			AETHER_LOG(LogDemux, Info, "The player died in {}: the run is over.", m_room->id);
			m_gameOver = true;
			return;
		}

		UpdateCamera();
		UpdateHud(float(seconds));

		if (m_showOverlay)
		{
			DrawOverlay();
		}

		if (input::IsJustPressed(input::Action::OpenMenu))
		{
			OpenMenu();
		}
	}

	const secs::Engine& DemuxWorld::GetECSWorld() const
	{
		return m_ecs->GetEngine();
	}

	void DemuxWorld::EnterRoom(troidgen::Room& room, std::optional<glm::ivec2> spawnPx)
	{
		const RoomMap* map = m_catalog.Find(room.rinfo);
		if (map == nullptr)
		{
			AETHER_LOG(LogDemux, Error, "A generated room has no map; staying in the current room.");
			return;
		}

		// gw.clear() + physics.Dispose(): every entity goes, with its sprite and trigger.
		m_ecs->SetRoomCollision(nullptr);
		m_ecs->Clear();
		m_player = secs::Entity();

		m_currentRoom = &room;
		m_room = map;
		m_roomCollision = std::make_unique<RoomCollision>(*m_room);
		m_ecs->SetRoomCollision(m_roomCollision.get());

		// Entities are drawn in creation order, the player first.
		DemuxFactory& factory = m_ecs->GetFactory();
		factory.ResetDrawOrder();
		glm::ivec2 spawn{ int(config::kDefaultSpawnXPx), int(config::kDefaultSpawnYPx) };
		if (spawnPx.has_value())
		{
			spawn = *spawnPx;
		}
		else
		{
			// makePlayer(32, 40), lifted out of the walls where that spot is inside them.
			const rzml::Recti rect = DemuxFactory::GetPlayerRectAt(spawn.x, spawn.y);
			const rzml::Recti freeRect = m_roomCollision->FindFreeSpot(rect, Walls::Player);
			if (freeRect.GetY() != rect.GetY())
			{
				AETHER_LOG(LogDemux, Info, "The default spawn is inside the walls of {}: lifted {} px.", m_room->id, freeRect.GetY() - rect.GetY());
				spawn.y += freeRect.GetY() - rect.GetY();
			}
		}
		m_player = factory.MakePlayer(spawn.x, spawn.y, m_playerState);

		// MapBodyBuilder: the "collision" bodies are the room's collision tile layer; the
		// "enemy-limits" ones are triggers.
		for (const RoomRect& limit : m_room->geometry.enemyLimits.rects)
		{
			factory.MakeEnemyLimit(limit);
		}

		MakeSlimes();

		const UpgradesComponent upgrades = m_playerState.uc.value_or(UpgradesComponent{});
		BuildMapEntities(room, upgrades.hasDash, upgrades.hasSJump);

		if (m_roomCollision->OverlapsWalls(DemuxFactory::GetPlayerRectAt(spawn.x, spawn.y), Walls::Player))
		{
			// Only through a door that is locked from this side, which takes the F3 debug key.
			AETHER_LOG(LogDemux, Warning, "The player appears inside the walls of {} at ({}, {}) px.", m_room->id, spawn.x, spawn.y);
		}

		m_scroller = RoomCameraScroller(m_room->widthInTiles, m_room->heightInTiles);
		BuildTilemapNode();
		room.isVisited = true;

		// The pickups placed in this room and not collected yet.
		int pickups = 0;
		const auto placed = m_generated->pickups.find(&room);
		if (placed != m_generated->pickups.end())
		{
			for (PickupEntry& pe : placed->second)
			{
				if (pe.pickupType.has_value() && !pe.collected)
				{
					factory.MakePickup(pe);
					++pickups;
				}
			}
		}
		if (pickups > 0)
		{
			AETHER_LOG(LogDemux, Info, "  {} pickups left in this room.", pickups);
		}
	}

	void DemuxWorld::MakeSlimes()
	{
		for (const RoomRect& spawner : m_room->geometry.enemySpawns.ellipses)
		{
			// makeSlimeEnemy(v.x, v.y): the body centered on the ellipse's bottom-left corner,
			// half in the floor (Box2D pushed it out; lifted here), walking a random way.
			const rzml::Recti rect = DemuxFactory::GetSlimeRectAt(int(spawner.x), int(spawner.y));
			const bool walkingLeft = m_generated->rng.NextBoolean();
			m_ecs->GetFactory().MakeSlime(m_roomCollision->FindFreeSpot(rect, Walls::Enemy), walkingLeft);
		}
	}

	void DemuxWorld::BuildMapEntities(troidgen::Room& room, bool hasDash, bool hasSJump)
	{
		int open = 0;
		int locked = 0;
		int walled = 0;
		for (troidgen::Link& link : room.links)
		{
			const bool isLocked = IsLinkLocked(link, hasDash, hasSJump);
			if (link.IsConnected())
			{
				m_ecs->GetFactory().MakeEntrance(link, isLocked);
			}

			if (!link.IsConnected() || isLocked)
			{
				// makeBlockEntrance: a solid box in the door slot. The maps draw a wall there, which
				// the collision layer keeps.
				++(isLocked ? locked : walled);
				continue;
			}

			// The original's collision geometry left every door slot open. Only the player's walls
			// open: enemies keep the drawn wall (Walls::Enemy).
			for (const glm::ivec2& cell : GetLinkSlotCells(link))
			{
				m_roomCollision->GetQuery(Walls::Player).SetCellOverride(cell.x, cell.y, aether::tilemap::TileCollisionBehaviourType::Empty);
			}
			++open;
		}

		const auto& rooms = m_generated->rooms;
		const auto index = std::distance(rooms.begin(), std::find(rooms.begin(), rooms.end(), &room));
		AETHER_LOG(LogDemux, Info, "Room {} of {}: {} at ({}, {}), constraint {}; doors: {} open, {} locked, {} walled up; {} slimes.",
			index + 1, rooms.size(), m_room->id, room.position.x, room.position.y, m_room->info.restriction.ToString(), open, locked, walled,
			m_room->geometry.enemySpawns.ellipses.size());
	}

	void DemuxWorld::ChangeRoomIfRequested()
	{
		if (!IsPlayerAlive())
		{
			return;
		}

		const troidgen::Link* link = m_ecs->GetEngine().GetComponent<PlayerComponent>(m_player).gotoRoom;
		if (link == nullptr || link->connectedRoom == nullptr || link->connectedLink == nullptr)
		{
			return;
		}

		// The player appears at the connected link of the next room, with its state.
		troidgen::Room& next = *link->connectedRoom;
		const glm::ivec2 spawn = GetArrivalSpawnPx(*link->connectedLink);
		SavePlayerState();
		EnterRoom(next, spawn);
	}

	void DemuxWorld::SavePlayerState()
	{
		secs::Engine& engine = m_ecs->GetEngine();
		m_playerState.plc = engine.GetComponent<PlayerComponent>(m_player);
		m_playerState.prevlvc = engine.GetComponent<LinearVelocityComponent>(m_player).linearVelocity;
		m_playerState.ac = engine.GetComponent<AttackComponent>(m_player);
		m_playerState.sc = engine.GetComponent<ShootComponent>(m_player);
		m_playerState.wc = engine.GetComponent<WeaponComponent>(m_player);
		m_playerState.gc = engine.GetComponent<GaugeComponent>(m_player);
		m_playerState.stc = engine.GetComponent<StaminaComponent>(m_player);
		m_playerState.uc = engine.GetComponent<UpgradesComponent>(m_player);
		m_playerState.hc = engine.GetComponent<HealthComponent>(m_player);
	}

	bool DemuxWorld::IsGameOver() const
	{
		return m_gameOver;
	}

	bool DemuxWorld::IsPlayerAlive() const
	{
		return m_player.IsValid() && m_ecs->GetEngine().HasComponent<PlayerComponent>(m_player);
	}

	void DemuxWorld::BuildTilemapNode()
	{
		aether::GEngine->RemoveNode(m_tilemapNode);

		// Tile layer i is drawn at depth i * step: bg 0, collision 10. The z check negates the
		// step, which puts the opaque bg layer in front of the walls.
		const float zStep = m_invertTileLayerZ ? -config::kTileLayerZStep : config::kTileLayerZStep;
		m_tilemapNode = aether::GEngine->CreateTilemapNode(m_room->tilemap, zStep);
	}

	void DemuxWorld::HandleDebugKeys()
	{
		using input::Action;
		using input::IsJustPressed;

		const auto& rooms = m_generated->rooms;
		const bool next = IsJustPressed(Action::DebugNextRoom);
		const bool previous = IsJustPressed(Action::DebugPreviousRoom);
		if ((next || previous) && IsPlayerAlive() && !rooms.empty())
		{
			const auto count = rooms.size();
			const auto current = std::size_t(std::distance(rooms.begin(), std::find(rooms.begin(), rooms.end(), m_currentRoom)));
			const std::size_t target = next ? (current + 1) % count : (current + count - 1) % count;
			SavePlayerState();
			m_playerState.prevlvc.reset();
			EnterRoom(*rooms[target], std::nullopt);
		}

		if (IsJustPressed(Action::DebugToggleAbilities) && IsPlayerAlive())
		{
			auto& upgrades = m_ecs->GetEngine().GetComponent<UpgradesComponent>(m_player);
			const bool grant = !(upgrades.hasDash && upgrades.hasSJump);
			upgrades.hasDash = grant;
			upgrades.hasSJump = grant;
			AETHER_LOG(LogDemux, Info, "Debug: dash and superjump {} (the doors follow from the next room).", grant ? "granted" : "removed");
		}

		if (IsJustPressed(Action::DebugTileDepth))
		{
			m_invertTileLayerZ = !m_invertTileLayerZ;
			BuildTilemapNode();
			AETHER_LOG(LogDemux, Info, "Tile layer depth step {}: the walls should be {}.",
				m_invertTileLayerZ ? "negated" : "normal", m_invertTileLayerZ ? "hidden behind bg" : "visible");
		}

		if (IsJustPressed(Action::DebugOverlay))
		{
			m_showOverlay = !m_showOverlay;
		}

		if (IsJustPressed(Action::DebugReloadTuning))
		{
			Tuning::Load();
			if (IsPlayerAlive())
			{
				// The guns are made from the tuning: rebuild them (as the menu does after a stat
				// change), so the new numbers apply to the next shot.
				secs::Engine& engine = m_ecs->GetEngine();
				auto& weapons = engine.GetComponent<WeaponComponent>(m_player);
				for (WeaponModel& model : weapons.weaponModel)
				{
					model = model.ws.MakeModel();
				}
				const WeaponModel& selected = weapons.weaponModel[std::size_t(weapons.selectedWeapon)];
				engine.GetComponent<AttackComponent>(m_player).attackCooldown = selected.rate;
				engine.GetComponent<ShootComponent>(m_player).bulletConfigs = selected.bulletEntries;
			}
			AETHER_LOG(LogDemux, Info, "Debug: tuning reloaded (player and slime stats apply from the next room, starting values and pickups from the next run).");
		}
	}

	void DemuxWorld::UpdateCamera()
	{
		// A dead player leaves the camera where it was.
		if (!IsPlayerAlive())
		{
			return;
		}

		// The center of the player's body, in the original's meters.
		const rzml::Recti& aabb = m_ecs->GetEngine().GetComponent<AABBComponent>(m_player).aabb;
		float x = float(aabb.GetX() + aabb.GetW() / 2) * config::kPixelsToMeters;
		float y = float(aabb.GetY() + aabb.GetH() / 2) * config::kPixelsToMeters;
		m_scroller.Step(x, y);

		// LibGDX's camera position is the center of the view; aether's is minus the view's
		// bottom-left corner.
		const float left = x * config::kMetersToPixels - float(config::kViewWidthPx) / 2.f;
		const float bottom = y * config::kMetersToPixels - float(config::kViewHeightPx) / 2.f;
		aether::GEngine->GetCamera(aether::render::CameraFlags::Default)->SetPosition(-left, -bottom);
	}

	void DemuxWorld::UpdateHud(float dt)
	{
		Notifications& notifications = m_ecs->GetNotifications();
		notifications.ttl -= dt;

		// After death the HUD keeps the last values (the original read the dead player's components,
		// which nothing changed any more).
		if (!IsPlayerAlive())
		{
			return;
		}

		secs::Engine& engine = m_ecs->GetEngine();
		const HealthComponent& hc = engine.GetComponent<HealthComponent>(m_player);
		const GaugeComponent& gac = engine.GetComponent<GaugeComponent>(m_player);
		const StaminaComponent& stc = engine.GetComponent<StaminaComponent>(m_player);
		const WeaponComponent& wep = engine.GetComponent<WeaponComponent>(m_player);
		const UpgradesComponent& uc = engine.GetComponent<UpgradesComponent>(m_player);

		Hud::Values values;
		values.hp = hc.currentHP;
		values.maxHP = hc.maxHP;
		values.gauge = gac.currentGauge;
		values.maxGauge = gac.maxGauge;
		values.stamina = stc.current;
		values.maxStamina = stc.max;
		values.weaponSlot = wep.selectedWeapon;
		values.gunName = uc.GunName(wep.selectedWeapon);
		m_hud->Show(values, notifications);
	}

	void DemuxWorld::OpenMenu()
	{
		// The menu reads the player's components, which a dead player no longer has.
		if (!IsPlayerAlive())
		{
			return;
		}

		// MenuScreen always shows from where it was left, which is the map: leaving it took Escape
		// on the map.
		m_hud->SetVisible(false);
		m_menu = std::make_unique<MenuView>(m_assets, m_layout, m_generated->rooms, m_menuState);
	}

	void DemuxWorld::CloseMenu()
	{
		m_menu = nullptr;
		m_hud->SetVisible(true);
	}

	void DemuxWorld::DrawOverlay()
	{
		DrawSolidCells(m_roomCollision->GetQuery(Walls::Player));
		DrawRoomGeometry(m_room->geometry);
		m_ecs->GetTriggers().VisitTriggers(&DrawTriggerBox);

		secs::Engine& engine = m_ecs->GetEngine();
		engine.Visit([&engine](const secs::Entity& e) {
			if (engine.HasComponent<AABBComponent>(e))
			{
				DrawSolidRect(engine.GetComponent<AABBComponent>(e).aabb);
			}
		});
	}

	void DemuxWorld::LogCatalog() const
	{
		AETHER_LOG(LogDemux, Info, "Room catalog: {} maps from '{}'.", m_catalog.Size(), kMapsFolder);
		for (std::size_t i = 0; i < m_catalog.Size(); ++i)
		{
			const RoomMap& room = m_catalog.At(i);
			const auto& info = room.info;
			const auto& geometry = room.geometry;
			AETHER_LOG(LogDemux, Info,
				"  {} {}: {}x{} blocks, {} links, constraint {}, needed {}; {} enemy limits, {} enemy spawns, {} ability pickup slots.",
				i, room.id, info.size.x, info.size.y, info.linkInfo.size(), info.restriction.ToString(), info.neededRooms,
				CountShapes(geometry.enemyLimits), CountShapes(geometry.enemySpawns), CountShapes(geometry.abilityPickups));
		}
	}

}
