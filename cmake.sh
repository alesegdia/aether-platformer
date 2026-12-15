#!/bin/bash
# Bash script to build every aether-platformer game.
# Run this from the repo root.

# Build configuration --------------------------------------------------------
# The configuration is an explicit argument, echoed before anything builds,
# rather than whatever the generator defaults to.
#
# Conan still provisions all three configurations regardless of the choice made
# here, so switching configuration later does not need another conan run.
BUILD_TYPE="Debug"

usage() {
    echo "Usage: $(basename "$0") [debug|release|relwithdebinfo]"
    echo ""
    echo "  Builds the given configuration (default: debug)."
    echo "  Output goes to build/<Configuration>/ with multi-config generators."
}

if [ "$#" -gt 1 ]; then
    echo "ERROR: too many arguments"
    usage
    exit 1
fi

case "$(echo "${1:-debug}" | tr '[:upper:]' '[:lower:]')" in
    debug)            BUILD_TYPE="Debug" ;;
    release)          BUILD_TYPE="Release" ;;
    relwithdebinfo)   BUILD_TYPE="RelWithDebInfo" ;;
    -h|--help|help)   usage; exit 0 ;;
    *)
        echo "ERROR: unknown build type '$1'"
        usage
        exit 1
        ;;
esac

echo "=========================================="
echo "Build configuration: $BUILD_TYPE"
echo "=========================================="

# Source Qt utilities.
# No game uses Qt, but aether-qt (built unconditionally by
# module/aether/cmake/files.cmake) links Qt6::OpenGL, so Qt must be
# discoverable. Checked before conan so a missing qt-version.conf fails fast.
source "$(dirname "$0")/qt-utils.sh"

if ! check_qt_installation; then
    exit 1
fi

# Run conan.
# compiler.runtime=static links the MSVC runtime statically (/MT, /MTd) so the
# game executables don't depend on msvcp140.dll / vcruntime140*.dll.
conan install . --output-folder=build --build=missing --settings=build_type=Release --settings=compiler.runtime=static
conan install . --output-folder=build --build=missing --settings=build_type=Debug --settings=compiler.runtime=static
conan install . --output-folder=build --build=missing --settings=build_type=RelWithDebInfo --settings=compiler.runtime=static

# Create build directory if it doesn't exist
if [ ! -d "build" ]; then
    mkdir build
fi

# Navigate to build directory
cd build

# Configure the project with CMake
show_qt_info
# The configure step stays configuration-agnostic: this is a multi-config
# generator, so one project generation serves every configuration and only
# `cmake --build --config` below picks which one is built.
#
# Aether's examples, tests, unused plugins and Qt editor are switched off: this
# repo only needs the engine, the platformer + fpscam plugins and the games.
cmake .. -DCMAKE_TOOLCHAIN_FILE="conan_toolchain.cmake" -DCMAKE_PREFIX_PATH="$QtPath" -DCMAKE_MODULE_PATH="$QtPath/lib/cmake/Qt6Core" -DAETHER_BUILD_EXAMPLES=OFF -DAETHER_BUILD_TESTS=OFF -DAETHER_BUILD_ALL_PLUGINS=OFF -DBUILD_QT_EDITOR=OFF

# Build the project
cmake --build . --config "$BUILD_TYPE"

echo "Build complete! $BUILD_TYPE game executables are in build/$BUILD_TYPE/."
echo "Run them from the repo root so assets/ and media/ resolve."
