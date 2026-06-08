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
    $p.ReadTimeout = 1000
    $p.Open()

    # Opening the native USB-Serial/JTAG port can trigger a chip reset
    # (rst:0x15 USB_UART_CHIP_RESET), which briefly drops the BLE link. Wait for
    # the board to reboot and the phone to auto-reconnect before sending, so the
    # text isn't skipped with "[skip] not connected".
    Start-Sleep -Seconds 5
    $p.DiscardInBuffer()

    $result = "no ack"
    for ($try = 1; $try -le 3; $try++) {
        $p.Write($payload)
        $ack = ""
        $deadline = (Get-Date).AddSeconds(3)
        while ((Get-Date) -lt $deadline) {
            if ($p.BytesToRead -gt 0) { $ack += $p.ReadExisting() }
            Start-Sleep -Milliseconds 100
        }
        if ($ack -match '\[typed\]') { $result = "OK (try $try): $($ack.Trim())"; break }
        elseif ($ack -match '\[skip\]') { $result = "not connected (try $try); waiting to reconnect..."; Start-Sleep -Seconds 3 }
        else { $result = "no ack (try $try)"; Start-Sleep -Seconds 2 }
    }
    $p.Close()
    Write-Host $result
} catch {
    Write-Host "FAILED: $($_.Exception.Message)"
    Write-Host "If this is error 31 / 'not functioning', press RESET on the board and retry."
}
