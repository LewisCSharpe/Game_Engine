# Let CMake find all .cpp files automatically
file(GLOB_RECURSE SOURCE_FILES "*.cpp")

# Exclude ImGui source files from automatic glob (we'll add them separately)
list(FILTER SOURCE_FILES EXCLUDE REGEX ".*imgui.*")

# Note: User scripts in assets/scripts/ are compiled separately as DLLs
# They are not included here because GLOB_RECURSE only searches within src/
# If any user scripts are accidentally placed in src/scripts/, they would be excluded here
# Core script system files (Script.cpp, ScriptRegistry.cpp, ScriptLoader.cpp, etc.) are included

# Add ImGui source files explicitly
file(GLOB IMGUI_SOURCE_FILES 
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_draw.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_tables.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_widgets.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_impl_sdl2.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_impl_opengl3.cpp"
)

# Combine source files
list(APPEND SOURCE_FILES ${IMGUI_SOURCE_FILES})

file(GLOB_RECURSE HEADER_FILES "*.h" "*.hpp")

# Create executable
add_executable(Game_Engine ${SOURCE_FILES} ${HEADER_FILES})

# Set target properties
target_include_directories(Game_Engine PRIVATE
    ${CMAKE_SOURCE_DIR}/external/include
    ${CMAKE_SOURCE_DIR}/external/include/imgui
    ${CMAKE_SOURCE_DIR}/external/include/imgui/backends
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/components
    ${CMAKE_CURRENT_SOURCE_DIR}/ecs
    ${CMAKE_CURRENT_SOURCE_DIR}/systems
    ${CMAKE_CURRENT_SOURCE_DIR}/rendering
    ${CMAKE_CURRENT_SOURCE_DIR}/resources
    ${CMAKE_CURRENT_SOURCE_DIR}/scripts
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
)

# Link libraries
target_link_libraries(Game_Engine
    ${CMAKE_SOURCE_DIR}/external/lib/glew32.lib
    ${CMAKE_SOURCE_DIR}/external/lib/SDL2.lib
    ${CMAKE_SOURCE_DIR}/external/lib/SDL2main.lib
    opengl32.lib
)

if(WIN32)
    target_link_libraries(Game_Engine
        gdi32
        user32
        shell32
        ole32
        oleaut32
        imm32
        version
    )
endif()

# Copy DLLs to output directory
add_custom_command(TARGET Game_Engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/external/bin/glew32.dll
        $<TARGET_FILE_DIR:Game_Engine>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/external/bin/SDL2.dll
        $<TARGET_FILE_DIR:Game_Engine>
    COMMENT "Copying DLLs to output directory"
)

# Copy assets
# Note: This will copy the UserScripts.dll if it exists in assets/scripts/
add_custom_command(TARGET Game_Engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:Game_Engine>/assets
    COMMENT "Copying assets to output directory"
)

# Copy standalone CMakeLists.txt and RegisterScripts.cpp to output for standalone script building
# This allows users to build scripts in the final built engine
# Only copy to scripts folder - ScriptBuilding folder in output only contains build artifacts (DLL, etc.)
add_custom_command(TARGET Game_Engine POST_BUILD
    # Create ScriptBuilding folder for build outputs (DLL, .ilk, .pdb)
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding
    # Copy RegisterScripts.cpp to ScriptBuilding (needed for building)
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/assets/scripts/ScriptBuilding/RegisterScripts.cpp
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding/RegisterScripts.cpp
    # Copy standalone CMakeLists.txt to scripts folder (this is what users open in Visual Studio)
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts
    COMMAND ${CMAKE_COMMAND} -E remove -f
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/CMakeLists.txt
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/assets/scripts/ScriptBuilding/CMakeLists.Standalone.txt
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/CMakeLists.txt
    COMMENT "Setting up standalone script build (CMakeLists.txt in scripts/, RegisterScripts.cpp in ScriptBuilding/)"
)

# Make Game_Engine depend on UserScripts if it exists
# This ensures the DLL is built before the engine tries to copy assets
if(TARGET UserScripts)
    add_dependencies(Game_Engine UserScripts)
endif()