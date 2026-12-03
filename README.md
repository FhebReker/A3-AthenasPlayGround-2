# Athena's Playground


BEFORE MOVING ON, MAKE SURE WE READJUST EVERYTHING AS NEEDED!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!



## CS 3307A Assignment 2 (Deliverable 2: Intermediate Design and Partial Implementation), Fall 2026
Group 2: Aaron Mendoza and Fardin Abbassi

**Video walkthrough:** [See here](https://youtu.be/Ajlb0Mx5Vmw)

## System description

Athena's Playground is a single-player, turn-based tactics game on a 10x10 grid. 

The player commands three units (Swordsman, Horse Knight, and Axe Warrior) against an AI-controlled enemy faction. 
Each turn, a unit may move within its movement range (terrain tiles have movement costs) and then attack an enemy in range. 
Combat uses attacker and defender statistics plus the defender's terrain bonus, and surviving defenders counterattack.

The match ends when one faction has no units left. 
Games can be saved to and loaded from a JSON file.

### How to play

| Action | How |
|---|---|
| Select a unit | Click one of your units (coloured blue) |
| Move | Click a highlighted blue tile |
| Attack | After selecting a unit, click a red-highlighted enemy in range |
| End your turn | **End Turn** button (the AI then plays its whole turn) |
| Save / Load | **Save** and **Load** buttons (file: `savegame.json`) |
| New game | **New Game** button, or from the main menu or match-end dialog |

## Architecture

The code follows the module layout from the Deliverable 1 proposal.

| Folder | Contents | Depends on |
|---|---|---|
| `core/` | Game rules: `GameEngine`, `Board`, `Tile`, `Unit` and subclasses, `UnitFactory`, `MoveValidator`, `CombatResolver`, `AIEngine`, `GameSnapshot`, `IGameObserver`, `ISaveRepository` | Standard library only (no Qt reliance) |
| `persistence/` | `JsonFileSaveRepository` (real), `InMemorySaveRepository` (for tests) | `core/` |
| `ui/` | Qt 6 Widgets front end: `MainWindow`, `BoardView`, `QtGameObserver` | `core/` |
| `app/` | `main.cpp`, the composition root that creates the engine, injects the repository and attaches the observer | all of the above |
| `tests/` | GoogleTest unit tests | `core/`, `persistence/` |

### Design patterns in use

| Pattern | Where | Used by |
|---|---|---|
| Factory Method (creational) | `core/UnitFactory` | `GameEngine::startNewGame` and `GameEngine::restoreFromSnapshot` create every unit through it |
| Observer (behavioral) | `core/IGameObserver`, `ui/QtGameObserver` | `GameEngine` notifies the UI of save, load and match end; `MainWindow` reacts through Qt signals |
| Prototype (creational) | `Unit::clone()` and subclasses | Implemented in each `Unit` subtype but not called yet; usage is planned for implementation in D3 |

## Requirements status

| ID | Requirement | Status | Notes |
|---|---|---|---|
| FR1 | Start a new game | Implemented | New Game button and main menu |
| FR2 | Validate movement within range | Implemented | `MoveValidator` (cost-based pathfinding); valid tiles are highlighted |
| FR3 | Attack and calculate battle outcomes | Implemented | `CombatResolver`: attack minus defense, terrain bonus, counterattack |
| FR4 | Track and alternate turns | Implemented | `GameEngine::endTurn` runs the AI turn, then returns control to the player |
| FR5 | Terrain modifiers | Planned for D3 | Movement cost and defense bonus are in the core and used by movement and combat, but the default map is all plains, so it is not visible in play|
| FR6 | Status effects | Planned for D3 | `BOOSTED` and `STUNNED` are read by combat, but nothing applies or clears them during play |
| FR7 | AI-controlled enemy faction | Implemented | `AIEngine` attacks if possible, otherwise moves toward the nearest player unit |
| FR8 | Save game state | Implemented | `JsonFileSaveRepository`; Save button. Unit status effects are not yet saved |
| FR9 | Load saved games | Implemented | Load button; a missing file shows a message; Corrupt file-handling and validation of save data before it replaces the current game is planned for D3 |
| FR10 | Automatic win-condition check | Implemented | `GameEngine::checkMatchOutcome`; result dialog, controls disabled after the match ends |
| FR11 | Select AI difficulty | Planned for D3 | `AIEngine` accepts a difficulty value, but all levels currently behave the same and there is no selector in the UI |
| FR12 | Special abilities | Planned for D3 | `executeSpecialAbility()` exists on each unit but is currently empty |

## Dependencies

- C++17 compiler (MinGW 64-bit with Qt on Windows; GCC or Clang on Linux and macOS)
- CMake 3.16 or newer
- Qt 6 (Widgets module); tested with Qt 6.12.0
- GoogleTest, downloaded automatically by CMake the first time you configure (internet connection required)

## Build and run (Qt Creator)

1. Install Qt 6 with the **Qt Creator** and **CMake** components and a desktop kit (for example *MinGW 64-bit* on Windows).
2. Clone the repository.
3. In Qt Creator choose **File > Open File** or **File > Open Project** and select `CMakeLists.txt` in the repository root.
4. Select a **Qt 6** desktop kit and click **Configure Project** (the first configure downloads GoogleTest).
5. In the run-target selector (bottom left), choose **Assignment2MidFidelity**.
6. Click **Run** (Ctrl+R). The main menu opens; click **New Game**.

`savegame.json` is written to the program's working directory: 
the build folder when run from Qt Creator, or the folder you launch the executable from when run in a terminal.

### Command line

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<path to your Qt 6 install>
cmake --build build
```

Then run the game and the tests from the repository root:
 
```
build/Assignment2MidFidelity      (build\Assignment2MidFidelity.exe on Windows)
build/GameTests                   (build\GameTests.exe on Windows)
```

If you run the executable outside Qt Creator on Windows, the Qt and compiler `bin` folders must be on your `PATH`,
or you can run `windeployqt` on the executable.

On Windows, the build copies the Qt runtime DLLs next to the executable automatically (a `windeployqt` post-build step), so no `PATH` setup is needed. 
If the program exits immediately with no window, run `windeployqt` on the executable
manually, or launch it from Qt Creator.

### Running the tests

Build and run the `GameTests` target (in Qt Creator, select `GameTests` in the run-target selector, or run `ctest` from the build folder).
The GoogleTest suites cover the board, movement, combat, AI planning, legality and
performance, turn flow, match outcomes, observers and persistence.

## Known limitations

- AI difficulty levels are not implemented yet (FR11); the AI always uses its basic behaviour.
- Terrain variety, status effects and special abilities are not yet part of the playable game (FR5, FR6, FR12).
- A match ends only when one faction is eliminated; objective-based wins are not implemented.
- Save files do not include unit status effects, and corrupt or incompatible save files are not yet handled gracefully (planned for D3).
- The AI turn is applied all at once, so there is no move animation.




# Assignment-3-High-Fidelity
Starter repository for CS 3307 Assignment 3 - High Fidelity, Fall 2026