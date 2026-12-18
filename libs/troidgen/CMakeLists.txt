cmake_minimum_required(VERSION 3.20)

# troidgen: C++ port of the original room-layout generator used by Demux.
# Standalone (no Aether dependency) so it can move to its own repository later.

project(troidgen LANGUAGES CXX)

option(TROIDGEN_BUILD_TESTS "Build the troidgen_tests executable" ON)

# The port must reproduce the original's float results bit for bit: plain IEEE single precision, no
# fused multiply-add contraction, no fast-math. MSVC's /fp:precise does not contract since
# Visual Studio 2022; GCC and Clang need -ffp-contract=off (GCC contracts by default).
function(troidgen_set_compile_options target)
    target_compile_features(${target} PUBLIC cxx_std_17)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /fp:precise)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -ffp-contract=off -fno-fast-math)
    endif()
endfunction()

add_library(troidgen STATIC
    include/troidgen/FloatMath.h
    include/troidgen/GenerationError.h
    include/troidgen/Geometry.h
    include/troidgen/GraphBuilder.h
    include/troidgen/GroupExtractor.h
    include/troidgen/Interfaces.h
    include/troidgen/LayoutBuilder.h
    include/troidgen/LinkBuilder.h
    include/troidgen/Matrix2D.h
    include/troidgen/OverlapSolver.h
    include/troidgen/Random.h
    include/troidgen/RestrictionSet.h
    include/troidgen/Room.h
    include/troidgen/RoomProviders.h
    include/troidgen/troidgen.h
    include/troidgen/Util.h
    include/troidgen/Validators.h
    src/Geometry.cpp
    src/GraphBuilder.cpp
    src/GroupExtractor.cpp
    src/LayoutBuilder.cpp
    src/LinkBuilder.cpp
    src/OverlapSolver.cpp
    src/Random.cpp
    src/RestrictionSet.cpp
    src/Room.cpp
    src/RoomProviders.cpp
    src/Util.cpp
    src/Validators.cpp
)
target_include_directories(troidgen PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
troidgen_set_compile_options(troidgen)
set_target_properties(troidgen PROPERTIES FOLDER "libs")

if(TROIDGEN_BUILD_TESTS)
    add_executable(troidgen_tests
        tests/golden_data.h
        tests/golden_types.h
        tests/troidgen_tests.cpp
    )
    target_link_libraries(troidgen_tests PRIVATE troidgen)
    target_include_directories(troidgen_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    troidgen_set_compile_options(troidgen_tests)
    if(MSVC)
        # golden_data.h is one large initializer.
        target_compile_options(troidgen_tests PRIVATE /bigobj)
    endif()
    set_target_properties(troidgen_tests PROPERTIES FOLDER "libs")

    add_test(NAME troidgen_tests COMMAND troidgen_tests)
endif()
