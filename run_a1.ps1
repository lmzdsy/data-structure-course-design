$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

if (-not (Test-Path ".\build\vscode-debug\A1_ParkingManagement.exe")) {
    & .\build.ps1
}

& .\build\vscode-debug\A1_ParkingManagement.exe

