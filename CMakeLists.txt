cmake_minimum_required(VERSION 3.16)
project(WrongFloor VERSION 0.1.0 LANGUAGES CXX)

add_library(wrong_floor_logic src/world/LevelMap.cpp src/gameplay/GameState.cpp)
target_compile_features(wrong_floor_logic PUBLIC cxx_std_17)
target_include_directories(wrong_floor_logic PUBLIC src/world src/gameplay)
set_target_properties(wrong_floor_logic PROPERTIES CXX_EXTENSIONS OFF)

list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.local/ogre")
find_package(OGRE REQUIRED COMPONENTS Bites Overlay RTShaderSystem CONFIG)

add_executable(wrong_floor
    src/main.cpp
    src/app/GameController.cpp
    src/graphics/SceneGraphics.cpp
    src/graphics/GameHud.cpp
)
target_include_directories(wrong_floor PRIVATE src/app src/graphics)
target_link_libraries(wrong_floor PRIVATE
    wrong_floor_logic OgreBites OgreOverlay OgreRTShaderSystem
)
set_target_properties(wrong_floor PROPERTIES CXX_EXTENSIONS OFF)

configure_file("${OGRE_CONFIG_DIR}/plugins.cfg"
               "${CMAKE_CURRENT_BINARY_DIR}/plugins.cfg" COPYONLY)
configure_file(resources/resources.cfg.in
               "${CMAKE_CURRENT_BINARY_DIR}/resources.cfg" @ONLY)

add_custom_target(wrong_floor_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${CMAKE_CURRENT_BINARY_DIR}/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/maps" "${CMAKE_CURRENT_BINARY_DIR}/maps"
)
add_dependencies(wrong_floor wrong_floor_assets)
