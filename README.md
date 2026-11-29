# The Last Train
### Programming Fundamentals – CS-1002
A console-based building exploration and rescue simulation developed as part of the Programming Fundamentals course (AI & DS).

## Project Overview
The Last Train is a C++ game in which the player explores a five-floor building, collects items, solves puzzles, and completes a series of objectives to reach the final train boarding platform.
The game involves resource management, room navigation, inventory handling, and interaction with different objects and characters throughout the building.

## Project Structure
The project is organised into the following directories:
- **include/** – Header files containing function declarations, constants, and game configurations.
- **src/core/** – C++ source files implementing the game's functionality.
- **data/** – Building map and initial game configuration files.
- **out/** – Generated save-state and game-summary files.
- **docs/** – Project diagrams and supporting documentation.

## Architecture
The project follows a procedural programming approach, in accordance with the course requirements.
- No structures or object-oriented programming.
- Primitive data types (`int`, `char`, and `bool`) are used to represent game information.
- Multidimensional and parallel arrays are used to manage rooms, connections, entities, and inventory.
- The implementation is divided into separate modules to keep the code organised and manageable.

## Building the Project
A C++17-compatible compiler (such as g++) is required.
Open a terminal in the project's root directory and execute:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

## Running the Game
After successful compilation, run the executable.
**Windows (PowerShell):**
```powershell
.\last_train.exe
```

**Linux:**
```bash
./last_train
```

Follow the instructions displayed in the terminal to select a starting room and begin the simulation. The available commands and their descriptions are displayed during gameplay.

## Output Files
The game generates its output files inside the `out/` directory:

| File | Description |
|---|---|
| `savegame.txt` | Contains the saved game state. |
| `game_summary.txt` | Contains the final score, remaining resources, and mission objectives. |

The `out/` directory must exist before running the game. The corresponding files are created automatically and overwritten when the save and summary functions execute.

## Verifying the Output
To verify the generated files:
1. Compile and run the game from the project root directory.
2. Select a starting floor and room.
3. Play through the simulation until it reaches an ending condition.
4. Open `out/savegame.txt` and check the recorded game state.
5. Open `out/game_summary.txt` and review the final score, remaining energy, remaining time, and objective statuses.

Running the same sequence of actions from the same initial conditions should produce consistent game results.
A completed sample run is also included in the `out/` directory.