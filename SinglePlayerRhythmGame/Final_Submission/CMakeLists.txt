cmake_minimum_required(VERSION 3.16)

project(RhythmGame
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Widgets
    Multimedia
)

qt_standard_project_setup()

include(CTest)

qt_add_executable(RhythmGame
    main.cpp

    ui/MainWindow.h
    ui/MainWindow.cpp
    ui/ChartView.h
    ui/ChartView.cpp

    core/song/Note.h
    core/song/TapNote.h
    core/song/HoldNote.h
    core/song/Chart.h
    core/song/Song.h
    core/song/ChartParser.h
    core/song/ChartParser.cpp
    core/song/SongLibrary.h
    core/song/SongLibrary.cpp
    core/song/NoteFactory.h
    core/song/StandardNoteFactory.h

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

    core/infrastructure/JsonSaveStore.h
    core/infrastructure/JsonSaveStore.cpp
)

target_include_directories(RhythmGame PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(RhythmGame PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Multimedia
)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)

    add_executable(rhythm_tests
        tests/chart_parser_test.cpp
        tests/JsonSaveStore_test.cpp
        tests/gameplay_test.cpp
        tests/profile_test.cpp
        tests/game_session_test.cpp
        tests/note_judge_mock_test.cpp
        tests/note_factory_test.cpp

        core/song/ChartParser.cpp
        core/infrastructure/JsonSaveStore.cpp
    )

    target_include_directories(rhythm_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
    )

    target_link_libraries(rhythm_tests PRIVATE
        GTest::gtest
        GTest::gmock
        Qt6::Core
    )

    include(GoogleTest)
    gtest_discover_tests(rhythm_tests)
endif()