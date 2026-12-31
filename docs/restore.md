# Going back to the factory software

The factory images are ELEGOO's software and may hold private settings, so they are **not in this repo**. Keep your own copies in two places.

> These commands haven't been tried yet. A trial restore is part of milestone 0.

| Image | SHA-256 |
|---|---|
| `uno-factory-flash-32k.bin` | `7501f89280e07d79a7a8ebac01aec3451c839feb25025077df27a9c6f4b573dd` |
| `esp32s3-factory-flash-8m.bin` | `ef1032666ae73fcc579be0076dd7cdae961168d8e9c74ec20a6bed09fdec5774` |

Both were verified against the chips on 2026-12-31. Only restore them to the car they came from. Switch the battery off first.

**Uno** (S1 on "upload", avrdude 8.3):
```
avrdude -c arduino -p m328p -P <port> -b 115200 -U flash:w:uno-factory-flash-32k.bin:r
```

**Camera board** (USB-A to USB-C cable, esptool 5.7.0):
```
esptool --chip esp32s3 --port <port> write-flash 0x0 esp32s3-factory-flash-8m.bin
```
