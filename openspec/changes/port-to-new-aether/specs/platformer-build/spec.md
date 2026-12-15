## Purpose

Defines how a developer configures and builds every platformer game in this repo against the embedded Aether engine, with one command and the same toolchain Lichwarrior uses.

## ADDED Requirements

### Requirement: One-command build per configuration
The repo SHALL provide `cmake.ps1` (PowerShell) and `cmake.sh` (Bash) at its root. Each takes an optional configuration argument (`Debug`, `Release` or `RelWithDebInfo`, any casing, default `Debug`), installs the Conan dependencies for all three configurations, configures CMake into `build/`, and builds the chosen configuration. The script SHALL print the chosen configuration before it builds.

#### Scenario: Default build
- **WHEN** a developer runs `./cmake.ps1` with no argument from the repo root
- **THEN** the script prints `Debug` as the build configuration and builds every enabled game in that configuration

#### Scenario: Explicit configuration with any casing
- **WHEN** a developer runs `./cmake.sh release`
- **THEN** the script builds the `Release` configuration, and the output folder name and the configuration it reports are spelled `Release`

#### Scenario: Unknown configuration
- **WHEN** a developer passes a configuration name that is not one of the three
- **THEN** the script stops before running Conan or CMake and shows the valid choices

### Requirement: Dependencies are provisioned by Conan with a static runtime
The build SHALL get every third-party dependency the engine needs from a `conanfile.txt` at the repo root. On Windows/MSVC it SHALL link the MSVC runtime statically, so game executables do not depend on the Visual C++ redistributable DLLs.

#### Scenario: Fresh machine
- **WHEN** a developer with CMake, Conan, Visual Studio 2022 and Qt installed runs the build script for the first time
- **THEN** Conan installs or builds every missing dependency and the configure step finds all of them without manual path setup

#### Scenario: No runtime DLL dependency
- **WHEN** a built game executable is inspected for imported DLLs
- **THEN** it does not import `msvcp140.dll` or `vcruntime140*.dll`

### Requirement: Qt location is configured per developer
The build SHALL read the local Qt version from a `qt-version.conf` file at the repo root and use it to locate Qt. Git SHALL ignore that file. If the file is missing, empty, or names a Qt install that does not exist, the script SHALL stop before configuring and explain how to create or fix the file.

#### Scenario: Missing Qt configuration
- **WHEN** `qt-version.conf` does not exist and a developer runs the build script
- **THEN** the script exits with an error naming the expected file and an example of its content, and does not run CMake

### Requirement: Engine is embedded from the submodule, with platformer plugins selected
The build SHALL build Aether from `module/aether` as part of this project. A root-level `aetherdeps.cmake` SHALL select the `platformer` and `fpscam` engine plugins, and every game executable SHALL link them. The repo SHALL NOT carry its own copies of libraries that the engine's platformer plugin already supplies (secs, hadron, rztl).

#### Scenario: Plugin selection reported at configure time
- **WHEN** CMake configures the project
- **THEN** the configure log reports that it read the plugin selection from the repo's `aetherdeps.cmake` and lists `platformer` and `fpscam` as direct selections

#### Scenario: No duplicate engine libraries
- **WHEN** CMake configures the project
- **THEN** configuration succeeds with exactly one `secs` and one `hadron` target, both supplied by the engine

### Requirement: Every game folder becomes a build target
Each subfolder of `gamesrc/` that contains source files SHALL produce a game executable named after the folder, unless the folder is on an explicit exclusion list in the build definition. `cortex` SHALL be on that list.

#### Scenario: Active games are built
- **WHEN** the project is built
- **THEN** executables for `enerjim`, `jojo` and `demux` are produced

#### Scenario: Excluded legacy game
- **WHEN** the project is configured
- **THEN** no target is created for `cortex`, and the configure log says it was skipped

#### Scenario: New game folder picked up
- **WHEN** a developer adds `gamesrc/<name>/` with sources and re-runs the build script
- **THEN** a `<name>` executable is built without any edit to the build definition

### Requirement: Games run from the repo root when debugged
In the Visual Studio solution, every game target SHALL use the repo root as its debugger working directory, so the relative `assets/` and `media/` paths resolve. `enerjim` SHALL be the solution's startup project.

#### Scenario: Debugging from Visual Studio
- **WHEN** a developer opens `build/aether-platformer.sln` and starts debugging with no extra setup
- **THEN** `enerjim` launches with the repo root as its working directory and loads `assets/enerjim/boot.lua`

### Requirement: Old build systems removed
The repo SHALL NOT contain the genie project generation (`gen.bat`, `gen.sh`, `scripts/genie.lua`, `aether-config.lua`) or the old shell-based game generator (`script/`). The CMake + Conan build SHALL be the only supported way to build.

#### Scenario: No genie entry points
- **WHEN** a developer lists the repo root and `scripts/`
- **THEN** no genie script or genie configuration file is present
