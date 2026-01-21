# CMakeLists.txt for User Scripts (Building WITH Engine)
# Located in: assets/scripts/ScriptBuilding/

cmake_minimum_required(VERSION 3.10)
project(UserScripts)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fixed paths from project root
get_filename_component(ENGINE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/src" ABSOLUTE)
get_filename_component(EXTERNAL_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/external/include" ABSOLUTE)

# Find script source files
file(GLOB USER_SCRIPT_SOURCES "../*.cpp")
file(GLOB REGISTER_SCRIPT_SOURCE "RegisterScripts.cpp")
list(REMOVE_ITEM USER_SCRIPT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/../RegisterScripts.cpp")
list(APPEND USER_SCRIPT_SOURCES ${REGISTER_SCRIPT_SOURCE})

# Create shared library
add_library(${PROJECT_NAME} SHARED ${USER_SCRIPT_SOURCES})

# Include directories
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
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

# Output to ScriptBuilding folder
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Copy DLL to engine output
if(TARGET Game_Engine)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:${PROJECT_NAME}>
            $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding/$<TARGET_FILE_NAME:${PROJECT_NAME}>
        COMMENT "Copying UserScripts DLL to output"
    )
endif()

# Windows DLL exports
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endif()

message(STATUS "User scripts output: ${CMAKE_CURRENT_SOURCE_DIR}")
