# Shared Qt utilities for aether-platformer (PowerShell version)
#
# No game uses Qt, but the embedded engine always builds its aether-qt library
# (module/aether/cmake/files.cmake), which links Qt, so Qt must be discoverable
# for a full build.

# Directory where this script lives
$script:QtUtilsDir = Split-Path -Parent $MyInvocation.MyCommand.Path

# Qt version / path configuration -------------------------------------------
$script:QtSetupSuccess = $true
$script:RequiredQtVersion = ""
$script:QtPath = ""

$QtVersionFile = Join-Path $script:QtUtilsDir "qt-version.conf"

if (-not (Test-Path -LiteralPath $QtVersionFile -PathType Leaf)) {
    Write-Host "ERROR: Qt version configuration file '$QtVersionFile' not found."
    Write-Host ""
    Write-Host "Please create the file 'qt-version.conf' in the project root directory"
    Write-Host "and add your Qt version number (e.g., '6.9.3') as the only content."
    Write-Host ""
    Write-Host "Example:"
    Write-Host "  Set-Content qt-version.conf '6.9.3'"
    Write-Host ""
    Write-Host "Note: This file is ignored by git, so each developer can set their own Qt version."
    $script:QtSetupSuccess = $false
}
else {
    $script:RequiredQtVersion = (Get-Content -Raw -LiteralPath $QtVersionFile) -replace '\s', ''
    if ([string]::IsNullOrEmpty($script:RequiredQtVersion)) {
        Write-Host "ERROR: Qt version configuration file '$QtVersionFile' is empty."
        Write-Host "Please add your Qt version number (e.g., '6.9.3') to the file."
        $script:QtSetupSuccess = $false
    }
    else {
        $script:QtPath = "C:/Qt/$($script:RequiredQtVersion)/msvc2022_64"
    }
}

# Check if Qt installation exists and is valid
function Test-QtInstallation {
    if (-not $script:QtSetupSuccess) {
        return $false
    }

    if (-not (Test-Path -LiteralPath $script:QtPath -PathType Container)) {
        Write-Host "ERROR: Qt installation not found at: $($script:QtPath)"
        Write-Host ""
        Write-Host "Please install Qt $($script:RequiredQtVersion) with the following components:"
        Write-Host "  - Qt $($script:RequiredQtVersion) (MSVC 2022 64-bit)"
        Write-Host "  - Qt Creator (optional but recommended)"
        Write-Host ""
        Write-Host "You can download Qt from: https://www.qt.io/download"
        Write-Host "Make sure to install it to the default location: C:\Qt\$($script:RequiredQtVersion)\msvc2022_64"
        Write-Host ""
        Write-Host "Alternatively, if Qt is installed in a different location, update the QtPath variable in qt-utils.ps1"
        return $false
    }
    return $true
}

# Check if a specific Qt tool exists
function Test-QtTool {
    param(
        [string]$ToolPath,
        [string]$ToolName
    )

    if (-not (Test-Path -LiteralPath $ToolPath -PathType Leaf)) {
        Write-Host "ERROR: Qt tool '$ToolName' not found at: $ToolPath"
        Write-Host "Please ensure Qt $($script:RequiredQtVersion) is properly installed with all required tools."
        return $false
    }
    return $true
}

# Display the Qt path being used
function Show-QtInfo {
    Write-Host "Using Qt $($script:RequiredQtVersion) installation at: $($script:QtPath)"
}
