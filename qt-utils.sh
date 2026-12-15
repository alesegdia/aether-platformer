#!/bin/bash
# Shared Qt utilities for aether-platformer
#
# No game uses Qt, but the embedded engine always builds its aether-qt library
# (module/aether/cmake/files.cmake), which links Qt, so Qt must be discoverable
# for a full build.

# Function to get Qt version from configuration file
get_qt_version() {
    # Get the directory where this script is located
    local script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
    local version_file="$script_dir/qt-version.conf"
    
    local qt_version=$(cat "$version_file" | tr -d '[:space:]')
    
    if [ -z "$qt_version" ]; then
        echo "ERROR: Qt version configuration file '$version_file' is empty."
        echo "Please add your Qt version number (e.g., '6.9.3') to the file."
        return 1
    fi
    
    echo "$qt_version"
    return 0
}

# Qt version and path configuration
# Check if qt-version.conf exists first and show error immediately if not
QT_SETUP_SUCCESS=0
# Get the directory where this script is located
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
QT_VERSION_FILE="$SCRIPT_DIR/qt-version.conf"

if [ ! -f "$QT_VERSION_FILE" ]; then
    echo "ERROR: Qt version configuration file '$QT_VERSION_FILE' not found."
    echo ""
    echo "Please create the file 'qt-version.conf' in the project root directory"
    echo "and add your Qt version number (e.g., '6.9.3') as the only content."
    echo ""
    echo "Example:"
    echo "  echo '6.9.3' > qt-version.conf"
    echo ""
    echo "Note: This file is ignored by git, so each developer can set their own Qt version."
    QT_SETUP_SUCCESS=1
    REQUIRED_QT_VERSION=""
    QtPath=""
else
    REQUIRED_QT_VERSION=$(get_qt_version)
    if [ $? -ne 0 ]; then
        QT_SETUP_SUCCESS=1
        QtPath=""
    else
        QtPath="/c/Qt/${REQUIRED_QT_VERSION}/msvc2022_64"
    fi
fi

# Function to check if Qt installation exists and is valid
check_qt_installation() {
    # First check if Qt setup was successful during sourcing
    if [ $QT_SETUP_SUCCESS -ne 0 ]; then
        return 1
    fi
    
    if [ ! -d "$QtPath" ]; then
        echo "ERROR: Qt installation not found at: $QtPath"
        echo ""
        echo "Please install Qt ${REQUIRED_QT_VERSION} with the following components:"
        echo "  - Qt ${REQUIRED_QT_VERSION} (MSVC 2022 64-bit)"
        echo "  - Qt Creator (optional but recommended)"
        echo ""
        echo "You can download Qt from: https://www.qt.io/download"
        echo "Make sure to install it to the default location: C:\\Qt\\${REQUIRED_QT_VERSION}\\msvc2022_64"
        echo ""
        echo "Alternatively, if Qt is installed in a different location, update the QtPath variable in qt-utils.sh"
        return 1
    fi
    return 0
}

# Function to check if a specific Qt tool exists
check_qt_tool() {
    local tool_path="$1"
    local tool_name="$2"
    
    if [ ! -f "$tool_path" ]; then
        echo "ERROR: Qt tool '$tool_name' not found at: $tool_path"
        echo "Please ensure Qt ${REQUIRED_QT_VERSION} is properly installed with all required tools."
        return 1
    fi
    return 0
}

# Function to display Qt path being used
show_qt_info() {
    echo "Using Qt ${REQUIRED_QT_VERSION} installation at: $QtPath"
}
