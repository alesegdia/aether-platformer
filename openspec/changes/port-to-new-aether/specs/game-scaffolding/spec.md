## Purpose

Lets a developer start a new platformer game from a template that already builds and runs on the current Aether, with no manual build registration and no hand-made asset files.

## ADDED Requirements

### Requirement: Template game targets the current engine
The game template used by `tools/create-game.py` SHALL use the same engine entry point, first-screen hand-off, window title and debug camera setup as the ported games.

#### Scenario: Template matches ported games
- **WHEN** the template's application and `main` sources are compared with a ported game's
- **THEN** they use the same entry-point structure and differ only in game name and game-specific content

### Requirement: Generated game builds and runs with no extra steps
`python tools/create-game.py <Name>` SHALL create the game's code in `gamesrc/<name>/` (lowercased) and its boot configuration in `assets/<Name>/boot.lua`. The game SHALL build as a new executable on the next run of the build script, with no edit to any build file, and SHALL start to its gameplay screen with no other manual step. The command SHALL behave the same from any working directory.

#### Scenario: Create, build and run a new game
- **WHEN** a developer runs `python tools/create-game.py Foo` and then `./cmake.ps1`
- **THEN** a `foo` executable is built next to the other games, and it opens a window sized by the generated `assets/Foo/boot.lua`

#### Scenario: Run from another directory
- **WHEN** a developer runs the generator from a directory other than the repo root
- **THEN** the game is still created under the repo's `gamesrc/` and `assets/`

#### Scenario: Existing assets are kept
- **WHEN** `assets/<Name>/` already exists and `gamesrc/<name>/` does not
- **THEN** the generator creates the code, leaves the existing assets untouched, and says so

### Requirement: Generator rejects unusable names
The generator SHALL reject a game name that cannot work as a C++ namespace and class-name prefix, or whose lowercased form clashes with an existing build target, an engine or library namespace, or a reserved Windows device name. It SHALL explain why and create nothing.

#### Scenario: Name that is not an identifier
- **WHEN** a developer runs the generator with `my-game`, `2dgame` or `My Game`
- **THEN** it reports that the name must be letters, digits and underscores starting with a letter, and exits with an error

#### Scenario: Name that clashes
- **WHEN** a developer runs the generator with `class`, `Aether`, `secs` or `con`
- **THEN** it reports which keyword, namespace, build target or device name the name clashes with, and exits with an error

### Requirement: Generator never leaves a partial game
The generator SHALL write nothing to the repo unless the whole game was generated. On any failure, or when `gamesrc/<name>/` already exists, it SHALL print the reason to standard error, exit with a non-zero status and leave the repo unchanged.

#### Scenario: Generator does not overwrite
- **WHEN** a developer runs the generator for a name whose `gamesrc/<name>/` folder already exists
- **THEN** the generator reports that the folder exists, exits with a non-zero status and changes nothing

#### Scenario: Missing template
- **WHEN** the code or assets template folder does not exist
- **THEN** the generator reports the missing folder, exits with a non-zero status and creates nothing

#### Scenario: Template files are copied faithfully
- **WHEN** a game is generated
- **THEN** each text file equals its template byte for byte except for the substituted name, keeping its line endings, and non-text files are copied unchanged
