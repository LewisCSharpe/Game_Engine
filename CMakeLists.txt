cmake_minimum_required(VERSION 3.15)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(Game_Engine VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Enable folders in Visual Studio
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Set output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Set the path to external dependencies
set(EXTERNAL_PATH ${CMAKE_SOURCE_DIR}/external)

# Add source subdirectory
add_subdirectory(src)

# Optionally build user scripts as DLLs
# User scripts in assets/scripts/ are compiled from ScriptBuilding folder
option(BUILD_USER_SCRIPTS "Build user scripts as DLLs" ON)
if(BUILD_USER_SCRIPTS)
    # Check if user scripts CMakeLists.txt exists in ScriptBuilding folder
    if(EXISTS "${CMAKE_SOURCE_DIR}/assets/scripts/ScriptBuilding/CMakeLists.txt")
        add_subdirectory(assets/scripts/ScriptBuilding)
    else()
        message(STATUS "User scripts CMakeLists.txt not found in ScriptBuilding folder.")
    endif()
endif()
