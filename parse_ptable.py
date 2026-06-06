import struct, sys

TYPES = {0x00: "app", 0x01: "data"}
SUBTYPES = {
    (0x00, 0x00): "factory",
    (0x00, 0x10): "ota_0", (0x00, 0x11): "ota_1",
    (0x00, 0x20): "test",
    (0x01, 0x00): "ota (otadata)",
    (0x01, 0x01): "phy",
    (0x01, 0x02): "nvs",
    (0x01, 0x03): "coredump",
    (0x01, 0x04): "nvs_keys",
    (0x01, 0x05): "efuse",
    (0x01, 0x06): "undefined",
    (0x01, 0x80): "esphttpd",
    (0x01, 0x81): "fat",
    (0x01, 0x82): "spiffs",
    (0x01, 0x83): "littlefs",
}

data = open("ptable.bin", "rb").read()
print(f"{'Label':<18}{'Type':<6}{'SubType':<16}{'Offset':<12}{'Size':<12}")
print("-" * 64)
for i in range(0, len(data), 32):
    entry = data[i:i+32]
    if len(entry) < 32:
        break
    magic = entry[0:2]
    if magic == b"\xeb\xeb" or magic == b"\xff\xff":
        continue  # md5 entry or empty
    if magic != b"\xaa\x50":
        continue
    t, st = entry[2], entry[3]
    offset, size = struct.unpack("<II", entry[4:12])
    label = entry[12:28].split(b"\x00")[0].decode("ascii", "replace")
    tname = TYPES.get(t, f"0x{t:02x}")
    stname = SUBTYPES.get((t, st), f"0x{st:02x}")
    print(f"{label:<18}{tname:<6}{stname:<16}0x{offset:08x}  0x{size:08x} ({size//1024} KB)")
