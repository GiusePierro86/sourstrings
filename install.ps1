# Installs Sourstrings.vst3 into the system VST3 folder (asks for admin rights).
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$src = @("$here\Sourstrings.vst3", "$here\build\Sourstrings_artefacts\Release\VST3\Sourstrings.vst3") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $src) { Write-Error "Sourstrings.vst3 not found next to this script."; exit 1 }
$dest = "$env:CommonProgramFiles\VST3"
$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $isAdmin) {
    Start-Process powershell -Verb RunAs -Wait -ArgumentList "-NoProfile -ExecutionPolicy Bypass -File `"$($MyInvocation.MyCommand.Path)`""
    exit
}
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item $src $dest -Recurse -Force
Write-Host "Sourstrings installed to $dest\Sourstrings.vst3 - rescan plugins in your DAW." -ForegroundColor Magenta
Start-Sleep 3
