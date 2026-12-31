# elegoo-rover-firmware

Custom software for the ELEGOO Smart Robot Car Kit V4.0 (Arduino Uno + ESP32-S3 camera), built around a safety layer and a set of modes that keeps growing.

**Status:** milestone 0 is done: both boards run small test programs and the camera sends pictures. Nothing drives yet.

- **First:** a safe base, a control page with live video, and the basic modes: drive, line, avoid and follow.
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

## Docs
- [Design for the basics](docs/design/basics.md)
- [Hardware reference](docs/hardware.md)
- [Going back to the factory software](docs/restore.md)

This is an independent hobby project, not affiliated with ELEGOO. It contains no ELEGOO code.

## License
[MIT](LICENSE)
