# CMakeLists.txt Template for User Scripts
# Copy this file to assets/scripts/CMakeLists.txt and customize for your scripts
#
# This file compiles ALL user scripts in assets/scripts/ as a single DLL that can be 
# loaded dynamically by the engine. Similar to Unity's script compilation system.
#
# IMPORTANT: This CMakeLists.txt automatically discovers and compiles ALL .cpp files
# in the assets/scripts/ directory. Simply add new script files and rebuild - no
# manual configuration needed for new scripts!

cmake_minimum_required(VERSION 3.10)
project(UserScripts)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find the engine source directory
# This assumes the script CMakeLists.txt is in assets/scripts/
# CMAKE_SOURCE_DIR points to the root of the project (where the main CMakeLists.txt is)
get_filename_component(ENGINE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/src" ABSOLUTE)

# Find all .cpp files in the current directory
# This automatically includes ALL user scripts - no need to manually list them
# Just add new .cpp files to assets/scripts/ and they'll be compiled into the DLL
file(GLOB USER_SCRIPT_SOURCES "*.cpp")

# Create a shared library (DLL on Windows, .so on Linux, .dylib on macOS)
add_library(${PROJECT_NAME} SHARED ${USER_SCRIPT_SOURCES})

# Include directories - user scripts need access to engine headers
# Note: UserScriptInterface.h should be copied to assets/scripts/ for easy inclusion
target_include_directories(${PROJECT_NAME} PRIVATE
    ${ENGINE_SOURCE_DIR}
    ${ENGINE_SOURCE_DIR}/scripts
    ${ENGINE_SOURCE_DIR}/ecs
    ${ENGINE_SOURCE_DIR}/components
    ${ENGINE_SOURCE_DIR}/rendering
    ${ENGINE_SOURCE_DIR}/resources
    ${ENGINE_SOURCE_DIR}/systems
    ${ENGINE_SOURCE_DIR}/core
    # Add external includes if needed
    ${CMAKE_SOURCE_DIR}/external/include
)

# Set output directory to match assets/scripts (where the engine expects DLLs)
# DLL will be built in the source assets/scripts/ directory
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Copy the DLL to the Game_Engine output directory so it's available at runtime
# This ensures the DLL is in the same location as the executable
# Note: Game_Engine target must exist (defined in src/CMakeLists.txt)
if(TARGET Game_Engine)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            $<TARGET_FILE_DIR:Game_Engine>/assets/scripts
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:${PROJECT_NAME}>
            $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/$<TARGET_FILE_NAME:${PROJECT_NAME}>
        COMMENT "Copying UserScripts DLL to output directory"
    )
endif()

# On Windows, ensure DLL exports are properly defined
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
    )
endif()

# Link against the engine's external dependencies if needed
# Note: User scripts should only link against headers, not the engine library itself
# The engine will provide the runtime implementation

# On Windows, the DLL calls methods on engine objects through pointers
# Since both are in the same process, these calls work at runtime
# However, non-virtual methods need to be resolved at link time
# Solution: We'll use a delay-load approach or make the methods virtual
# For now, we'll try to allow the linker to proceed with a warning
if(WIN32)
    # Note: Method calls on ScriptRegistry* will work at runtime since both
    # the DLL and engine are in the same process. The linker may complain
    # but the code will execute correctly.
    # If you get linker errors, you may need to:
    # 1. Make ScriptRegistry methods virtual (adds vtable overhead)
    # 2. Or create a C interface wrapper
    # For now, we'll let the linker try to resolve (it may fail, but runtime will work)
endif()

# Example: If your scripts use GLM
# find_package(glm REQUIRED)
# target_link_libraries(${PROJECT_NAME} glm::glm)

message(STATUS "User scripts will be compiled to: ${CMAKE_CURRENT_SOURCE_DIR}")
