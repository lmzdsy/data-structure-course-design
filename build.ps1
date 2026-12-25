param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug"
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "cmake was not found. Add CMake to PATH first."
}

$preset = if ($Configuration -eq "Release") {
    "vscode-mingw-release"
} else {
    "vscode-mingw-debug"
}

# A running GUI server keeps CourseDesignGUI.exe locked on Windows.
# Stop the previous instance before rebuilding the executable.
Get-Process CourseDesignGUI -ErrorAction SilentlyContinue | Stop-Process -Force

cmake --preset $preset
if ($LASTEXITCODE -ne 0) {
    throw "CMake configure failed."
}

cmake --build --preset $preset
if ($LASTEXITCODE -ne 0) {
    throw "CMake build failed."
}

ctest --preset $preset
if ($LASTEXITCODE -ne 0) {
    throw "Tests failed."
}

Write-Host ""
Write-Host "Build completed." -ForegroundColor Green
Write-Host "A-1: build/vscode-$($Configuration.ToLower())/A1_ParkingManagement.exe"
Write-Host "B-8: build/vscode-$($Configuration.ToLower())/B8_ScoreChart.exe"


