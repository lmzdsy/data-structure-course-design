$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

if (-not (Test-Path ".\build\vscode-debug\Test_MemberA.exe")) {
    & .\build.ps1
}

ctest --preset vscode-mingw-debug --output-on-failure
if ($LASTEXITCODE -ne 0) {
    throw "Acceptance tests failed."
}

Write-Host ""
Write-Host "All six acceptance tests passed." -ForegroundColor Green

