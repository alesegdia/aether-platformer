# Demux → Aether port: investigation, architecture & strategy

## Context
Demux (2015, LibGDX 1.7.2 / Java 8, unfinished jam game) is a procedurally generated metroidvania. Rooms are hand-made TMX chunks; the world layout is composed at startup by **troidgen** (alesegdia's Java lib, submodule `demux/game/troidgen`). Goal: port it to C++ on **Aether** inside `aether-platformer/gamesrc/demux` (scaffold already generated from the template), using **secs** (the engine's ECS) instead of demux's hand-rolled `com.alesegdia.demux.ecs`, and port **troidgen to C++ in-tree in aether-platformer** (no subrepo yet, nothing committed).

**Status:** investigation done, awaiting review. No code, CMake, asset or engine changes have been made yet; implementation starts at phase 0 (§9) once approved.

Outcome in one line: Demux runs in aether-platformer with the original art and behaviour (bugs included), a seedable C++ troidgen, secs ECS, movement on aether's tile solver plus hadron triggers, and four small opt-in engine fixes (hadron events/filters, 60/60 loop, sprite alpha, multi-key input). See §10 for decisions.

Sources: `c:\Users\alejandro.segui\repos\demux\game` (Java), `aether-platformer/` (C++ games + `module/aether` engine submodule). Java paths below are relative to `demux/game/core/src/com/alesegdia/demux/`.

---

## 1. Original architecture & dependencies

### 1.1 Modules
| Gradle module | Contents | Deps |
|---|---|---|
| `desktop` | `DesktopLauncher` (LWJGL2 backend, 800x600, title "Demux") | core, gdx-backend-lwjgl, natives |
| `core` | the game (~5k lines, 70 files) | troidgen, gdx, gdx-box2d, gdx-freetype, gdx-controllers*, libgdx-utils(-box2d)* |
| `troidgen` | layout generator (~1.9k lines + 10 test mains) | none (Swing only in `RectDebugger`) |

\* declared but **unused**: gdx-controllers, gdx-tools, ashley, box2dlights, gdx-ai, dermetfan libgdx-utils. No audio, no shaders, no saves, no gamepad code anywhere.

### 1.2 Package map (core)
```
GdxGame (Game)                      owns batch, ShapeRenderer, 3 cameras, 3 fonts, Physics, 4 screens
 ├─ screen/SplashScreen             splash.png, SPACE → RestartGameScreen
 ├─ screen/RestartGameScreen        world generation (troidgen) + pickup placement, then → MapGameplayScreen
 ├─ screen/MapGameplayScreen        room lifecycle (reset), frame loop, HUD, room transitions, ESC → menu
 ├─ screen/MenuScreen               minimap (ShapeRenderer), weapon slots, stat redistribution, ESC → back
 ├─ GameWorld (static instance)     secs-equivalent world: system list + entity factories (player/slime/entrance/bullet/pickup)
 ├─ ecs/                            Engine, Entity, EntitySystem, ComponentType, Component (to be REPLACED by secs)
 ├─ components/ (25)                pure data
 ├─ systems/ (17)                   logic per component family
 ├─ physics/                        Physics (Box2D world, body factories), CollisionLayers, MapBodyBuilder
 ├─ assets/                         Gfx (static textures/anims), Spritesheet, Tmx (map registry), TilemapWrapper, TmxRoomInfoLoader
 ├─ map/                            MultipleConstraintComposer (active), SingleConstraintComposer (dead), pickup/spawn collectors
 ├─ interp/ + Interpolators         Lerper/Square/Cubic min..max curves for weapon stats
 └─ BulletConfigs, WeaponStats, PickupType/Entry, PlayerRespawnData, DirectionUtils, CameraScroller, GameConfig
```
Global/static coupling: `GameWorld.instance`, `GameWorld.playerPositionComponent`, `Gfx.*`, `Tmx.mapHash`, `RNG.rng`, `Interpolators.Instance()`, screens reaching into each other (`g.restartScreen.pickupMap`, `g.tilemapScreen.gw.getPlayer()`).

### 1.3 Demux's own ECS (being replaced)
- `Entity`: `Component[64]` + `Bits`; `isDead` flag; `name`.
- `EntitySystem(Class...)`: "all-of" family; membership evaluated **only at `addEntity`** (components added later are ignored); `process(e)` per entity in insertion order (`LinkedList`); `notifyEntityRemoved`.
- `Engine`: `stepSystems` / `renderingSystems`; `step()` runs systems then `cleanupEntities()` (removes `isDead`); `Clear()` removes all.
- Order and timing matter for parity (see §5.3).

---

