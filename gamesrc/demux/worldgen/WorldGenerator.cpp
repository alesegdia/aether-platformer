#include "demux/worldgen/WorldGenerator.h"

#include "demux/assets/RoomCatalog.h"
#include "demux/core/DemuxLog.h"
#include "demux/core/GameConfig.h"
#include "demux/core/Tuning.h"

#include <troidgen/troidgen.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <limits>
#include <random>
#include <string>
#include <utility>

namespace Demux {

namespace {

using troidgen::BiggestGroupFilter;
using troidgen::ExactRoomProvider;
using troidgen::ExactRoomProviderValidator;
using troidgen::GenerationError;
using troidgen::GraphBuilder;
using troidgen::GroupExtractor;
using troidgen::LayoutBuilder;
using troidgen::LayoutBuilderConfig;
using troidgen::LinkBuilder;
using troidgen::Random;
using troidgen::Rect;
using troidgen::RestrictionSet;
using troidgen::Room;
using troidgen::RoomInfo;
using troidgen::RoomPool;
using troidgen::RoomRestrictionValidator;
using troidgen::RoomType;

// Seeds that fail are replaced by the next one; this many in a row means something is broken.
constexpr int kMaxSeedAttempts = 100;

// Random seeds stay below 2^53, so the logged value can be written in boot.lua (a Lua number).
constexpr int64_t kMaxRandomSeed = (int64_t(1) << 53) - 1;

// The restriction sets of the original's two zones: "0000" (reachable from the start) and "1000"
// (needs ability 0).
RestrictionSet Level0Restriction()
{
    return RestrictionSet { false, false, false, false };
}

RestrictionSet Level1Restriction()
{
    return RestrictionSet { true, false, false, false };
}

int64_t PickRandomSeed()
{
    std::random_device device;
    const auto now = std::chrono::steady_clock::now().time_since_epoch().count();
    std::seed_seq sequence { device(), device(), static_cast<unsigned int>(now) };
    std::mt19937_64 engine(sequence);
    return std::uniform_int_distribution<int64_t>(1, kMaxRandomSeed)(engine);
}

int64_t NextSeed(int64_t seed)
{
    return seed == std::numeric_limits<int64_t>::max() ? 1 : seed + 1;
}

// Tmx.GetRoomsOfTypeFitting.
void AddRoomsFitting(ExactRoomProvider& provider, const std::vector<const RoomInfo*>& catalog, const RestrictionSet& rs)
{
    for (const RoomInfo* info : catalog)
    {
        if (info->rtype == RoomType::Common && info->restriction.Resolves(rs))
        {
            provider.Add(*info);
        }
    }
}

// Tmx.GetRoomsOfTypeAndRestriction.
void AddRoomsExactly(ExactRoomProvider& provider, const std::vector<const RoomInfo*>& catalog, const RestrictionSet& rs)
{
    for (const RoomInfo* info : catalog)
    {
        if (info->rtype == RoomType::Common && info->restriction == rs)
        {
            provider.Add(*info);
        }
    }
}

// MultipleConstraintComposer.addNotAdded.
void AddNotAdded(std::vector<Room*>& result, const std::vector<Room*>& tmp)
{
    for (Room* room : tmp)
    {
        if (std::find(result.begin(), result.end(), room) == result.end())
        {
            result.push_back(room);
        }
    }
}

// MultipleConstraintComposer.compose: at least 10 "0000" rooms, then "1000" rooms until there are
// 20 and 40 rooms (the dropped "0000" rooms of the first phase are put back each round). Same as
// ComposeDemux in libs/troidgen/tests, which checks it against the original library's output.
std::vector<Room*> ComposeLayout(const std::vector<const RoomInfo*>& catalog, RoomPool& pool, Random& rng)
{
    const LayoutBuilder builder {};
    LayoutBuilderConfig config;
    config.spawnRect = Rect(-30.f, -30.f, 30.f, 30.f);
    config.numIterations = 20;

    config.osc.separationParameter = 1.f;
    config.osc.enableTweakNearSeparation = true;
    config.osc.resolution = 1;
    config.osc.enclosingRect = Rect(-20.f, -15.f, 150.f, 150.f);

    config.spawnRect = Rect(-8.f, -8.f, 30.f, 30.f);

    const RestrictionSet rs1 = Level0Restriction();
    const RestrictionSet rs2 = Level1Restriction();

    // The loops below end in the original; the guard only stops a broken port from spinning.
    int rounds = 0;
    const auto guard = [&rounds] {
        if (++rounds > 1000)
        {
            throw GenerationError("compose: too many rounds");
        }
    };

    std::vector<Room*> result;
    {
        ExactRoomProvider provider;
        AddRoomsFitting(provider, catalog, rs1);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, pool, rng);
    }

