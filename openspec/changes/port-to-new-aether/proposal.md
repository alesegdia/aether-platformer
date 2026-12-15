## Why

The `module/aether` submodule was moved to the current Aether (815db05, the same revision Lichwarrior uses), and none of the platformer games build against it anymore. The project still uses a genie-based build (`gen.bat`, `scripts/genie.lua`) and an older CMake path (`module/aether/cmake/Build.cmake`, `ADD_AETHER_TARGET`). The new engine has dropped both. It now builds with CMake + Conan and enables plugins per project through `aetherdeps.cmake`. The platformer framework itself (`aether/plugin/platformer`) still lives in the engine and still compiles there, so the work is in this repo: the build and how each game starts.

## What Changes

- **BREAKING** Replace the genie build and the old `CMakeLists.txt` with a CMake + Conan build that copies Lichwarrior's setup: `add_subdirectory(module/aether)`, `add_aether_executable` per game, a root `aetherdeps.cmake` selecting `platformer` and `fpscam`, `conanfile.txt`, `CMakeUserPresets.json`, and `cmake.ps1` / `cmake.sh` + `qt-utils.ps1` / `qt-utils.sh` build scripts.
- Each folder under `gamesrc/` becomes a game executable automatically. An explicit exclusion list keeps legacy games out of the build.
- **BREAKING** Move game startup to Aether's API, as Lichwarrior does: `main()` calls `aether_run_app`, and each game defines `aether_create_app`, `aether_boot_screen` and `get_window_name`. The first screen comes from `aether_boot_screen` instead of the now-private `ApplicationBase::SetScreen`.
- Each game's `Ready()` installs the debug free-fly camera through `aether::fpscamera::InstallDebugFPSCamera()`, so the existing `ToggleFeature("debugfpscam")` key binding keeps working now that `fpscam` is an opt-in plugin.
- Port the three active games (`enerjim`, `jojo`, `demux`) and the `create-game.py` template (`tools/gametemplate`) to the new entry point.
- Re-sync `media/` (engine shaders and fonts) from `module/aether/media`. The local copy is stale: `tilemap.vs/.fs` and `font.fs` differ, and `default_discard.*`, which the engine loads at a fixed path, is missing.
- **BREAKING** Remove the repo's own `module/secs`, `module/hadron` and `module/rztl` submodules. The platformer plugin brings Aether's copies and publishes their include paths, and keeping both would define duplicate `secs` / `hadron` targets.
- Remove the old build files: `gen.bat`, `gen.sh`, `scripts/genie.lua`, `aether-config.lua`, and the old `script/creategame.sh` + `script/template/` generator, which `tools/create-game.py` replaces.
- Commit the `module/aether` submodule bump.

## Capabilities

### New Capabilities
- `platformer-build`: how the repo configures and builds every platformer game against the embedded Aether (CMake + Conan, plugin selection, build scripts, game discovery, output and working directory).
- `platformer-game-runtime`: how a platformer game starts and runs on the current Aether: entry points, first screen, debug camera, engine media assets.
- `game-scaffolding`: how `tools/create-game.py` produces a new game that builds and runs under the new build with no manual registration.

### Modified Capabilities
<!-- none: the repo had no specs before this change -->

## Impact

- **Build**: `CMakeLists.txt` (rewritten), new `aetherdeps.cmake`, `conanfile.txt`, `CMakeUserPresets.json`, `cmake.ps1`, `cmake.sh`, `qt-utils.ps1`, `qt-utils.sh`, `.gitignore`. Needs CMake 3.28+, Conan, VS 2022 and a local Qt install named in `qt-version.conf`. Aether's `aether-qt` library is part of the default build and links Qt.
- **Game code**: `gamesrc/{enerjim,jojo,demux}/main.cpp` and `*App.{h,cpp}`, `tools/gametemplate/{main.cpp,TemplateApp.*}`. No changes to gameplay code (ECS, factories, worlds, screens).
- **Assets**: `media/` refreshed from the engine. `assets/` is unchanged.
- **Submodules**: `module/aether` bumped; `module/secs`, `module/hadron` and `module/rztl` removed.
- **Not touched**: `module/aether` itself. Aether is a separate project, so any engine-side fix is a separate change in that repo.
- **Legacy**: `gamesrc/cortex` stays in the repo but is excluded from the build. It depends on APIs the engine removed (`TilemapMovementSolver` base type, `createECSWorld` override, `math::Recti`), and genie had already disabled it.
