# Rover basics: design

Status: approved by Mark on 2026-12-31. Hardware facts and pins are in [hardware.md](../hardware.md).

## Why
Mark wants a rover that keeps growing new modes. This design replaces ELEGOO's software with our own small, safe base. "Follow a person" is the first big mode after it and gets its own design.

## Goals
- The five basics, rebuilt and improved: Standby, Drive, Line, Avoid, Follow (hand).
- One safety layer under every mode.
- A control page with live video, served by the rover, for phone and PC.
- A new mode can be added without touching the safety code or other modes.
- Claude can build, test, flash and read the rover with single commands.

## Not in this design
AI modes, room mapping, patrol, wireless updates, a phone app, or new hardware beyond the replacement distance sensor. A rear sensor comes later.

## This would be a failure if
- the car can move with a lost connection, a faulty sensor or a crashed board;
- adding a mode means editing the safety code;
- the setup needs manual clicking in an IDE.

## Decided by Mark
- Mode system; every mode avoids obstacles and bumps by default. Falls come later.
- Basics first, then person following, with detection running on the PC.
- Modern, functional, no bloat, and easy for Claude to use.

## Approaches
| | Trade-off |
|---|---|
| **A. PlatformIO, Uno on Arduino, camera on ESP-IDF (picked)** | One tool, pinned versions, tests. Most control over video and Wi-Fi, more code to write |
| B. PlatformIO, both on Arduino | Quickest start, less control on the camera board |
| C. Arduino CLI + ESP-IDF directly | Straight from each vendor, two setups. Our fallback if A fails |

## How it fits together
```
phone / PC browser --Wi-Fi--> camera board --serial--> Uno --> motors
                    <-video--              <-status--   ^ safety layer
```
- **Uno:** motors, sensors, safety layer, the five modes, remote and MODE button. It works without the camera board.
- **Camera board:** Wi-Fi, video, control page, and passing commands and status along. It never drives the motors directly.

### Safety layer
A mode only *requests* a movement. The safety layer decides what reaches the motors.

| Situation | Response |
|---|---|
| No fresh command in Drive for 300 ms | Stop |
| Obstacle ahead | Slow down with distance, then stop. Turning away is allowed |
| Distance sensor giving nonsense | Report a fault. Avoid and Follow refuse to run; other modes crawl |
| Bump, tilt or lifted | Stop until the driver lets go |
| Reversing | Slow and short, because the car is blind behind |
| Battery low | Warn, then refuse to drive |
| Uno program hangs | Hardware watchdog restarts it with the motors off |

- **Override:** in Drive only, holding a button allows crawling past a false alarm. It never bypasses the lost-connection stop.
- **Line mode:** black tape can look like a drop, so it uses its own rule: all three sensors dark for longer than a tape crossing means stop.
- "No echo" and "very close" are separate results. ELEGOO's code treats both as 0 cm.
- **Obstacle stops hold through confusing readings:** something moving close by can look like a faulty sensor, so the car stays stopped until the readings are clear again or the driver lets go.
- **Battery warning:** shown only over USB so far. The status light in milestone 5 will show it on the car.
- Distances, speeds and times are starting values, to be tuned on the car.
- **No drop protection yet** (Mark, 2026-12-31): the car stays on the floor, away from stairs and tables. Planned for later: stop when no floor is seen, back off briefly, and trust it only after a test on a low, padded edge.
- **Bumps are a backup, not the main protection:** at crawl speed a firm hit stops the car, but a hand stopped it in some tries and not in others (2027-01-01). Stopping before contact is the distance sensor's job.
- **Speed builds up gradually,** because a sudden start shakes the car as much as a bump. Slowing down and stopping are immediate.
- Lifting is noticed by the floor sensors: about 40 over a light floor, nearly 1000 in the air (measured 2026-12-31). The gyro can't tell a lift from normal movement.

### Link between the boards
Short messages with a checksum and sequence number; damaged ones are dropped. The message format is defined once and shared by both boards. The final speed is chosen by an error test on the real hardware.

**Before our code uses the link:** measure the Uno's 5 V signal at the 3.3 V camera board. If it is too high, add a small level shifter or two resistors.

### Wi-Fi and privacy
- Joins your home Wi-Fi. Without it, the rover opens its own password-protected network.
- Controlling it needs a pairing code. One person drives at a time; others can watch only after pairing.
- Wi-Fi passwords are stored on the rover, never in Git. Video stays on the local network.

## Tools
Versions checked on 2026-12-31. Everything is pinned.

| Tool | Version | For |
|---|---|---|
| PlatformIO Core | 6.2.0 | Build, test, flash both boards |
| espressif32 / ESP-IDF | 9.0.0 / 6.1.1 | Camera board |
| esp32-camera | 2.2.0 | Camera driver |
| atmelavr | 5.3.0 | Uno |
| uv / Python | 0.14.0 / 3.14.11 | Installs the Python tools from a lockfile. Python 3.15 waits for a `windows-curses` package, which the ESP-IDF setup installs |
| Zig | 0.17.1 | C++ compiler for the PC tests, from the same lockfile |

- Firmware in C++ with warnings treated as errors.
- The control page is one small strict-TypeScript page with no framework, built into the firmware.
- Other libraries are added only when needed, each with a reason.

## Repo
```
CLAUDE.md          commands, safety rules, hardware gotchas
firmware/uno/      Uno program
firmware/camera/   camera board program
firmware/shared/   message format and logic, testable on the PC
web/               control page
tools/rover/       command-line helper
docs/              hardware reference, designs, restore guide
```
ELEGOO's files and the backups stay out. Restore steps and checksums go in.

### Easy for Claude
- One helper, `uv run rover ...`: `check`, `build`, `flash uno`, `flash camera`, `status`, `sensors`, `stop`. It finds the right port itself and can print JSON.
- `check` runs everything that needs no hardware; GitHub runs the same checks.
- Commands that move the car need an explicit flag and a time limit. Claude asks before moving it.
- Flashing still needs the USB cable, and S1 on "upload" for the Uno.

## Testing
- Modes, safety rules and messages are plain logic, tested on the PC first, including replayed bad sensor data like today's.
- Then on the car with wheels raised, then on the floor.
- A mode is done when its tests pass **and** Mark has seen it work.

## Milestones
0. **Prove the setup:** repo, tools, checks; both boards run a trivial program; camera gives a picture; one trial restore of each backup.
1. **Safe base:** motors, sensors, safety layer, remote.
2. **Connection:** board link, Wi-Fi, control page with video, Drive mode.
3. **Line** mode.
4. **Avoid and Follow** modes (need the new distance sensor).
5. **Polish:** settings on the page, status light, guide. Then design person following.

## Risks
- PlatformIO with ESP-IDF 6.1.1 and this camera is untested by us: checked first, fallback C.
- The Uno has 2 KB RAM and 32 KB storage: sizes are checked on every build.

