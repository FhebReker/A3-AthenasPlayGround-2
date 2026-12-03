cmake_minimum_required(VERSION 3.16)

project(Assignment3HighFidelity)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Actual Game
add_executable(Assignment3HighFidelity
    app/main.cpp

    core/Board.cpp
    core/Tile.cpp

    core/Unit.cpp
    core/UnitFactory.cpp
    core/Swordsman.cpp
    core/HorseKnight.cpp
    core/AxeWarrior.cpp

    core/GameEngine.cpp
    core/MoveValidator.cpp
    core/CombatResolver.cpp
    core/AIEngine.cpp
    persistence/JsonFileSaveRepository.cpp
)

# Game Tests
add_executable(
    GameTests

    tests/TestMain.cpp
    tests/BoardTests.cpp
    tests/GameEngineTests.cpp
    tests/UnitFactoryTests.cpp
    tests/MoveValidatorTests.cpp
    tests/CombatResolverTests.cpp
    tests/AIEngineTests.cpp
    tests/GamePersistenceTests.cpp

    core/Board.cpp
    core/Tile.cpp

    core/Unit.cpp
    core/UnitFactory.cpp
    core/Swordsman.cpp
    core/HorseKnight.cpp
    core/AxeWarrior.cpp

    core/GameEngine.cpp
    core/MoveValidator.cpp
    core/CombatResolver.cpp
    core/AIEngine.cpp
    persistence/JsonFileSaveRepository.cpp
    persistence/InMemorySaveRepository.cpp
)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
enable_testing()

target_link_libraries(
    GameTests
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(GameTests)

# ---------------------------------------------------------------------------
# Qt 6 UI (ui/). core/ never includes Qt; only the main executable links it.
# If CMake can't find Qt, pass -DCMAKE_PREFIX_PATH=<path to your Qt6 install>.
# ---------------------------------------------------------------------------
find_package(Qt6 REQUIRED COMPONENTS Widgets)

target_sources(Assignment3HighFidelity PRIVATE
    ui/MainWindow.cpp
    ui/BoardView.cpp
    ui/QtGameObserver.cpp
)
set_target_properties(Assignment3HighFidelity PROPERTIES AUTOMOC ON)
target_link_libraries(Assignment3HighFidelity PRIVATE Qt6::Widgets)

# Copy the Qt DLLs and plugins next to the exe after each build (Windows only)
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt
        HINTS "${Qt6_DIR}/../../../bin")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET Assignment3HighFidelity POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations
                    "$<TARGET_FILE:Assignment3HighFidelity>"
            COMMENT "Deploying Qt runtime next to the executable")
    else()
        message(WARNING "windeployqt not found: run the exe from Qt Creator or add Qt's bin folder to PATH")
    endif()
endif()