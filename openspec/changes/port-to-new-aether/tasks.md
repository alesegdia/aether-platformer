## 1. Repo cleanup and submodules

- [x] 1.1 Stage the `module/aether` submodule bump to 815db05 (same revision as Lichwarrior)
- [x] 1.2 Remove the `module/secs`, `module/hadron` and `module/rztl` submodules (`git submodule deinit -f`, `git rm`, drop their `.gitmodules` entries)
- [x] 1.3 Delete the genie build files: `gen.bat`, `gen.sh`, `scripts/genie.lua`, `aether-config.lua`
- [x] 1.4 Delete the old shell generator: `script/creategame.sh` and `script/template/`
- [x] 1.5 Update `.gitignore`: add `qt-version.conf`; keep `/build/`, `/bin/`, `*.dll`

## 2. Build definition

- [x] 2.1 Add root `aetherdeps.cmake` with `set(AETHER_PLUGINS platformer fpscam)` and a header comment explaining why each plugin is there (Lichwarrior style)
- [x] 2.2 Add root `conanfile.txt` copied from `module/aether/conanfile.txt` (same packages and versions, CMakeDeps + CMakeToolchain)
- [x] 2.3 Add `CMakeUserPresets.json` that includes `build/CMakePresets.json` (same as Lichwarrior)
- [x] 2.4 Rewrite `CMakeLists.txt`: CMake 3.28, `CMP0091 NEW`, `project(aether-platformer)`, `add_subdirectory(module/aether ${CMAKE_CURRENT_BINARY_DIR}/aether)`
- [x] 2.5 In `CMakeLists.txt`, discover `gamesrc/*` folders, skip `PLATFORMER_EXCLUDED_GAMES` (`cortex`) with a status message, and call `add_aether_executable(<name> <sources> gamesrc "")` for each
- [x] 2.6 Per game target: `source_group(TREE)`, `FOLDER "games"`, `VS_DEBUGGER_WORKING_DIRECTORY` = repo root; set `VS_STARTUP_PROJECT enerjim`; silence `tmxparser` warnings (`/W0` / `-w`)

## 3. Build scripts

- [x] 3.1 Copy Lichwarrior's `qt-utils.ps1` / `qt-utils.sh`, with messages naming this repo's root as the place for `qt-version.conf`
- [x] 3.2 Add `cmake.ps1` modeled on Lichwarrior's: `ValidateSet` config argument normalized to proper casing, echo the config, Conan install for Release/Debug/RelWithDebInfo with `compiler.runtime=static`, Qt check, configure with the toolchain + Qt prefix and `-DAETHER_BUILD_EXAMPLES=OFF -DAETHER_BUILD_TESTS=OFF -DAETHER_BUILD_ALL_PLUGINS=OFF -DBUILD_QT_EDITOR=OFF`, then `cmake --build . --config <cfg>`
- [x] 3.3 Add `cmake.sh` with the same behavior (case-insensitive argument, usage on bad input, `compiler.runtime=static` included)

## 4. Engine media

- [x] 4.1 Replace `media/` with the contents of `module/aether/media` (brings in `default_discard.*`, the new `tilemap.vs/.fs` and `font.fs`)
- [x] 4.2 Check that no game asset path depends on a file that only existed in the old `media/` (grep `gamesrc/` and `assets/` for `media/`)

## 5. Port game entry points

- [x] 5.1 `enerjim`: `main.cpp` → `aether_run_app`. In `EnerjimApp.{h,cpp}`: remove `createApp`; add `aether_create_app`, `aether_boot_screen` (returns `GameplayScreen`) and `get_window_name`; `Ready()` calls `InstallDebugFPSCamera()` then `ApplicationBase::Ready(args)`, with no `SetScreen`
- [x] 5.2 `jojo`: same changes in `main.cpp` and `jojoapp.{h,cpp}`
- [x] 5.3 `demux`: same changes in `main.cpp` and `DemuxApp.{h,cpp}`
- [x] 5.4 `tools/gametemplate`: same changes in `main.cpp` and `TemplateApp.{h,cpp}`, using `##GAMENAME##` placeholders (`get_window_name()` returns `"##GAMENAME##"`)
- [x] 5.5 Add `tools/assetstemplate/boot.lua` (`windowWidth`, `windowHeight`, `orthoScale`, with `##GAMENAME##` in comments)
- [x] 5.6 Harden `tools/create-game.py`:
  - `create-game.py <Name>` with paths resolved from the script's location, plus `--src`/`--assets-src`/`--dest`/`--assets-dest` overrides
  - renders the assets template into `assets/<Name>/`, leaving an existing assets folder untouched
  - name checks: identifier, C++ keyword, engine/library namespace, CMake target, Windows device name
  - staged generation (nothing written on failure), stderr plus exit 1 on error
  - byte-faithful copy
  - prints next steps
- [x] 5.7 Test the generator against scratchpad destinations:
  - a valid name produces the full tree with no leftover placeholders, byte-identical to the template after substitution (CRLF kept)
  - invalid and clashing names, an existing folder and a missing template each exit 1 and create nothing
  - an existing assets folder is kept

## 6. Build verification (user runs the build)

- [ ] 6.1 Delete the stale `build/` folder, create `qt-version.conf`, run `./cmake.ps1 Debug`; the configure log shows `platformer`, `fpscam` as direct plugins and `cortex` skipped, with no duplicate `secs`/`hadron` target error
- [ ] 6.2 Fix any remaining compile errors in game code only (not in `module/aether`; record any engine-side issue as a follow-up for the aether repo)
- [ ] 6.3 Build `Release` and `RelWithDebInfo` too; check with `dumpbin /dependents` that one game exe imports no `vcruntime140*.dll` or `msvcp140.dll`
- [ ] 6.4 Run `./cmake.sh debug` from Git Bash to confirm the Bash script works the same way

## 7. Runtime verification (user runs the games)

- [ ] 7.1 Launch `enerjim` from VS (startup project): window has the `boot.lua` size and the game's title, starting map and player render, no shader or asset errors in the log
- [ ] 7.2 In `enerjim`, walk and jump against solid and one-way tiles, camera follows, N1 toggles the debug camera, Escape quits, ImGui SECS and collision panels show
- [ ] 7.3 Launch `jojo` and `demux`; each reaches its gameplay screen and quits on Escape
- [ ] 7.4 Run `python tools/create-game.py Foo`, re-run the build script; a `foo` executable is built and opens a window sized by the generated `assets/Foo/boot.lua`; then delete `gamesrc/foo` and `assets/Foo`

## 8. Docs and commit

- [x] 8.1 Rewrite `README.md`: prerequisites (CMake 3.28+, Conan, VS 2022, Qt + `qt-version.conf`), `cmake.ps1`/`cmake.sh` usage, how to add a game with `create-game.py`, re-syncing `media/` and `conanfile.txt` after an aether bump, why `cortex` is excluded
- [ ] 8.2 Commit everything as one change (submodule bump, submodule removals, build, scripts, media, game ports, docs), leaving out the unrelated `.tiled-project`/`.tiled-session` edits