## 2. LibGDX systems & APIs used
| Area | APIs |
|---|---|
| App/lifecycle | `Game`, `Screen` (only `render(delta)` used; show/hide/resize/pause/dispose empty), `LwjglApplication(+Configuration)`, `Gdx.graphics.getDeltaTime/getWidth/getHeight/getFrameId` |
| 2D render | `SpriteBatch` (begin/end/draw/setProjectionMatrix), `Sprite` (setScale, setRotation, setOriginCenter, setAlpha, setPosition, setRegion, flip, draw(batch, alpha)), `TextureRegion`, `Texture`, `Animation` (getKeyFrame(t, loop=true), `PlayMode.LOOP_PINGPONG`) |
| Cameras | `OrthographicCamera` ×3 (`cam` meters, `menuCam` 168x126 px, `textCam` 800x600), `Camera.position/update/combined` |
| Shapes | `ShapeRenderer` Filled rects with RGBA (menu minimap; default 800x600 projection, never set) |
| Raw GL | `glClear/glClearColor`, `glEnable/Disable(GL_BLEND)`, `glBlendFunc(SRC_ALPHA, ONE_MINUS_SRC_ALPHA)` |
| Fonts | `FreeTypeFontGenerator` (`visitor1.ttf`, size 32), `BitmapFont.draw` (multi-line `\n`) |
| Tiled | `TmxMapLoader`, `TiledMap`, `OrthogonalTiledMapRenderer(unitScale=1/16)`, `MapProperties`, `MapObjects`, `Rectangle/Polygon/Polyline/Circle/Ellipse/TextureMapObject` |
| Box2D | `World(gravity (0,-10), sleep)`, `Body/BodyDef(Static/Dynamic)`, `Fixture/FixtureDef` + `Filter`(category/mask/group), `PolygonShape.setAsBox`, `CircleShape`, `ChainShape`, `ContactListener`(begin/end/pre/post), `WorldManifold.normal`, `setGravityScale`, `setBullet`, `setFixedRotation`, `setTransform`, `setLinearVelocity`, user data, `Box2DDebugRenderer` |
| Input | `Gdx.input.isKeyPressed / isKeyJustPressed`, `Input.Keys` (keyboard only) |
| Files | `Gdx.files.internal`, `FileHandle.list/extension/nameWithoutExtension` (enumerate `maps/*.tmx`) |
| Utils | `Vector2` (angle, nor, scl, sub, add), `Array`, `ObjectMap`, `Bits` |

---

## 3. LibGDX-independent logic vs framework-coupled code
**Pure (port almost verbatim):**
- **troidgen** (entire lib, only `java.util`; `RectDebugger` = Swing, drop).
- `WeaponStats`, `Interpolators` + `interp/*`, `BulletConfigs` (except texture ref), `PickupType/PickupEntry`, `PlayerRespawnData`, `GameConfig`, `DirectionUtils` (Vector2 only).
- World composition: `MultipleConstraintComposer`, pickup placement (`RestartGameScreen.show/placePickups`), `TmxRoomInfoLoader` string parsing of map properties.
- All component data; systems that only use `deltaTime`: `AttackTriggering`, `Gauge`, `Pain`, `CountdownDestruction`, `Dashing`, `Pickup` (+ `GameWorld.notify`), weapon menu state machine in `MenuScreen`.

**Coupled (rewrite against Aether / physics lib):**
- Physics: `Physics`, `PhysicsSystem` (contact router), `MapBodyBuilder`; body access in `Movement`, `UpdatePhysics`, `Flip`, `SineMovement`, `AIWalking`, `HumanController`, `GameWorld.make*`.
- Rendering: `DrawingSystem` (incl. afterimage trail), `AnimationSystem`, `Gfx`, `Spritesheet`, `TilemapWrapper`, `CameraScroller`, all screens' drawing, HUD, minimap.
- Input: `HumanControllerSystem`, screens.
- TMX access: `Tmx`, `MapObjectPositionCollector`, `MapPickupCollector`, `MapBodyBuilder`.

---

## 4. Assets, formats & loading
### 4.1 Loading systems (original)
- `Gfx.Initialize()`: eager, static; `Texture` per PNG; `Spritesheet(path, ROWS, COLS)` — **note: the String ctor swaps args, so the 2nd param is rows, 3rd is columns**; row 0 = top of image.
- `Tmx.Initialize()`: enumerates `assets/maps/*.tmx`, builds `TilemapWrapper` (TiledMap + renderer + `RoomInfo` from map props). Hashtable keyed by file name w/o extension (= room id).
- Fonts: FreeType at startup, 3 identical size-32 fonts (only `font` used).

### 4.2 Inventory (runtime-used)
| Asset | Format / dims | Use | In `aether-platformer/assets/demux`? |
|---|---|---|---|
| `tiacascoanim2.png` | 48x48, 3x3 of 16x16 | player: stand 0, jump(up/down) 1, walk 2-4 ping-pong @0.1s, dash 6 | yes |
| `entrance-sheet.png` | 64x32, 2 rows x 4 cols 16x16 | doors closed 0-3 / open 4-7; index R=0,L=1,T=2,B=3 | renamed `entrance-sheet-1.png` |
| `pickups-sheet.png` | 21x28, 4 rows x 3 cols 7x7 | 0 heal,1 incSp,2 dash,3 tri,4 sine,5 demux,6 sjump,7 incStamina,8 bi,9 incGauge | yes |
| `enemy-slime-sheet.png` | 32x7, 1x2 of 16x7 | slime walk 0-1 @0.2s | **missing** (has `enemy-slime.ase`) |
| `enemy-jumper-sheet.png` | 64x16, 1x4 | loaded, unused | **missing** |
| `bala.png` | 4x3 | player bullet (rotated by velocity angle) | **missing** |
| `menu.png` / `splash.png` | 168x128 | menu bg / splash | yes |
| `visitor1.ttf` | TTF | all text, size 32 | yes |
| `maps/*.tmx` (8) + `maps/tiles.png` 80x40 (8x8 tiles) | Tiled 1.0, CSV, embedded tileset | rooms | yes (identical) |

Extra in aether copy (not used by Java): `player-anims.{ase,json,png}` (from an old C++ jam attempt; its `meta.image` is an absolute `C:\Users\johnbob\...` path → would fail to load), `demux-bullets.ase`, `enemies-8x8.ase`, `menu-old.ase`, `entrance-sheet-2.png`. `assets/demux/boot.lua` is a copy of **enerjim's** (wrong `startingMap`, unused VaniaJumper values).

