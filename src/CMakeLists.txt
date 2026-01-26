file(GLOB_RECURSE SOURCE_FILES "*.cpp")

# ImGui source files separately
list(FILTER SOURCE_FILES EXCLUDE REGEX ".*imgui.*")

file(GLOB IMGUI_SOURCE_FILES 
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_draw.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_tables.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_widgets.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_impl_sdl2.cpp"
    "${CMAKE_SOURCE_DIR}/external/src/imgui/imgui_impl_opengl3.cpp"
)

# combine source files
list(APPEND SOURCE_FILES ${IMGUI_SOURCE_FILES})

file(GLOB_RECURSE HEADER_FILES "*.h" "*.hpp")

# Create executable
add_executable(Game_Engine ${SOURCE_FILES} ${HEADER_FILES})

# set target properties
target_include_directories(Game_Engine PRIVATE
    ${CMAKE_SOURCE_DIR}/external/include
    ${CMAKE_SOURCE_DIR}/external/include/imgui
    ${CMAKE_SOURCE_DIR}/external/include/imgui/backends
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Core
    ${CMAKE_CURRENT_SOURCE_DIR}/Components
    ${CMAKE_CURRENT_SOURCE_DIR}/Rendering
    ${CMAKE_CURRENT_SOURCE_DIR}/Scene
    ${CMAKE_CURRENT_SOURCE_DIR}/PostProcessing
    ${CMAKE_CURRENT_SOURCE_DIR}/Lighting
    ${CMAKE_CURRENT_SOURCE_DIR}/ResourceManagement
    ${CMAKE_CURRENT_SOURCE_DIR}/Scripting
    ${CMAKE_CURRENT_SOURCE_DIR}/Audio
    ${CMAKE_CURRENT_SOURCE_DIR}/Editor
    ${CMAKE_CURRENT_SOURCE_DIR}/Ui
    ${CMAKE_CURRENT_SOURCE_DIR}/Input
    ${CMAKE_CURRENT_SOURCE_DIR}/Physics
    ${CMAKE_CURRENT_SOURCE_DIR}/Window
)

# Link libraries
target_link_libraries(Game_Engine
    ${CMAKE_SOURCE_DIR}/external/lib/glew32.lib
    ${CMAKE_SOURCE_DIR}/external/lib/SDL2.lib
    ${CMAKE_SOURCE_DIR}/external/lib/SDL2main.lib
    ${CMAKE_SOURCE_DIR}/external/lib/SDL2_mixer.lib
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
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/external/bin/SDL2_mixer.dll
        $<TARGET_FILE_DIR:Game_Engine>
    COMMENT "Copying DLLs to output directory"
)

# Copy assets
add_custom_command(TARGET Game_Engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:Game_Engine>/assets
    COMMENT "Copying assets to output directory"
)

# Setup standalone script building in output
add_custom_command(TARGET Game_Engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/assets/scripts/ScriptBuilding/RegisterScripts.cpp
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/ScriptBuilding/RegisterScripts.cpp
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts
    COMMAND ${CMAKE_COMMAND} -E remove -f
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/CMakeLists.txt
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/assets/scripts/ScriptBuilding/CMakeLists.Standalone.txt
        $<TARGET_FILE_DIR:Game_Engine>/assets/scripts/CMakeLists.txt
    COMMENT "Setting up standalone script build"
)

# this ensures the DLL is built before the engine tries to copy assets
if(TARGET UserScripts)
    add_dependencies(Game_Engine UserScripts)
endif()