# Rover firmware

Custom software for an ELEGOO Smart Robot Car V4.0. Read `docs/design/basics.md` (approved design) and `docs/hardware.md` (pins and gotchas) before changing anything.

## State
Milestone 1, the safe base, is done: the car drives with the remote through the safety layer, on the floor at crawl speed. Not proven on the car: obstacle stopping and driving above crawl speed, which need the new distance sensor. Measure the bump limit again then. Next: plan milestone 2, the connection. Update this section when a milestone is finished.

## Commands
- `uv run rover check`: everything that needs no hardware. Run it before each commit; GitHub runs the same.
- `uv run rover build`, `flash uno|camera`, `status uno|camera`, `snapshot`, `sensors`, `stop`. `drive` moves the car and needs `--allow-movement`. `--json` goes right after `rover`.
- One firmware test: `uv run pio test -d firmware/shared -f test_line`.
- Pictures in `snapshots/` show the home. Never commit them.
- Python stays on 3.14 until `windows-curses` supports 3.15.

## Safety rules
- Ask Mark before running anything that can move the car. Wheels raised for first tests.
- Modes only request movement; the safety layer on the Uno decides. Never bypass it.
- Soft or slow contact isn't always noticed as a bump, and then the car keeps pushing. Someone must be ready to stop it.
- No drop protection yet: only drive on the floor, away from stairs and tables.
- Before flashing: battery off, factory backup present, and the right board on the right port.

## Hardware work
- Mark handles cables, S1 and the battery. Give short numbered steps and say what they should see.
- Uno: USB, S1 on "upload". Camera board: USB-A to USB-C data cable.
- Shows up on USB as: Uno `1A86:7523`, camera board `303A:1001`. Port numbers can change.

## Public repo
- Never commit ELEGOO files, factory backups, Wi-Fi details, pairing codes, device addresses or photos of the home.
- Local paths go in `CLAUDE.local.md`, which Git ignores.
