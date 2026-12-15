# aether-platformer

Platformer games built on the [Aether](https://github.com/alesegdia/aether) engine and its `platformer` plugin (ECS components/systems, entity factory, room/world helpers under `module/aether/src/aether/plugin/platformer`).

Each folder under `gamesrc/` is one game. The active ones are `enerjim`, `jojo` and `demux`.

## Prerequisites

- CMake 3.28+
- [Conan](https://conan.io/) 2
- Visual Studio 2022 (MSVC, 64-bit)
- Qt 6, MSVC 2022 64-bit build, installed at `C:/Qt/<version>/msvc2022_64`

No game uses Qt. It is still required because the engine always builds its `aether-qt` library, which links Qt.

After cloning, initialise the engine submodule:

```sh
git submodule update --init --recursive
```

Create `qt-version.conf` at the repo root with only your Qt version in it. Git ignores this file.

```powershell
Set-Content qt-version.conf '6.9.3'
```

## Build

From the repo root:

```powershell
./cmake.ps1                  # Debug (default)
./cmake.ps1 Release          # or RelWithDebInfo
```

```sh
./cmake.sh                   # Git Bash; same arguments, any casing
```

The scripts do the following:
1. Install the Conan dependencies for all three configurations, with the static MSVC runtime.
2. Configure CMake into `build/`.
3. Build the chosen configuration.

Executables end up in `build/<Configuration>/`. The Visual Studio solution is `build/aether-platformer.sln`, with `enerjim` as the startup project.

Games load `assets/` and `media/` relative to the working directory, so run them from the repo root. Visual Studio's debugger already uses the repo root as the working directory.

## How the build is put together

- `CMakeLists.txt` adds the engine with `add_subdirectory(module/aether)` and turns every `gamesrc/<name>/` folder into a `<name>` executable through the engine's `add_aether_executable`.
- `aetherdeps.cmake` chooses the engine plugins every game links: `platformer` and `fpscam`, the debug free-fly camera toggled with N1. The `platformer` plugin brings `secs` and `hadron` with it.
- `conanfile.txt` mirrors `module/aether/conanfile.txt`.
- `PLATFORMER_EXCLUDED_GAMES` in `CMakeLists.txt` lists the game folders that are not built. `cortex` is on it: it depends on platformer APIs the engine has since removed.

## How a game starts

`main()` calls `aether_run_app()`. Each game's `*App.cpp` provides the engine's entry-point hooks:

- `aether_create_app()`: the application, with its window size read from `assets/<game>/boot.lua`
- `aether_boot_screen()`: the first screen (the game's `GameplayScreen`)
- `get_window_name()`: the window title

The app's `Ready()` installs the debug camera with `aether::fpscamera::InstallDebugFPSCamera()`.

## Adding a game

```sh
python tools/create-game.py MyGame
```

This works from any directory. It creates:
- `gamesrc/mygame/`: the code, from `tools/gametemplate/`
- `assets/MyGame/boot.lua`: window size and camera scale, from `tools/assetstemplate/`. If `assets/MyGame/` already exists, it is left untouched.

Then run the build script again. The new `mygame` executable is picked up automatically, with no build files to edit.

Rules for the name:
- It must be a C++ identifier starting with a letter, because it becomes the game's namespace and class prefix.
- It must not clash with a C++ keyword, an engine or library namespace (`aether`, `secs`, ...), an existing build target or a Windows device name.

If the name is rejected or anything else fails, the script exits with an error and writes nothing. Run `python tools/create-game.py --help` to override the template or destination folders.

## After bumping `module/aether`

- Copy `module/aether/media/` over `media/`. The engine loads some shaders by fixed path, and they must match its vertex layout.
- Diff `module/aether/conanfile.txt` against `conanfile.txt` and copy over any new or changed packages.
- Delete `build/` if the configure step complains about stale targets.
