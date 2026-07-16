# SnapDaemon

**SnapDaemon** is a lightweight, low-latency Linux daemon that brings hardware-agnostic "Snap Tap" (SOCD — Simultaneous Opposing Cardinal Directions) resolution to any keyboard.

It works by intercepting your physical keyboard input and re-emitting it through a virtual `uinput` device. When two opposing keys in the same group are held at once, SnapDaemon always favors whichever one was pressed most recently, then seamlessly falls back to the other key the moment it's released — so rapid alternating presses (like counter-strafing in FPS games) always register cleanly.

## Contents

- [Features](#features)
- [Prerequisites](#prerequisites)
- [Building](#building)
- [Configuration](#configuration)
- [Usage](#usage)
- [Daemon Controls (Signals)](#daemon-controls-signals)
- [Troubleshooting](#troubleshooting)

## Features

- **True Snap Tap / SOCD resolution** — always prioritizes the most recently pressed key, and instantly resumes the previous key on release. No more dead-zoning.
- **Hardware agnostic** — works with any keyboard Linux recognizes.
- **Low latency** — written in plain C++ and talks directly to the Linux input subsystem (`/dev/input/eventX`).
- **Hot-reloadable config** — change your key groups on the fly, no daemon restart needed.
- **Toggleable lock state** — pause and resume interception instantly via signals.
- **Single-instance protection** — guards against accidental duplicate instances, which could otherwise cause input loops.

## Prerequisites

To build and run SnapDaemon, you'll need:

- A Linux environment.
- Root privileges (needed to read raw input devices and create virtual `uinput` devices).
- A C++ compiler that supports C++17 or later (`g++` or `clang++` both work fine).

## Building

Clone the repository, then compile the source with your preferred toolchain.

### Using CMake

```bash
mkdir -p build && cd build
cmake ..
make
```

### Using g++

```bash
# Compile the project directly
g++ src/main.cpp src/keyboard.cpp src/daemon.cpp -o snapkey -O3
```

## Configuration

SnapDaemon reads a `config.cfg` file to figure out which keys should be grouped together for SOCD resolution. Any keys placed in the same `[Group]` will mutually exclude one another according to the Snap Tap logic described above.

Create a `config.cfg` file next to the executable, using standard Linux keycodes:

```ini
# Left / right strafe group
[Group]
key1=30  # KEY_A
key2=32  # KEY_D

# Forward / backward group (optional)
[Group]
key1=17  # KEY_W
key2=31  # KEY_S
```

> **Tip:** Not sure of a key's code? Run `evtest` to find it interactively, or look it up directly in `/usr/include/linux/input-event-codes.h`.

## Usage

### 1. Find your keyboard device

Locate the `/dev/input/eventX` file for your keyboard using `evtest`:

```bash
sudo evtest
```

Note the event number listed for your primary keyboard (for example, `/dev/input/event4`).

### 2. Run SnapDaemon

Start the daemon as root, passing in the target device:

```bash
sudo ./snapkey /dev/input/event4
```

> Once running, SnapDaemon grabs your physical keyboard. Ungrouped keys pass straight through to the virtual device as usual, while grouped keys are intercepted and resolved through the Snap Tap logic.

## Daemon Controls (Signals)

SnapDaemon runs in the background and responds to a few standard Linux signals:

| Signal | Command | Effect |
|---|---|---|
| Graceful exit | `sudo kill -SIGINT <pid>` or `Ctrl+C` | Releases the physical keyboard, tears down the virtual device, and exits cleanly. |
| Reload configuration | `sudo kill -SIGHUP <pid>` | Reloads `config.cfg` on the spot — change your binds without interrupting your session. |
| Toggle lock state | `sudo kill -SIGUSR1 <pid>` | Temporarily disables Snap Tap logic, so keys behave normally until you toggle it back on. |

## Troubleshooting

- **"Unable to open /dev/uinput. Are you root?"** — Run the executable with `sudo`.
- **"SnapDaemon is already running!"** — SnapDaemon found an existing PID file at `/var/run/snapkey.pid`. If the previous instance crashed instead of exiting cleanly, remove it manually: `sudo rm /var/run/snapkey.pid`.
- **Keyboard is completely unresponsive** — SnapDaemon grabbed your keyboard but failed to create the virtual device. From another TTY or SSH session, run `sudo killall snapkey` to kill the process and release the grab.
