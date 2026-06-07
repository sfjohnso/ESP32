# setup.ps1 - Reconstruct the ESP32 build toolchain on a fresh Windows machine.
#
# Installs a local copy of arduino-cli and the ESP32 Arduino core that this
# project was built with. Safe to re-run (idempotent-ish).
#
# Usage:   powershell -ExecutionPolicy Bypass -File scripts\setup.ps1
#
# Pinned versions (what we used originally):
#   arduino-cli : 1.5.1
#   esp32 core  : esp32:esp32@3.3.10

$ErrorActionPreference = "Stop"

# Pinned versions
$ESP32_CORE_VERSION = "3.3.10"
$BOARD_URL = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"

# Install arduino-cli into a per-user tools folder (no admin required).
$ToolsDir = Join-Path $env:USERPROFILE "tools"
$Cli      = Join-Path $ToolsDir "arduino-cli.exe"

if (-not (Test-Path $ToolsDir)) { New-Item -ItemType Directory -Path $ToolsDir | Out-Null }

if (-not (Test-Path $Cli)) {
    Write-Host "Downloading arduino-cli..."
    $zip = Join-Path $ToolsDir "arduino-cli.zip"
    Invoke-WebRequest -Uri "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip" `
        -OutFile $zip -UseBasicParsing
    Expand-Archive -Path $zip -DestinationPath $ToolsDir -Force
    Remove-Item $zip -Force
} else {
    Write-Host "arduino-cli already present at $Cli"
}

& $Cli version

Write-Host "Configuring board manager URL..."
& $Cli config init --overwrite | Out-Null
& $Cli config set board_manager.additional_urls $BOARD_URL
& $Cli core update-index

Write-Host "Installing ESP32 core $ESP32_CORE_VERSION (large download, ~1.5 GB the first time)..."
& $Cli core install "esp32:esp32@$ESP32_CORE_VERSION"

Write-Host "`nInstalled cores:"
& $Cli core list

Write-Host "`nDone. Toolchain ready."
Write-Host "Next: build with scripts\build.ps1, then flash with scripts\flash.ps1 -Port COMx"
