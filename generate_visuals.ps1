param(
    [ValidateSet("All", "A1", "B8")]
    [string]$Only = "All"
)

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

function Find-Executable {
    param([string]$Name)

    $candidates = @(
        ".\build\vscode-debug\$Name.exe",
        ".\build\Debug\$Name.exe",
        ".\build\$Name.exe"
    )
    foreach ($candidate in $candidates) {
        if (Test-Path $candidate) {
            return (Resolve-Path $candidate).Path
        }
    }
    return $null
}

New-Item -ItemType Directory -Force ".\visuals" | Out-Null

$a1Executable = Find-Executable "A1_ParkingManagement"
$b8Executable = Find-Executable "B8_ScoreChart"

if (($Only -eq "All" -or $Only -eq "A1") -and -not $a1Executable) {
    throw "A1_ParkingManagement.exe was not found. Build the project first."
}
if (($Only -eq "All" -or $Only -eq "B8") -and -not $b8Executable) {
    throw "B8_ScoreChart.exe was not found. Build the project first."
}

if ($Only -eq "All" -or $Only -eq "A1") {
    $a1Input = "9`n10`n11`n14`nvisuals\a1_visual.html`n0`n"
    $a1Output = $a1Input | & $a1Executable
    if ($LASTEXITCODE -ne 0) {
        throw "A-1 program failed."
    }
    Write-Host "A-1 visual generated: visuals\a1_visual.html" -ForegroundColor Green
}

if ($Only -eq "All" -or $Only -eq "B8") {
    $b8Input = "11`n7`n8`n9`n13`nvisuals\b8_visual.html`n0`n"
    $b8Output = $b8Input | & $b8Executable
    if ($LASTEXITCODE -ne 0) {
        throw "B-8 program failed."
    }
    Write-Host "B-8 visual generated: visuals\b8_visual.html" -ForegroundColor Green
}

Write-Host ""
Write-Host "Done. Open the HTML files with Edge or Chrome." -ForegroundColor Cyan