### 4.3 TMX room format (game-specific contract)
- 1 block = 12x10 tiles of 8 px (`BLOCK_X=12, BLOCK_Y=10`). Map size = `size` × block.
- Map props: `size="WxH"`, `links="X-Y-SIDES ..."` (block coords **y-up**, SIDES ⊂ {T,B,L,R}, one LinkInfo per letter), `constraint="0000"|"1000"` (RestrictionSet bits, char0=index0), `type=common` (passage/ability unused), `needed=N` (copies required by ExactRoomProvider).
- Layers: tile `bg`, `blocks`; object groups `collision` (rects; `0000-common_2x2` has 1 axis-aligned closed polyline), `pickups` (ellipses, **counted but never used**), `ability-pickups` (ellipses = pickup slots), `enemy-limits` (rects, enemy-only walls), `enemy-spawn-easy` (ellipses).
- Tileset tiles 2-5 carry a `link` prop (unused by code).
- 8 rooms: five `0000` (needed 1+3+3+3+3) + three `1000` (needed 3+2+6).

### 4.4 Units & coordinates (must be reproduced)
- `METERS_TO_PIXELS = 16`; tile 8 px = 0.5 m; block = 6 x 5 m.
- World camera: 10.5 x 7.875 m = **168 x 126 art px**, window 800x600 → non-integer scale ≈4.76.
- y-up everywhere (LibGDX flips TMX). Ellipse objects yield bottom-left corner (y-up).
- Sprites drawn centered at body position, size = texture px / 16, then pixel-snapped (`UpdatePhysicsSystem` rounds to 1/16 m).
- HUD text in an 800x600 space; HUD icons + menu in 168x126 px space; minimap in 800x600 screen px.

---

## 5. Lifecycle & execution flows
### 5.1 Startup → generation → play
1. `DesktopLauncher` → `GdxGame.create()`: batch, ShapeRenderer, cameras, `Tmx.Initialize()` (parse all rooms), `Gfx.Initialize()`, `Physics` (Box2D world + `PhysicsSystem` as contact listener), construct 4 screens (`MapGameplayScreen` ctor builds `GameWorld` + registers systems), `setScreen(splash)`, fonts.
2. **Splash**: draws `splash.png`; SPACE → `setScreen(restartScreen)`.
3. **RestartGameScreen.show()** (all in one frame):
   - `MultipleConstraintComposer.compose()` → phase1: `0000` rooms until ≥10; phase2: `1000` rooms until ≥20; phase3: until ≥40 (re-adds dropped rooms; may create disconnected components).
   - `GraphBuilder.build` (neighbours) → `LinkBuilder.generate` (**doors are created here**).
   - Start room = random room of the biggest connected `0000`-only group.
   - Split rooms lvl0 (`0000`) / lvl1 (`1000`); build pickup slots from `ability-pickups`; place 24 lvl0 pickups (DASH, SJUMP, BI, SINE, 5 GAUGE, 5 STAMINA, 10 SP) and 22 lvl1 (TRI, DEMUX, 5/5/10) with biased `Util.shuffle`; crashes if slots < pickups. HEAL is never placed.
   - lvl1 rooms `opened=false` (unused flag); `tilemapScreen.reset(start)`; `setScreen(tilemap)`.

### 5.2 Room load — `MapGameplayScreen.reset(room, prd)`
`gw.clear()` (removes all entities → PhysicsSystem destroys bodies) → `physics.Dispose()` (destroys remaining = map bodies) → `makePlayer` (default spawn px (32,40); carries PlayerComponent, Attack/Shoot/Weapon, Gauge, Stamina, Upgrades, velocity; **Health resets to 100, Dash/Graphics/Animation fresh**) → static bodies from `collision` (MAP) and `enemy-limits` (ENEMYLIMIT) → slimes at `enemy-spawn-easy` (respawn every visit, random dir) → `buildMapEntities`: door entity per connected link (sensor LINK body + closed/open anim; `1000` target rooms closed until hasDash && hasSJump) and a solid MAP blocker for unconnected or locked links → `CameraScroller` → `isVisited=true` → uncollected pickups for this room.

### 5.3 Gameplay frame (`MapGameplayScreen.render(delta)`)
1. F9 toggles Box2D debug.
2. `engine.step()` systems in order: HumanController → AttackTriggering → Gauge → Shooting → Animation → Dashing → Movement → CountdownDestruction → Pain → AIWalking → Physics(no-op) → UpdatePhysics → SineMovement → Pickup → Flip; then cleanup of `isDead`.
3. `physics.step(delta)`: fixed 1/60 accumulator, 10/5 iterations; contact callbacks set flags only.
4. Camera = player pos, then `CameraScroller` clamp (fixed center when map smaller than 2× viewport in that axis).
5. Clear, render tilemap, `DrawingSystem` (insertion order = draw order: player, slimes, doors, pickups, bullets), optional debug.
6. Room transition: if `plc.gotoRoom` (set by PLAYERLOGIC×LINK contact) → spawn pos at the connected link (+direction tweak) → `reset(connectedRoom, prd)`.
7. ESC → menu. HUD: gauge% (50,30) and stamina% (690,30) in textCam; notification (10,580) for 3 s; gauge/stamina icons in menuCam.

### 5.4 Menu (`MenuScreen`)
States MAP / SLOT / REDIST. MAP: minimap of visited rooms (F9 = all), current room blinking alpha `sin(frame/10)`, colours by restriction. 1-4 → SLOT (weapon stats text). R → REDIST: W/S select stat, SPACE buys (+1 costs current+1 AP), ESC saves (`makeModel`, keeps modifier) → SLOT → ESC → MAP → ESC → gameplay (world untouched; gameplay paused). Upgrade icons drawn from `UpgradesComponent`.

