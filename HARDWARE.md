# Hardware

## Board: Adafruit Feather ESP32-S3 (No PSRAM)

Identified 2026-06-06. The definitive ID comes from the USB bus-reported device
descriptor: **`Feather ESP32-S3 No PSRAM`** (Adafruit, USB **VID 0x239A /
PID 0x8113**, product 5323). Chip details detected via `esptool flash-id`.

### Board identification
- **USB descriptor** (`DEVPKEY_Device_BusReportedDeviceDesc`): `Feather ESP32-S3 No PSRAM`
- **Corroborating evidence:**
  - 8 MB flash, **no PSRAM** → matches the "No PSRAM" variant
  - **TinyUF2** bootloader + **TinyUSB** CDC → Adafruit firmware stack
  - I2C device at **0x36** → onboard **MAX17048** LiPo fuel gauge (standard on this board)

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

## On-chip peripherals (from eFuse summary)

All confirmed enabled / present via `espefuse summary`:

| Peripheral | State | Notes |
|------------|-------|-------|
| Wi-Fi 802.11 b/g/n | present | 2.4 GHz, on-chip RF |
| Bluetooth 5 (LE) | present | coexists with Wi-Fi |
| USB-Serial/JTAG | enabled | `DIS_USB_SERIAL_JTAG = False` |
| USB-OTG | enabled | `DIS_USB_OTG = False`, internal PHY for device |
| JTAG | enabled | routed via USB; `SOFT_DIS_JTAG`/`DIS_PAD_JTAG` not set |
| CAN / TWAI | enabled | `DIS_TWAI = False` |
| ADC1 & ADC2 | present | factory-calibrated (cal V1 in eFuse) |
| Temperature sensor | present | `TEMP_CALIB` burned |
| Dual-core LX7 | enabled | `DIS_APP_CPU = False`; + LP core |

> Note: eFuses only reveal *on-chip* blocks. External hardware wired to GPIOs
> (sensors, PDM/I2S microphone, display, etc.) is **not** detectable over
> serial/JTAG — that requires the firmware or the board schematic.

### Security posture (typical open dev board)
- Secure Boot: **disabled**
- Flash Encryption: **disabled** (`SPI_BOOT_CRYPT_CNT = 0`)
- Download mode: **enabled** (not locked)
- Key blocks 0–5: empty, purpose `USER` (no keys burned)
- `WR_DIS = 0` (nothing write-protected)

## Partition table (read from flash @ 0x8000)

| Label   | Type | SubType  | Offset     | Size     |
|---------|------|----------|------------|----------|
| nvs     | data | nvs      | 0x00009000 | 20 KB    |
| otadata | data | ota      | 0x0000e000 | 8 KB     |
| ota_0   | app  | ota_0    | 0x00010000 | 2048 KB  |
| ota_1   | app  | ota_1    | 0x00210000 | 2048 KB  |
| uf2     | app  | factory  | 0x00410000 | 256 KB   |
| ffat    | data | fat      | 0x00450000 | 3776 KB  |

The `uf2` factory partition + `ffat` FAT filesystem + dual OTA slots is the
signature of Adafruit's **TinyUF2 bootloader**. The currently flashed app is a
**custom Arduino-style sketch** (see I2C section), not CircuitPython.

## Microphone

**No onboard microphone.** The Adafruit Feather ESP32-S3 (No PSRAM, product 5323)
does not include a PDM/I2S microphone — its only onboard I2C peripheral is the
MAX17048 fuel gauge (at 0x36). For audio input, add an external mic:
- a **PDM mic** breakout wired to I2S clock/data GPIOs, or
- an **I2S MEMS mic** (e.g. SPH0645 / ICS-43434), optionally via the STEMMA QT /
  Qwiic I2C connector for an I2C-interfaced mic module.

## Attached I2C hardware (observed over serial)

The board is running a **custom Arduino-style sketch** (not CircuitPython — no
REPL/banner) that loops printing an I2C bus scan:

```
I2C scan: 0x36,
```

- **0x36** — the onboard **MAX17048 LiPoly battery monitor / fuel gauge**,
  confirmed by the board identification (it is built onto the Feather ESP32-S3).

> A **microphone is NOT visible on I2C** — PDM/I2S mics use dedicated data/clock
> GPIOs, not the I2C bus. See the Microphone section below for the conclusion.

### Serial-session caveat
The native USB-CDC port (COM5, Adafruit identity) allows **one clean serial
session per board reset**. Closing the port toggles DTR, which crashes the
firmware's USB-CDC stack and re-wedges the port (error 31). To capture more
serial output, physically reset the board again before each session.

## Connection notes
- In the application firmware, the board enumerates with Adafruit's USB identity
  (**VID 239A / PID 8113**), typically as **COM5**.
- In the ROM download mode (hold **BOOT/IO0**, tap **RESET**, release BOOT), it
  enumerates with Espressif's native USB-Serial/JTAG identity
  (**VID 303A / PID 1001**), and may land on a different COM port (seen as **COM6**).
- A wedged USB-CDC port (error 31, "device not functioning") could not be cleared
  by a Windows PnP disable/enable cycle — it required a physical board reset. The
  wedge was in the app firmware's USB-CDC stack, not the hardware.
- The board also exposes a USB **mass-storage volume** (seen as drive **D:**,
  FAT32, label `ESP`) — its TinyUF2/MSC filesystem. Windows could not enumerate
  files in the root; it was **left untouched (no writes)** to avoid corrupting the
  board's filesystem. The board identity was obtained from the USB descriptor
  instead, so reading this volume was unnecessary.

## Reading chip info
```powershell
# Chip type, flash size, MAC
python -m esptool --port <COMx> flash-id

# Full eFuse / peripheral / security summary
python -m espefuse --port <COMx> summary

# Dump + decode the partition table
python -m esptool --port <COMx> read-flash 0x8000 0xc00 ptable.bin
python parse_ptable.py
```

> Bulk flash reads over the native USB-Serial/JTAG can drop
> ("Packet content transfer stopped" / error 22) because esptool's RTS-based
> hard reset re-enumerates the USB device. Small reads (partition table) are
> reliable; for large dumps, prefer booting to app mode or use a stable session.
