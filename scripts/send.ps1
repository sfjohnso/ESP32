# send.ps1 - Send a text message to the board over serial; it types the text to
# the paired phone as BLE keyboard keystrokes.
#
# Usage:
#   powershell -ExecutionPolicy Bypass -File scripts\send.ps1 -Port COM6 -Message "Hello from ESP32!"
#   powershell -ExecutionPolicy Bypass -File scripts\send.ps1 -Port COM6 -Message "search term" -NoEnter
#
# Notes:
#   * Open with DTR/RTS de-asserted. On this board the hardware USB-Serial/JTAG
#     uses DTR/RTS as reset lines, so asserting them resets the chip. Keeping them
#     false avoids resetting/wedging the port.
#   * The firmware presses Enter when it receives a newline (APPEND_ENTER_ON_NEWLINE
#     is true in the sketch). Use -NoEnter to omit the trailing newline.
#   * Make sure a text field is focused on the phone (e.g. the Notes app) so the
#     keystrokes land somewhere.

param(
    [Parameter(Mandatory = $true)] [string]$Port,
    [Parameter(Mandatory = $true)] [string]$Message,
    [switch]$NoEnter
)

$ErrorActionPreference = "Stop"

$payload = $Message
if (-not $NoEnter) { $payload += "`n" }

try {
    $p = New-Object System.IO.Ports.SerialPort($Port, 115200)
    $p.DtrEnable = $false
    $p.RtsEnable = $false
    $p.ReadTimeout = 1500
    $p.Open()
    Start-Sleep -Milliseconds 300
    $p.Write($payload)
    Start-Sleep -Milliseconds 500

    # Read back any acknowledgement the firmware prints (e.g. "[typed] N chars"
    # or "[skip] not connected ...").
    $out = ""
    $deadline = (Get-Date).AddSeconds(2)
    while ((Get-Date) -lt $deadline) {
        if ($p.BytesToRead -gt 0) { $out += $p.ReadExisting() }
        Start-Sleep -Milliseconds 100
    }
    $p.Close()
    if ($out.Trim()) { Write-Host "Board: $out" } else { Write-Host "Sent (no ack received)." }
} catch {
    Write-Host "FAILED: $($_.Exception.Message)"
    Write-Host "If this is error 31 / 'not functioning', press RESET on the board and retry."
}
