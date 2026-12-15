## Context

State of the repo after the submodule bump (`module/aether` 0bb3ba7 → 815db05, uncommitted):

- **Build**: two stale paths exist. `CMakeLists.txt` includes `module/aether/cmake/Build.cmake` and calls `ADD_AETHER_TARGET`; both are gone from the engine. The build that actually worked was genie (`gen.bat` → `scripts/genie.lua` → `aetherProject()` from aether's `scripts/util`), with output in `build/` as a VS solution.
- **Framework**: the platformer framework is the engine plugin `src/aether/plugin/platformer` (ECS components and systems, entity factory, room/world helpers). In the new engine it is its own static library, `aether_plugin_platformer` (`EXCLUDE_FROM_ALL`). It is declared with `LIBS secs hadron` and publishes their include dirs to whatever links it. It already compiles against 815db05: Lichwarrior's build tree contains `aether_plugin_platformer.lib` for Debug, Release and RelWithDebInfo, because `AETHER_BUILD_ALL_PLUGINS` defaults to ON.
- **How the engine expects a consumer** (from Lichwarrior):
  - `add_subdirectory(module/aether ${CMAKE_BINARY_DIR}/aether)`
  - a root `aetherdeps.cmake` with `set(AETHER_PLUGINS ...)`
  - `add_aether_executable(name sources includes extra_libs)`, which links `${AETHER_CONSUMER_PLUGIN_TARGETS}` + `aether`
  - Conan with `compiler.runtime=static` for all three configs
  - a `qt-version.conf` + `qt-utils.*` pair that finds Qt
  - `cmake.ps1` / `cmake.sh` taking a config argument
- **Game API drift** (static review of `enerjim`, `jojo`, `demux`, `tools/gametemplate`):
  - `ApplicationBase::SetScreen` is now private. All four apps call it in `Ready()`.
  - `get_window_name()` must be defined by the consumer: `gl_application.cpp` calls it when it creates the window.
  - `ToggleFeature("debugfpscam")` only does something if `fpscam` is linked and `aether::fpscamera::InstallDebugFPSCamera()` has run.
  - Everything else games touch still exists with compatible signatures:
    - `LegacyTilemapMovementSolver`, `AetherTilemapCollisionQueryInterface`, `BuildMap`
    - the scrollers, `AsepriteAnimationLoader`, `LuaState`
    - `CreateSpriteNode/CreateTilemapNode`, `CameraFlags::Default`, `GetInstantRenderer()->DrawAABB`
    - `AddEventOnKeyJustPressed`, `Logger::LogError`
    - secs `GetAllSystems/GetName`
- **Media**: `media/` is a copy of an older `module/aether/media`. `tilemap.vs` and `tilemap.fs` no longer match the engine's tilemap vertex layout (the engine's version adds `aTileUvBounds` / `aAnimWave`). `font.fs` lacks the outline uniforms. `default_discard.*`, which `Engine.cpp` loads by fixed path, is missing.
- **Constraint**: `module/aether` is a separate project with its own rules (Lichwarrior's AGENTS.md). Nothing in this change edits it.

## Goals / Non-Goals

**Goals:**
- A build that is structurally identical to Lichwarrior's, so knowledge and fixes carry over between the two consumers.
- The smallest possible code diff in games: change only the entry point and app class, and leave gameplay code alone.
- Adding a game stays zero-config: generator, then build.

**Non-Goals:**
- Porting `cortex`. Its API drift goes beyond the entry point (`TilemapMovementSolver` is now an interface split into Legacy/New, it overrides a removed `createECSWorld`, and it uses `math::Recti`), and genie had already disabled it.
- Enforcing `/W4 /WX` on game code as Lichwarrior does. The legacy sources carry warnings (for example `#pragma once` in `EnerjimConfig.cpp`, unused locals). A warnings pass can be a follow-up.
- Changing anything in `module/aether`, including making `aether-qt` optional.
- Linux/macOS builds. `cmake.sh` targets Git Bash on Windows, as Lichwarrior's does.
- Updating `.tiled-project` / `.tiled-session` edits already in the working tree.

## Decisions

### D1. Root CMake: copy Lichwarrior, but discover games
```cmake
cmake_minimum_required(VERSION 3.28)
cmake_policy(SET CMP0091 NEW)          # per-target MSVC runtime, as Lichwarrior
project(aether-platformer)
set(AETHER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/module/aether)
add_subdirectory(${AETHER_DIR} ${CMAKE_CURRENT_BINARY_DIR}/aether)

set(PLATFORMER_EXCLUDED_GAMES cortex)
file(GLOB game_dirs LIST_DIRECTORIES true ${CMAKE_CURRENT_SOURCE_DIR}/gamesrc/*)
foreach(dir ${game_dirs})          # IS_DIRECTORY, skip excluded (message), glob *.cpp/*.h
  add_aether_executable(${name} "${srcs}" "${CMAKE_CURRENT_SOURCE_DIR}/gamesrc" "")
  source_group(TREE ...); FOLDER "games"; VS_DEBUGGER_WORKING_DIRECTORY = repo root
endforeach()
VS_STARTUP_PROJECT enerjim; tmxparser /W0 (as Lichwarrior)
```
- The include root is `gamesrc/`, because games include `enerjim/EnerjimWorld.h`, `Demux/...` and so on. Secs, hadron and the platformer headers arrive as usage requirements from `aether_plugin_platformer`, so the old hand-written include paths go away.
- *Alternative*: an explicit game list, as in genie. Rejected because it breaks `create-game.py`'s zero-config flow. The globbing mirrors how aether discovers `examples/*`, so the pattern is already familiar.

### D2. `aetherdeps.cmake` = `platformer fpscam`
Every executable in the tree links the same `AETHER_CONSUMER_PLUGIN_TARGETS` (one selection per build tree), and all games need the same two plugins. `fpscam` is listed so the existing N1 binding works. *Alternative*: drop the N1 binding and `fpscam`. Rejected because it is a debugging aid users rely on, and the engine moved it to opt-in on purpose.

### D3. Configure flags in the scripts
`-DAETHER_BUILD_EXAMPLES=OFF -DAETHER_BUILD_TESTS=OFF -DAETHER_BUILD_ALL_PLUGINS=OFF -DBUILD_QT_EDITOR=OFF`. The platformer build compiles only the engine, its two plugins and the games. Lichwarrior turns examples and tests on in `cmake.ps1` because it co-develops the engine; this repo does not. `AETHER_BUILD_DEBUG_SERVER` keeps its default (ON), so `cpp-httplib` stays in `conanfile.txt`.

### D4. Conan: copy aether's `conanfile.txt`
The games add no third-party dependencies of their own, so the engine's list is exactly what the build needs (zlib, sdl, freetype, harfbuzz, glm, imgui-docking, lua, enet, libpng, fmt, cpp-httplib). Same versions as `module/aether/conanfile.txt`. Lichwarrior's extras (magic_enum, libiconv, lua 5.4.8) are game-specific and not needed here. Scripts run `conan install` for Release, Debug and RelWithDebInfo with `compiler.runtime=static` in **both** `.ps1` and `.sh`. Lichwarrior's `.sh` leaves the runtime flag out, and that inconsistency is not copied.

### D5. Qt: required, through Lichwarrior's `qt-utils`
`module/aether/cmake/files.cmake` always adds the `aether-qt` static library to ALL, and it links Qt6::OpenGL, so an ALL build needs Qt even though no game uses it. Copy Lichwarrior's `qt-utils.ps1` / `qt-utils.sh`, which read `qt-version.conf` at the repo root, and pass `-DCMAKE_PREFIX_PATH=$QtPath` as Lichwarrior does.
- *Alternative A*: build only the game targets (`cmake --build . --target enerjim jojo demux`) so `aether-qt` is never built. Rejected: a plain IDE "Build Solution" would still try `aether-qt` and fail, and the scripts would drift from Lichwarrior.
- *Alternative B*: mark `aether-qt` `EXCLUDE_FROM_ALL` in the engine. This is the right long-term fix, but it is an engine change, so it is out of scope here (see Non-Goals) and can be raised in the aether repo.

### D6. Entry point: Lichwarrior's `aether_run_app` pattern
Each game's `main.cpp` becomes `return aether_run_app(argc, argv);` (from `<aether/api/aetherapi.h>`). Each game's `*App.cpp` defines:
- `aether_create_app()`, which builds the app with its window size from `<Game>Config::instance()`, still read from `boot.lua` before the window exists
- `aether_boot_screen(args)`, which returns the game's `GameplayScreen`
- `get_window_name()`, which returns the game's display name

`Ready()` drops `SetScreen()`, calls `aether::fpscamera::InstallDebugFPSCamera()`, then `ApplicationBase::Ready(args)`. This is the same order as Lichwarrior's `LichApp::Ready`, and it is required: `GEngine` is not usable before `Ready`. `aether_run_app` gives the boot screen to `SetNextScreen` before `Exec`, which replaces the private `SetScreen`. The Escape-to-quit check in `Update()` stays as it is.
- *Alternative*: keep each game's own `createApp(w,h)->Exec(args)` and only swap `SetScreen` → `SetNextScreen`, as aether's examples do. That is a smaller diff, but the user asked to follow how Lichwarrior uses the engine, and the `aetherapi` hooks are the engine's public way to boot a game. Each game is its own executable, so the three free functions per game never collide.
- `createApp(int,int)` is removed from each game namespace. It is replaced by `aether_create_app` and has no other callers.

### D7. Media: refresh by copy, not by redirect
Replace `media/` with the contents of `module/aether/media`. Lichwarrior also keeps its own `media/` copy, and the engine loads some files by the fixed relative path `media/...`, so pointing `GetAssetPaths()` at `module/aether/media/` would not cover those loads. *Alternative*: a post-build copy step. Rejected: it adds build machinery for a folder that changes only when the engine is bumped. The migration notes say to re-sync media after every engine bump.

### D8. Submodule cleanup
`git submodule deinit` + `git rm` for `module/secs`, `module/hadron`, `module/rztl`, and remove their `.gitmodules` entries. Aether adds its own `module/secs` and `module/hadron` through `add_subdirectory` whenever `platformer` is selected, so the repo's copies would cause a duplicate-target configure error if anything added them. No game includes rztl directly. The engine publishes its rztl as a SYSTEM include anyway.

### D9. Template and generator
`tools/gametemplate/{main.cpp,TemplateApp.h,TemplateApp.cpp}` get the same D6 shape, with `##GAMENAME##` substitutions and `get_window_name()` returning `"##GAMENAME##"`. With D1 there is nothing to register in the build. The legacy `script/` generator is deleted because `tools/` replaced it in the "project generation" commit.

`tools/create-game.py` is hardened so a generated game works without manual steps:
- **Assets template.** It now also renders `tools/assetstemplate/` into `assets/<Name>/`. That template holds a `boot.lua` with the three values the template config reads (`windowWidth`, `windowHeight`, `orthoScale`). Without it the game started with an unset window size and only a logged Lua error. If `assets/<Name>/` already exists, it is left alone and the script says so.
- **Command line.** `python tools/create-game.py <Name>`, with paths resolved from the script's own location; `--src`, `--assets-src`, `--dest` and `--assets-dest` override them. The old 3-positional form is dropped, because its two folder arguments were always the same.
- **Name checks.** The name must be a C++ identifier starting with a letter. It must not be a C++ keyword or an engine or library namespace. Lowercased, it must not be an existing or generated CMake target (case-insensitive, since VS project files share a folder) or a Windows device name.
- **No partial games.** Everything is rendered into a temp folder and moved in only when complete. Errors go to stderr with exit code 1.
- **Exact copies.** Files are processed as bytes and decoded as UTF-8 only for substitution, so line endings are preserved and binary files are copied unchanged.
- **Deferred.** The folder is lowercased while include and asset paths keep the name's casing. That only works on case-insensitive filesystems, and is left alone while Windows is the only target.

## Risks / Trade-offs

- [The secs revision changes, from the repo's 279b216 to aether's 51ccc60] → The games only use `Engine`, `Entity`, `GetEntityProcessor().AddEntity`, `GetComponent`, `GetAllSystems` and `GetName`, and all of these exist in aether's copy. The plugin already compiles against it.
- [Static review can miss API drift that only shows up in a full compile] → The task list compiles each game separately and fixes errors in game code only. If the fix would belong in the engine, stop and raise it as an aether change instead of patching the submodule.
- [Shader refresh changes how things look, since the engine's tilemap shader now does animated tiles and UV bounds] → This is intended: the engine's vertex layout requires it. Check visually against the previous build if one is available.
- [Engine include-path gap, found at first build: tmxparser writes the generated `Tmx.h` to its binary dir, but Aether only publishes tmxparser's source include dir (which holds only `Tmx.h.in`), so every engine file that includes `<Tmx.h>` fails with C1083. Lichwarrior only builds because of a hand-copied, untracked `Tmx.h` in its tmxparser checkout] → The root `CMakeLists.txt` adds `$<tmxparser BINARY_DIR>/include` as a SYSTEM PUBLIC include on `aether` and `aether-qt`, without touching the submodule. Follow-up in the aether repo: publish that dir in `AETHER_COMMON_THIRDPARTY_INCLUDE_DIRS`, then delete the workaround.
- [Requiring Qt for a game that does not use Qt] → Documented in the script errors and the README. Removed later by Alternative B in the engine.
- [The old `build/` folder holds a genie VS solution and old artifacts, and the new build writes to the same folder] → The migration plan deletes `build/` first, so stale `.sln`/`.vcxproj` files are not mistaken for the new ones.
- [Window size is read from Lua in `aether_create_app`, before the engine starts] → Same timing as today's `main()`, which reads `Config::instance()` before `Exec`. `LuaState` is standalone and does not need `GEngine`.

## Migration Plan

1. Delete the stale `build/` folder. Create `qt-version.conf` at the repo root (git-ignored), for example with `6.9.3`.
2. Run `./cmake.ps1 Debug`, then open `build/aether-platformer.sln`.
3. **Rollback**: everything is one commit in this repo plus the submodule pointer. Revert the commit and run `git submodule update --init` to restore the old submodules and the genie flow (it also needs `module/aether` back at 0bb3ba7).
4. After every future aether bump: re-sync `media/` from `module/aether/media`, and diff `module/aether/conanfile.txt` against the root `conanfile.txt`.

## Open Questions

- Should `cortex` be deleted outright rather than excluded? This does not affect the build design: removing it from `PLATFORMER_EXCLUDED_GAMES` and the tree is a one-line follow-up.
