# D3 - Final Submission
CS 3307, Fall 2026 Project Deliverable 3

Group 75:
- Seongmin Park (spark776@uwo.ca)

## Acknowledgement

Special thanks to:
 - [Reku Mochizuki](https://https://rekumczk.com/), and
 - [Lime](https://kanki2.net/)

for the amazing music!

## Video Walkthrough
[Watch on YouTube](https://youtu.be/EJmfHp-__r4)

### Gameplay Demos
- [Chronomia (Hard) by Lime](https://youtu.be/DNCV1hb58kU)

- [VEZZELiX (Hard) by Reku Mochizuki](https://youtu.be/4LDN9yi-Oh4)

## Description

This repository contains a desktop rhythm game developed in C++17 using Qt 6.

Players can select songs and difficulties, play charts containing tap and hold notes, receive timing-based judgements,
and track their scores and personal bests.

The project emphasizes object-oriented design, separation of concerns, design patterns, and automated testing.

## System Description

The application is organized into the following main modules:

| Directory | Responsibility |
|---|---|
| `core/song/` | Song data, chart representation, note types, chart parsing, and song loading |
| `core/gameplay/` | Game sessions, lifecycle states, player input, note judgement, scoring, and combos |
| `core/progression/` | Player profiles, song results, and progression information |
| `core/infrastructure/` | Interfaces for external dependencies, including clocks and save storage |
| `infrastructure/` | Concrete infrastructure implementations, including JSON persistence and system time |
| `ui/` | Qt-based desktop interface, gameplay presentation, and user interaction |
| `tests/` | GoogleTest and GoogleMock automated tests |

### Gameplay Features

The game currently supports:

- Browsing available songs and selecting a difficulty.
- Loading song charts from text-based chart files.
- 4 lane rhythm gameplay, including tap and hold notes.
- Timing-based judgements.
- Keyboard input with configurable lane bindings.
- Adjustable note scroll speed.
- Score, combo, and accuracy tracking.
- Visual presentation of notes and gameplay feedback.
- Pause, resume, and finish functionality.
- Results display after completing a song.
- Player profiles and personal-best scores for each song and difficulty.
- JSON-based persistence of player data.

### Chart File Format

The game uses a custom plain-text `.chart` format to represent note sequences.

Each chart file contains a header, chart metadata, and a list of notes.

#### Example
```text
RHYTHM_CHART 1
difficulty = Easy
lanes = 4
offset_ms = 0

# type, lane, time_ms, duration_ms
tap,0,1000,0
tap,1,1500,0
hold,2,2000,800
hold,3,3000,1000
```

#### Format Specification

| Field | Description |
|---|---|
| `RHYTHM_CHART 1` | Identifies the chart format and its version |
| `difficulty` | Difficulty level of the chart |
| `lanes` | Number of lanes; Currently fixed at 4 |
| `offset_ms` | Timing offset applied to chart |
| `type` | Note type: `tap` or `hold` |
| `lane` | Lane containing the note, numbered `0` to `3` |
| `time_ms` | Note start time in milliseconds |
| `duration_ms` | Hold duration in milliseconds; must be `0` for tap notes |

#### Note Types

- **Tap:** A single key press at the specified timestamp.
- **Hold:** A key must be held from the start timestamp until the end of its duration.

For example, `hold,2,2000,800` represents a hold note in 3rd lane that starts at 2000ms and ends at 2800ms.

#### Validation

Chart files are validated when loaded.
Invalid data, such as unsupported note types, and invalid lane numbers, are rejected by the chart parser.

Blank lines and comments beginning with `#` are ignored.

### Design Patterns

The following design patterns are implemented in the system:

- **State pattern:** Represents the lifecycle of a game session using `PreparingState`, `PlayingState`, `PausedState`, and `FinishedState`. Invalid transitions are rejected.
- **Strategy pattern:** Separates note judgement rules from scoring rules through the `NoteJudgement` and `ScoringPolicy` interfaces. Different implementations can be injected into `NoteJudge`.
- **Factory pattern:** The `NoteFactory` interface and `StandardNoteFactory` implementation encapsulate the creation of `TapNote` and `HoldNote` objects. `ChartParser` receives the factory through dependency injection, separating chart parsing from concrete note construction.

## Project Structure

```text
./
├── core/
│   ├── song/
│   ├── gameplay/
│   ├── progression/
│   └── infrastructure/
├── infrastructure/
├── ui/
├── tests/
│   └── mocks/
├── songs/
├── saves/
├── CMakeLists.txt
├── main.cpp
└── README.md
```

## Build Guide

> [!NOTE]
> Since I use CachyOS, an Arch-based Linux distro, most of the description assumes you are using UNIX system.
>
> Hence, some stuff might not work as described.

### Prerequisites

Install the following tools:

- A compiler that is compatible with C++ 17 (GCC, Clang, or MSVC)
- CMake 3.16 or newer
- Qt 6 with the following modules:
    - Qt Core
    - Qt Widgets
    - Qt Multimedia
- GoogleTest and GoolgeMock for building and running the automated tests.
- A build tool supported by CMake, such as Ninja or Make (I will be using Ninja)

Ensure that your C++ compiler, CMake, build tool, and Qt 6 development libraries are installed and available.

### Cloning the Repository

Since this repository is private, you might need to setup GitHub CLI first. 

Install GitHub CLI, and run:
```bash
gh auth login
```
and you will be prompted to authenticate with GitHub. Make sure to use HTTPS to authenticate.

And clone the repository by:
```bash
git clone https://github.com/jspace418/A3-SeongminPark-Group75.git
cd A3-SeongminPark-Group75
```

### Configure and Build

Run the following commands from the project root directory, where `CMakeLists.txt` is located.

#### Build
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
```

#### Running Game
##### UNIX
```bash
./build/RhythmGame
```

##### Windows
```powershell
.\build\RhythmGame.exe
```

## Testing

Automated tests cover the core domain and infrastructure components.

The test suite includes:

- **Chart parsing:** Valid chart loading, malformed input, and parsing errors.
- **JSON persistence:** Saving and loading player data, including validation of invalid save data.
- **Gameplay rules:** Judgement thresholds, scoring policies, score updates, and combo handling.
- **Game sessions:** Note input, timing, hold-note behavior, and session lifecycle transitions.
- **Player profiles:** Personal-best result tracking, song unlocking, and validation of player results.
- **Mock-based tests:** GoogleMock implementations of `NoteJudgement` and `ScoringPolicy` to test dependency injection and policy delegation.

The session tests also exercise illegal lifecycle transitions and failure scenarios, including invalid timestamps, invalid session states, and missing dependencies.

### Running Tests

The project uses GoogleTests and GoogleMock for automated testing.

You can run all registered tests using CTest:
```bash
ctest --test-dir build --output-on-failure
```

## Requirements Status

The following table summarizes the current implementation status.

| ID | Requirement | Status | Notes |
|---|---|---|---|
| DP1 | Domain model with at least six classes across three modules | Implemented | Song, Chart, Note types, gameplay classes, and progression classes |
| DP2 | Support variation points in gameplay rules | Implemented | Judgement and scoring strategies are independently configurable |
| DP3 | Game session lifecycle | Implemented | Preparing, Playing, Paused, and Finished states; illegal transitions are rejected and tested |
| DP4 | Enforce gameplay business rules | Implemented | Lane-aware input, tap and hold handling, timing windows, scoring, combos, and missed-note handling |
| DP5 | Support core game use cases | Implemented | Song selection, difficulty selection, gameplay, results, and personal-best tracking |
| DP6 | Keep UI responsive to game state | Implemented | Qt interface updates gameplay presentation and responds to session state |
| DP7 | Abstract external dependencies behind interfaces | Implemented | Clock and SaveStore abstractions separate domain logic from infrastructure |
| DP8 | Persist player data using JSON | Implemented | Player profile and personal-best results are saved and loaded using JSON |
| DP9 | Handle invalid input and infrastructure failures | Implemented | Validation and error handling cover invalid data, state transitions, and persistence scenarios |
| DP10 | Provide a Qt desktop interface | Implemented | Complete desktop interface with song selection, gameplay, and results |
| R1 | Apply suitable design patterns | Implemented | State and Strategy patterns, and Factory pattern are implemented |
| R2 | Apply object-oriented design and SOLID principles | Implemented | Domain responsibilities are separated and dependencies are injected through interfaces |
| R3 | Separate domain logic from UI | Implemented | Core domain code is independent of Qt UI components |
| R4 | Include automated tests | Implemented | GoogleTest and GoogleMock tests cover domain behavior and mocked dependencies |
| R5 | Build and run from a clean repository clone | Implemented | Build instructions are provided; perform a clean-clone verification |
| R6 | Document the architecture and implementation | Implemented | README and project design documentation describe the system |


## Persistence

Player data is stored in JSON format.

The profile tracks personal-best results for each song and difficulty.
A new result replaces the stored result only when it achieves a higher score.

The persistence implementation is separated behind the `SaveStore` interface, allowing the application to use different save-storage implementations without coupling gameplay logic to JSON.
