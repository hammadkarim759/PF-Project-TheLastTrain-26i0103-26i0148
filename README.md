# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`), configuration (`initial-state.txt`) and input test file (`test_input.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Blueprint diagrams (`Project_Diagram.jpg`) and documentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train
```

## Run Instructions
Run the game from the main project folder (the one that has `data` and `out` inside it), otherwise the game cannot find its files.

When it starts it asks if you want to continue your saved game. Type 0 for a new game or 1 to load `out/savegame.txt`. After that, type the floor and room you want to start in. Then you get a menu from 1 to 9 (move, inspect, collect, use, unlock cabinet, save, load, objectives, quit). For collect and use you have to type the symbol of the item, like `%` for the Medical Kit. When the game is over, the report is written in `out/game_summary.txt`.

## Verifying Deterministic Output
There is nothing random in the game, so the same inputs always give the same output. `data/test_input.txt` has all the inputs of one full winning run, so we use it to check this.

First build the game, then run it with the test file:
```bash
./last_train < data/test_input.txt
```
Save a copy of the summary it made:
```bash
cp out/game_summary.txt out/summary_run1.txt
```
Now run the same command again and compare the two summaries:
```bash
./last_train < data/test_input.txt
diff out/game_summary.txt out/summary_run1.txt
```
If `diff` prints nothing, both files are the same, which means the score, energy, time and audit log are all identical. After checking, delete `out/summary_run1.txt`.

On Windows PowerShell the run command is `Get-Content data/test_input.txt | .\last_train.exe`
