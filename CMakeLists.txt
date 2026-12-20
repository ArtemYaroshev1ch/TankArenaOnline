cmake_minimum_required(VERSION 3.28)

project(TankArenaOnline LANGUAGES CXX)

if(MSVC)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded CACHE STRING "" FORCE)
endif()

include(FetchContent)
include(CTest)
find_package(Threads REQUIRED)

set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_GRAPHICS ON CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM
)

FetchContent_MakeAvailable(SFML)

if(TARGET freetype)
    set_target_properties(freetype PROPERTIES UNITY_BUILD OFF)
endif()

if(MSVC AND TARGET libssh2_static)
    set_target_properties(libssh2_static PROPERTIES MSVC_DEBUG_INFORMATION_FORMAT Embedded)
    target_compile_options(libssh2_static PRIVATE /Z7)
endif()

add_library(tank_logic SHARED
    src/game_logic/game.cpp
)

target_include_directories(tank_logic PUBLIC include)
target_compile_features(tank_logic PUBLIC cxx_std_17)
set_target_properties(tank_logic PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)

add_executable(tank_client
    src/client/main.cpp
)

target_include_directories(tank_client PRIVATE include)
target_compile_features(tank_client PRIVATE cxx_std_17)
target_link_libraries(tank_client PRIVATE tank_logic SFML::Graphics SFML::Network)

add_executable(tank_server
    src/server/main.cpp
)

target_include_directories(tank_server PRIVATE include)
target_compile_features(tank_server PRIVATE cxx_std_17)
target_link_libraries(tank_server PRIVATE tank_logic SFML::Network Threads::Threads)

if(BUILD_TESTING)
    set(CATCH_BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(CATCH_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(CATCH_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
    set(CATCH_INSTALL_EXTRAS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.4
        GIT_SHALLOW ON
        EXCLUDE_FROM_ALL
        SYSTEM
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(game_tests tests/game_tests.cpp)
    target_compile_features(game_tests PRIVATE cxx_std_17)
    target_link_libraries(game_tests PRIVATE tank_logic SFML::Network Catch2::Catch2WithMain)

    list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
    include(Catch)
    catch_discover_tests(game_tests)
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT tank_client)
