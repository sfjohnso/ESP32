# flash.ps1 - Upload the compiled sketch to the board.
#
# Usage:   powershell -ExecutionPolicy Bypass -File scripts\flash.ps1 -Port COM6
#
# IMPORTANT - getting the board into bootloader mode:
#   The native-USB auto-reset is unreliable on this board. If upload fails with
#   "Could not open COMx ... PermissionError(13 ... not functioning)" (error 31),
#   put the board into the ROM bootloader MANUALLY:
#       1. Press and HOLD the BOOT button.
#       2. Press and release RESET (while still holding BOOT).
#       3. Release BOOT.
#   The board re-enumerates as the native USB-Serial/JTAG (VID 303A), usually on a
#   new COM number. Re-run this script with that -Port.

param(
    [Parameter(Mandatory = $true)]
    [string]$Port
)

$ErrorActionPreference = "Stop"

$Cli  = Join-Path $env:USERPROFILE "tools\arduino-cli.exe"
$Root = Split-Path $PSScriptRoot -Parent
$Sketch = Join-Path $Root "ble_keyboard"
$FQBN = "esp32:esp32:adafruit_feather_esp32s3_nopsram:USBMode=hwcdc"

if (-not (Test-Path $Cli)) { throw "arduino-cli not found. Run scripts\setup.ps1 first." }

Write-Host "Flashing $Sketch to $Port ..."
& $Cli upload -p $Port --fqbn $FQBN $Sketch
Write-Host "`nFlash complete. The board reboots into the BLE keyboard firmware."
Write-Host "Pair 'ESP32-S3 Keyboard' from your phone, then use scripts\send.ps1 to type."
