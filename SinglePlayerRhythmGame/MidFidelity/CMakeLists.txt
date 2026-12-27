cmake_minimum_required(VERSION 3.16)

project(MidFidelity
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

# Main Application
qt_add_executable(RhythmGame
    main.cpp

    ui/MainWindow.h
    ui/MainWindow.cpp

    core/gameplay/Judgement.h
    core/gameplay/NoteJudgement.h
    core/gameplay/NormalJudgement.h
    core/gameplay/ScoringPolicy.h
    core/gameplay/StandardScoringPolicy.h
    core/gameplay/Score.h
    core/gameplay/Combo.h
    core/gameplay/NoteJudge.h
    core/gameplay/GameState.h
    core/gameplay/PlayerInput.h
    core/gameplay/GameSession.h

    core/song/Note.h
    core/song/TapNote.h
    core/song/HoldNote.h
    core/song/Chart.h
    core/song/Song.h
)

target_link_libraries(RhythmGame PRIVATE 
    Qt6::Core
    Qt6::Widgets
)

add_executable(save_store_test
    tests/JsonSaveStore_test.cpp
    core/infrastructure/JsonSaveStore.cpp
)

target_link_libraries(save_store_test PRIVATE
    Qt6::Core
)