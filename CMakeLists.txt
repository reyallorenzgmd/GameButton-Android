
cmake_minimum_required(VERSION 3.25)

project(OBSJukeboxAndroid LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUKEBOX_VERSION 3.9.0)

add_library(${PROJECT_NAME} SHARED
    src/Main_Android.cpp
    src/AndroidManager.cpp
    src/SongManager.cpp
    src/PauseVolume.cpp
    src/AudioTap.cpp
    src/EffectsPlayback.cpp
    src/MusicPlayback.cpp
    src/GameplayMusic.cpp
    src/LevelIdentity.cpp
    src/OBSRowControl.cpp
    src/JukeboxLink.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    vendor/jukebox-${JUKEBOX_VERSION}
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    JUKEBOX_VERSION="${JUKEBOX_VERSION}"
)

if(NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Set GEODE_SDK to the Geode SDK directory")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_BINARY_DIR}/geode)

setup_geode_mod(
    ${PROJECT_NAME}
    EXTERNALS
        fleym.nongd:v${JUKEBOX_VERSION}
        geode.node-ids:v1.24.0
)
