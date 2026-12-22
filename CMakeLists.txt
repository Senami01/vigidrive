cmake_minimum_required(VERSION 3.16)
project(VigiDrive VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SQLite3 REQUIRED)

add_executable(vigidrive
    src/main.cpp
    src/boitier.cpp
    src/menu.cpp
    src/console.cpp
    src/reglages.cpp
    src/reaction.cpp
    src/base.cpp
    src/simulateur.cpp
    src/score.cpp
    src/trajet.cpp
    src/synchronisation.cpp
)

target_include_directories(vigidrive PRIVATE include)
target_link_libraries(vigidrive PRIVATE SQLite::SQLite3)
target_compile_options(vigidrive PRIVATE -Wall -Wextra)