### 5.5 No game over, no win, no save, no dispose
Player death (`isDead`) only removes the player from systems → frozen soft-lock. `isPlayerDead()` unused.

### 5.6 Gameplay facts & quirks to preserve (or consciously fix)
- Controls: A/D move (2.5 m/s), SPACE jump (vy=5.75; superjump 8 if dashing && hasSJump, 10 stamina), E/Q dash ±6 m/s 0.3 s (10 stamina, hasDash, cancelled when airborne), C (just pressed) / V (held) shoot, 1-4 weapon slot, ESC menu, F9 debug. TAB `showMap` and DOWN `isPressingDown` set but unused; 1-way platforms category defined, unused.
- Velocity is **overwritten every frame** (`Movement` sets body vel = lvc); y keeps body vel except jump. Gravity -10.
- Grounded = begin contact PLAYERPHYSIC×MAP with normal.y≈-1; tracks a single `platform`; end contact with it → airborne.
- Player body: 2 box fixtures 0.28x0.72 m (PHYSIC) / 0.30x0.72 (LOGIC, non-sensor but only meets sensors). Slime: circle r=4px, LOGIC sensor + PHYSIC; walks 2 m/s, vy forced 0 each frame (sinks slowly); reverses on ENEMYLOGIC×ENEMYLIMIT.
- Damage: only PLAYERLOGIC×ENEMYLOGIC begin contact → player PainComponent += 1. **Bullets never damage enemies** (no callback; `BulletComponent.power` unused); bullets are sensors, pass through walls, die by TTL.
- Stamina regen applied twice per frame (effective 2×). Weapon cost = power+rate+speed+ttl. Slot i starts with WeaponStats(i,i,i,i). `BI_MOD` also sets slot 1 modifier=2 (bug). `makeDemuxType()` returns null (unreachable).
- Flip: art faces right; entities with flipX=false (default, incl. static doors) render mirrored.
- Afterimage trail: 5 sprite snapshots every 0.05 s, alpha 0.5 fading 1/s, shown while dashing/superjumping (player; slime has buffer but never enabled).
- Sine gun: bullet y = baseY + sin(t·40) m (amplitude 1 m!), set via `setTransform`.

---

## 6. Target engine findings (what Aether/secs/hadron actually provide)
- **Loop**: fixed **64 Hz update** (dt always 15625 µs, no catch-up) and **32 Hz render**; `SetUpdateFPS/SetRenderFPS` are **private** in `ApplicationBase.h:98-99`. `IScreen::Render()` is never called (`ApplicationBase.cpp:168`) — rendering is retained-mode scene graph.
- **Rendering**: sprite nodes (`GEngine->CreateSpriteNode`, `SetTextureRegion`, `SetXFlip`, `PlayAnimation`, `SetMaterial` + uniforms), tilemap nodes (`CreateTilemapNode`, y-flipped), text nodes (`.font` INI, FreeType, fixed size per file), cameras (Default/UI/Debug flags, `SetOrthographicSize`, position = −world), `TopDownMapScroller`, `IInstantRenderer` (wireframe AABB/rect/line only). Layers: only "default" + "ui" from game code.
- **Alpha**: `media/sprite.fs` discards a<0.1 and on-screen layers use default blend func (`glBlendFunc` commented out, `gl_application.cpp:234`) → **no translucent sprites**; only FBO-backed layer compositing blends.
- **Animation**: `Animation` Once/Loop/Repeat (no ping-pong), `Spritesheet`, `TextureRegion`, Aseprite JSON loader (hash/array).
- **Input**: `is_key_down / is_key_just_pressed` (only **one** just-pressed key tracked per tick), gamepad API exists. App currently quits on Escape; GameplayScreen binds **N1** to debug cam (conflicts with weapon slot 1).
- **TMX**: tmxparser + `TileMap/ObjectLayer`; ObjectLayer keeps only AABB+props (no ellipse/polyline) → use raw `Tmx::Map` objects for those.
- **Platformer plugin**: `ECSWorld` always pushes FlipFacing/Movement/TilemapCollision/Hadron systems; integer tile solver; no health/bullets/pickups. `RoomLayoutGameWorld` expects authored `doors`/`layout` layers — not usable for generated layouts.
- **Tile movement solver** (`map/TilemapMovementSolver.h`): `LegacyTilemapMovementSolver::Move(Recti& rect, int x, int y)` → `CollisionInfo{xCollision, yCollision, x/yCollisionNormal}`; rect = bottom-left, y-up; resolves X then Y against solid cells at the **destination edge only** (no sweep → sub-step fast moves); ramps/one-way/ledge-step only kick in for ramp/oneway cells. Query sources: `AetherTilemapCollisionQueryInterface` (tile layer) or `SimpleTileCollisionQueryInterface` (`rztl::Matrix2Di`, any cell size). `GetTilePos` truncates → coords must stay ≥ 0.
- **hadron** (`module/hadron`): AABB overlap only; no categories/masks/response; `CollisionHappened` re-emits Enter **every step** while overlapping and appends to an unbounded pair list; Exit only via `Update()` (plugin calls `Step()` → never); pairs hold `Body&` (dangling on removal). Usable as the trigger layer **after fixing** (see §7.3).
- **TMX geometry alignment**: most objects are 8 px aligned, but 5 are not (`0000-common_4x1` collision x=193 w=6.01 and a zero-width rect at x=376; limit at x=166; two `*_2x1` rects at y=32.0625/x=31.75) and door blockers sit on half tiles → collision grid uses **1 px cells**.
- **secs**: `secs::Engine`, `EntityProcessor::AddEntity/RemoveEntity` (deferred), `AddComponent<T>`, `TypedEntitySystem<Cs...>::Process(delta, e, cs&...)`, `SetExecutionPriority`, `OnEntityAdded/Removed`, membership re-evaluated on component change (better than Demux). Caveats: no entity generations (recycled ids), `TagEntity` wipes tags, `FreeComponent` never called, all-of aspects only.
- No Box2D anywhere in the engine.
- RNG: only `std::rand` helpers → troidgen brings its own.