    const float k = 0.0001f;

    while (result.size() < 10)
    {
        guard();
        ExactRoomProvider provider;
        AddRoomsFitting(provider, catalog, rs1);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, result, pool, rng);
    }

    const std::vector<Room*> tmp = result;

    while (result.size() < 20)
    {
        guard();
        config.spawnRect.position.x -= k;
        config.spawnRect.position.y -= k;
        config.osc.enclosingRect.position.x -= k;
        config.osc.enclosingRect.position.y -= k;
        ExactRoomProvider provider;
        AddRoomsExactly(provider, catalog, rs2);
        AddNotAdded(result, tmp);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, result, pool, rng);
    }

    while (result.size() < 40)
    {
        guard();
        config.spawnRect.position.x += k;
        config.spawnRect.position.y += k;
        config.osc.enclosingRect.position.x += k;
        config.osc.enclosingRect.position.y += k;
        ExactRoomProvider provider;
        AddRoomsExactly(provider, catalog, rs2);
        AddNotAdded(result, tmp);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, result, pool, rng);
    }

    return result;
}

// MapPickupCollector.buildRoomPickupHash: one empty entry per "ability-pickups" ellipse of each
// room's map, in room order, also appended to all.
void CollectPickupSlots(GeneratedWorld& world, const RoomCatalog& catalog, const std::vector<Room*>& rooms, std::vector<PickupEntry*>& all)
{
    for (Room* room : rooms)
    {
        const RoomMap* map = catalog.Find(room->rinfo);
        if (map == nullptr)
        {
            throw GenerationError("a room without a map");
        }

        std::vector<PickupEntry>& entries = world.pickups[room];
        entries.clear();
        for (const RoomRect& ellipse : map->geometry.abilityPickups.ellipses)
        {
            PickupEntry entry;
            entry.position = { ellipse.x / config::kMetersToPixels, ellipse.y / config::kMetersToPixels };
            entries.push_back(entry);
        }

        // The map's vectors never change size from here on, so the pointers stay valid.
        for (PickupEntry& entry : entries)
        {
            all.push_back(&entry);
        }
    }
}

// The zone's pickups in the original's order: its unique ones, the gauge and stamina upgrades in
// turns, the ability points. (Not the heals: they are placed after both zones.)
std::vector<PickupType> MakeZonePickups(std::vector<PickupType> unique, const ZonePickups& counts)
{
    std::vector<PickupType> pickups = std::move(unique);
    for (int i = 0; i < std::max(counts.gaugeUpgrades, counts.staminaUpgrades); ++i)
    {
        if (i < counts.gaugeUpgrades)
        {
            pickups.push_back(PickupType::IncGauge);
        }
        if (i < counts.staminaUpgrades)
        {
            pickups.push_back(PickupType::IncStamina);
        }
    }
    pickups.insert(pickups.end(), std::size_t(counts.abilityPoints), PickupType::IncSp);
    return pickups;
}

// RestartGameScreen.placePickups: each pickup in order goes to the first slot of a freshly
// shuffled list of the free slots. The original crashed when the slots ran out; the counts come
// from tuning.ini now, so the last pickups are left out instead (the unique ones go first).
void PlacePickups(const char* zone, const std::vector<PickupType>& pickups, const std::vector<PickupEntry*>& slots, Random& rng)
{
    std::vector<PickupEntry*> entries;
    for (PickupEntry* slot : slots)
    {
        if (!slot->pickupType.has_value())
        {
            entries.push_back(slot);
        }
    }

    for (std::size_t i = 0; i < pickups.size(); ++i)
    {
        if (entries.empty())
        {
            AETHER_LOG(LogDemux, Warning, "The {} zone ran out of pickup slots ({} in all): {} pickups are left out (tuning.ini).", zone,
                slots.size(), pickups.size() - i);
            return;
        }
        troidgen::Shuffle(entries, rng);
        entries.front()->pickupType = pickups[i];
        entries.erase(entries.begin());
    }
}

