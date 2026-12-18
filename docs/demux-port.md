# Demux → Aether port: investigation, architecture & strategy

## Context
Demux (2015, LibGDX 1.7.2 / Java 8, unfinished jam game) is a procedurally generated metroidvania. Rooms are hand-made TMX chunks; the world layout is composed at startup by **troidgen** (alesegdia's Java lib, submodule `demux/game/troidgen`). Goal: port it to C++ on **Aether** inside `aether-platformer/gamesrc/demux` (scaffold already generated from the template), using **secs** (the engine's ECS) instead of demux's hand-rolled `com.alesegdia.demux.ecs`, and port **troidgen to C++ in-tree in aether-platformer** (no subrepo yet, nothing committed).

**Status:** phases 0 (housekeeping), E (engine changes E1-E5, §7.3), 1 (troidgen C++, §6.2), 2 (room catalog + render, §6.3), 3 (collision + player, §6.4), 4 (worldgen + rooms, §6.6), 5 (combat & enemies, §6.7), 6 (pickups & progression, §6.8), 7 (UI, §6.9) and 8 (afterimage trail, §6.10) written; none of phases 1-8 has been built or run yet (`troidgen_tests`, then `demux.exe` with the checks of §6.6-§6.10; re-run the CMake configure step first, new source files are globbed). The maps use tile-type collision like the other aether-platformer games (§6.4), and since phase 4 movement works like theirs too: the platformer plugin's gravity / movement / tile collision systems instead of a Box2D emulation (§6.5). Phase 8's side-by-side feel review and phase 9 (bug fixes) wait for you: the review needs a running build, and phase 9 needs your pick of fixes from §5.6.

Outcome in one line: Demux runs in aether-platformer with the original art and behaviour (bugs included), a seedable C++ troidgen, secs ECS, movement the aether-platformer way (the platformer plugin's tile-collision systems) plus hadron triggers, and five small opt-in engine fixes (hadron events/filters, 60/60 loop, sprite alpha, multi-key input, instant-renderer topologies freed). See §10 for decisions.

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
- Layers: tile `bg`, `blocks`; object groups `collision` (rects; `0000-common_2x2` has 1 axis-aligned closed polyline), `pickups` (ellipses, **counted but never used**), `ability-pickups` (ellipses = pickup slots), `enemy-limits` (rects, touched only by the enemies' logic sensor), `enemy-spawn-easy` (ellipses). *(The port's copies were converted to tile collision in phase 3: `blocks` → `collision` tile layer, `collision` object group removed, external `tiles.tsx`; §6.4.)*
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
- **TMX**: tmxparser + `TileMap/ObjectLayer`; ObjectLayer keeps only AABB+props (no ellipse/polyline), and tmxparser itself stores object x/y/width/height as **int** (truncated) → object geometry is read with tinyxml2 instead (§6.3).
- **Platformer plugin**: `ECSWorld` always pushes FlipFacing/Movement/TilemapCollision/Hadron systems; integer tile solver; no health/bullets/pickups. `RoomLayoutGameWorld` expects authored `doors`/`layout` layers — not usable for generated layouts.
- **Tile movement solver** (`map/TilemapMovementSolver.h`): `LegacyTilemapMovementSolver::Move(Recti& rect, int x, int y)` → `CollisionInfo{xCollision, yCollision, x/yCollisionNormal}`; rect = bottom-left, y-up; resolves X then Y against solid cells at the **destination edge only** (no sweep → sub-step fast moves); ramps/one-way/ledge-step only kick in for ramp/oneway cells. Query sources: `AetherTilemapCollisionQueryInterface` (tile layer) or `SimpleTileCollisionQueryInterface` (`rztl::Matrix2Di`, any cell size). `GetTilePos` truncates → coords must stay ≥ 0.
- **hadron** (`module/hadron`): AABB overlap only; no categories/masks/response; `CollisionHappened` re-emits Enter **every step** while overlapping and appends to an unbounded pair list; Exit only via `Update()` (plugin calls `Step()` → never); pairs hold `Body&` (dangling on removal). Usable as the trigger layer **after fixing** (see §7.3).
- **TMX geometry alignment**: most objects are 8 px aligned, but 5 are not (`0000-common_4x1` collision x=193 w=6.01172 and a zero-width rect at x=376 y=50 h=4; limit at x=166; two `*_2x1` rects at y=32.0625, one also at x=31.75) and door blockers sit on half tiles → the first plan rasterized them into 1 px grids. *Superseded in phase 3*: walls come from the tile layer (§6.4); all the fractional objects were collision objects.
- **secs**: `secs::Engine`, `EntityProcessor::AddEntity/RemoveEntity` (deferred), `AddComponent<T>`, `TypedEntitySystem<Cs...>::Process(delta, e, cs&...)`, `SetExecutionPriority`, `OnEntityAdded/Removed`, membership re-evaluated on component change (better than Demux). Caveats: no entity generations (recycled ids), `TagEntity` wipes tags, `FreeComponent` never called, all-of aspects only.
- No Box2D anywhere in the engine.
- RNG: only `std::rand` helpers → troidgen brings its own.

### 6.1 troidgen internals (port notes)
- **Units/coords**: blocks (12x10 tiles), floats, y-up, `Rect.position` = bottom-left. `Link` = one door: `relCoord` cell + side; two links connect if rooms differ, `isTouching`, opposite sides, adjacent absolute cells. `isTouching` is also true for overlapping rects (GroupExtractor adds `!collideWith`).
- **`LayoutBuilder.generate`**: resets global RNG **unseeded** each call; loop until the validator passes (no cap; `numIterations` is dead): provider rooms → `RandomPlaceInRange` (inclusive ints, truncation) → `OverlapSolver` (fixed rooms by identity, previous best group stays fixed) → `GroupExtractor` → keep the biggest group (ties: first; may drop fixed rooms) → `notifySelected`. Its inner `LinkBuilder` call is a no-op.
- **`OverlapSolver`**: repulse by summed centroid deltas, random +[0,0.2) displacement (biased +x/+y), ±1 random push if zero, tweak scales by room size; clamp bug (right/bottom clamp sets origin to bound, not bound−size → possible endless loop); `Vec2.nor` quirk (`y` divided by the post-`x` length); final `Math.round` (ties toward +∞, unlike `std::round`).
- **`ExactRoomProvider`**: per-`RoomInfo` needed counts (identity-keyed `Hashtable` → iteration order differs per run), dead shuffle still consumes RNG, `isOk` lags one pass.
- **Game-side use**: `MultipleConstraintComposer` 3 phases (≥10 `0000`, ≥20 and ≥40 with `1000`, spawn/enclosing rects nudged ±0.0001), then `GraphBuilder` (neighbours) + `LinkBuilder` (one random door per adjacent pair — the real door creation), start group via `GroupExtractor` + `RoomRestrictionValidator(0000)` + `BiggestGroupFilter`. `FloydWarshallSolver`, `MinSpace` validator, `RestrictionSetFactory`, Swing `RectDebugger` unused.
- **Java-isms to mirror in C++**: `java.util.Random` LCG (`troidgen::Random`: 48-bit, a `std::linear_congruential_engine` with the same parameters, `nextInt(bound)` rejection loop, inclusive `nextInt(min,max)`, `nextFloat`, `nextBoolean`); biased `Util.shuffle` (2 `nextInt(n)` per element); left-to-right argument evaluation (split `nextInt` pairs into statements); identity equality for Room/Rect (pointer compare, insertion-ordered containers instead of hash maps); `Float.MIN_VALUE` = `denorm_min`; asserts were disabled; no `-ffast-math`/FP contraction.
- **C++ shape**: rooms owned by an arena (`std::vector<std::unique_ptr<Room>>`, rooms non-copyable; `clone()` recreates links), links stored without reallocation (pointers back to owner/connected link), `const RoomInfo*` templates owned by `RoomCatalog`.

### 6.2 troidgen C++ — as implemented (phase 1)
Lives in `libs/troidgen/` (static lib `troidgen` + `troidgen_tests`, C++17, no Aether dependency, namespace `troidgen`). Overview, API sketch and the full list of differences from Java: `libs/troidgen/README.md`; golden-data workflow: `libs/troidgen/tests/golden/README.md`.

- **API shape.** Every Java class has a counterpart with PascalCase methods and the Java public fields kept as public members (`room.position`, `room.links`, `link.connectedRoom`, `room.isVisited`, `room.opened`). All randomness comes from a `Random&` argument. Rooms are created in a `RoomPool` and handled as `Room*`; `LayoutBuilder::Generate` keeps each attempt's temporary rooms in a scratch pool and moves only the final layout's rooms into the caller's pool (without this, Demux generation would keep every discarded attempt alive). `ExactRoomProvider::Add` also takes a `RoomInfo` directly, so the game does not need to build throwaway rooms to fill it. `ParseRoomSize` / `ParseRoomLinks` parse the TMX `size` / `links` properties exactly like `TmxRoomInfoLoader` (phase 2's `RoomCatalog` uses them).
- **Loop caps.** `OverlapSolverConfig::maxPasses` (100000) and `LayoutBuilderConfig::maxIterations` (10000) throw `GenerationError`; so do `GroupExtractor` with a duplicated room and `LayoutBuilder` with no rooms at all. Phase 4's `WorldGenerator` catches it and retries with the next seed.
- **Exact floats.** The float math sits in `.cpp` files built with `/fp:precise` (MSVC) or `-ffp-contract=off` (GCC/Clang), so the demux target's flags cannot change results; `FloatMath.h` has `Math.round(float)`, the saturating `(int)` cast, `Math.signum`, `Math.max`.
- **Bit-exact against the original Java.** `tests/golden/GoldenHarness.java` runs the *unmodified* Java library and writes `tests/golden_data.h`. Two tricks make it deterministic without patching Java: a validator wrapper that puts a shared seeded `RNG` back after `LayoutBuilder.generate()` replaces it (the validator is always called before the RNG is used), and `RoomInfo` subclasses whose `hashCode` makes the `ExactRoomProvider` `Hashtable` iterate in insertion order — the order the C++ port uses. So the "bit-exact reproduction is impossible without patching Java" risk from §9 did not materialise. The tests compare whole layouts bit for bit (ids, positions/sizes as float bits, every link connection, the Demux start room, and the next random number, which proves the same amount of randomness was consumed) for: random rooms with Demux's overlap settings, resolution 64, and 5 full Demux generations (`MultipleConstraintComposer` + graph + links + start room, seeds 1-5).
- **Findings from the golden runs.**
  - `Test_LayoutBuilder`'s own settings (enclosing 40x30, no size tweak) **never finish** in the original for any seed tried: a `jstack` of the stuck JVM showed `OverlapSolver.solve` looping (the clamp bug). The tests require the port to throw `GenerationError` for those seeds. Demux's settings (enclosing 150x150, size tweak on) finished every seed tried.
  - At resolution 64 the shrinking of fixed rooms is visible in the golden data (later attempts see the previous layout at 1/64 size). Demux uses resolution 1, where it is harmless.
  - `MultipleConstraintComposer` reuses one `OverlapSolverConfig` object by reference: the ±0.0001 nudges move both the spawn rectangle and the enclosing rectangle, and because spawn bounds are truncated toward zero, `(int)(-8 + 30 - 0.0001)` is 21, not 22. The C++ test port (`ComposeDemux` in `tests/troidgen_tests.cpp`) mirrors that; phase 4's `WorldGenerator` must too.
