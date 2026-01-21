# CMakeLists.txt for User Scripts (Building WITH Engine)
# This file is used when building scripts as part of the main engine build
# Located in: assets/scripts/ScriptBuilding/

cmake_minimum_required(VERSION 3.10)
project(UserScripts)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Engine source directory is known from main CMakeLists.txt
# CMAKE_SOURCE_DIR points to project root, so src/ is CMAKE_SOURCE_DIR/src
get_filename_component(ENGINE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/src" ABSOLUTE)
get_filename_component(EXTERNAL_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/external/include" ABSOLUTE)

# Find all .cpp files in the parent directory (assets/scripts/)
# Exclude RegisterScripts.cpp from parent - we include it from ScriptBuilding
file(GLOB USER_SCRIPT_SOURCES "../*.cpp")
file(GLOB REGISTER_SCRIPT_SOURCE "RegisterScripts.cpp")

# Remove RegisterScripts.cpp from parent sources if it exists
list(REMOVE_ITEM USER_SCRIPT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../RegisterScripts.cpp")

# Combine sources (RegisterScripts.cpp from ScriptBuilding + all scripts from parent)
list(APPEND USER_SCRIPT_SOURCES ${REGISTER_SCRIPT_SOURCE})

# Create a shared library (DLL on Windows, .so on Linux, .dylib on macOS)
add_library(${PROJECT_NAME} SHARED ${USER_SCRIPT_SOURCES})

# Include directories - user scripts need access to engine headers
target_include_directories(${PROJECT_NAME} PRIVATE
    ${ENGINE_SOURCE_DIR}
    ${ENGINE_SOURCE_DIR}/scripts
    ${ENGINE_SOURCE_DIR}/ecs
    ${ENGINE_SOURCE_DIR}/components
    ${ENGINE_SOURCE_DIR}/rendering
    ${ENGINE_SOURCE_DIR}/resources
    ${ENGINE_SOURCE_DIR}/systems
    ${ENGINE_SOURCE_DIR}/core
    ${EXTERNAL_INCLUDE_DIR}
    # Include parent directory for script headers (assets/scripts/)
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Set output directory to ScriptBuilding folder for cleaner separation
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Copy the DLL to the Game_Engine output directory (ScriptBuilding folder)
# The engine uses recursive directory iteration, so it will find DLLs in ScriptBuilding subfolder
if(TARGET Game_Engine)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:${PROJECT_NAME}>
            $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding/$<TARGET_FILE_NAME:${PROJECT_NAME}>
        COMMENT "Copying UserScripts DLL to output directory (ScriptBuilding)"
    )
endif()

# On Windows, ensure DLL exports are properly defined
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endif()

message(STATUS "User scripts will be compiled to: ${CMAKE_CURRENT_SOURCE_DIR}")
