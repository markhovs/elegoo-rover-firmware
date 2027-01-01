# Hardware reference

Read from the boards, ELEGOO's schematics and its stock code, for a kit with the TB6612 motor driver, MPU6050 gyro and ESP32-S3 camera board. Other V4.0 kits use different parts.

## Boards
| Part | Details |
|---|---|
| Main board | ELEGOO Uno R3 "Car V2.0", ATmega328P: 32 KB flash, 2 KB RAM, CH340 USB |
| Shield | SmartCar-Shield-V1.1 |
| Motor driver | TB6612FNG. Both motors on a side share a channel. No wheel encoders |
| Gyro | MPU6050 on a GY-521-style board. Check its ID: `getDeviceID()` returns 52 (0x34) |
| Line sensor | 3 channels, facing the floor |
| Distance sensor | HC-SR04, 5 V, on the servo head |
| Camera board | ESP32S3-Camera-V1.0: ESP32-S3-WROOM-1 N8R8 (8 MB flash, 8 MB octal PSRAM), OV2640, native USB-C |

## Uno pins
| Function | Pin |
|---|---|
| Motor PWM | D5 right, D6 left |
| Motor direction | D7 right, D8 left |
| Motor standby | D3 |
| Head servo | D10 (second servo port: D11, unused) |
| Distance sensor | TRIG D13, ECHO D12 |
| Line sensors | A2 left, A1 middle, A0 right |
| Battery | A3, through a 10K / 1.5K divider from Vin |
| RGB light (WS2812) | D4 |
| IR receiver | D9 |
| MODE button | D2 |
| Gyro (I2C) | A4 SDA, A5 SCL |

Motor sockets: M1 left front, M2 right front, M3 right rear, M4 left rear.

## Camera board pins
Same camera pins as `CAMERA_MODEL_ESP32S3_EYE`.

| Function | GPIO |
|---|---|
| XCLK / PCLK / VSYNC / HREF | 15 / 13 / 6 / 7 |
| SDA / SCL | 4 / 5 |
| Y2 to Y9 | 11, 9, 8, 10, 12, 18, 17, 16 |
| Serial to Uno | RX 3, TX 40 |
| Status LED | 46, active low |
| BOOT button | 0 |

## Things to know
- **S1 switch:** "upload" to use the Uno over USB, "cam" to let the camera board send to the Uno.
- **USB-C:** the camera board has no CC resistors, so a C-to-C cable gives no power. Use a USB-A to USB-C data cable.
- **Serial lines:** on the camera board, closing the port with DTR and RTS on restarts it. The first picture after a start is dark. `rover` keeps both lines off.
- **Unmeasured:** the schematics show the Uno's 5 V TX going straight into the 3.3 V GPIO3. Measure it before our firmware uses the link.
- **Uno EEPROM** can't be read through the bootloader: avrdude returns program memory instead, without an error.
- **Distance sensor (2026-12-31):** the original returns random values, mostly 0 to 20 cm, with two different cables. Replacement ordered. Retest with a flat object at 30 cm.
- **Reversing is blind,** and black tape or dark floors look like a drop to the line sensor.
- **RAM in use:** `rover status uno` shows how much was never used: at least 1,360 of 2,048 bytes so far.
- **Watchdog:** works with this car's bootloader (optiboot 4.4). A program hung on purpose while driving restarted with the motors off, in about 0.2 s.
- **Battery off:** with only USB connected, the battery reads about 4.8 V.
- **Remote keys:** up 0x46, back 0x15, left 0x44, right 0x43, OK 0x40, NEC address 0.

## Measured on the car
Sideways shock in gyro units, where 8192 is 1 g:

| Situation | Highest shock |
|---|---|
| Light taps, standing | 2,732 |
| Sudden start, without building up speed | 5,408 |
| Crawling over the floor, with gradual starts | 4,497 |
| Hits that stopped the car at crawl speed | 5,573 to 8,853 |

The limit is 5,000. It was only measured at crawl speed, so measure again before driving faster.