- **Tests** (`troidgen_tests`, also `ctest -C <cfg>` from `build/`): Java primitives against golden values, the Java test mains as assertions (`Test_RectCollision`, `Test_RectTouching`, `Test_Restrictions`), unit checks (link generation order, template link order, `CanConnect`, clone semantics, `GroupExtractor` with and without validator, overlap without connection, `RoomPool`, solver pass cap), the golden scenarios, and a pool-size check. `troidgen_tests --sweep 1000` also generates 1000 Demux worlds and fails if any hits a cap (slow; Release build).

### 6.3 Room catalog + render — as implemented (phase 2)
New files: `core/GameConfig.h` (the original's constants: 16 px/m, 8 px tiles, 12x10-tile blocks, 10.5 x 7.875 m view = 168x126 px, default spawn (32, 40) px, render depths), `core/DemuxLog.*` (`LogDemux` category for `AETHER_LOG`), `assets/RoomCatalog.*`, `render/RoomCameraScroller.*`, `debug/RoomDebugDraw.*`; `DemuxWorld` loads the catalog and runs a temporary room viewer; `GameplayScreen` fails its `Load` (the engine then closes the app) when the catalog does not load, and its `Unload` removes the tilemap node and the "game" key events.

- **`RoomCatalog`** (`Tmx.Initialize` + `TmxRoomInfoLoader`). Loads every `.tmx` of `assets/demux/maps`, **sorted by id in byte order** (`0000-common_4x1` sorts before `0000_common_2x1`: `-` < `_`). That is the order troidgen's golden harness used for the Demux catalog, so phase 4's generation can be checked against the golden layouts; the original iterated a `Hashtable` (deterministic per JVM, but meaningless). Per room it keeps:
  - `troidgen::RoomInfo` parsed from the map properties with troidgen's `ParseRoomSize` / `ParseRoomLinks` / `RestrictionSet::FromString` / `RoomTypeFromString`; `needed` (and `constraint-solved`) parsed strictly like `Integer.parseInt`; `needed-constraint` / `constraint-solved` only for passage / ability rooms, as in Java. `RoomMap`s are heap-allocated and never move, so `room->rinfo` pointers stay valid; `Find(const RoomInfo*)` maps a generated room back to its map.
  - the aether `TileMap` (`BuildMap`) for rendering;
  - the object geometry of the object layers the game reads (`enemy-limits`, `enemy-spawn-easy`, `ability-pickups`, `pickups`; `collision` until phase 3) in room pixels, y-up;
  - since phase 3, the `collision` tile layer (`RoomMap::collisionLayer`), required, and rejected when it has no solid tile (tileset properties lost).
- **Why tinyxml2 for objects.** tmxparser stores object x/y/width/height as `int` (`TmxObject.cpp` uses `IntAttribute`), which would truncate the three fractional collision rects (`x=31.75`, `y=32.0625` twice, `width=6.01172`). The catalog reads the object groups with tinyxml2 (bundled with tmxparser, already on the include path) and reproduces LibGDX 1.7.2's `TmxMapLoader.loadObject` with `flipY`: `y' = mapHeightPx - y` in float; rectangles and ellipses store their bottom-left corner (`y' - height`); polylines/polygons store transformed vertices (`position + (px, -py)`); tile objects (`gid`) are skipped, as every reader in the original skipped them; a missing width/height is 0 (the `x=376` rect in `0000-common_4x1` has width 0; phase 3 rasterizes it 1 px wide).
- **Stricter than the original, deliberately.** A missing map property or object layer, a malformed `size`/`links`/`needed`, or tiles that are not 8 px fail the load with a logged error (the original threw a `NullPointerException` or similar). A map whose tile size disagrees with its `size` property only warns (the original never checked; doors would not line up).
- **Tile rendering matches LibGDX.** `TilemapTopology` puts TMX row 0 at the top with the origin at the bottom-left of the map (`top = (H - row - 1) * th`), the same y-up space LibGDX's flipped loader used, so object coordinates and tiles line up without conversion. Only tile layers are baked (layers hidden in Tiled are skipped); tile layer *i* is drawn at depth *i* × `kTileLayerZStep` (bg 0, blocks 10). Tiled 1.0 maps with CSV data and an embedded tileset without `columns` parse fine through tmxparser (columns come from the image width). Both tile shaders discard alpha < 0.1; the bg tile is fully opaque black. Textures default to nearest filtering, so 5x stays crisp.
- **Z direction.** The orthographic projection is `glm::ortho(…, near -1e6, far 1e6)` with the default `GL_LESS` depth test, so **higher z is in front**. Entities must therefore sit above 10 (the blocks layer), and "draw order = creation order" from §7.4 becomes increasing z. The viewer's F7 key re-bakes the tilemap with the depth step negated: if the blocks vanish behind the opaque bg, the direction is confirmed at runtime (painter's order alone would keep them visible).
- **Camera.** aether's camera position is *minus* the bottom-left corner of the view (`view = translate(position)`, projection `0..viewport/orthoScale`), while LibGDX's is the view center. With the 168x126 px view: `SetPosition(-(cx·16 − 84), −(cy·16 − 63))` for a center (cx, cy) in meters. `SetOrthographicSize(orthoScale)` is set from boot.lua (it was never set before), and `DemuxWorld::Init` warns when the window is not exactly 168x126 × orthoScale. The clear color is black, as `MapGameplayScreen` cleared it.
- **`RoomCameraScroller`** is `CameraScroller` ported now (planned for phase 4) because placing the camera in a room needs it: same statements and order, map size in tiles, view compared in tiles (21 x 15.75), clamps in meters. On an axis where the room is at most 21 (15.75) tiles, the camera stays on the room center, so 1x1 rooms appear centered with black around them; wider/taller rooms scroll and are clamped to their edges. Clamped and player-snapped centers are whole pixels, so the view never sits between pixels.
- **Room viewer (temporary; phase 3 replaced it with the player, §6.4).** F5 / F6 previous / next room of the catalog (resets the focus to the default spawn), arrow keys move the camera focus 2 px per update (clamped to the room), F7 depth check (above), F9 object overlay: collision green, enemy limits red, enemy spawns yellow, ability-pickup slots cyan, unused `pickups` slots magenta. The overlay must sit exactly on the solid tiles of the `blocks` layer; that is the y-flip check. Every room's parsed properties and object counts are logged at startup (`LogDemux`).
- **Debug draw caveats.** `IInstantRenderer` shapes queued with a TTL of −1 are drawn by the next rendered frame only. Update and render run on separate 60 Hz timers, and the update timer drifts by a few µs per tick, so very rarely a frame renders without a fresh update and the overlay blinks for one frame. Harmless. **Engine leak (fixed by E5, §7.3):** every `DrawAABB` / `DrawLine` builds a new `GLTopology` through `TopologyFactory`, which `GLRenderModule` kept in `m_allTopologies` forever; `IInstantRenderer::Draw` deleted the drawable but not its topology. With F9 on in `0000-common_2x2` (~40 shapes + 16 polyline segments) that was ~3400 GL buffer sets per second never freed (enerjim's per-update `DebugTilemap` leaked the same way). E5 destroys the topology when its drawable expires, so the overlay can stay on.
- **Not done yet** (done in phase 3): the ECS was still the scaffold's `DemuxECS : ECSWorld`; no sprites.

### 6.4 Collision + player — as implemented (phase 3)
> **Partly superseded in phase 4 (§6.5):** the movement below (`KinematicBody`, `PhysicsStepSystem`, `UpdatePhysicsSystem`, Demux's own `TransformComponent`) was replaced, on request, by the platformer plugin's components and systems. The maps, `RoomCollisionQuery`, the solver facts, the ground begin/end semantics and the logic systems' order still hold.

**Maps switched to tile-type collision** (requested: walls as tile types, the way enerjim and jojo do it, not TMX geometry). Convention: a visible tile layer named `collision` whose tiles carry the aether `collision` tile property (`solid` / `oneway` / `ramp` + `slope`/`offset` / `empty`, read by `TileSet`).
- New `assets/demux/maps/tiles.tsx` (external tileset over `tiles.png`, 80x40, 50 tiles of 8 px): `collision=solid` on tile ids 0, 2-7, 12-17, 22-27 (every wall tile; 1 is the opaque black background tile); the `link` props of tiles 2-5 kept. The 8 `.tmx` in `assets/demux/maps` now reference it (`firstgid=1`, replacing the identical embedded tilesets), their `blocks` layer is renamed `collision`, and the `collision` object group is deleted (8 files, +16 / −324 lines). The Java repo's maps are untouched.
- **Checked before deleting the objects**: in all 8 maps the solid tiles are exactly the cells covered by the old collision objects (cell centers inside an object), except the 2 tiles of every door slot (e.g. `0000-common_1x1-a`: (0,7) (0,8) (5,0) (5,9) (6,0) (6,9) (11,7) (11,8)), drawn as wall but without an object: the original put a door blocker (unconnected / locked link) or a link sensor there at runtime. So a closed slot is the map's own wall, and phase 4 opens a door by overriding its 2 cells to empty (`RoomCollisionQuery::SetCellOverride`). Slot cells: top/bottom doors columns `bx·12+5`, `+6` on the map's top/bottom row; left/right doors rows `by·10+1`, `+2` (y-up) on the first/last column.
- All the fractional objects of §6 were collision objects: the remaining layers are pixel aligned. tinyxml2 still reads them (exact LibGDX transform, ellipses/polylines).
- **`enemy-limits` are triggers, not walls.** `CollisionLayers.MASK_ENEMYPHYSIC` is `CATEGORY_MAP` only, so a limit never blocked an enemy's PHYSIC fixture; only the ENEMYLOGIC sensor touched it, which turned the slime around. Player and enemies therefore share the one wall query, and limits become trigger bodies (phase 5, `TriggerSystem`). This corrects the `enemyGrid` of the first plan (§7.2).

**Files**: `physics/RoomCollision.*`, `physics/KinematicBody.*`, `render/FrameAnimation.*`, `assets/DemuxAssets.*`, `ecs/Components.h`, `ecs/systems/{HumanController,Animation,Dashing,Movement,UpdatePhysics,Flip,PhysicsStep,SpriteSync}System.*`; rewritten `DemuxEcs.*` (plain `secs::Engine`, no `ECSWorld`), `DemuxFactory.*` (`MakePlayer`, no `BaseEntityFactory`), `DemuxWorld.*`, `debug/RoomDebugDraw.*`; `RoomCatalog` drops the collision objects and requires the tile layer.

- **`RoomCollisionQuery`**: a `TileBasedCollisionQueryInterface` over the room's `collision` layer with y-up cells (it flips the TMX rows itself instead of `SetInvertedY`, so overrides use the same cells), empty outside the map, and per-cell overrides. Not `AetherTilemapCollisionQueryInterface` (no overrides) nor `SimpleTileCollisionQueryInterface` (casts ints to types, loses ramp data). `RoomCollision` owns it and one `LegacyTilemapMovementSolver`.
- **`KinematicBody`** replaces the Box2D body: center (m), velocity (m/s), gravity scale, mover size (px), contacts. `StepKinematicBody` is one `b2World.step` for one body: `v.y += −10·gs·dt`, target = pos + v·dt; the rect (`Math.round` rounding) is moved by `Move` in sub-steps of ≤ 4 px (the solver tests only the cells under the destination edge, so a move of a whole 8 px cell could skip a wall); a blocked axis snaps the position to the rect and zeroes its velocity, an unblocked axis keeps the float target (sub-pixel motion accumulates; rounding it gives the same rect back). Then 1 px probes (the solver itself on a copy of the rect) find resting contacts on the 4 sides, and velocity into a touching wall is zeroed with the position snapped, as Box2D's contact solver did: standing keeps vy at 0 instead of accumulating gravity, pushing a wall keeps the body vx at 0 (so the walk animation stops against walls, as in the original). Bodies without a mover only integrate.
- **Solver facts that matter**: leading edge only; the cross axis is inset by 1 px at the bottom/left (`y+1 .. y+h−1`, `x+1 .. x+w−1`); touching exactly is not a collision (depth 0); a rect never ends a move overlapping a cell it moved into; `GetTilePos` truncates, so negative pixels map to cell 0.
- **Player**: mover 5x12 px (`kPlayerMoverWidthPx/HeightPx`: the 0.28 x 0.72 m box plus Box2D's 0.01 m skin on it and on the walls), sprite 16x16 centered on the transform. A 5 px player does not fit the 4 px notches a blocked door left (§5.2), consistent with closed slots being solid.
- **Ground contacts** (the PLAYERPHYSIC×MAP callbacks): begin = the mover starts resting on a solid cell → `jumping=false, grounded=true, superJump=false`; end = it stops resting → `grounded=false, jumping=true`; only for entities with `PlayerComponent`. Not reproduced: the original tracked one `platform` body, so leaving one of two collision rects while standing on their seam ungrounded the player; tiles have no seams.
- **Frame order** (`DemuxECS::Step`, = `MapGameplayScreen.render`): `secs::Engine::Step` runs HumanController → Animation → Dashing → Movement → UpdatePhysics → Flip (Java order; later systems are commented placeholders; all priority 0, secs keeps push order) → `ForceApplyChanges` (entities removed by the systems never reach the physics step, as with `cleanupEntities`; entities added by them do get it, as in Java) → `PhysicsStepSystem` (one 1/60 s step) → `SpriteSyncSystem` (the draw) → camera (`DemuxWorld::UpdateCamera` from the transform, which still holds the pre-step position: the original's one-step lag) → F9 overlay. Physics and sprite sync are secs systems with `SetStepConfiguration(false, false)`, stepped by hand. Logic dt = engine dt (µs → s, ≈ 1/60); physics dt = 1/60 exactly.
- **Ported systems keep the Java statements and quirks**: stamina regenerated twice per frame (fixed later, §6.15); `dashTimer` zeroed while airborne; superjump only when grounded and dashing; walk/stand from the post-step body velocity; jump animations only while `jumping`; transform = `Math.round(pos·16)/16` before the step; flip from the velocity Movement just set; animation time never reset (`FrameAnimation` = LibGDX 1.7.2 `Animation.getKeyFrame(t, true)` incl. LOOP_PINGPONG). The `DrawingSystem` flip is kept literally (`spriteFlipped` toggled when `!isFlipped && !flipX`, cleared by the animation's `setRegion`): animated sprites are mirrored exactly when `flipX` is false (the art faces right); a non-animated sprite would toggle every frame (none yet; check bullets in phase 5).
- **Spawn inside walls**: the default spawn (32, 40) px overlaps the stairs of `0000-common_2x2` (a possible start room) and walls of `1000-common_1x1-a` / `1000_common_2x1` (entered only through doors in the original). Box2D pushed such bodies out; `FindFreePosition` lifts the spawn to the lowest free spot above it (14 px in `0000-common_2x2`; logged).
- **Sprites**: `GEngine->CreateSpriteNode({16, 16})` (the quad is centered on the node), `SetRelativePosition(transform·16, z)`, `SetXFlip`; z = 20 + 0.01 × creation index (reset per room), so entities are in front of the tiles and later ones in front of earlier ones (bullets will need the counter wrapped in phase 5). `SetTextureRegion` only when the frame changes. Nodes are removed in `SpriteSyncSystem::OnEntityRemoved`, triggered by `DemuxECS::Clear` (room change, `Dispose`).
- **secs notes**: component storage is a sparse set (`push_back`): a reference to a component can dangle once another component of the same type is added; systems that create entities (phase 5) must not hold such references across it. Recycled entity ids get fresh `{}` components.
- **Not ported yet**: attack/weapon keys (phase 5), `TAB` (`showMap`, never read; aether has no Tab key code), afterimages (phase 8), `ActiveComponent`, Health, the rest of `PlayerRespawnData` (only `UpgradesComponent` is carried across F5/F6). `TriggerWorld` moves to the phases that need it (links in 4, enemies and limits in 5, pickups in 6): phase 3 has no trigger pairs.
- **Debug keys** (until doors exist): F5 / F6 previous / next room (the player respawns), F3 toggle dash + superjump (`hasDash` / `hasSJump` default to false), F7 tile depth check, F9 overlay: solid cells merged into green rectangles, the player's mover rect white, object layers as in phase 2. Arrow-key panning is gone: the camera follows the player.
- **To check on the first run**: the player falls to the floor and stands; A/D walk at 2.5 m/s with the ping-pong walk animation, facing follows the direction; SPACE jumps ≈ 26 px (5.75²/20 m), a ceiling stops the jump, walls stop walking (stand animation against a wall); after F3, E/Q dash (6 m/s for 0.3 s, ground only) and SPACE while dashing superjumps ≈ 51 px; the F9 white rect never enters green cells; the camera follows and clamps in the 2x2 / 4x1 / 1x4 rooms.

### 6.5 Movement the aether-platformer way (phase 4 rework)
Requested: "the physics should be more like it's done in aether-platformer, no need for actual physics". Phase 3's Box2D emulation (sub-stepped moves in meters, resting-contact probes on four sides, dt integration) is gone; solid entities move like enerjim's and jojo's player.
- **Components** (the platformer plugin's, global namespace, included by `ecs/Components.h`), as enerjim's `addBasicTilemapEntity` sets them up: `TransformComponent` (room px; for solid entities the bottom-left corner of the AABB, else the entity's center), `AABBComponent` (the player's 5x12 px rect), `VelocityComponent` (px per update; the original's body velocity), `TilemapCollisionComponent` (last `CollisionInfo`), `GravityComponent`, `HadronCollisionComponent` (trigger body + offset from the transform). Demux's `PhysicsComponent` keeps only `grounded`.
- **Systems** (the plugin's), stepped by hand by `DemuxECS` where the original stepped Box2D (after the logic systems and the removal of dead entities): `GravitySystem` (vy −= `gravityFactor`, capped) → `::MovementSystem` (position += velocity) → `TilemapCollisionSystem` (since §6.16 Demux's `TileCollisionSystem`, the same with player and enemy walls: one `LegacyTilemapMovementSolver::Move` per update, only when the integer position changed; on a hit the transform snaps to the rect; stores `lastCollisionInfo`). The plugin's `ECSWorld` is still not used (it would also push its door-only `HadronCollisionSystem` and the `FlipFacingSystem`, which fights the original's flip quirk); the systems are created with `SetStepConfiguration(false, false)` before `PushSystem`, so `secs::Engine::Step` skips them.
- **Units.** One update = one step of the original's fixed 60 Hz Box2D step. The gameplay code keeps the original's m/s numbers (`LinearVelocityComponent`, the tuning of §6.15); Demux's `MovementSystem` (the Java one: caps, then `setLinearVelocity`) writes `VelocityComponent` × 16/60 (`config::ToPixelsPerTick`), and HumanController reads the body velocity back ÷ 16/60. Gravity −10 m/s² = 0.0444 px/update² (`tuning.ini [physics] gravity`, converted by `DemuxFactory`'s `MakeGravityConfig`). Expected: walk 0.667 px/update, dash 1.6, jump apex ≈ 26 px after 34 updates (5.75 m/s), superjump ≈ 50 px (8 m/s): the same as before.
- **No sub-steps.** Falls are capped at 7 px/update (`tuning.ini [physics] max_fall_speed`, 26.25 m/s, which the tuning reader keeps under 29 m/s; the original did not cap, but no fall in its rooms passes ≈ 20 m/s), so no move reaches a whole 8 px tile and the destination-edge-only solver can not skip a wall. The plugin's default cap (−1) would force every fall to +1 px/update: always set it.
- **`WallContactSystem`** (Demux, right after the tile step) does what Box2D's contact solver did and the platformer systems do not: vy = 0 after a floor or ceiling hit (else gravity accumulates while standing, so walking off a ledge drops at full cap speed, and a jump sticks under a ceiling until gravity wins), and vx = 0 when a 1 px probe ahead of the AABB touches a wall. Why a probe for x: the tile collision step only moves (and only reports hits) on updates where the integer position changes, which at 0.667 px/update is every other update against a wall: the walk / stand animation would flicker. y needs no probe: gravity moves every body every update, so its collision info is always fresh. It also turns ground contact into the player's flags: on the ground = `yCollision && yCollisionNormal == 1` (the VaniaJumper / animator test); begin → `jumping=false, grounded=true, superJump=false`, end → `grounded=false, jumping=true`.
- **Drawing and camera.** Sprites of solid entities are centered on the AABB center rounded down to whole pixels (the original drew the pixel-snapped body); other entities on their transform. The original drew, and centered the camera on, the position before the step (its `UpdatePhysicsSystem` ran before Box2D); the port uses the current one: one update of lag less, invisible.
- **Positions stay ≥ 0.** The tile collision step truncates the float position toward zero; rooms start at (0, 0) and the door triggers fire before the player can leave the map.
- **Removed:** `physics/KinematicBody.*`, `ecs/systems/PhysicsStepSystem.*`, `ecs/systems/UpdatePhysicsSystem.*`, Demux's `TransformComponent`, `PhysicsComponent::body`. `FindFreePosition` → `RoomCollision::FindFreeSpot` / `OverlapsWalls` (px rects). `RoomCollision` owns the solvers (`std::shared_ptr`) the tile collision step uses (§6.16).

### 6.6 Worldgen + rooms — as implemented (phase 4)
New files: `core/Pickups.*` (`PickupType`, `PickupEntry`), `worldgen/WorldGenerator.*`, `worldgen/RoomLinks.*` (DirectionUtils + door math), `physics/CollisionLayers.h`, `ecs/systems/TriggerSystem.*`, `ecs/systems/WallContactSystem.*` (§6.5). Changed: `DemuxAssets` (entrance sheet, 4 closed + 4 open door animations), `Components.h` (`RoomLinkComponent`, `PlayerComponent::gotoRoom`), `DemuxFactory` (`PlayerRespawnData`, `MakePlayer(x, y, prd)`, `MakeEntrance`), `DemuxEcs`, `DemuxWorld`, `debug/RoomDebugDraw` (trigger boxes).
- **`GenerateWorld`** = `RestartGameScreen.show`: `ComposeLayout` (`MultipleConstraintComposer.compose`; the same code as `ComposeDemux` in `troidgen_tests`, which matches the Java library's golden layouts) → `GraphBuilder` → `LinkBuilder` (the doors) → start room (biggest connected group of "0000" rooms, `Util.shuffle`d, first) → rooms split into "0000" / other in layout order → pickup slots (the `ability-pickups` ellipses of each room's map, corner / 16 m, room by room) → `placePickups` for the 24 "0000" pickups (DASH, SJUMP, BI_MOD, SINE_MOD, 5 × (INC_GAUGE, INC_STAMINA), 10 × INC_SP) then the 22 others (TRI_MOD, DEMUX_MOD, then the same) with a fresh biased shuffle of the free slots per pickup → "1000" rooms `opened = false`. One `Random` drives all of it and stays in `GeneratedWorld` for later phases (slime directions). The pickup map is kept per room; pickups are not spawned until phase 6.
- **Seeds.** boot.lua `seed`; 0 picks a random one below 2^53 (so the logged value can be pasted into boot.lua). With the catalog in byte order of ids, a seed gives the same layout as `troidgen_tests`' demux scenario. A seed troidgen gives up on (`GenerationError` from its loop caps) or with fewer pickup slots than pickups (the original crashed) is replaced by the next seed, logged; 100 failures in a row fail `Init`. Logged: seed, time, rooms per zone, doors, pickups / slots, start room.
- **Doors** (`GameWorld.buildMapEntities`), per link of the room entered: connected → `MakeEntrance` (LINK trigger 9.6 x 3.2 px for top / bottom doors, 3.2 x 9.6 px for side doors, at (relCoord · block + DirectionUtils offset) · 8 px; door art frame right 0, left 1, top 2, down 3, closed frames 0-3 when the room behind is "1000" and the player lacks dash or superjump, open 4-7 otherwise; sprite 0.25 m towards the room; drawn mirrored by the flip quirk, as in the original). Unconnected or locked → the slot keeps the wall tiles of the map (= `makeBlockEntrance`); otherwise its two slot cells are overridden to empty. Doors are created after the player, so they draw in front of it, as in the original.
- **Transition.** `TriggerSystem` (§6.5: the plugin's `HadronCollisionSystem` pattern plus routing by category pair) sets `plc.gotoRoom` on PLAYERLOGIC × LINK. `DemuxWorld::Update` checks it at the start of the next update (the original checked after drawing the same frame: the same frames are shown) and enters `connectedRoom` at (connectedLink.relCoord · block + offset + tweak) · 8 px, truncated (tweak in tiles: top y − 1, down y + 1, right x − 0.8 y − 0.2, left x + 0.8 y − 0.2). Checked for all four sides: the player appears just inside the door, its trigger 1-2 px clear of that door's sensor, on the floor for side doors. `PlayerRespawnData` carries `PlayerComponent` (gotoRoom cleared), `lvc.linearVelocity` (to the body and to lvc: falling through a bottom door keeps falling, a jump through a top door keeps rising), `StaminaComponent`, `UpgradesComponent`; everything else is fresh (Dash, Graphics, Animation, `grounded = false`). Attack / Shoot / Weapon / Gauge come with phase 5.
- **Room entry** (`EnterRoom` = `reset`): clear entities → room collision → player (default spawn (32, 40) px lifted out of walls, or the door spawn) → doors and slot overrides → scroller, tilemap → `isVisited = true`. Slimes and enemy limits come with phase 5, the room's uncollected pickups with phase 6. A player spawned inside walls (only possible through a door locked from the other side, i.e. after F3) is logged.
- **Debug keys:** F5 / F6 previous / next room of the generated layout (default spawn, player state carried, velocity reset), F3 toggle dash + superjump (doors follow from the next room entered), F4 reload tuning.ini (added later, §6.15), F7 tile depth check, F9 overlay (solid cells green, player AABB white, triggers: player blue, doors orange, object layers).
- **To check on the first run:** the log shows the seed and the world; the start room is a "0000" room; open doors show the open frames and let the player through every side; "1000" doors are closed and solid until F3 and re-entering; after a transition the player stands (or keeps moving) just inside the matching door; the same boot.lua seed gives the same world; the movement checks of §6.4 still hold (walk, jump ≈ 26 px, stand still against walls, ceilings stop jumps).

### 6.7 Combat & enemies — as implemented (phase 5)
New files: `core/Weapons.*` (`Lerper` + the four `interpolators` (speed 6..30, ttl 0.2..0.5, rate 0.1..0.5, power 2..10; now `StatCurve`s in the tuning, §6.15), `BulletModel`, `BulletEntry`, `WeaponStats` with `MakeModel` / `ComputeShootCost`, `WeaponModel`: `WeaponStats.java` + `BulletConfigs.java` without the texture field, every bullet uses `bala.png`), systems `AttackTriggering`, `Gauge`, `Shooting`, `CountdownDestruction`, `Pain`, `AIWalking`, `SineMovement`. Changed: `Components.h` (Active, Attack, Shoot, Weapon, Gauge, Health, Pain, Bullet, CountdownDestruction, SineMovement, AIWalk), `HumanControllerSystem`, `TriggerSystem`, `DemuxFactory`, `DemuxEcs`, `DemuxWorld`, `DemuxAssets` (bullet, slime, jumper sheets).
- **System order** in `DemuxECS` = the Java order of §5.3: HumanController → AttackTriggering → Gauge → Shooting → Animation → Dashing → Movement → CountdownDestruction → Pain → AIWalking → SineMovement → Pickup → Flip; then `ForceApplyChanges`, the plugin's Gravity / Movement / TilemapCollision, WallContact, Trigger, SpriteSync (§6.5). `DemuxECS` now owns the `DemuxFactory` (Shooting makes bullets) and the `Notifications` (phase 6).
- **Weapons.** Slot i starts as `WeaponStats(i, i, i, i)` → `MakeModel` (8 slots, modifier 0). Keys C (just pressed) / V (held) set `wantToAttack`; 1-4 (number row) pick the slot: cooldown, bullet configs and `selectedWeapon` as `HumanControllerSystem.java` did. `AttackTriggering` ported as is (cooldown, `doAttack = canAttack && wantToAttack`). `Gauge`: the cost (power + rate + speed + ttl of the slot) is taken only when the gauge is strictly above it, else the shot is cancelled; then regen.
- **Bullets** (`createDirectionalBullet`): one per bullet config at the player's AABB center + origin (x mirrored when the player faces left), velocity = speed along the config direction (mirrored too), TTL from the config, fixed z `kBulletZ` (drawn over the room, the player and the slimes; growing z per bullet would climb forever), rotated to the velocity angle, never flipped. PLBULLETS / ENBULLETS triggers of 2.5 x 2.5 px with no handler: **bullets still hurt nothing** (§5.6, parity). Sine bullets (wavegun): y = baseY + sin(t·40) m, x rounded to whole pixels like `UpdatePhysicsSystem`'s snap. `ShootingSystem` copies the position and the configs before calling the factory (adding components grows the component arrays and would invalidate references). The enemy aim branch of `ShootingSystem.java` (aim at the player) is not ported: no enemy shoots in the original.
- **Slimes** (`makeSlime`): one per `enemy-spawn-easy` ellipse on every room entry, at the ellipse's bottom-left (the original's center), lifted out of walls like the player, random direction (`m_generated->rng.NextBoolean()`, the shared Java RNG). 8 x 8 px AABB (the r = 4 px circle), gravity and tile collision like the player, sprite 16 x 7 px with the 2-frame 0.2 s walk. `AIWalking` sets the velocity to ±2 m/s with vy = 0 every update, so each update only one update's worth of gravity moves it down (the original's slow sinking). An 8 x 8 px ENEMYLOGIC trigger.
- **Enemy limits**: one static ENEMYLIMIT trigger per `enemy-limits` rect (`MakeEnemyLimit`). Limits are not walls, so the slime walks into one and the overlap fires; ENEMYLOGIC × ENEMYLIMIT flips `walkingLeft` (§7.2).
- **Damage**: PLAYERLOGIC × ENEMYLOGIC adds 1 pain to the player per touch (on Enter, as the begin contact did); `Pain` moves pain into health and removes an entity at hp ≤ 0. Health resets to 100 on every room entry (`makePlayer`, kept). 100 touches kill the player: the entity goes away, the camera stays, the world keeps running and the log says so once (the original's frozen soft-lock, §5.5). **Superseded by §6.12** (bullets hurt, 10 damage per touch, respawn). The menu cannot open while the player is dead (the original's menu read the removed entity's stale components; in secs those are recycled storage).
- **Deviations**: a bullet's countdown starts one update later than in Java (secs adds entities at the next `ApplyChanges`; the bullet still moves in the update it is fired in, `ForceApplyChanges` runs before the movement step). The jumper sheet is loaded (`jumperAnim`) but, as in the original, nothing uses it.
- **To check on the first run:** C fires once per press, V fires while held, both only when the gauge is above the cost (HUD of §6.9); 1-4 change the stats (slot 0 fires slow, short-lived single bullets; higher slots fire faster, longer-lived bullets at a higher gauge cost; more bullets per shot only after the weapon pickups of §6.8, the wavegun waving 1 m up and down); bullets pass through walls and slimes and vanish after their TTL; slimes walk, turn at the limits (F9 shows the limit boxes), stop at walls without turning, and drift slowly down off ledges (vy reset every update, as in the original); each touch costs 1 HP.

### 6.8 Pickups & progression — as implemented (phase 6)
New files: `ecs/systems/PickupSystem.*`, `core/Notifications.h` (`Notify(text)` = `GameWorld.notify`: text + 3 s). Changed: `DemuxFactory::MakePickup`, `TriggerSystem`, `DemuxAssets` (pickups sheet, 10 icons, one animation per type), `DemuxWorld` (room pickups).
- **Placement** was done in phase 4 (`GenerateWorld`: 24 lvl0 + 22 lvl1 pickups on the `ability-pickups` slots, §6.6). On room entry every uncollected `PickupEntry` of the room becomes an entity: 7 x 7 px sprite with its type's animation, center = (slot + 0.25 m) · 16, a 4 x 4 px PICKUP trigger.
- **Collecting**: PICKUP × PLAYERLOGIC pushes the pickup into the player's `pickupsCollectedLastFrame`; `PickupSystem` applies each one as `PickupSystem.java` did, with its notification texts: heal (the notification only, it heals nothing), stamina / gauge regen +4, sp +18, dash, superjump, and the weapon pickups; it marks the entry collected (it never comes back) and removes the entity. Weapons go through `UpdateWeapon(slot, modifier)` (rebuild the slot's model from its stats with the new modifier): binary sets slot 1's modifier to 2, then makes slot 0 binary (the `BI_MOD` bug, kept); trivium makes slot 1 trivium; wavegun makes slot 2 a wavegun; demux only sets its upgrade flag.
- **Progression**: `UpgradesComponent` flags gate dash (E/Q), superjump (SPACE while dashing) and the "1000" doors (closed until dash and superjump, from the next room entered, §6.6). Upgrades, weapons, gauge and stamina carry over between rooms through `PlayerRespawnData` (now also attack, shoot, weapon and gauge); health resets.
- **To check on the first run:** pickups sit on the slots of the start rooms (24 + 22 over the world, none in rooms without slots); touching one removes it, shows its notification top left for 3 s, and it is gone when coming back; after dash + superjump the "1000" doors open (re-enter a room); the binary pickup changes slot 0 (bug kept).

### 6.9 UI — as implemented (phase 7)
New files: `ui/UiLayout.*`, `ui/Hud.*`, `ui/MenuView.*`, `screens/SplashScreen.*`, `assets/demux/white.png` (1 x 1 white, for the minimap rects). Changed: `DemuxApp` (boots the splash), `DemuxWorld` (HUD, menu), `DemuxAssets` (menu, splash, white), `GameConfig.h` (UI depths, font metrics).
- **Spaces** (`UiLayout`): every UI node is on the "ui" layer with the UI camera (window pixels, origin bottom-left). The original's two spaces are scaled into it: the 800 x 600 text space (`textCam`) by 840 / 800, the 168 x 126 art space (`menuCam`) by the ortho scale (5). LibGDX drew text from the top of the first line, aether from the baseline: text y = y · scale − `kFontAscentPx`, lines `kFontLineHeightPx` apart (both approximations of visitor1 at size 32, tune on the first run).
- **Splash** (`SplashScreen`): `splash.png` over the window; SPACE → `GameplayScreen`, which generates the world in `Load` (= `RestartGameScreen`). Its own screen like the original.
- **HUD** (`Hud`): gauge % at (50, 30) and stamina % at (690, 30) (text space, rounded like `Math.round`), the notification at (10, 580) while its 3 s last, the gauge (frame 9) and stamina (frame 7) icons at (1, 1) and (160, 1) of the art space. Hidden while the menu is open; keeps its last values after the player dies.
- **Menu** (`MenuView`, `MenuState`): opened with Escape (player alive), drawn over everything on the "ui" layer (`kMenuZ`, the menu art covers the world and the HUD as `menu.png` did; `menu.png` is 56% transparent and the original cleared the screen to black before drawing it, so an opaque black rect at `kMenuZ - kDepthGap` stands in for that clear, else the paused world shows through); the gameplay is paused while it is open (`DemuxWorld::Update` returns before the ECS step, as `setScreen(menu)` stopped `MapGameplayScreen`). An in-world view instead of an aether subscreen: it needs the live player entity and the generated rooms, and the subscreen API would only add plumbing. States as `MenuScreen`: MAP (minimap of the visited rooms, F9 = all rooms, 20 px per block around (500, 250), colours by restriction, the current room blinking with alpha (sin(frame / 10) + 1) / 2, upgrade icons, health / stamina regen / gauge regen texts), 1-4 → SLOT (the slot's stats), R → REDIST (W / S select, SPACE buys a point (point n costs n), Escape saves through `MakeModel` keeping the modifier) → Escape back up to MAP → Escape closes. Minimap rects are `white.png` sprites tinted with `SetColor` (E3); the translucent ones (alpha 0.5, blinking) take the blended path.
- **Deviations**: aether's text layout collapses runs of spaces (its `TextDistributor` splits on single spaces), so the original's column padding ("ttl   3") shows as one space. Font metrics are approximated (above).
- **To check on the first run:** splash, SPACE starts; HUD numbers and icons in the corners and the notification top left (tune `kFontAscentPx` / `kFontLineHeightPx` if text sits off); Escape opens the map with the current room blinking, F9 shows all rooms; 1-4, R, W / S, SPACE and Escape walk the slot and redistribution screens; closing the menu resumes where the game paused.

### 6.10 Afterimage trail — as implemented (phase 8)
Changed: `SpriteSyncSystem` (`StepAfterimages`), `GraphicsComponent` (`shadowBuffer` of 5 `ShadowBufferEntry`, `nextBufferCopy`, `currentShadowIndex`), `GameConfig.h` (`kAfterimageZOffset`).
- `DrawingSystem`'s trail for entities with `hasShadowEffect` (player, slime): every 0.05 s the next of 5 slots takes a snapshot of the sprite (region, flip, position) with alpha 0.5, active only if `shadowEffectEnabled` at that moment (set by `HumanControllerSystem` while dashing or superjumping, so the slime's trail never shows, as in the original); active entries fade 1 / s and are drawn with alpha · the entity's alpha.
- The snapshot sprites are made lazily (only once a slot becomes active) on the "ui" layer with the Default camera: E3 sprites are not z-sorted inside a layer, so translucent sprites go to a layer drawn after the room (§7.3). They sit just behind their entity (`gc.z + kAfterimageZOffset`) so the shared depth buffer hides them where the entity covers them, as the original drew the trail before the sprite. Removed with the entity.
- **Not done (needs you):** the side-by-side feel review of phase 8 (needs a running build next to `run.bat`) and the quirk list sign-off (= your picks for phase 9).
- **To check on the first run:** dashing (E / Q) and superjumping leave 5 fading copies behind the player, none while walking; the copies stay behind the player and in front of the room.

### 6.11 Input bindings and gamepad (after phase 8)
New files: `core/InputBindings.h/.cpp`. Changed: every input site (`HumanControllerSystem`, `DemuxWorld`, `MenuView`, `SplashScreen`, `GameplayScreen`), engine E4 (gamepad part, §7.3).
- Game code asks for `input::Action`s (`IsDown`, `IsJustPressed`), never for keys or buttons. `kBindings` has one row per action (up to 2 keys, 2 gamepad buttons, 1 stick or trigger axis); a `static_assert` keeps the rows in `Action` order. Any gamepad slot (0-3) drives the game.
- Axes count for `IsDown` only (no previous-tick state is kept), so stick and triggers move, crouch and shoot, and the menu is walked with the D-pad.
- Gamepad layout (SDL / Xbox button names): left stick or D-pad move, stick or D-pad down = `isPressingDown`; A jump; LB / RB dash left / right; X or right trigger shoot (held); Y next gun slot (gamepad only, cycles 1-4); Start opens the menu. Splash: A or Start. Game over: A or Start (SPACE / Enter on the keyboard). Menu: B or Start back (as Escape), LB / RB open the last slot shown and cycle the slots (not from the redistribution, which would drop its unsaved points), X reset points (R), D-pad up / down pick a stat (W / S), A buys a point (SPACE). Debug keys stay keyboard only.
- The menu texts still name the keyboard keys (`<R>`, `<space>`, `<escape>`), as the original's did.
- **To check on the first run:** with a pad connected (the log shows "Gamepad connected on slot N"), all of the above; keyboard and pad together; jump + shoot pressed on the same update both register; unplugging the pad while moving stops the player.

### 6.12 Combat (phase 9 picks: enemies die, enemies hurt, respawn)
Your picks: respawn in the room, invulnerability + blink after a hit, tuned numbers. Changed: `core/Weapons.cpp` (bullet power), `GameConfig.h` (combat constants), `Components.h` (`PainComponent` timers, new `ContactDamageComponent`, `BulletComponent::spent`, `GraphicsComponent::shownAlpha`), `PainSystem`, `TriggerSystem`, `SpriteSyncSystem`, `DemuxEcs`, `DemuxFactory`, `DemuxWorld`, `Hud`, `MenuView`.
- **Numbers** (first in `GameConfig.h`, now in `tuning.ini`, §6.15): player 100 HP; slime 20 HP (was 100); a slime touch 10 damage (was 1); bullets do their `power`, now `interpolators.power` (2..10) of the weapon's power stat × 0.1 like ttl and speed (the original's `provideStats` left it at 0 and nothing read it), so 2-10 shots per slime. Player invulnerable 1 s after a hit, blinking meanwhile; a hit slime blinks 0.2 s, no invulnerability. Blink step 0.05 s.
- **Bullets hit enemies**: PLBULLETS × ENEMYLOGIC on Enter → the enemy's pain += bullet power; the bullet is removed (`DestroyEntity`, applied right after `ResolveContacts` so it is not drawn inside the enemy) unless `trespassingEnabled` (no gun sets it). `spent` stops one bullet from hurting two enemies in the same update. Bullets still fly through walls (original behaviour).
- **Enemies hurt the player**: PLAYERLOGIC × ENEMYLOGIC adds the enemy's `ContactDamageComponent` damage on Enter **and on every Stay** (hadron E1 reports Stay each update while overlapping). `PainSystem` drops damage while `invulnerableTimer` runs, so the player loses 10 HP per touch and again every second it stays on a slime. Two slimes touching in the same update add up.
- **PainSystem**: counts the two timers down, applies the pending damage only when not invulnerable (then starts both timers), removes entities at ≤ 0 HP **except the player**.
- **Death → respawn** (replaced by the game over screen, §6.14) (`DemuxWorld::RespawnPlayerIfDead`, start of the next update, before the room change): the current room is entered again (`EnterRoom`) with the player at `m_roomEntrySpawnPx` (where it came in: its door, or the default spawn), state from `CapturePlayer` (upgrades, guns, gauge, stamina) without velocity, full HP (`makePlayer`); the room's slimes respawn, pickups already taken stay taken; notification "you died".
- **Blink** (`SpriteSyncSystem`): while `blinkTimer` > 0 the sprite alternates hidden / shown every `[effects] blink_step` through `SetColor` alpha 0 / 1 (E3; alpha 0 draws nothing). Afterimages do not blink.
- **HP shown**: HUD bottom center, percent + heal icon (port's addition; the position mirrors the gauge's layout, tune if it sits off). The menu's health line shows the real `hp/max` instead of the original's placeholder "83/100".
- ~~Still as in the original: the heal pickup is never placed and heals nothing.~~ Heal pickups are placed and heal now (§6.15). (HP no longer resets on room entry: §6.14.)
- **To check on the first run:** shooting a slime makes it blink and the bullet disappears; slot i starts with i power points, so slot 1 (power 0, 2 damage) needs 10 shots and slot 4 (power 3, 4.4 damage) 5; touching a slime: HUD 100% → 90%, the player blinks 1 s, no more damage during the blink, standing on it hurts again after; at 0% the game over screen shows (§6.14); the menu shows the real HP.

### 6.13 Gamepad rumble and weapon HUD (port's additions)
New files: `core/Rumble.h/.cpp`. Changed: `InputBindings.h` (`kGamepadSlots` public), `PainSystem`, `PickupSystem`, `ShootingSystem`, `HumanControllerSystem`, `Components.h` (`UpgradesComponent::GunName`), `Hud`, `MenuView`, `DemuxWorld`.
- **Rumble**: `rumble::Play(Effect)` rumbles every connected pad (`aether::core::rumble_gamepad`, SDL). `kDefaultPatterns` has one row per effect (heavy motor, light motor, ms; `static_assert` keeps Effect order); `tuning.ini [rumble]` overrides each pattern, scales them all (`strength`) or switches rumble off (`enabled`), §6.15. Effects, lowest priority first: Shot (player shot fired, faint buzz 35 ms), Dash (a dash that starts on the ground), EnemyHit, Pickup, EnemyKilled, SuperJump, PlayerHurt (220 ms), PlayerDeath (600 ms). A pad plays one rumble at a time and a new one replaces it, so an effect is skipped while a higher one is still playing (the held-fire buzz never cuts a hurt rumble).
- **Weapon HUD** (top right): the slots as `1 [2] 3 4`, the selected one in brackets (1-based like the keys 1-4; the menu keeps the original's 0-based "slot 0"), and on a second line the slot's gun name with its pickup icon once taken (binary / trivium / wavegun / demux, `UpgradesComponent::GunName`, shared with the menu's slot screen). Text at (616, 580) of the 800 x 600 space, icon at art (120, 118): placed by estimate, tune if it sits off.
- **To check on the first run:** with a pad, shooting buzzes lightly, a ground dash and a superjump thump, hits on slimes tick, a kill and a pickup are stronger, taking damage is a strong 0.2 s rumble and death a long one; holding fire while hurt does not cut the hurt rumble. The HUD shows `[1] 2 3 4` at the start, follows 1-4 and the pad's Y, and shows the gun name and icon once the slot's gun pickup is taken.

### 6.14 Run-wide player state and game over (port's)
New files: `ecs/PlayerState.h`, `screens/GameOverScreen.h/.cpp`, `assets/demux/visitor1-big.font` (visitor1 at 96 px). Changed: `DemuxFactory` (`PlayerRespawnData` → `PlayerState`, health), `DemuxWorld`, `GameplayScreen`, `InputBindings.h` (`GameOverConfirm`), `GameConfig.h` (`kBigFontPath`, `kBigFontCapHeightPx`), `PainSystem` (comment).
- **PlayerState** replaces the original's `PlayerRespawnData` and lasts the whole run: `DemuxWorld::m_playerState`, empty at `Init` (first room: everything fresh), written from the entity by `SavePlayerState` when the player leaves a room (door, F5 / F6), read by `DemuxFactory::MakePlayer` in every `EnterRoom`. It carries what `PlayerRespawnData` carried plus **health**, so HP no longer resets to 100 in every room. Dash, graphics, pain timers (invulnerability ends at a door) and last frame's pickups are fresh in each room.
- **Death → game over**: when the player's HP reaches 0 after the ECS step, `DemuxWorld` logs it, sets `m_gameOver` and does nothing more; `GameplayScreen::Update` then goes to `GameOverScreen` (the world is disposed with the gameplay screen). The §6.12 respawn is gone.
- **GameOverScreen**: black, a big centered "GAME OVER" (`visitor1-big.font`, centered with `SetMaxWidth(window width)` + `TextAlign::Center`, baseline at (height − cap height) / 2), and `GameOverConfirm` (SPACE / Enter, A / Start) goes to `SplashScreen` (the main menu), where SPACE / A / Start starts a new run (new world; the same one with a fixed boot.lua seed). Confirm is ignored for the first second (`[ui] game_over_confirm_delay`) so a button mashed at the moment of death does not skip the screen.
- **To check on the first run:** take damage, go through a door: the HUD keeps the HP; die: "GAME OVER" centered (tune `kBigFontCapHeightPx` if it sits off vertically), nothing happens for 1 s, then SPACE / Enter / A / Start shows the splash; starting again gives full HP.

### 6.15 Tuning file and heal pickups (port's)
New files: `core/Tuning.h/.cpp`, `assets/demux/tuning.ini`. Changed: `GameConfig.h` (gameplay numbers moved out), `Weapons.*` (`Lerper` / `interpolators` → `StatCurve`s in the tuning), `Rumble.*` (`kDefaultPatterns`, no `kEnabled`), `HumanControllerSystem`, `PickupSystem`, `SineMovementSystem`, `SpriteSyncSystem`, `DemuxFactory`, `WorldGenerator`, `GameOverScreen`, `Notifications.h`, `Pickups.h`, `InputBindings.h` (`DebugReloadTuning`, F4), `DemuxWorld`.
- **tuning.ini** holds every gameplay number meant for tweaking, in the original's units (m, s, m/s), each with a comment and "(original)" where it is the original's value: [player] max HP, walk / jump speed, invulnerability time, starting ability points, stamina and gauge max / regen; [dash] dash and superjump speed, time, stamina cost; [physics] gravity, max fall speed; [slime] HP, touch damage, walk speed, hit blink; [guns] the four stat curves as "value at 0 points, value at 10 points" (damage, bullet speed, bullet lifetime, shot interval), trivium spread, wavegun amplitude / frequency; [pickups] heal amount, regen and ability point bonuses; [start_zone] / [locked_zone] pickup counts; [effects] blink step, afterimages; [rumble] on / off, strength, "low high ms" per effect; [ui] notification time, game over confirm delay. Left in code: units and conversions, render depths and layout, fonts, collision sizes and layers, key bindings (`InputBindings.h`), the world composition (troidgen's golden-tested setup).
- **Reading** (`Tuning::Load`, the way lichwarrior's `AppGlobalConfig` reads lichwarrior.ini: aether's vendored inipp, typed reads each with a default and a range): a missing key keeps its default quietly; a value of the wrong shape keeps it and is logged; one out of range is clamped and logged; unknown keys and unreadable lines are logged (typos); no file means the built-in defaults, logged. Speeds of solid things are capped at 29 m/s (under a tile, 8 px, per update: the solver checks only where a move ends). `Tuning::Get()` is a read-only global with the values in use. Read-only: the game never writes the file, so its comments stay.
- **When values apply**: the file is read at every run start (`DemuxWorld::Init`) and with **F4**. Values read every update apply at once (speeds, costs, bonuses, wavegun, effects, rumble, ui). F4 also rebuilds the player's gun models, as the menu does after a stat change, so gun numbers apply to the next shot (this also brings out the `BI_MOD` quirk: slot 1 becomes trivium). Values given to entities when made (gravity, invulnerability, slime stats) apply from the next room; the starting values (max HP, stamina, gauge, ability points) and the pickup counts from the next run.
- **Heal pickups**: `PickupType::Heal` restores `heal_amount` (25) HP up to the max, notification "heal +N". At full HP it is not taken and stays for later; `TriggerSystem` also offers pickups on Stay, so one the player stands on is taken as soon as HP drops. 5 in the start zone and 8 in the locked zone by default, placed into the free slots after both zones' original pickups, so with 0 heals a seed places everything as before. Slots measured over 300 seeds: the start zone always has 13 rooms and 39 slots (the original's pickups use 24), the locked zone 68 to 89 (22 used). Too many pickups no longer fail the generation: the last ones are left out with a warning (the unique ones go first, heals last).
- **Stamina regen fixed** (phase 9 pick): `HumanControllerSystem` adds `regenRate · dt` once per update (the original added it twice, the second time capped), so stamina comes back at the stated rate: half the original's pace (`stamina_regen = 2` restores it; each stamina pickup's +4 also counted double before).
- **To check on the first run:** the log says "Tuning read from 'assets/demux/tuning.ini'" when a run starts; change `walk_speed`, press F4: the new speed at once; change `[slime] touch_damage`, F4, go through a door: the new damage; heal pickups (frame 0 of the pickups sheet, the HUD's HP icon) in rooms of both zones; at full HP touching one does nothing; after a hit it heals 25 and shows "heal +25"; misspell a key: a warning in the log.

### 6.16 Enemy walls (port's)
New files: `ecs/systems/TileCollisionSystem.*`. Changed: `physics/RoomCollision.*` (two sets of walls, `Walls` enum), `WallContactSystem`, `DemuxEcs`, `DemuxWorld`.
- **Bug** (found in play): a slime walking over an open door in the floor fell through it and out of the map. Slimes moved against the player's walls, where an open door is a gap. The original did the same (`MASK_ENEMYPHYSIC` = MAP, and its collision geometry left every door slot open), so it could happen there too wherever no enemy limit turned the slime first.
- **Fix:** `RoomCollision` keeps two sets of walls over the same `collision` layer, each with its own query and solver: `Walls::Player` (the slots of open doors overridden to empty, as before) and `Walls::Enemy` (the layer as drawn: all 8 maps draw a wall in every door slot, checked, so no slot opens for enemies). `TileCollisionSystem` replaces the plugin's `TilemapCollisionSystem`, which takes one solver for every entity: the same move-and-snap per update, with the player's walls for entities with a `PlayerComponent` and the enemy walls for the rest. `WallContactSystem`'s side probe and the slime spawn's `FindFreeSpot` use the same choice. The F9 overlay shows the player's walls.
- **Side doors:** a slime reaching a side door slot stops there as at any wall; only enemy limits turn slimes around, as in the original.
- **To check on the first run:** a slime walking over an open floor door walks across it; the player still drops through that door to the next room; slimes do not leave through side doors.

---

## 7. Proposed C++ architecture
Principles: keep the gameplay numbers in the original's **meters** and m/s (all constants verbatim), convert where they become positions and velocities (×16, ×16/60 per update; since phase 4 movement is in pixels per update, §6.5); no global singletons (a `DemuxSession` context is passed explicitly); retained scene-graph nodes owned by render components; **plain `secs::Engine`** with Demux-owned components/systems plus the platformer plugin's movement components and systems (§6.5; not its `ECSWorld`, which would also push its door-only hadron system and its own flip); engine changes are generic, opt-in, and carry no Demux logic.

### 7.1 Layout

```
aether-platformer/
  libs/troidgen/                      standalone C++17 static lib, namespace troidgen, NO aether deps (future subrepo)
    CMakeLists.txt
    include/troidgen/  troidgen.h (umbrella), Geometry (Vec2, Rect), Random, FloatMath, RestrictionSet,
                       Room (Direction, RoomType, LinkInfo, RoomInfo, Link, LinkPair, Room, RoomPool, TMX prop parsing),
                       Matrix2D, Util (Shuffle, RandomPlaceInRange), Interfaces, RoomProviders (Exact, Manual, Random),
                       Validators (+ BiggestGroupFilter), OverlapSolver, GroupExtractor, GraphBuilder, LinkBuilder,
                       LayoutBuilder, GenerationError
    src/*.cpp
    README.md
    tests/troidgen_tests.cpp          Java test mains + unit checks + golden layouts (CTest)
    tests/golden_types.h, golden_data.h   golden data generated from the original Java library
    tests/golden/                     GoldenHarness.java + generate.sh + README.md (how to regenerate)
  gamesrc/demux/
    DemuxApp, DemuxConfig             (exist) window/title; boot.lua: window, scale, seed, debug flags
    core/GameConfig.h                 constants (16 px/m, blocks, viewport, render depths, UI layout)
    core/Tuning.*                     gameplay numbers read from assets/demux/tuning.ini, F4 reload (done, §6.15)
    core/DemuxLog.*                   LogDemux category (AETHER_LOG)
    core/Pickups.*                    PickupType, PickupEntry (done)
    core/Weapons.*                    WeaponStats, BulletModel / BulletEntry, WeaponModel; stat curves in the tuning (done)
    core/Notifications.h              GameWorld.notify: text + 3 s, shown by the HUD (done)
    core/InputBindings.*              input actions + keyboard / gamepad binding table, IsDown / IsJustPressed (done)
    core/Rumble.*                     gamepad rumble effects table + rumble::Play (done)
    ecs/PlayerState.h                 the player's state for the whole run (was PlayerRespawnData) (done)
    assets/DemuxAssets.*              textures, spritesheets, animations, materials (replaces Gfx/Spritesheet) (done)
    assets/RoomCatalog.*              loads maps/*.tmx (sorted by id), parses props → troidgen::RoomInfo, keeps TileMap + object geometry (tinyxml2, y-up px)
    debug/RoomDebugDraw.*             F9 overlay: solid cells, AABBs, trigger boxes, TMX objects (done)
    worldgen/WorldGenerator.*         MultipleConstraintComposer + start room + pickup placement → GeneratedWorld (done)
    worldgen/RoomLinks.*              DirectionUtils, door centers / sensors / slot cells, arrival spawn, locks (done)
    physics/CollisionLayers.h         category/mask bits copied from Java (done)
    physics/RoomCollision.*           queries over the room's "collision" tile layer (y-up, door-slot overrides): player and enemy walls, one LegacyTilemapMovementSolver each (done, §6.16)
    render/FrameAnimation.*           LibGDX Animation frame picking (ping-pong, time never reset) (done)
    ecs/Components.h                  secs components (1:1 with Java data, sprite node instead of LibGDX types) + the platformer plugin's movement components
    ecs/systems/*                     1 file per ported system, same order as §5.3, + TileCollision, WallContact, Trigger and SpriteSync (stepped by hand) (done)
    DemuxEcs.*                        owns secs::Engine, the factory and the notifications; logic systems, then the plugin's Gravity/Movement and TileCollision by hand (done)
    DemuxFactory.*                    make{Player, Entrance, EnemyLimit, Slime, Bullet, Pickup}; PlayerRespawnData (done)
    DemuxWorld.*                      generation, room lifecycle (EnterRoom / transitions), camera scroller, HUD + menu, frame orchestration (done)
    render/RoomCameraScroller.*       port of CameraScroller (done in phase 2)
    (afterimage trail)                in SpriteSyncSystem::StepAfterimages, sprite alpha via E3 (done, §6.10)
    ui/UiLayout.*                     the original's text (800x600) and art (168x126) spaces on the UI camera (done)
    ui/Hud.*                          gauge / stamina %, icons, notification (done)
    ui/MenuView.*                     MenuScreen: minimap, slots, redistribution; drawn over the paused world (done)
    screens/SplashScreen, GameplayScreen (generation on Load), GameOverScreen (done)
  assets/demux/                       + original PNGs copied from the Java repo, visitor1.font, fixed boot.lua, white.png (1x1, minimap rects), tuning.ini
```

### 7.2 Collision model — two colliders per entity (mirrors Box2D PHYSIC + LOGIC fixtures)
**Mover (solid response) = aether tile movement solver, driven the aether-platformer way** (§6.5 since phase 4; phase 3 drove it from a Box2D emulation, §6.4; the first plan rasterized the TMX collision objects into 1 px grids, dropped when the maps moved to tile-type collision).
- Walls = the room's `collision` tile layer, tiles typed by the `collision` property of `tiles.tsx` (all `solid`), read through `RoomCollisionQuery` (y-up cells, overrides for door slots) by two `LegacyTilemapMovementSolver`s: the player's walls and the enemies' walls, where no door slot opens (§6.16; the original's `MASK_PLAYERPHYSIC` and `MASK_ENEMYPHYSIC` were both MAP).
- Door slots: drawn as wall in the maps = blocked (the original's blocker); the 2 cells of a connected, unlocked door are overridden to empty (§6.6).
- `enemy-limits` are not walls (`MASK_ENEMYPHYSIC` lacks ENEMYLIMIT): triggers for ENEMYLOGIC only.
- Where `physics.step()` ran (after the ECS systems), once per update: the plugin's `GravitySystem` → `::MovementSystem` → Demux's `TileCollisionSystem` (the plugin's `TilemapCollisionSystem` with per-entity walls; one `Move` per update, max 7 px), then Demux's `WallContactSystem` (velocity into walls zeroed; ground contact begins/ends → the old "PLAYERPHYSIC×MAP begin" (`grounded`, `jumping=false`, `superJump=false`) / "end" (`grounded=false`, `jumping=true`)).
- Entities without an AABB (bullets, pickups: sensors in the original) get a `VelocityComponent` and no `TilemapCollisionComponent`: `::MovementSystem` moves them, nothing stops them; sine bullets set the position directly (old `setTransform`).
- AABB sizes: player 5x12 px (0.28x0.72 m + Box2D skin), slime 8x8 px (r = 4 px circle).

**Trigger (overlap events) = hadron, fixed (E1).**
- Each trigger is a hadron body (`HadronCollisionComponent`) with the Java `CollisionLayers` category/mask; `TriggerSystem` syncs it to the transform after the movement step, updates hadron, and routes Enter by category pair (all four pairs done, §6.6-§6.8; first matching pair wins):

| Pair (Java `PhysicsSystem`) | Handler |
|---|---|
| PLAYERLOGIC × LINK | `plc.gotoRoom = link` |
| PICKUP × PLAYERLOGIC | add to `pickupsCollectedLastFrame` |
| ENEMYLOGIC × ENEMYLIMIT | flip `walkingLeft` |
| PLAYERLOGIC × ENEMYLOGIC | `pain += 1` |

- Trigger sizes (px): player 4.8x11.5; slime 8x8 (no skin needed: limits are not walls, the slime walks into them); pickup 4x4; link 9.6x3.2 / 3.2x9.6; enemy-limit rects (static); bullets 2.5x2.5, inert PLBULLETS / ENBULLETS (no handler = parity, ready for the later "bullets damage" fix). Map walls need no triggers.
- Handlers only set flags (as in Java); room transition still happens after the frame.

### 7.3 Engine changes (in `aether-platformer/module/aether`, uncommitted, defaults unchanged for other games)
| # | Change | Files |
|---|---|---|
| E1 | hadron: per-body `category`/`mask` filter; active-pair set → Enter once, Exit on separation and on `UnregisterBody`; pairs by `Body*` (no dangling refs); `Step()` performs the full update (also fixes the platformer plugin's missing Exit); clear dirty flag | `module/hadron/src/lib/hadron/{body.h,body.cpp,broadphase/broadphase.h,broadphase/bruteforcebroadphase.cpp}` |
| E2 | Make `SetUpdateFPS` / `SetRenderFPS` callable by apps (protected); `DemuxApp::Ready` sets 60/60 | `src/aether/core/ApplicationBase.h` |
| E3 | Sprite tint/alpha: `ISpriteNode::SetColor(vec4)` → `color` uniform in `sprite.fs`; alpha blending for sprites (blend func set in the sprite pass) | `src/aether/scene/spritenode.h`, `src/aether/render/gl/GLSpriteNode.cpp`, `media/sprite.fs` (+ re-sync `aether-platformer/media/`) |
| E4 | Input: remember every key and gamepad button just pressed in a tick (sets instead of `last_key_pressed` / `last_gamepad_button_pressed`) | `src/aether/core/input.cpp/.h` |
| E5 | Free instant-renderer topologies: `IRenderModule::DestroyTopology` (GL: removed from `m_allTopologies`, `Destroy()`, deleted), `Engine::DestroyTopology`; `IInstantRenderer` destroys a drawable's topology when it expires (and when queued while creation is disabled, which leaked the drawable too) | `src/aether/render/{IRenderModule.h,gl/GLRenderModule.h,gl/GLRenderModule.cpp,IInstantRenderer.cpp}`, `src/aether/core/Engine.h/.cpp` |

Regression check after E1-E5: enerjim and jojo still run unchanged.

**As implemented (phase E):**
- **E1** `Body::SetFilter(category, mask)` / `ShouldCollide` (defaults category 1, mask all = old behaviour). `Broadphase` keeps the overlapping pairs (by pointer, in start order): `OnCollisionEnter` once, `OnCollisionStay` every later `Step()` while overlapping (it was declared but never called), `OnCollisionExit` on separation and from `UnregisterBody` (body still valid at that point). `Update()` is now the same as `Step()`; `CollisionStep()` is gone. `Step()` clears every body's dirty flag. Listeners must not register/unregister bodies inside callbacks. Only cortex (excluded from the build) reads hadron events; enerjim and jojo create no hadron bodies, so they are unaffected.
- **E2** `SetUpdateFPS` / `SetRenderFPS` are protected; `DemuxApp::Ready` sets 60/60. Note: the loop resets the update accumulator to 0 instead of subtracting the step, so a tick is never caught up; fine with the GL app's busy loop (no vsync), but a driver-forced vsync could drop ticks at 60/60.
- **E3** `ISpriteNode::SetColor(glm::fvec4)` / `GetColor()` → `tint` uniform in `sprite.fs` (`media/` and `module/aether/media/` both updated), set by `GLSpriteNode::Draw` on every draw. Alpha 1 (default) = exact old path. Alpha < 1 = blend `SRC_ALPHA, ONE_MINUS_SRC_ALPHA`, no depth writes, state restored after the draw. Batches are not z-sorted (grouped by shader, then insertion order; `SetTextureRegion` moves a node to the end of its batch), so translucent sprites must live in a render layer drawn after the opaque one: Demux will put afterimages there (phase 8) and the minimap on the UI layer (phase 7).
- **E5** fixes the leak found in phase 2 (§6.3): every debug shape built a `GLTopology` that `GLRenderModule` kept forever. `DestroyTopology` logs an error and does nothing for a topology it did not create. `GLRenderModule` is the only render module. enerjim's per-update `DebugTilemap` stops leaking too.
- **E4** `is_key_just_pressed` reads a per-key array filled by `_notify_key_down` and cleared in `_input_post_update` / `clear_last_key_just_pressed` (both per update tick), so several keys pressed in one tick all report. `sdl/sdl_input.cpp` is fully commented out; `input.cpp` is the live implementation. Gamepad part (§6.11): the same per-button array per pad slot for `is_gamepad_button_just_pressed`; button and axis ids are bounds-checked (SDL reports buttons past `DPadRight`, e.g. paddles and touchpad, which wrote past the state arrays); `_set_gamepad_handle` (called on connect and disconnect) clears the slot's buttons and axes, so a pad unplugged mid-press does not stay held. Engine-side write-up (mechanism, reasons, cost, pitfalls): `module/aether/docs/input-just-pressed.md`.

### 7.4 Other key mappings
- `Entity.isDead` → `EntityProcessor::RemoveEntity` + `ForceApplyChanges()` right after the systems, before the movement step (dead entities never move, as with `cleanupEntities`).
- Removal hooks (`OnEntityRemoved`) unregister and delete hadron bodies (`TriggerSystem`) and remove sprite nodes (`SpriteSyncSystem`, `GEngine->RemoveNode`).
- Hadron bodies map back to their entity through a `Body*` → `secs::Entity` table in `TriggerSystem` (no heap `secs::Entity*` user data as in the plugin); ids are never kept across ticks (secs recycles ids without generations).
- `GraphicsComponent.sprite` → `ISpriteNode*`; draw order = creation sequence → incrementing z (direction verified in phase 2).
- `AnimationComponent` → game-side frame player over `TextureRegion`s (ping-pong + "time never resets on anim switch"), not `PlayAnimation`.
- `CameraScroller` → ported verbatim in meters, then camera px; view 168x126 px, window 840x630 (`SetOrthographicSize(5)`); HUD layout scaled from 800x600.
- The player entity is recreated per room exactly like `makePlayer(prd)` (HP reset etc.), from a `PlayerRespawnData` taken from the old entity (§6.6); no separate session object was needed.
- RNG: one `troidgen::Random` (seed from boot.lua or time) shared by worldgen, slime direction and pickup shuffles.
- Screens: Splash → Gameplay (generates world in `Load`); the menu is a view drawn over the paused gameplay (§6.9), not a subscreen.
- HUD and menu nodes are hidden with alpha 0 / empty text instead of being recreated.

---

## 8. Compatibility matrix
| Original functionality | Needs from engine | Aether status | Plan |
|---|---|---|---|
| App window 800x600, title | window cfg | present (boot.lua) | 840x630, 5x integer scale |
| Screens + switching | screens | present (`GoToScreen`, subscreens) | Splash + Gameplay screens, menu as an in-world view (§6.9) |
| Variable-dt logic + fixed 60 Hz physics | timestep | fixed 64 Hz, private setter | E2 → 60 Hz update, 1 movement step/update in px per update (§6.5) |
| 60 fps rendering | render rate | **32 Hz, private setter** | E2 → 60 Hz render |
| Sprite draw centered, scaled, rotated, flipped | sprite nodes | present | render sync system |
| Translucent afterimages, minimap alpha | alpha blending | **missing** (cutout only) | E3 sprite tint/alpha |
| Ping-pong animation | anim modes | missing | game-side frame player |
| Spritesheet regions | Spritesheet/TextureRegion | present | DemuxAssets |
| TMX tile layers render (8px, CSV, embedded tileset) | tilemap node | present (y-up like LibGDX, §6.3) | RoomCatalog |
| TMX map props | `TileMap::GetProperty` | present | RoomInfo parse |
| TMX rect/ellipse/polyline objects | object access | partial (AABB only; tmxparser truncates to int) | tinyxml2 in RoomCatalog (§6.3) |
| Solid collision (player/enemy vs map, door blockers) | movement | `LegacyTilemapMovementSolver` (no filters, no sweep) + platformer plugin systems | `collision` tile layer + `tiles.tsx` types, door-slot overrides, plugin Gravity/Movement/TilemapCollision + `WallContactSystem` (§6.5) |
| Sensors, category/mask, begin/end events | triggers | hadron (broken events, no filters) | E1 hadron fix + `TriggerSystem` router (§6.6) |
| Grounded via contact normal | ground check | `CollisionInfo` | `yCollisionNormal == 1`, begin/end transitions (§6.5) |
| Physics debug draw (F9) | debug lines | wireframe only (leaked topologies) | InstantRenderer, E5 |
| Ortho camera + clamped scroller | camera | present | port scroller |
| Keyboard pressed / just pressed | input | present (1 just-pressed/tick) | E4 all just-pressed keys and buttons |
| FreeType text, multi-line, 800x600 space | text nodes | present (fixed size per .font; baseline origin; runs of spaces collapsed) | `visitor1.font` on UI camera, scaled 840/800, ascent offset (§6.9) |
| Filled rect minimap | shapes | **missing filled** | `white.png` 1x1 sprite + E3 tint (§6.9) |
| Procedural room layout | — | not in engine | troidgen C++ lib |
| Seedable RNG | RNG | missing | `troidgen::Random` shared |
| ECS | secs | present | secs directly |
| Gamepad (not in the original) | gamepad buttons / axes | present (1 just-pressed/tick, unchecked ids) | E4 + `core/InputBindings` (§6.11) |
| Audio | — | present but unused by original | out of scope |

---

## 9. Incremental porting strategy
Each phase ends runnable; parity checked against the Java build (`demux/game/run.bat`).

| # | Phase | Depends | Deliverable / milestone |
|---|---|---|---|
| 0 | Housekeeping (**done**) | — | this doc; `assets/demux/boot.lua` (840x630, `orthoScale=5`, `seed`, 0 = random; read by `DemuxConfig::GetSeed`); copied `bala.png`, `enemy-slime-sheet.png`, `enemy-jumper-sheet.png`, `entrance-sheet.png` from the Java repo (`entrance-sheet-1.png` is byte-identical to `entrance-sheet.png`); `visitor1.font` (size 32, final HUD size decided in phase 7); exit-on-Escape removed; debug cam `N1` → `F2`; lowercase `demux/` include + asset paths; `#pragma once` fixes in `DemuxApp.h` / `DemuxConfig.cpp` |
| E | **Engine changes** E1-E5 (**done**; E5 added in phase 4) | — | §7.3; enerjim/jojo regression run (parallel with 1) |
| 1 | **troidgen C++** (**written, awaiting first build/test run**) | — | `libs/troidgen` + `troidgen_tests` (§6.2): Java test mains, unit checks, layouts bit-exact against the original Java (golden data), loop caps; root `CMakeLists.txt`: `enable_testing()`, `add_subdirectory(libs/troidgen)`, `troidgen` linked into `demux` only |
| 2 | Room catalog + render (**written, awaiting first build/run**) | 0 | §6.3: `RoomCatalog` (8 rooms sorted by id, props → `RoomInfo`, TileMap, float object geometry via tinyxml2), rooms rendered at the 168x126 px view / 5x, `RoomCameraScroller` (pulled forward from phase 4), F9 object overlay, temporary room viewer (F5/F6 rooms, arrows pan, F7 z check). To check on the first run: all 8 rooms listed in the log, tiles drawn right side up, F9 outlines exactly on the solid tiles, F7 hides the blocks, 1x1 rooms centered, 2x2 / 4x1 / 1x4 rooms scroll and stop at their edges |
| 3 | Collision + player (**written, awaiting first build/run**) | 2, E | §6.4: maps converted to tile-type collision (`tiles.tsx`, `collision` tile layer); `RoomCollision`, `KinematicBody`, plain secs `DemuxECS`, player systems (HumanController, Animation, Dashing, Movement, UpdatePhysics, Flip, PhysicsStep, SpriteSync), `MakePlayer`, camera follows the player, F9 overlay, F3 abilities; run/jump/dash in every room (F5/F6). `TriggerWorld` moved to phases 4-6 |
| 4 | Worldgen + rooms (**written, awaiting first build/run**) | 1, 3 | §6.6: `GenerateWorld` (layout, doors, start room, pickup placement, seed retry), door entities + LINK triggers (`TriggerSystem`), open slots = cell overrides, transitions with `PlayerRespawnData`, start room; plus the movement rework of §6.5 (platformer plugin systems, `WallContactSystem`; `KinematicBody` / `PhysicsStep` / `UpdatePhysics` removed). Traverse the whole generated world |
| 5 | Combat & enemies (**written, awaiting first build/run**) | 3 | §6.7: `core/Weapons`, Attack/Gauge/Shooting, bullets/TTL/Sine; slimes + enemy-limits (triggers) + Pain/Health; full Java system order |
| 6 | Pickups & progression (**written, awaiting first build/run**) | 4, 5 | §6.8: room pickups, PickupSystem (10 types, `BI_MOD` bug kept), upgrades, lvl1 gating, notifications |
| 7 | UI (**written, awaiting first build/run**) | 4-6 | §6.9: Splash screen, HUD, menu view (minimap, slots, redistribution), `white.png` |
| 8 | Parity polish (**trail written; review needs you**) | all | §6.10: afterimage trail; side-by-side feel review and quirk list sign-off need a running build |
| 9 | Bug-fix pass (later, separate; open bugs with causes and fixes: [demux-known-bugs.md](demux-known-bugs.md); **in progress**: bullets damage enemies, enemy contact damage (§6.12), HP carried over rooms, death → game over screen (§6.14), heal pickups (§6.15), stamina regen once per update (§6.15), slimes kept out of floor doors (§6.16) done) | 8 | fixes you pick from §5.6 and §6.7-§6.8: ~~bullets damage enemies~~, ~~death → game over / respawn~~, ~~double stamina regen~~, `BI_MOD` (binary changes slot 0 and slot 1's modifier), ~~HP reset on every room~~, ~~heal pickup heals nothing (and is never placed)~~, slimes sinking (vy reset), demux weapon (no bullets), unused TAB map / DOWN / one-way platforms |

Risks:
- **Collision feel vs Box2D**: the solver resolves X then Y per move (Box2D resolves contacts jointly) → corner behaviour can differ slightly; no ghost-edge snags or seam ungrounding between adjacent rects (original had some). Grounded is the platformer games' `yCollisionNormal == 1` instead of contact normals. Integer rects vs Box2D's skin: up to a pixel of difference at walls. Tune by side-by-side comparison.
- Solver checks the destination edge only → falls are capped at 7 px/update (§6.5; the original's falls never got that fast).
- **hadron E1** changes event semantics (Enter no longer repeats every step) → check the platformer plugin's door logic (`HadronCollisionSystem::IsHittingDoor`) and enerjim/jojo.
- **E3 blending** with depth testing: translucent sprites must draw after what they cover (z order); keep default opaque path unchanged for other games; re-sync `media/` after shader change.
- **secs**: deferred add → a bullet's logic (countdown) starts the next tick (it still moves the tick it is fired, §6.7); recycled ids w/o generation → no stale `secs::Entity` across ticks; component storage never freed (bullets spawn constantly) — watch memory; adding a component can reallocate that component's storage, so systems that create entities must not hold references to components of the same types across the call (`ShootingSystem` copies first).
- **Text**: visitor1's ascent and line height are approximated (`kFontAscentPx`, `kFontLineHeightPx`); the HUD and menu texts may sit a few pixels off until tuned. Runs of spaces collapse to one.
- **Afterimages and minimap on the "ui" layer**: they rely on that layer being drawn after "default" with the shared depth buffer (§6.10); a change in aether's layer order would break the trail's look.
- **troidgen**: unbounded loops (LayoutBuilder, OverlapSolver clamp-bug corner lock, GroupExtractor) → caps throw `GenerationError`, regenerate with a new seed. (The Java identity-hash ordering risk was solved in the golden harness without patching Java, §6.2.)
- Pickup placement crashes in Java if slots < pickups → guarded: the seed is replaced (§6.6).
- Tiled 1.0 / embedded-tileset parse through tmxparser + `BuildMap`: read through and wired in phase 2 (§6.3), not yet run.
- Include/asset path casing (`Demux/` vs `demux/`) only works on Windows.
- Draw order/z direction in aether 2D scenes: higher z is in front by the projection and depth test (§6.3); the phase 2 viewer's F7 key confirms it at runtime. **Found on the first run (black screen):** the engine sets `glClipControl(GL_LOWER_LEFT, GL_ZERO_TO_ONE)` but `glm::ortho` maps eye z to [-1, 1], so only eye z ≤ 0 survives clipping; with the cameras at z = 0 every Demux node (all at z > 0) was clipped. Fixed game-side like enerjim / jojo (camera z -500): `DemuxApp::Ready` puts the Default and UI cameras at `config::kCameraZ` (-10000). SDL's default depth buffer is 16 bits (≈ 15 z units per step over the ±1e6 range), so the depth constants were re-spaced `kDepthGap` (32) apart; entities 0.01 apart can tie and then stack by draw order.

---

## 10. Decisions
**Approved:**
1. Physics: aether `LegacyTilemapMovementSolver` for movement + fixed hadron for triggers (two colliders per entity, §7.2). No Box2D. Since phase 4, at your request, no physics emulation either: movement is the aether-platformer games' (the platformer plugin's components and systems, §6.5).
2. Engine edits allowed → E1-E5 (§7.3), generic and opt-in.
3. Original bugs ported 1:1; fixes in a later, separate pass (phase 9).
4. troidgen: same algorithm and quirks, seedable `troidgen::Random` (the original generator's 48-bit LCG on `std::linear_congruential_engine`), deterministic insertion order, loop caps with reseed-retry; tests from the Java tests + invariants.
5. 840x630 window, 5x integer scale, same 168x126 px world view.
6. Engine loop 60 Hz update / 60 Hz render for Demux (E2).
7. Original Java art; missing PNGs copied from the Java repo.

**Defaults to apply unless overridden:**
8. Plain `secs::Engine` with Demux components (no platformer `ECSWorld`); since phase 4 also the platformer plugin's movement components and systems, stepped by hand (§6.5).
9. troidgen at `aether-platformer/libs/troidgen/`: own static lib + test exe, namespace `troidgen`, no aether deps (ready to become a subrepo). Nothing committed.
10. Debug FPS cam moved from `N1` to `F2`; app exit-on-Escape disabled (ESC opens the menu).
11. ~~Collision grids with 1 px cells~~ → replaced at your request in phase 3: walls from tile types (`collision` tile layer + `tiles.tsx`, as in enerjim/jojo), maps converted, door slots by cell overrides (§6.4).
12. Out of scope: audio, save/load, game over / win condition. (Gamepad added later at your request, §6.11.)
13. This doc lives at `aether-platformer/docs/demux-port.md`.

## Reused engine pieces
Platformer plugin: `TransformComponent`, `VelocityComponent`, `AABBComponent`, `TilemapCollisionComponent`, `GravityComponent`, `HadronCollisionComponent`, `GravitySystem`, `MovementSystem`, `TilemapCollisionSystem` (copied into `TileCollisionSystem`); `aether::tilemap::LegacyTilemapMovementSolver`, `TileBasedCollisionQueryInterface` (subclassed), `TileLayer` collision behaviours from tileset properties (`src/aether/map/`); `aether::tilemap::BuildMap` + `GEngine->CreateTilemapNode`; tinyxml2 (bundled with tmxparser) for float-exact object geometry; `GEngine->CreateSpriteNode`, `TextureRegion`, `Spritesheet` (`src/aether/render/`); `GEngine->CreateTextNode` + `.font`; `Camera::SetOrthographicSize/SetPosition`; `IInstantRenderer::DrawRect/DrawAABB`; `aether::core::is_key_down/is_key_just_pressed`; `aether::lua::LuaState` (DemuxConfig); `IScreen::GoToScreen/PushSubscreen/SetOnParentBehaviour`; `secs::Engine`, `TypedEntitySystem`, `EntityProcessor`; hadron `World`/`Body`.

## Verification (per phase)
- Build: `./cmake.ps1` (built and tested by hand; not run automatically).
- `troidgen_tests` via CTest: ported asserts + invariants; the same seed gives the same layout every run; loop caps never hit on 1000 seeds.
- Engine: enerjim and jojo still launch and play after E1-E5.
- Run `build/<cfg>/demux.exe` from the repo root next to the Java build (`demux/game/run.bat`): room look, jump apex (~1.65 m / 26 px), walk 2.5 m/s / dash 6 m/s, slime turning at limits, door placement and locks, pickup counts, HUD positions, menu flow.
- F9 overlay (solid spans + trigger AABBs) compared with Java's Box2DDebugRenderer.
