# build.ps1 - Compile the BLE keyboard sketch for the Adafruit Feather ESP32-S3.
#
# Usage:   powershell -ExecutionPolicy Bypass -File scripts\build.ps1
#
# We use USBMode=hwcdc (Hardware CDC and JTAG) on purpose: on this native-USB
# board it gives a single, stable serial port (the USB-Serial/JTAG) for both the
# boot log and the serial->keyboard bridge. The default USB-OTG/TinyUSB mode made
# the COM port ambiguous and unreliable in testing.

$ErrorActionPreference = "Stop"

$Cli  = Join-Path $env:USERPROFILE "tools\arduino-cli.exe"
$Root = Split-Path $PSScriptRoot -Parent
$Sketch = Join-Path $Root "ble_keyboard"
$FQBN = "esp32:esp32:adafruit_feather_esp32s3_nopsram:USBMode=hwcdc"

if (-not (Test-Path $Cli)) { throw "arduino-cli not found. Run scripts\setup.ps1 first." }

Write-Host "Compiling $Sketch"
Write-Host "FQBN: $FQBN"
& $Cli compile --fqbn $FQBN $Sketch
Write-Host "`nBuild complete."
