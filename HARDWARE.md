# Hardware

## Board: ESP32-S3 (N8 variant)

Detected via `esptool flash-id` on 2026-06-06.

### Chip
- **MCU:** ESP32-S3 (QFN56), revision **v0.2**
- **Cores:** Dual-core Xtensa LX7 @ 240 MHz, plus an LP (low-power) core
- **Crystal:** 40 MHz
- **Wireless:** Wi-Fi + Bluetooth 5 (LE)
- **USB:** Native USB-Serial/JTAG
- **MAC:** `f0:9e:9e:74:c9:b4`

### Flash
- **Size:** 8 MB (embedded)
- **Manufacturer:** GigaDevice (`c8`), device `4017` (GD25Q64)
- **Mode:** Quad SPI (4 data lines)
- **Voltage:** 3.3 V (set in eFuse)

### RAM (from ESP32-S3 datasheet)
- **Internal SRAM:** 512 KB
- **ROM:** 384 KB
- **PSRAM:** none (N8 = 8 MB flash, 0 MB PSRAM)

## Connection notes
- In the application firmware, the board enumerates with Adafruit's USB identity
  (**VID 239A / PID 8113**), typically as **COM5**.
- In the ROM download mode (hold **BOOT/IO0**, tap **RESET**, release BOOT), it
  enumerates with Espressif's native USB-Serial/JTAG identity
  (**VID 303A / PID 1001**), and may land on a different COM port (seen as **COM6**).
- A wedged USB-CDC port (error 31, "device not functioning") could not be cleared
  by a Windows PnP disable/enable cycle — it required a physical board reset. The
  wedge was in the app firmware's USB-CDC stack, not the hardware.

## Reading chip info
```powershell
python -m esptool --port <COMx> flash-id
```
