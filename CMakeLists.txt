cmake_minimum_required(VERSION 3.28)

# Per-target MSVC runtime selection (CMAKE_MSVC_RUNTIME_LIBRARY), so the static
# runtime Conan is told to use (compiler.runtime=static in cmake.ps1/cmake.sh)
# applies to the games too.
cmake_policy(SET CMP0091 NEW)

project(aether-platformer)

# ---------------------------------------------------------------------------
# Aether engine
#
# Built as part of this project. Which engine plugins the games link is decided
# by aetherdeps.cmake at the repo root (platformer + fpscam); secs and hadron
# come in with the platformer plugin, together with their include paths.
# ---------------------------------------------------------------------------
set(AETHER_DIR ${CMAKE_CURRENT_SOURCE_DIR}/module/aether)

add_subdirectory(${AETHER_DIR} ${CMAKE_CURRENT_BINARY_DIR}/aether)

# Workaround for an engine include-path gap. tmxparser generates Tmx.h from
# Tmx.h.in into its *binary* dir (configure_file in
# module/aether/3rdparty/tmxparser/CMakeLists.txt), but Aether only publishes
# tmxparser's *source* include dir, which holds Tmx.h.in and no Tmx.h, so
# everything including <Tmx.h> fails with C1083. (Lichwarrior only builds
# because its checkout carries a hand-copied, untracked Tmx.h in the source
# tree.) Publishing the generated header's dir on the engine libraries reaches
# aether and aether-qt, the plugins (they take aether's compile requirements)
# and the games. Remove once Aether publishes this dir itself.
get_target_property(TMXPARSER_BINARY_DIR tmxparser BINARY_DIR)
foreach(AETHER_BASE_TARGET aether aether-qt)
    target_include_directories(${AETHER_BASE_TARGET} SYSTEM PUBLIC "${TMXPARSER_BINARY_DIR}/include")
endforeach()

# Suppress warnings in third-party library: tmxparser
if(TARGET tmxparser)
    if(MSVC)
        target_compile_options(tmxparser PRIVATE /W0)
    else()
        target_compile_options(tmxparser PRIVATE -w)
    endif()
endif()

# ---------------------------------------------------------------------------
# Libraries
#
# troidgen: C++ port of the Java room-layout generator Demux uses. Standalone
# (no Aether dependency) so it can become its own repository later; only demux
# links it. Its test executable, troidgen_tests, is registered with CTest
# (TROIDGEN_BUILD_TESTS, on by default).
# ---------------------------------------------------------------------------
enable_testing()
add_subdirectory(libs/troidgen)

# ---------------------------------------------------------------------------
# Games
#
# Every folder under gamesrc/ is a game: it becomes an executable named after
# the folder, built from every .cpp/.h inside it. A new game generated with
# tools/create-game.py is therefore picked up on the next configure without
# touching this file.
#
# Games listed here are skipped. cortex depends on platformer APIs the engine
# has since removed and was already disabled in the old genie build.
# ---------------------------------------------------------------------------
set(PLATFORMER_EXCLUDED_GAMES
    cortex
)

set(PLATFORMER_GAMES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/gamesrc)

file(GLOB PLATFORMER_GAME_DIRS LIST_DIRECTORIES true "${PLATFORMER_GAMES_DIR}/*")

foreach(GAME_DIR ${PLATFORMER_GAME_DIRS})
    if(NOT IS_DIRECTORY ${GAME_DIR})
        continue()
    endif()

    get_filename_component(GAME_NAME ${GAME_DIR} NAME)

    if(GAME_NAME IN_LIST PLATFORMER_EXCLUDED_GAMES)
        message(STATUS "Skipping game: ${GAME_NAME} (in PLATFORMER_EXCLUDED_GAMES)")
        continue()
    endif()

    file(GLOB_RECURSE GAME_SOURCES
        "${GAME_DIR}/*.cpp"
        "${GAME_DIR}/*.h"
    )

    if(NOT GAME_SOURCES)
        message(WARNING "No source files found for game: ${GAME_NAME}")
        continue()
    endif()

    # Games include their own headers relative to gamesrc/
    # (e.g. "enerjim/EnerjimWorld.h"), so that is the include root.
    add_aether_executable(${GAME_NAME}
        "${GAME_SOURCES}"
        "${PLATFORMER_GAMES_DIR}"
        ""  # extra_libs: the platformer/fpscam plugins are linked by add_aether_executable
    )

    source_group(TREE ${GAME_DIR} FILES ${GAME_SOURCES})

    # Games load assets/ and media/ relative to the working directory.
    set_target_properties(${GAME_NAME} PROPERTIES
        FOLDER "games"
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        XCODE_SCHEME_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )

    list(LENGTH GAME_SOURCES GAME_SOURCE_COUNT)
    message(STATUS "Added game: ${GAME_NAME} (${GAME_SOURCE_COUNT} source files)")
endforeach()

# Per-game libraries.
if(TARGET demux)
    target_link_libraries(demux PRIVATE troidgen)
endif()

# Set enerjim as the startup project in Visual Studio
set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT enerjim)
