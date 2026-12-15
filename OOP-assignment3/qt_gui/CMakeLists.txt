cmake_minimum_required(VERSION 3.16)
project(BoardGamesQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Works with Qt 6 or Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# The games live in the parent folder (the repository root), exactly as they are.
set(GAMES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)

set(GAME_SOURCES
    ${GAMES_DIR}/5x5_Tic_Tac_Toe.cpp
    ${GAMES_DIR}/Diamond.cpp
    ${GAMES_DIR}/Four-in-a-row.cpp
    ${GAMES_DIR}/FourByFour_Game.cpp
    ${GAMES_DIR}/Memory_Game.cpp
    ${GAMES_DIR}/Misère.cpp
    ${GAMES_DIR}/Numerical.cpp
    ${GAMES_DIR}/Pyramid_Game.cpp
    ${GAMES_DIR}/SUS.cpp
    ${GAMES_DIR}/Ultimate_Game.cpp
    ${GAMES_DIR}/WordTicTacToe.cpp
)

add_executable(BoardGamesQt WIN32
    main.cpp
    MainWindow.cpp
    MenuPage.cpp
    GamePage.cpp
    SetupDialog.cpp
    BoardWidget.cpp
    GameSession.cpp
    ${GAME_SOURCES}
)

target_include_directories(BoardGamesQt PRIVATE ${GAMES_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(BoardGamesQt PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(MSVC)
    target_compile_options(BoardGamesQt PRIVATE /utf-8)
endif()

# Word Tic-Tac-Toe needs dic.txt next to the executable
if(EXISTS ${GAMES_DIR}/dic.txt)
    add_custom_command(TARGET BoardGamesQt POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${GAMES_DIR}/dic.txt $<TARGET_FILE_DIR:BoardGamesQt>)
endif()
