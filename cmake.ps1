# PowerShell script to build every aether-platformer game.
# Run this from the repo root.
# Usage: ./cmake.ps1 [Debug|Release|RelWithDebInfo]

param(
    # The configuration is an explicit argument, echoed before anything builds,
    # rather than whatever the generator defaults to. Conan still provisions all
    # three configurations regardless of the choice, so switching later needs
    # no further conan run.
    [ValidateSet("Debug", "Release", "RelWithDebInfo")]
    [string]$BuildType = "Debug"
)

# ValidateSet accepts any casing but passes the string through exactly as
# typed; normalise it so --config and the reported path match the real output
# directory name.
$BuildType = @{ debug = "Debug"; release = "Release"; relwithdebinfo = "RelWithDebInfo" }[$BuildType.ToLower()]

Write-Host "=========================================="
Write-Host "Build configuration: $BuildType"
Write-Host "=========================================="

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Source Qt utilities.
# No game uses Qt, but aether-qt (built unconditionally by
# module/aether/cmake/files.cmake) links Qt6::OpenGL, so Qt must be
# discoverable. Checked before conan so a missing qt-version.conf fails fast.
. (Join-Path $ScriptDir "qt-utils.ps1")

if (-not (Test-QtInstallation)) {
    exit 1
}

# Run conan.
# compiler.runtime=static links the MSVC runtime statically (/MT, /MTd) so the
# game executables don't depend on msvcp140.dll / vcruntime140*.dll.
# --build=missing rebuilds any dependency lacking a static-runtime binary in the
# local cache.
conan install . --output-folder=build --build=missing --settings=build_type=Release --settings=compiler.runtime=static
conan install . --output-folder=build --build=missing --settings=build_type=Debug --settings=compiler.runtime=static
conan install . --output-folder=build --build=missing --settings=build_type=RelWithDebInfo --settings=compiler.runtime=static

# Create build directory if it doesn't exist
if (-not (Test-Path -LiteralPath "build" -PathType Container)) {
    New-Item -ItemType Directory -Path "build" | Out-Null
}

# Navigate to build directory
Push-Location "build"
try {
    # Configure the project with CMake
    Show-QtInfo
    # The configure step stays configuration-agnostic: this is a multi-config
    # generator, so one project generation serves every configuration and only
    # `cmake --build --config` below picks which one is built.
    #
    # Aether's examples, tests, unused plugins and Qt editor are switched off:
    # this repo only needs the engine, the platformer + fpscam plugins and the
    # games.
    cmake .. -DCMAKE_TOOLCHAIN_FILE="conan_toolchain.cmake" -DCMAKE_PREFIX_PATH="$script:QtPath" -DCMAKE_MODULE_PATH="$script:QtPath/lib/cmake/Qt6Core" -DAETHER_BUILD_EXAMPLES=OFF -DAETHER_BUILD_TESTS=OFF -DAETHER_BUILD_ALL_PLUGINS=OFF -DBUILD_QT_EDITOR=OFF

    # Build the project
    cmake --build . --config $BuildType

    Write-Host "Build complete! $BuildType game executables are in build/$BuildType/."
    Write-Host "Run them from the repo root so assets/ and media/ resolve."
}
finally {
    Pop-Location
}
