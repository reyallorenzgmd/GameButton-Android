
cmake_minimum_required(VERSION 3.25)

project(OBSJukeboxAndroid LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Jukebox version
set(JUKEBOX_VERSION 3.9.0)

# Android port source files
add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/Main_Android.cpp
    src/AndroidManager.cpp
    src/SongManager.cpp
    src/PauseVolume.cpp
    src/AudioTap.cpp
    src/EffectsPlayback.cpp
    src/LevelIdentity.cpp
    src/JukeboxLink.cpp
)

# Jukebox headers
target_include_directories(${PROJECT_NAME} PRIVATE
    vendor/jukebox-${JUKEBOX_VERSION}
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    JUKEBOX_VERSION="${JUKEBOX_VERSION}"
)

# Compiler warnings
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()

# Geode SDK
if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Set GEODE_SDK to the Geode SDK directory")
endif()

add_subdirectory(
    $ENV{GEODE_SDK}
    ${CMAKE_BINARY_DIR}/geode
)

# Geode dependencies
setup_geode_mod(
    ${PROJECT_NAME}
    EXTERNALS
        fleym.nongd:v${JUKEBOX_VERSION}
        geode.node-ids:v1.24.0
)
