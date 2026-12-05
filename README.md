# MayDay-404 - Real-Time Console ATC Simulator

CL2001 Data Structures - Semester Project, BCS-3F, Fall 2026

MayDay-404 is a menu driven console game in C++. You play the Chief Routing Officer (CRO) of
BlackBox airline and have to keep BitLand's airspace safe for 30 ticks (1 tick = 30 seconds).
Flights burn fuel, emergencies escalate, hijackers and cyber groups attack, flights go missing and
NullAir sends military jets. Every part of the game runs on data structures we wrote ourselves
(no STL containers or algorithms).

## Team 7

| Name | Roll Number | Modules |
|---|---|---|
| Muhammad Inshal Mudassar | 25F-0774 | 1 (Registry + Hash Table), 2 (Queue + Heap), 3 (Command History + Undo), 4 (BST), 5 (AVL), 11 (File Persistence / Leaderboard) |
| Muhammad Ahmad | 25F-0503 | 6 (Airspace Graph), 7 (BFS/DFS Radar Sweep), 8 (Dijkstra Route Finder), 9 (Prim's MST), 10 (Game Engine + UI) |

## Build and Run

### Visual Studio (recommended)
1. Open `MayDay-404.sln` in Visual Studio 2022.
2. Select `Debug | x64` and press `Ctrl + F5`.
3. The .txt files are inside the `MayDay-404` project folder, which is the default working
   directory when you run from Visual Studio, so the game finds them.

If you use an older Visual Studio, right click the project > Retarget Projects.

### macOS with VS Code
1. Install the compiler once: open Terminal and run `xcode-select --install`.
2. Open the whole project folder in VS Code (File > Open Folder).
3. Press `Cmd + Shift + P`, type `Tasks: Run Task`, pick **Run MayDay-404**.
   It builds with clang++ and starts the game in the VS Code terminal.
4. To debug with breakpoints, install the **CodeLLDB** extension and press `F5`.

Or from Terminal:
```
cd MayDay-404
clang++ -std=c++14 -o MayDay404 *.cpp
./MayDay404
```

### g++ (any OS)
```
cd MayDay-404
g++ -std=c++14 -o MayDay404 *.cpp
./MayDay404
```
Run it from inside the `MayDay-404` folder so the .txt files are found.

## Files

| File | Module | What it does |
|---|---|---|
| `Flight.h/.cpp` | 1 | Flight and Crew records, priority names |
| `Registration.h/.cpp` | 1 | Singly linked flight list, crew list, hash table (size 101, linear probing, tombstones) |
| `EmergencyLanding.h/.cpp` | 2 | Circular array queue for normal arrivals, array min-heap for emergencies |
| `CommandHistory.h/.cpp` | 3 | Doubly linked command log, linked stack of snapshots for undo |
| `BSTflight.h/.cpp` | 4 | Flight manifest BST by callsign |
| `AVLflight.h/.cpp` | 5 | Self balancing AVL index with the four rotations |
| `SpaceGraph.h/.cpp` | 6 | Airspace graph, adjacency list + adjacency matrix (2D dynamic array) |
| `RadarSweep.h/.cpp` | 7 | BFS (own queue) and DFS (own stack), missing flight search |
| `RouteFinder.h/.cpp` | 8 | Dijkstra with own min-heap and parent tracing |
| `RadarMST.h/.cpp` | 9 | Prim's with our own array based min-heap of corridors |
| `GameEngine.h/.cpp`, `GameActions.cpp` | 10 | Game loop, simulation, events, all 24 menu options |
| `LeaderBoard.h/.cpp`, `GameData.h/.cpp` | 11 | Loading all .txt files, rules, saving and ranking results |
| `Utils.h/.cpp` | - | Small string helpers and box printing (shared) |
| `main.cpp` | - | Starts the game |

### Text files used
`flights.txt`, `crew.txt`, `airspace.txt`, `scenario.txt`, `rules.txt`, `about.txt`, `gamemenu.txt`,
`mainmenu.txt`, `leaderboard.txt` (same formats as the samples), plus:
- `threats.txt` - Table 5 threat actors (name, motive, window)
- `missing.txt` - Table 6 missing flights (sector, tick window, credibility needed)
- `callsigns.txt` - 15 callsigns in alphabetical order for the BST vs AVL height demo (option 22)

## How to play (short)
- Each turn = 1 tick. You get 2 actions per turn, then the tick advances by itself.
- Options 13, 14, 15, 16, 22 and 23 are free. Option 24 leaves the game and counts as LOSE.
- Flights that are not cleared fly to the sector next to their runway and wait there (holding).
  Clear them with option 07 so they land.
- Sectors can be typed in short: `Syntax`, `Alpha Tree`, `Air`. Runways can be typed as `12`, `09`, `Runway 17`.
- Emergency runways are 12 and 09. Landing an emergency on 04 or 17 costs 10 credibility.

## Changes from the manual (with reasons)
- **Weights are in ticks, not seconds.** The sample `airspace.txt` uses `WeightTicks`, so we kept it.
  The route output also prints the time in seconds (ticks x 30).
- **Extra lines in `rules.txt`:** `Max Credibility`, `Actions Per Turn`, `Medical Casualty Penalty` and
  `Emergency Runways`. The manual says a medical failure loses credibility but gives no number, so we
  put 20 in the file. All of them have defaults if the file is missing.
- **`threats.txt` and `missing.txt`:** Tables 5 and 6 are data, so we kept them in files instead of
  hard coding them. If the files are missing the game uses the table values.
- **Standby pilots in `crew.txt`:** new flights that spawn during the game get a random pilot whose
  callsign is `STANDBY`.
- **Cyber escalation timeline:** the manual gives two slightly different timings. We used the threat
  actor's window from Table 5: at the window one corridor goes down (-15), one tick later the
  Control Tower is degraded (routing costs 2 actions, -5 extra on penalties), and one more tick
  after that it is a cyber breach (lose).
- **Normal flights:** a normal flight not cleared within 8 ticks (Table 7) declares low fuel.
- **Fuel emergency:** fuel is cut to the 5 tick window, but never below what the flight needs to
  reach the closest runway, so the emergency can always be saved.
- **Missing flight found in the Restricted Zone** (MH370) comes back as a hijack that must be
  intercepted, this is our version of the "hijack-style alarm".
- **Leaderboard columns:** War failure and Restricted Zone breach are counted in the `Breach` column.

## Known limitations
- The game screen is plain text, there is no colour or real-time clock, the tick only moves when
  the turn ends.
- The airspace size is limited by `MAX_ROUTE` (64 vertices on one route) and the hash table size (101 flights).
- The `about.txt` file is not edited from inside the game, it is updated by hand.
- Undo works on the last command only through the stack, and a command cannot be undone after its
  flight has landed or crashed.
- The leaderboard is read fully into memory to sort it, so a very large file would be slow.