std::unique_ptr<GeneratedWorld> TryGenerate(const RoomCatalog& catalog, int64_t seed)
{
    auto world = std::make_unique<GeneratedWorld>();
    world->seed = seed;
    world->rng.SetSeed(seed);
    Random& rng = world->rng;

    // compose, then the room graph (neighbours) and the doors.
    std::vector<Room*> result = ComposeLayout(catalog.GetRoomInfos(), world->pool, rng);
    GraphBuilder().Build(result);
    LinkBuilder().Generate(result, rng);
    world->rooms = result;

    // A random room of the biggest group of connected "0000" rooms.
    RoomRestrictionValidator only0000(Level0Restriction());
    std::vector<Room*> start = BiggestGroupFilter().Filter(GroupExtractor().Solve(result, &only0000));
    troidgen::Shuffle(start, rng);
    if (start.empty())
    {
        throw GenerationError("no start room");
    }
    world->startRoom = start.front();

    std::vector<Room*> level0Rooms;
    std::vector<Room*> level1Rooms;
    const RestrictionSet level0 = Level0Restriction();
    for (Room* room : result)
    {
        if (room->rinfo->restriction == level0)
        {
            level0Rooms.push_back(room);
        }
        else
        {
            level1Rooms.push_back(room);
        }
    }

    // 5 gauge, 5 stamina and 10 ability point pickups per zone in the original.
    const PickupTuning& tuning = Tuning::Get().pickups;
    const std::vector<PickupType> level0Pickups = MakeZonePickups(
        { PickupType::AbilityDash, PickupType::AbilitySJump, PickupType::BiMod, PickupType::SineMod }, tuning.startZone);
    const std::vector<PickupType> level1Pickups = MakeZonePickups({ PickupType::TriMod, PickupType::DemuxMod }, tuning.lockedZone);

    std::vector<PickupEntry*> level0Slots;
    std::vector<PickupEntry*> level1Slots;
    CollectPickupSlots(*world, catalog, level0Rooms, level0Slots);
    CollectPickupSlots(*world, catalog, level1Rooms, level1Slots);
    PlacePickups("start", level0Pickups, level0Slots, rng);
    PlacePickups("locked", level1Pickups, level1Slots, rng);

    // Port's heals, in the slots left. Placed last, so that without heals a seed places the other
    // pickups as before.
    PlacePickups("start", std::vector<PickupType>(std::size_t(tuning.startZone.heals), PickupType::Heal), level0Slots, rng);
    PlacePickups("locked", std::vector<PickupType>(std::size_t(tuning.lockedZone.heals), PickupType::Heal), level1Slots, rng);

    // The "1000" zone starts closed (a flag nothing read).
    for (Room* room : level1Rooms)
    {
        room->opened = false;
    }

    return world;
}

void LogWorld(const GeneratedWorld& world, double milliseconds)
{
    std::size_t level0Rooms = 0;
    std::size_t doors = 0;
    const RestrictionSet level0 = Level0Restriction();
    for (const Room* room : world.rooms)
    {
        if (room->rinfo->restriction == level0)
        {
            ++level0Rooms;
        }
        for (const troidgen::Link& link : room->links)
        {
            doors += link.IsConnected() ? 1 : 0;
        }
    }

    std::size_t slots = 0;
    std::size_t placed = 0;
    for (const auto& roomPickups : world.pickups)
    {
        for (const PickupEntry& entry : roomPickups.second)
        {
            ++slots;
            placed += entry.pickupType.has_value() ? 1 : 0;
        }
    }

    const Room& start = *world.startRoom;
    AETHER_LOG(LogDemux, Info,
        "World seed {} ({:.1f} ms): {} rooms ({} \"0000\", {} \"1000\"), {} doors, {} pickups in {} slots; start room {} at ({}, {}).",
        world.seed, milliseconds, world.rooms.size(), level0Rooms, world.rooms.size() - level0Rooms, doors / 2,
        placed, slots, start.rinfo->id, start.position.x, start.position.y);
}

}

std::unique_ptr<GeneratedWorld> GenerateWorld(const RoomCatalog& catalog, int64_t seed)
{
    int64_t current = seed != 0 ? seed : PickRandomSeed();
    for (int attempt = 0; attempt < kMaxSeedAttempts; ++attempt)
    {
        const auto begin = std::chrono::steady_clock::now();
        try
        {
            std::unique_ptr<GeneratedWorld> world = TryGenerate(catalog, current);
            const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - begin;
            LogWorld(*world, elapsed.count());
            return world;
        }
        catch (const GenerationError& error)
        {
            const int64_t next = NextSeed(current);
            AETHER_LOG(LogDemux, Warning, "World seed {} can not be generated ({}); trying seed {}.", current, error.what(), next);
            current = next;
        }
    }

    AETHER_LOG(LogDemux, Error, "No world could be generated from {} seeds in a row.", kMaxSeedAttempts);
    return nullptr;
}

}
