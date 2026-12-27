# D2 - Intermediate Design and Partial Implementation
CS 3307, Fall 2026 Project Deliverable 2

Group 75:
- Seongmin Park (spark776@uwo.ca)

## Video Walkthrough
[Watch on YouTube](https://youtu.be/636BS7BMgTM)

## Description

This repository contains a desktop rhythm game developed in C++17 using Qt 6.
The project focuses on rhythm-based gameplay, note judgement, scoring,
and player progression, with a modular and testable software design.

## System Description

The project is organized into the following main areas:

| Directory | Responsibility |
|---|---|
| `core/song/` | Song data, charts, and note types |
| `core/gameplay/` | Game sessions, states, note judgement, scoring, and combos |
| `core/progression/` | Player profiles, song results, and unlock information |
| `core/infrastructure/` | Interfaces for external services such as clocks and save storage |
| `infrastructure/` | Concrete infrastructure implementations, such as JSON persistence and system time |
| `ui/` | Qt-based desktop interface |
| `tests/` | Test files |

### Design Patterns

The current implementation uses:

- **State pattern:** Represents the lifecycle of a game session through Preparing, Playing, Paused, and Finished states.
- **Strategy pattern:** Separates note judgement rules and scoring rules so they can be changed independently.

Additional creational patterns, including Factory Method and Abstract Factory, are planned for the final development stage.

## Project Structure

```text
./
├── core/
│   ├── song/
│   ├── gameplay/
│   ├── progression/
│   └── infrastructure/
├── ui/
├── tests/
├── CMakeLists.txt
└── README.md
```

## Build Guide

> [!NOTE]
> Since I use CachyOS, an Arch-based Linux distro, most of the description assumes you are using UNIX system.
>
> Hence, some stuff (such as `.gitignore`) might not work as described.

### Prerequisites

Install the following tools:

- A compiler that is compatible with C++ 17 (GCC, Clang, or MSVC)
- CMake 3.16 or newer
- Qt 6 with the Qt Widgets development module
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
git clone https://github.com/jspace418/A2-SeongminPark-Group75.git
cd A2-SeongminPark-Group75
```

### Configure and Build

Run the following commands from the project root directory, where
`CMakeLists.txt` is located.

#### Build
```bash
cmake -S . -B build -G Ninja
cmake --build build
```

#### Run
##### UNIX
```bash
./build/RhythmGame
./build/save_store_test
```

##### Windows
```bash
.\build\RhythmGame.exe
.\build\save_store_test.exe
```

## Requirements Status

The following table tracks the current implementation against the project's functional requirements. Requirements marked Planned are intended for the final development stage (D3).

| ID | Requirement | Status | Notes |
|---|---|---|---|
| DP1 | Domain model with at least six classes across three modules | Implemented | Song, Chart, Note types, gameplay classes, and progression classes |
| DP2 | Support variation points in gameplay rules | Partially implemented | Judgement and scoring strategies are available; further variation can be added |
| DP3 | Game session lifecycle | Implemented | Preparing, Playing, Paused, and Finished states |
| DP4 | Enforce gameplay business rules | Partially implemented | Timing judgement, scoring, combo handling, and missed-note handling are implemented; lane and hold-note rules remain |
| DP5 | Support core game use cases | Partially implemented | Session lifecycle and basic note input are supported; complete song selection and results flow remain |
| DP6 | Keep UI responsive to game state | Partially implemented | Main window supports session lifecycle controls; full gameplay presentation remains |
| DP7 | Abstract external dependencies behind interfaces | Implemented | Clock and SaveStore abstractions are defined |
| DP8 | Persist player data using JSON | Partially implemented | JSON save/load implementation and smoke testing are in progress; verify against the current infrastructure code |
| DP9 | Handle invalid input and infrastructure failures | Partially implemented | Domain validation exists; complete UI and persistence error handling remains |
| DP10 | Provide a Qt desktop interface | Partially implemented | Main window and basic game-session controls are implemented |
| R1 | Apply suitable design patterns | Partially implemented | State and Strategy are implemented; additional creational patterns are planned |
| R2 | Apply object-oriented design and SOLID principles | Partially implemented | Responsibilities and interfaces are separated; further refinement is planned |
| R3 | Separate domain logic from UI | Implemented | Core domain logic is designed to compile independently of Qt |
| R4 | Include automated tests | Partially implemented | Smoke tests exist; broader GoogleTest and GoogleMock coverage is planned |
| R5 | Build and run from a clean repository clone | Partially implemented | CMake build instructions are provided; clean-clone verification is still required |
| R6 | Document the architecture and implementation | Partially implemented | README, UML diagrams, and design rationale document are being maintained |

## Development Plan for D3

The remaining work focuses on completing the end-to-end gameplay experience and strengthening the architecture.

Planned tasks include:

- Complete lane-aware keyboard input.
- Implement hold-note input and judgement.
- Connect song selection to the gameplay session.
- Display active notes and gameplay feedback in the Qt interface.
- Show final results and update player progression.
- Complete JSON persistence and integrate it with the UI.
- Improve error handling for invalid saves and unavailable storage.
- Add broader GoogleTest and GoogleMock coverage.
- Implement and integrate the planned creational design patterns.
- Verify that the project builds and runs from a clean clone.
