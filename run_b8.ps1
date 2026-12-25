$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

if (-not (Test-Path ".\build\vscode-debug\B8_ScoreChart.exe")) {
    & .\build.ps1
}

& .\build\vscode-debug\B8_ScoreChart.exe

