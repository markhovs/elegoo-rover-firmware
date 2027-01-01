# elegoo-rover-firmware

Custom software for the ELEGOO Smart Robot Car Kit V4.0 (Arduino Uno + ESP32-S3 camera), built around a safety layer and a set of modes that keeps growing.

**Status:** milestone 1 is done: the car drives with the ELEGOO remote, and a safety layer on the Uno decides every movement. Stopping for obstacles is tested on the PC but not yet on the car, because the distance sensor is being replaced.

- **Next:** a control page with live video, and the basic modes: drive, line, avoid and follow.
- **Then:** following a person, with detection running on a PC on the local network.

## Getting started
Install [uv](https://docs.astral.sh/uv/) 0.14.0, then:
```
uv run rover check          # lint, types, tests and both builds; needs no hardware
uv run rover flash uno      # or camera
uv run rover status uno     # or camera
uv run rover snapshot       # save a picture to snapshots/
```
The first run downloads the compilers and takes several minutes. Add `--json` right after `rover` for output that scripts can read.

## Driving
Keep the car on the floor, away from stairs and tables: it can't see drops yet.

- **Remote:** hold an arrow to drive, let go to stop. OK also stops, and so does the MODE button on the car.
- **Battery:** under 7.0 V, `rover sensors` shows `battery: warn`. Under 6.6 V the car refuses to drive. A warning light comes later.
- **After a bump, tilt, lift or the MODE button** it stays stopped until you let go and press again.
- **Without a working distance sensor** it only crawls, and it won't stop for what's in front of it.
- **Over USB:** `uv run rover sensors` shows what the car sees and why it stopped. `uv run rover drive` needs `--allow-movement`.

## Docs
- [Design for the basics](docs/design/basics.md)
- [Hardware reference](docs/hardware.md)
- [Going back to the factory software](docs/restore.md)

This is an independent hobby project, not affiliated with ELEGOO. It contains no ELEGOO code.

## License
[MIT](LICENSE)
