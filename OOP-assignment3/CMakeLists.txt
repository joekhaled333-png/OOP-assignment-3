cmake_minimum_required(VERSION 3.10)
project(BoardGames CXX)

# The framework uses std::optional, so C++17 is required
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Option to build the GUI version (Windows only, bonus task)
option(BUILD_GUI "Build the Windows GUI version" OFF)

# Pick up every .cpp file in this folder automatically,
# so new games (Numerical_Game.cpp, ...) are added without editing this file.
# After adding a new file, re-run: cmake -B build
file(GLOB ALL_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/*.cpp")

# XO-Windows.cpp has its own WinMain, so it can't be mixed with main.cpp
list(FILTER ALL_SOURCES EXCLUDE REGEX ".*XO-Windows\\.cpp$")

if(BUILD_GUI)
    if(NOT WIN32)
        message(FATAL_ERROR "BUILD_GUI is only supported on Windows")
    endif()
    # GUI build: exclude main.cpp, include XO-Windows.cpp
    list(FILTER ALL_SOURCES EXCLUDE REGEX ".*main\\.cpp$")
    add_executable(BoardGames WIN32 ${ALL_SOURCES} XO-Windows.cpp Four-in-a-row.h Four-in-a-row.cpp Four-in-a-row.cpp)
else()
    # Console build: main.cpp + game files
    add_executable(BoardGames ${ALL_SOURCES} FourByFour_Game.cpp Four-in-a-row.h Four-in-a-row.cpp Four-in-a-row.cpp)
endif()

target_include_directories(BoardGames PRIVATE ${CMAKE_SOURCE_DIR})

# Warnings
if(MSVC)
    target_compile_options(BoardGames PRIVATE /W4)
else()
    target_compile_options(BoardGames PRIVATE -Wall -Wextra)
endif()

# Copy dic.txt next to the executable (needed for Word Tic-Tac-Toe, Part 2)
if(EXISTS "${CMAKE_SOURCE_DIR}/dic.txt")
    add_custom_command(TARGET BoardGames POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/dic.txt" $<TARGET_FILE_DIR:BoardGames>)
endif()