### 6.1 troidgen internals (port notes)
- **Units/coords**: blocks (12x10 tiles), floats, y-up, `Rect.position` = bottom-left. `Link` = one door: `relCoord` cell + side; two links connect if rooms differ, `isTouching`, opposite sides, adjacent absolute cells. `isTouching` is also true for overlapping rects (GroupExtractor adds `!collideWith`).
- **`LayoutBuilder.generate`**: resets global RNG **unseeded** each call; loop until the validator passes (no cap; `numIterations` is dead): provider rooms → `RandomPlaceInRange` (inclusive ints, truncation) → `OverlapSolver` (fixed rooms by identity, previous best group stays fixed) → `GroupExtractor` → keep the biggest group (ties: first; may drop fixed rooms) → `notifySelected`. Its inner `LinkBuilder` call is a no-op.
- **`OverlapSolver`**: repulse by summed centroid deltas, random +[0,0.2) displacement (biased +x/+y), ±1 random push if zero, tweak scales by room size; clamp bug (right/bottom clamp sets origin to bound, not bound−size → possible endless loop); `Vec2.nor` quirk (`y` divided by the post-`x` length); final `Math.round` (ties toward +∞, unlike `std::round`).
- **`ExactRoomProvider`**: per-`RoomInfo` needed counts (identity-keyed `Hashtable` → iteration order differs per run), dead shuffle still consumes RNG, `isOk` lags one pass.
- **Game-side use**: `MultipleConstraintComposer` 3 phases (≥10 `0000`, ≥20 and ≥40 with `1000`, spawn/enclosing rects nudged ±0.0001), then `GraphBuilder` (neighbours) + `LinkBuilder` (one random door per adjacent pair — the real door creation), start group via `GroupExtractor` + `RoomRestrictionValidator(0000)` + `BiggestGroupFilter`. `FloydWarshallSolver`, `MinSpace` validator, `RestrictionSetFactory`, Swing `RectDebugger` unused.
- **Java-isms to mirror in C++**: `java.util.Random` LCG (`JavaRandom`: 48-bit, `nextInt(bound)` rejection loop, inclusive `nextInt(min,max)`, `nextFloat`, `nextBoolean`); biased `Util.shuffle` (2 `nextInt(n)` per element); left-to-right argument evaluation (split `nextInt` pairs into statements); identity equality for Room/Rect (pointer compare, insertion-ordered containers instead of hash maps); `Float.MIN_VALUE` = `denorm_min`; asserts were disabled; no `-ffast-math`/FP contraction.
- **C++ shape**: rooms owned by an arena (`std::vector<std::unique_ptr<Room>>`, rooms non-copyable; `clone()` recreates links), links stored without reallocation (pointers back to owner/connected link), `const RoomInfo*` templates owned by `RoomCatalog`.

---

