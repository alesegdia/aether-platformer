## Purpose

Lets a developer start a new platformer game from a template that already builds and runs on the current Aether, with no manual build registration.

## ADDED Requirements

### Requirement: Template game targets the current engine
The game template used by `tools/create-game.py` SHALL use the same engine entry point, first-screen hand-off, window title and debug camera setup as the ported games.

#### Scenario: Template matches ported games
- **WHEN** the template's application and `main` sources are compared with a ported game's
- **THEN** they use the same entry-point structure and differ only in game name and game-specific content

### Requirement: Generated game builds and runs with no extra steps
A game generated with `python tools/create-game.py tools/gametemplate gamesrc <Name>` SHALL build as a new executable on the next run of the build script, with no edit to any build file. It SHALL start to its gameplay screen once `assets/<name>/boot.lua` exists.

#### Scenario: Create and build a new game
- **WHEN** a developer runs the generator for `Foo` and then runs `./cmake.ps1`
- **THEN** a `foo` executable is built next to the other games

#### Scenario: Generator does not overwrite
- **WHEN** a developer runs the generator for a name whose `gamesrc/<name>/` folder already exists
- **THEN** the generator reports that the folder exists and changes nothing
