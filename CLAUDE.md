# Rover firmware

Custom software for an ELEGOO Smart Robot Car V4.0. Read `docs/design/basics.md` (approved design) and `docs/hardware.md` (pins and gotchas) before changing anything.

## State
Design approved, no firmware yet. Next: write the implementation plan for milestone 0, then build milestone by milestone. Update this section when a milestone is finished.

## Safety rules
- Ask Mark before running anything that can move the car. Wheels raised for first tests.
- Modes only request movement; the safety layer on the Uno decides. Never bypass it.
- Before flashing: battery off, factory backup present, and the right board on the right port.

## Hardware work
- Mark handles cables, S1 and the battery. Give short numbered steps and say what they should see.
- Uno: USB, S1 on "upload". Camera board: USB-A to USB-C data cable.
- Shows up on USB as: Uno `1A86:7523`, camera board `303A:1001`. Port numbers can change.

## Public repo
- Never commit ELEGOO files, factory backups, Wi-Fi details, pairing codes, device addresses or photos of the home.
- Local paths go in `CLAUDE.local.md`, which Git ignores.
