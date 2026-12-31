# Going back to the factory software

The factory images are ELEGOO's software and may hold private settings, so they are **not in this repo**. Keep your own copies in two places.

| Image | SHA-256 |
|---|---|
| `uno-factory-flash-32k.bin` | `7501f89280e07d79a7a8ebac01aec3451c839feb25025077df27a9c6f4b573dd` |
| `esp32s3-factory-flash-8m.bin` | `ef1032666ae73fcc579be0076dd7cdae961168d8e9c74ec20a6bed09fdec5774` |

Both were restored to the car on 2026-12-31, and each chip then matched its image exactly. Only restore them to the car they came from.

**First:** battery off, wheels raised, hands clear, checksums verified. The factory software starts as soon as it is restored.

Run the commands from the repo root in Git Bash. Replace `<port>` and `<backup>`.

## Uno
USB cable, S1 on "upload". The last 512 bytes of the image are the bootloader. It can't replace itself and our programs never change it, so cut it off first:
```
head -c 32256 <backup>/uno-factory-flash-32k.bin > uno-factory-program.bin
A=~/.platformio/packages/tool-avrdude
$A/avrdude -C $A/avrdude.conf -c arduino -p m328p -P <port> -b 115200 -U flash:w:uno-factory-program.bin:r
```
PlatformIO installs this avrdude (6.3) with the first Uno build. The settings in the Uno's EEPROM are not in the backup, so our programs must not write to it.

## Camera board
USB-A to USB-C cable. The second command compares the whole chip with the image, before the factory software can change its settings:
```
uv run esptool --chip esp32s3 --port <port> --after no-reset write-flash 0x0 <backup>/esp32s3-factory-flash-8m.bin
uv run esptool --chip esp32s3 --port <port> verify-flash 0x0 <backup>/esp32s3-factory-flash-8m.bin
```
