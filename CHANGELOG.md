# Changelog

All notable changes to this project are documented here. The format is loosely
based on [Keep a Changelog](https://keepachangelog.com/).

    ## [Unreleased]

### Added

- CLI options: `--device`/`-d`, `--config`/`-c`, `--list`/`-l`, `--verbose`/`-v`,
  `--version`/`-V`, `--help`/`-h` (a bare positional device argument still works).
- Keyboard discovery: `--list` enumerates keyboards, and `--device` accepts a
  device-name substring in addition to a `/dev/input/eventN` path.
- Key names in config (`A`, `D`, `SPACE`, `LCTRL`, `LEFT`, …, with optional
  `KEY_` prefix) alongside raw evdev codes.
- Config search path: `$XDG_CONFIG_HOME` → `/etc/snapdaemon` → `./config.cfg`,
  with a real default config written on first run.
- Support for groups with more than two keys, via a per-group press-order stack.
- Unit tests for the SOCD core (`tests/test_snaptap.cpp`) wired into CTest.
- GitHub Actions CI (GCC + Clang, `-Werror`, CTest, clang-format check) and a
  `.clang-format`.
- Packaging: systemd unit, udev rule for unprivileged `/dev/uinput` access, and
  a CMake `install` target.
- Leveled logging (`[Error]`/`[Warn]`/`[Info]`/`[Debug]`) to stderr/journald.

### Fixed

- Signal handlers are now async-signal-safe (they only set flags; logging and
  config reloads happen in the main loop).
- Single-instance check now records the PID, checks `open`/`flock` errors, and
  keeps the lock fd for the process lifetime; the PID file is cleaned up on exit.
- Config reload (`SIGHUP`) now validates the new file and keeps the previous
  configuration if the reload fails.
- `write()`/`ioctl()` return values are checked and failures are logged.
- Removed a redundant `EV_SYN` emitted per key event.
- The blocking input read now handles `EINTR` instead of exiting on any signal.
- Completed the SnapKey → SnapDaemon rename (binary, PID file, virtual device
  name, and log messages).

### Changed

- Refactored the SOCD logic into a testable `SnapTap` core decoupled from device
  I/O; config parsing moved out of the regex-based parser into `config.cpp`.
- Replaced the misleading Windows virtual-key-code table in `config.cfg` with
  Linux evdev guidance.
- Build now produces a `snapcore` static library shared by the daemon and tests.

### Removed

- Committed `build/` artifacts are no longer tracked; `.gitignore` updated.