## 7. Proposed C++ architecture
Principles: keep sim in **meters** (all original constants verbatim), convert to pixels only at solver/trigger/render boundaries (×16); no global singletons (a `DemuxSession` context is passed explicitly); retained scene-graph nodes owned by render components; **plain `secs::Engine`** with Demux-owned components/systems (not the platformer plugin's `ECSWorld`, whose implicit Movement/TilemapCollision/Hadron systems use px/tick velocities, one global solver and door-only hadron logic); engine changes are generic, opt-in, and carry no Demux logic.

### 7.1 Layout

```
aether-platformer/
  libs/troidgen/                      standalone C++17 static lib, namespace troidgen, NO aether deps (future subrepo)
    CMakeLists.txt
    include/troidgen/  Vec2 Rect Direction RestrictionSet RoomInfo LinkInfo Room Link LinkPair
                       JavaRandom LayoutBuilder(+Config) OverlapSolver(+Config) GroupExtractor GraphBuilder
                       LinkBuilder ExactRoomProvider Validators/Filters Matrix2D FloydWarshall(optional) Util
    src/*.cpp
    tests/troidgen_tests.cpp          ported Java tests + invariants (CTest)
  gamesrc/demux/
    DemuxApp, DemuxConfig             (exist) window/title; boot.lua: window, scale, seed, debug flags
    core/GameConfig.h                 constants (16 px/m, blocks, viewport, gameplay numbers)
    core/DemuxSession.h               generated world + persistent PlayerState + notifications (replaces statics & PlayerRespawnData)
    assets/DemuxAssets.*              textures, spritesheets, animations, fonts, materials (replaces Gfx/Spritesheet)
    assets/RoomCatalog.*              loads maps/*.tmx (sorted by id), parses props → troidgen::RoomInfo, keeps TileMap + Tmx::Map
    worldgen/WorldGenerator.*         MultipleConstraintComposer + start room + pickup placement → GeneratedWorld
    physics/CollisionLayers.h         category/mask bits copied from Java
    physics/RoomCollision.*           per-room 1 px collision grids (player / enemy) → SimpleTileCollisionQueryInterface → LegacyTilemapMovementSolver
    physics/KinematicStep.*           replaces b2World::Step: gravity, integration, sub-stepped solver moves, grounded transitions
    physics/TriggerWorld.*            hadron world + category-pair Enter/Exit router (port of PhysicsSystem callbacks)
    physics/PhysicsDebugDraw.*        F9 overlay (solid spans + trigger AABBs) via IInstantRenderer
    ecs/Components.h                  secs components (1:1 with Java data, Sprite/Body handles instead of LibGDX types)
    ecs/systems/*                     1 file per ported system, same order as §5.3
    ecs/DemuxEcs.*                    owns secs::Engine; registers systems; dt µs→s; applies removals before physics step
    DemuxFactory.*                    make{Player,Slime,Entrance,BlockedEntrance,Bullet,Pickup}
    DemuxWorld.*                      room lifecycle (LoadRoom/transition), camera scroller, frame orchestration
    render/RoomCameraScroller.*       port of CameraScroller (or TopDownMapScroller config)
    render/Afterimage.*               trail effect (sprite alpha via engine change E3)
    ui/Hud.*, ui/MinimapView.*, ui/WeaponMenu.*
    screens/SplashScreen, GameplayScreen (generation on Load), MenuScreen (subscreen over gameplay, gameplay paused)
  assets/demux/                       + original PNGs copied from the Java repo, visitor1.font, fixed boot.lua
```

### 7.2 Collision model — two colliders per entity (mirrors Box2D PHYSIC + LOGIC fixtures)
**Mover (solid response) = aether tile movement solver.**
- Per room, `RoomCollision` rasterizes TMX geometry into two `rztl::Matrix2Di` grids with **1 px cells** (row 0 = bottom, `SetInvertedY(false)`), each wrapped by `SimpleTileCollisionQueryInterface` + `LegacyTilemapMovementSolver` (no ramp/oneway cells → plain AABB vs solid):
  - `playerGrid` = `collision` rects + filled `collision` polylines + door blockers (= Box2D `MASK_PLAYERPHYSIC` ∩ solids).
  - `enemyGrid` = `playerGrid` + `enemy-limits` (= `MASK_ENEMYPHYSIC` + limits).
  - Zero-width rects rasterize as 1 px (Box2D skin still blocked them).
- `KinematicStep` runs where `physics.step()` ran (after ECS systems), dt = 1/60:
  1. `v.y += g · gravityScale · dt` (g = −10 m/s², Box2D order: velocity then position).
  2. target = pos + v·dt → px; `Move` in sub-steps of ≤ 1 cell (solver has no sweep).
  3. x/y collision → zero that velocity component (Box2D-like); float pos snapped to the resolved rect.
  4. grounded = landed this step or solid 1 px below. Transition false→true = old "PLAYERPHYSIC×MAP begin" (`grounded`, `jumping=false`, `superJump=false`); true→false = "end" (`jumping=true`).
- Entities without a mover (bullets, pickups) just integrate (they were sensors); sine bullets set position directly (old `setTransform`).
- Mover sizes: player 5x12 px (0.28x0.72 m + Box2D skin), slime 8x8 px (r = 4 px circle).

**Trigger (overlap events) = hadron, fixed (E1).**
- Each trigger is a hadron body with the Java `CollisionLayers` category/mask; `TriggerWorld` syncs positions after `KinematicStep`, updates, and routes Enter/Exit by category pair:

| Pair (Java `PhysicsSystem`) | Handler |
|---|---|
| PLAYERLOGIC × LINK | `plc.gotoRoom = link` |
| PICKUP × PLAYERLOGIC | add to `pickupsCollectedLastFrame` |
| ENEMYLOGIC × ENEMYLIMIT | flip `walkingLeft` |
| PLAYERLOGIC × ENEMYLOGIC | `pain += 1` |

- Trigger sizes (px): player 4.8x11.5; slime 8x8 + 1 px skin (so touching a limit fires, as Box2D's polygon skin did); pickup 4x4; link 9.6x3.2 / 3.2x9.6; enemy-limit rects (static). Bullets get inert PLBULLETS triggers (no handler = parity, ready for the later "bullets damage" fix). Map walls need no triggers.
- Handlers only set flags (as in Java); room transition still happens after the frame.

### 7.3 Engine changes (in `aether-platformer/module/aether`, uncommitted, defaults unchanged for other games)
| # | Change | Files |
|---|---|---|
| E1 | hadron: per-body `category`/`mask` filter; active-pair set → Enter once, Exit on separation and on `UnregisterBody`; pairs by `Body*` (no dangling refs); `Step()` performs the full update (also fixes the platformer plugin's missing Exit); clear dirty flag | `module/hadron/src/lib/hadron/{body.h,body.cpp,broadphase/broadphase.h,broadphase/bruteforcebroadphase.cpp}` |
| E2 | Make `SetUpdateFPS` / `SetRenderFPS` callable by apps (protected); `DemuxApp::Ready` sets 60/60 | `src/aether/core/ApplicationBase.h` |
| E3 | Sprite tint/alpha: `ISpriteNode::SetColor(vec4)` → `color` uniform in `sprite.fs`; alpha blending for sprites (blend func set in the sprite pass) | `src/aether/scene/spritenode.h`, `src/aether/render/gl/GLSpriteNode.cpp`, `media/sprite.fs` (+ re-sync `aether-platformer/media/`) |
| E4 | Input: remember every key just pressed in a tick (set instead of `last_key_pressed`) | `src/aether/core/input.cpp/.h` |

Regression check after E1-E4: enerjim and jojo still run unchanged.

### 7.4 Other key mappings
- `Entity.isDead` → `EntityProcessor::RemoveEntity` + `ForceApplyChanges()` right after the systems, before `KinematicStep` (dead entities never step, as with `cleanupEntities`).
- Removal hooks (`OnEntityRemoved`) unregister hadron bodies and remove sprite nodes (`GEngine->RemoveNode`); the plugin's `HadronCollisionSystem` already reads components in `OnEntityRemoved`, so that pattern works.
- Hadron user data = entity id value (no heap `secs::Entity*`); ids are never kept across ticks (secs recycles ids without generations).
- `GraphicsComponent.sprite` → `ISpriteNode*`; draw order = creation sequence → incrementing z (direction verified in phase 2).
- `AnimationComponent` → game-side frame player over `TextureRegion`s (ping-pong + "time never resets on anim switch"), not `PlayAnimation`.
- `CameraScroller` → ported verbatim in meters, then camera px; view 168x126 px, window 840x630 (`SetOrthographicSize(5)`); HUD layout scaled from 800x600.
- Player persists as `PlayerState` in the session; the entity is recreated per room exactly like `makePlayer(prd)` (HP reset etc.).
- RNG: one `troidgen::JavaRandom` (seed from boot.lua or time) shared by worldgen, slime direction and pickup shuffles.
- Screens: Splash → Gameplay (generates world in `Load`) ↔ Menu (subscreen, parent update off).

---

## 8. Compatibility matrix
| Original functionality | Needs from engine | Aether status | Plan |
|---|---|---|---|
| App window 800x600, title | window cfg | present (boot.lua) | 840x630, 5x integer scale |
| Screens + switching | screens | present (`GoToScreen`, subscreens) | 3 screens |
| Variable-dt logic + fixed 60 Hz physics | timestep | fixed 64 Hz, private setter | E2 → 60 Hz update, 1 physics step/tick |
| 60 fps rendering | render rate | **32 Hz, private setter** | E2 → 60 Hz render |
| Sprite draw centered, scaled, rotated, flipped | sprite nodes | present | render sync system |
| Translucent afterimages, minimap alpha | alpha blending | **missing** (cutout only) | E3 sprite tint/alpha |
| Ping-pong animation | anim modes | missing | game-side frame player |
| Spritesheet regions | Spritesheet/TextureRegion | present | DemuxAssets |
| TMX tile layers render (8px, CSV, embedded tileset) | tilemap node | present (verify Tiled 1.0 parse) | RoomCatalog |
| TMX map props | `TileMap::GetProperty` | present | RoomInfo parse |
| TMX rect/ellipse/polyline objects | object access | partial (AABB only) | raw `Tmx::Map` |
| Solid collision (player/enemy vs map, limits, blockers) | movement | `LegacyTilemapMovementSolver` (no filters, no sweep) | 2 per-room 1 px grids + sub-stepped `KinematicStep` |
| Sensors, category/mask, begin/end events | triggers | hadron (broken events, no filters) | E1 hadron fix + `TriggerWorld` router |
| Grounded via contact normal | ground check | `CollisionInfo.yCollisionNormal` | landed / 1 px probe, begin/end transitions |
| Physics debug draw (F9) | debug lines | wireframe only | InstantRenderer |
| Ortho camera + clamped scroller | camera | present | port scroller |
| Keyboard pressed / just pressed | input | present (1 just-pressed/tick) | E4 all just-pressed keys |
| FreeType text, multi-line, 800x600 space | text nodes | present (fixed size per .font) | `visitor1.font` on UI camera |
| Filled rect minimap | shapes | **missing filled** | 1x1 white texture sprite + E3 tint |
| Procedural room layout | — | not in engine | troidgen C++ lib |
| Seedable RNG | RNG | missing | `troidgen::JavaRandom` shared |
| ECS | secs | present | secs directly |
| Audio / gamepad | — | present but unused by original | out of scope |

---

## 9. Incremental porting strategy
Each phase ends runnable; parity checked against the Java build (`demux/game/run.bat`).

| # | Phase | Depends | Deliverable / milestone |
|---|---|---|---|
| 0 | Housekeeping | — | this doc (done); `assets/demux/boot.lua` (840x630, `orthoScale=5`, optional `seed`); copy `bala.png`, `enemy-slime-sheet.png`, `enemy-jumper-sheet.png`, `entrance-sheet.png` from the Java repo; `visitor1.font`; disable exit-on-Escape; debug cam `N1` → `F2`; lowercase `demux/` include + asset paths |
| E | **Engine changes** E1-E4 | — | §7.3; enerjim/jojo regression run (parallel with 1) |
| 1 | **troidgen C++** | — | `libs/troidgen` + `troidgen_tests` (Rect collide/touch, RestrictionSet table, link gen order, canConnect, link parsing, nor quirk, GroupExtractor, Graph/Link invariants, JavaRandom golden values, solver/layout properties, loop caps); CMake: `add_subdirectory(libs/troidgen)` in root `CMakeLists.txt`, link only into `demux`, test exe registered with CTest |
| 2 | Room catalog + render | 0 | load 8 rooms (sorted), parse props → `RoomInfo`; render one room at 168x126 px view / 5x; verify y-flip, z direction, Tiled 1.0 parse |
| 3 | Collision + player | 2, E | `RoomCollision` grids, `KinematicStep`, `TriggerWorld`, F9 overlay; player systems (HumanController, Dashing, Movement, UpdatePhysics, Flip, Animation, Draw); run/jump/dash in one room |
| 4 | Worldgen + rooms | 1, 3 | WorldGenerator, doors + blockers, transitions with PlayerState carry-over, CameraScroller, start room; traverse the whole generated world |
| 5 | Combat & enemies | 3 | Attack/Gauge/Shooting, bullets/TTL/Sine; slimes + enemy-limits + Pain/Health |
| 6 | Pickups & progression | 4, 5 | placement, PickupSystem, upgrades, lvl1 gating, notifications |
| 7 | UI | 4-6 | Splash, HUD, Menu (minimap, slots, redistribution) |
| 8 | Parity polish | all | afterimage trail, side-by-side feel review, quirk list sign-off |
| 9 | Bug-fix pass (later, separate) | 8 | fixes you pick from §5.6 (bullets damage, death/respawn, double regen, BI_MOD, HP reset…) |

Risks:
- **Collision feel vs Box2D**: solver resolves X then Y per sub-step (Box2D resolves contacts jointly) → corner behaviour can differ slightly; no ghost-edge snags between adjacent rects (original had some). Grounded uses landed/probe instead of contact normals. Tune by side-by-side comparison.
- Solver checks the destination edge only → sub-steps ≤ 1 px; fall speed is uncapped (doCap off), so sub-step count grows with speed (bounded by room height).
- **hadron E1** changes event semantics (Enter no longer repeats every step) → check the platformer plugin's door logic (`HadronCollisionSystem::IsHittingDoor`) and enerjim/jojo.
- **E3 blending** with depth testing: translucent sprites must draw after what they cover (z order); keep default opaque path unchanged for other games; re-sync `media/` after shader change.
- **secs**: deferred add → bullets start processing next tick (1-tick latency; Java processed them the same frame); recycled ids w/o generation → no stale `secs::Entity` across ticks; component storage never freed (bullets spawn constantly) — watch memory.
- **troidgen**: unbounded loops (LayoutBuilder, OverlapSolver clamp-bug corner lock, GroupExtractor) → add caps + regenerate with new seed; Java identity-hash ordering means bit-exact Java reproduction is impossible without patching Java.
- Pickup placement crashes in Java if slots < pickups → guard.
- Tiled 1.0 / embedded-tileset parse through tmxparser + `BuildMap` untested.
- Include/asset path casing (`Demux/` vs `demux/`) only works on Windows.
- Draw order/z direction in aether 2D scenes to verify early (phase 2).

---

## 10. Decisions
**Approved:**
1. Physics: aether `LegacyTilemapMovementSolver` for movement + fixed hadron for triggers (two colliders per entity, §7.2). No Box2D.
2. Engine edits allowed → E1-E4 (§7.3), generic and opt-in.
3. Original bugs ported 1:1; fixes in a later, separate pass (phase 9).
4. troidgen: same algorithm and quirks, seedable `JavaRandom` (Java LCG), deterministic insertion order, loop caps with reseed-retry; tests from the Java tests + invariants.
5. 840x630 window, 5x integer scale, same 168x126 px world view.
6. Engine loop 60 Hz update / 60 Hz render for Demux (E2).
7. Original Java art; missing PNGs copied from the Java repo.

**Defaults to apply unless overridden:**
8. Plain `secs::Engine` with Demux components (no platformer `ECSWorld`).
9. troidgen at `aether-platformer/libs/troidgen/`: own static lib + test exe, namespace `troidgen`, no aether deps (ready to become a subrepo). Nothing committed.
10. Debug FPS cam moved from `N1` to `F2`; app exit-on-Escape disabled (ESC opens the menu).
11. Collision grids with 1 px cells (exact for the misaligned TMX objects and half-tile door blockers).
12. Out of scope: gamepad, audio, save/load, game over / win condition.
13. This doc lives at `aether-platformer/docs/demux-port.md`.

## Reused engine pieces
`aether::tilemap::LegacyTilemapMovementSolver`, `SimpleTileCollisionQueryInterface`, `rztl::Matrix2Di` (`src/aether/map/`); `aether::tilemap::BuildMap` + `GEngine->CreateTilemapNode`; raw `Tmx::Map` objects (tmxparser) for ellipses/polylines; `GEngine->CreateSpriteNode`, `TextureRegion`, `Spritesheet` (`src/aether/render/`); `GEngine->CreateTextNode` + `.font`; `Camera::SetOrthographicSize/SetPosition`; `IInstantRenderer::DrawRect/DrawAABB`; `aether::core::is_key_down/is_key_just_pressed`; `aether::lua::LuaState` (DemuxConfig); `IScreen::GoToScreen/PushSubscreen/SetOnParentBehaviour`; `secs::Engine`, `TypedEntitySystem`, `EntityProcessor`; hadron `World`/`Body`.

## Verification (per phase)
- Build: `./cmake.ps1` (built and tested by hand; not run automatically).
- `troidgen_tests` via CTest: ported asserts + invariants; the same seed gives the same layout every run; loop caps never hit on 1000 seeds.
- Engine: enerjim and jojo still launch and play after E1-E4.
- Run `build/<cfg>/demux.exe` from the repo root next to the Java build (`demux/game/run.bat`): room look, jump apex (~1.65 m / 26 px), walk 2.5 m/s / dash 6 m/s, slime turning at limits, door placement and locks, pickup counts, HUD positions, menu flow.
- F9 overlay (solid spans + trigger AABBs) compared with Java's Box2DDebugRenderer.
