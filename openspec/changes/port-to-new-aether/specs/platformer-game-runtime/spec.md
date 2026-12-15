## Purpose

Defines how a platformer game built on the current Aether starts and runs: window, first screen, debug tools, and the engine assets it loads. These behaviors must work the same way in every game in the repo.

## ADDED Requirements

### Requirement: Games start through the engine's application entry point
Every game SHALL start through Aether's standard application entry point. Each game provides its application object, its first screen and its window title to the engine. It does not drive the application loop itself.

#### Scenario: Game launches to its gameplay screen
- **WHEN** a developer runs the `enerjim`, `jojo` or `demux` executable from the repo root
- **THEN** a window opens at the width and height set in that game's `assets/<game>/boot.lua`, and the game's gameplay screen is the first active screen

#### Scenario: Window title identifies the game
- **WHEN** any game window opens
- **THEN** its title bar shows that game's name

### Requirement: Game configuration is read from Lua before the window opens
Each game SHALL read its window size and gameplay tuning (movement, jump, gravity, starting map) from `assets/<game>/boot.lua` before it creates the window, as it did before the port.

#### Scenario: Changing window size
- **WHEN** a developer changes `windowWidth` / `windowHeight` in `assets/enerjim/boot.lua` and relaunches `enerjim`
- **THEN** the window opens at the new size with no rebuild

### Requirement: Escape quits the game
Pressing Escape during gameplay SHALL close the game.

#### Scenario: Quit with Escape
- **WHEN** the player presses Escape on the gameplay screen
- **THEN** the application exits cleanly

### Requirement: Debug free-fly camera is available
Every game SHALL make the engine's debug free-fly camera available, and the N1 key on the gameplay screen SHALL toggle it on and off, as before the port.

#### Scenario: Toggle debug camera
- **WHEN** the player presses N1 on the gameplay screen
- **THEN** the debug free-fly camera turns on, and pressing N1 again returns to the game camera

### Requirement: Engine media assets match the engine version
The `media/` folder SHALL contain the shaders, fonts and other engine assets that the embedded Aether revision expects. That includes every shader the engine loads by fixed path.

#### Scenario: Tilemap and sprites render
- **WHEN** `enerjim` loads its starting map
- **THEN** the tilemap and the player sprite render, and no shader compile, link or missing-asset error is logged

#### Scenario: Engine-loaded shader present
- **WHEN** the engine looks for `media/default_discard.shader` at startup
- **THEN** the file exists and loads

### Requirement: Gameplay behavior preserved
The port SHALL NOT change gameplay. Player movement, jumping, gravity, tilemap collision, camera scrolling and the ImGui debug panels SHALL behave as they did on the previous engine revision.

#### Scenario: Player movement on starting map
- **WHEN** the player walks and jumps in `enerjim`'s starting map
- **THEN** the player collides with solid and one-way tiles, lands on platforms and is followed by the camera as before the port

#### Scenario: ImGui debug panels
- **WHEN** a game runs with ImGui enabled
- **THEN** the SECS system list and the tilemap collision debug panel are shown
