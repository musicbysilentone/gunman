# GUNMAN installer for Windows – copies the VST3 and the sample library to their standard places.
# Run via Install-GUNMAN.bat (asks for administrator rights, needed for Program Files).
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$vst3Dir = Join-Path $env:CommonProgramFiles "VST3"
$libDir  = "C:\Users\Public\Documents\GUNMAN\Library"

Write-Host "Installing GUNMAN.vst3 -> $vst3Dir"
New-Item -ItemType Directory -Force $vst3Dir | Out-Null
if (Test-Path (Join-Path $vst3Dir "GUNMAN.vst3")) { Remove-Item -Recurse -Force (Join-Path $vst3Dir "GUNMAN.vst3") }
Copy-Item -Recurse (Join-Path $here "GUNMAN.vst3") $vst3Dir

Write-Host "Installing library -> $libDir (your files in User\ are kept)"
New-Item -ItemType Directory -Force $libDir | Out-Null
Get-ChildItem (Join-Path $here "Library") | Where-Object { $_.Name -ne "User" } | ForEach-Object {
    Copy-Item -Recurse -Force $_.FullName $libDir
}
New-Item -ItemType Directory -Force (Join-Path $libDir "User") | Out-Null

Write-Host ""
Write-Host "Done. Rescan plugins in your DAW and load GUNMAN (Instrument)."
Read-Host "Press Enter to close"
