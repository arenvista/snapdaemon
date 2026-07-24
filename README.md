# SnapDaemon

    [![CI](https://github.com/arenvista/snapdaemon/actions/workflows/ci.yml/badge.svg)](https://github.com/arenvista/snapdaemon/actions/workflows/ci.yml)
    [![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

**SnapDaemon** is a lightweight, low-latency Linux daemon that brings hardware-agnostic "Snap Tap" (SOCD — Simultaneous Opposing Cardinal Directions) resolution to any keyboard.

It works by intercepting your physical keyboard input and re-emitting it through a virtual `uinput` device. When two opposing keys in the same group are held at once, SnapDaemon always favors whichever one was pressed most recently, then seamlessly falls back to the other key the moment it's released — so rapid alternating presses (like counter-strafing in FPS games) always register cleanly.

```
You:            hold A ............ press D (A still held) ... release D ......
Game sees:      A down ............ A up, D down ............. D up, A down ...
```

## Contents

    - [Features](#features)
    - [Prerequisites](#prerequisites)
    - [Building](#building)
    - [Configuration](#configuration)
    - [Usage](#usage)
    - [Running as a service](#running-as-a-service)
    - [Daemon Controls (Signals)](#daemon-controls-signals)
    - [Troubleshooting](#troubleshooting)
    - [License](#license)

## Features

- **True Snap Tap / SOCD resolution** — always prioritizes the most recently pressed key, and instantly resumes an earlier key on release. Groups may contain more than two keys.
- **Hardware agnostic** — works with any keyboard Linux recognizes.
- **Low latency** — plain C++17 talking directly to the Linux input subsystem (`/dev/input/eventX`).
- **Human-readable config** — bind keys by name (`A`, `D`, `SPACE`, `LCTRL`, `LEFT`, …) or by raw evdev code.
- **Hot-reloadable config** — change your key groups on the fly with `SIGHUP`; a broken edit is rejected and the running config is kept.
- **Toggleable pass-through** — pause and resume interception instantly via `SIGUSR1`.
- **Single-instance protection** — a flock'd PID file guards against duplicate instances that could otherwise cause input loops.

## Prerequisites

- A Linux environment.
- A C++ compiler supporting C++17 or later (`g++` or `clang++`).
- CMake 3.10+.
- Permission to read raw input devices and write `/dev/uinput` — either run as root, or set up the unprivileged path described under [Running as a service](#running-as-a-service).

## Building

```bash
git clone https://github.com/arenvista/snapdaemon.git
cd snapdaemon
cmake -S . -B build
cmake --build build
```

This produces the `snapdaemon` binary in `build/` and a `test_snaptap` unit-test binary. Run the tests with:

```bash
ctest --test-dir build --output-on-failure
```

## Configuration

SnapDaemon reads a `config.cfg` that defines which keys are grouped for SOCD resolution. Any keys in the same `[Group]` mutually exclude one another via the Snap Tap logic above.

Keys may be given by **name** or by **raw Linux evdev code**:

```ini
# Left / right strafe group
	[Group]
key1=A
key2=D

# Forward / backward group
	[Group]
key1=W
key2=S
```

Supported names include letters (`A`–`Z`), arrows (`LEFT`/`RIGHT`/`UP`/`DOWN`), modifiers (`LCTRL`/`RCTRL`/`LSHIFT`/`RSHIFT`/`LALT`/`RALT`), and `SPACE`, `ENTER`, `TAB`, `ESC`, `BACKSPACE`. An optional `KEY_` prefix is accepted (`KEY_A` == `A`). Any key not covered by name can be given as a raw code instead (see `/usr/include/linux/input-event-codes.h`, or run `evtest`).

> **Note:** a purely numeric value is always interpreted as a raw evdev code, not a key name — so for the top-row digit keys use their evdev codes (`1` key = code `2`, … `9` = code `10`, `0` = code `11`).

**Config search order** (first match wins) when `--config` is not given:

1. `$XDG_CONFIG_HOME/snapdaemon/config.cfg` (or `~/.config/snapdaemon/config.cfg`)
2. `/etc/snapdaemon/config.cfg`
3. `./config.cfg`

If none exists, SnapDaemon writes a default config to the per-user path on first run.

## Usage

### 1. Find your keyboard

```bash
sudo ./build/snapdaemon --list
```

This prints each keyboard's `/dev/input/eventN` path and name.

### 2. Run SnapDaemon

Pass the device as a path, or as a substring of its name:

```bash
sudo ./build/snapdaemon --device /dev/input/event4
# or
sudo ./build/snapdaemon --device "Logitech"
```

A bare positional argument (`sudo ./build/snapdaemon /dev/input/event4`) is still accepted for compatibility. Run `snapdaemon --help` for all options (`--config`, `--verbose`, `--version`).

> Once running, SnapDaemon grabs your physical keyboard. Ungrouped keys pass straight through to the virtual device, while grouped keys are resolved through the Snap Tap logic.

## Running as a service

Configure with the `/usr` prefix and install (so the paths baked into the bundled
systemd unit line up — binary in `/usr/bin`, config in `/etc/snapdaemon`):

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
```

This installs the binary, an example config to `/etc/snapdaemon/`, a systemd unit, and a udev rule.

To run **without root**, the bundled udev rule places `/dev/uinput` in the `input` group so a dedicated user can access it:

```bash
sudo useradd --system --no-create-home --groups input snapdaemon
sudo udevadm control --reload-rules && sudo udevadm trigger
sudo cp packaging/snapdaemon.env.example /etc/snapdaemon/snapdaemon.env
sudoedit /etc/snapdaemon/snapdaemon.env   # set SNAPDAEMON_DEVICE
sudo systemctl enable --now snapdaemon
```

Logs go to the journal: `journalctl -u snapdaemon -f`.

## Daemon Controls (Signals)

| Effect               | Command                                             |
| -------------------- | --------------------------------------------------- |
| Graceful exit        | `Ctrl+C`, or `kill -INT <pid>` / `kill -TERM <pid>` |
| Reload configuration | `pkill -HUP snapdaemon`                             |
| Toggle pass-through  | `pkill -USR1 snapdaemon`                            |

The running PID is recorded in `/var/run/snapdaemon.pid`.

## Troubleshooting

- **"Unable to open /dev/uinput …"** — run with `sudo`, or set up the udev rule + `input` group as above.
- **"SnapDaemon is already running!"** — another instance holds the lock on `/var/run/snapdaemon.pid`. The lock is released automatically when the process exits; a stale file left by a crash is harmless (the lock, not the file, is what's checked).
- **Keyboard is completely unresponsive** — SnapDaemon grabbed your keyboard but the virtual device failed. From another TTY or SSH session, run `sudo pkill snapdaemon` to release the grab.

## License

SnapDaemon is released under the [MIT License](LICENSE). See the [CHANGELOG](CHANGELOG.md) for release history.
