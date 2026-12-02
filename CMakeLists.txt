cmake_minimum_required(VERSION 3.16)
project(WrongFloor VERSION 0.1.0 LANGUAGES CXX)

include(CTest)
option(WRONG_FLOOR_BUILD_GAME "Build the Ogre application" ON)

add_library(wrong_floor_logic
    src/world/LevelMap.cpp
    src/gameplay/FusePlacement.cpp
    src/gameplay/GameSession.cpp
    src/gameplay/ElevatorSequence.cpp
)
target_compile_features(wrong_floor_logic PUBLIC cxx_std_17)
target_include_directories(wrong_floor_logic PUBLIC src/world src/gameplay)
set_target_properties(wrong_floor_logic PROPERTIES CXX_EXTENSIONS OFF)

if(WRONG_FLOOR_BUILD_GAME)
    list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/.local/ogre")
    find_package(OGRE REQUIRED COMPONENTS Bites Overlay RTShaderSystem CONFIG)

    add_executable(wrong_floor
        src/main.cpp
        src/app/GameApplication.cpp
        src/app/GameController.cpp
        src/graphics/RenderPrimitives.cpp
        src/graphics/LevelGraphics.cpp
        src/graphics/FuseGraphics.cpp
        src/graphics/Elevator.cpp
        src/graphics/CreatureGraphics.cpp
        src/graphics/IntroTitle.cpp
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
endif()

if(BUILD_TESTING)
    add_executable(gameplay_tests tests/GameplayTests.cpp)
    target_link_libraries(gameplay_tests PRIVATE wrong_floor_logic)
    add_test(NAME gameplay COMMAND gameplay_tests "${CMAKE_CURRENT_SOURCE_DIR}/maps/test.txt")
endif()
