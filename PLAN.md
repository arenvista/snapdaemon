# SnapDaemon Improvement Plan

SnapDaemon is a Linux Snap Tap / SOCD daemon: it grabs a physical keyboard via evdev
(`EVIOCGRAB`) and re-emits events through a virtual uinput device, resolving opposing
key presses in favor of the most recent one. The core works, but the project carries
bugs from its port from the Windows "SnapKey" tool, has no tests or CI, and its repo
hygiene and packaging need work. Improvements below are grouped and roughly ordered
by priority.

## 1. Correctness and robustness fixes (high priority)

- **Make signal handlers async-signal-safe.** `SignalHandler` in `src/daemon.cpp:15-26`
  writes to `std::cout` — undefined behavior in a signal handler. Set only
  `volatile sig_atomic_t` flags in the handler and do the logging in the main loop.
- **Fix `CheckSingleInstance()`** (`src/daemon.cpp:28-35`): it never writes the PID to
  `/var/run/snapkey.pid` (the README tells users to inspect it), doesn't check whether
  `open()` failed before calling `flock()`, and treats any `flock` error other than
  `EWOULDBLOCK` as success. Write the PID, check errors, and keep the fd deliberately
  (not as a leaked local).
- **Implement or remove `CreateDefaultConfig()`** (`src/keyboard.cpp:199`): it's an
  empty stub, so a missing `config.cfg` makes the daemon exit despite the function's
  name promising a default. Either write a sensible default WASD config or fail with
  a clear message pointing at an example file.
- **Support more than 2 keys per group.** `GroupState` (`src/states.hpp:14`) has a
  single `previousKey` slot, so 3+ keys in a `[Group]` resolve incorrectly even though
  `LoadConfig` accepts any number. Replace `previousKey` with a small press-order stack.
- **Check I/O return values.** Nearly all `write()`/`ioctl()` results are ignored
  (`src/keyboard.cpp:70,84,90,145-161,203-208`). Handle or at least log failures;
  this also silences `-Wextra` unused-result warnings.
- **Honor `LoadConfig`'s return value on SIGHUP reload** (`src/keyboard.cpp:54`) —
  init checks it, reload doesn't; a bad reload should keep the old config and log.
- **Remove the redundant `EV_SYN`**: `SendKey` emits its own SYN (`src/keyboard.cpp:86-90`)
  while the event loop also forwards the source device's SYN events (`:69-71`).

## 2. Repo hygiene (high priority, quick wins)

- **Remove the committed `build/` tree from git** (CMake cache, `.o` files, and a
  compiled `a.out` binary) and add `build/` to `.gitignore`.
- **Fix `.gitignore`**: it currently contains only the misspelled `snapdemon`. Ignore
  the actual binary names and standard CMake/editor artifacts.
- **Adopt meaningful commit messages** going forward (recent history: `batman`, `robin`).

## 3. Finish the SnapKey → SnapDaemon rename

The project was rebranded in the README only; everything else still says SnapKey:

- PID file `/var/run/snapkey.pid` (`src/daemon.cpp:29`)
- Virtual device name `"SnapKey Virtual Keyboard"` (`src/keyboard.cpp:154`)
- Log messages throughout, including the typo `"Initalizing Snapkey"` (`src/main.cpp:13`)
- The README's run command `./snapkey`, which doesn't match the CMake target `snapdaemon`

Pick one name and apply it consistently across the binary, docs, PID file, and logs.

## 4. Configuration improvements

- **Delete the Windows keycode table from `config.cfg`** (lines ~12-85): it lists
  Windows/ASCII virtual-key codes (`A - 65`, `SPACE - 32`, ...) that contradict the
  Linux evdev keycodes the daemon actually uses, and references a nonexistent
  `README.pdf`. Replace with a short Linux keycode reference (or point at
  `/usr/include/linux/input-event-codes.h`).
- **Support key names, not just numeric codes** (e.g. `key=KEY_A` or `key=A`), mapping
  to evdev codes internally — removes the biggest usability trap.
- **Use a proper config search path** instead of the CWD-relative `"config.cfg"`
  (`src/keyboard.cpp:23,54`): e.g. `/etc/snapdaemon/config.cfg` with a `--config`
  CLI override.
- **Replace the regex-based line parser** (`src/keyboard.cpp:165-197`) with simple
  string parsing; report line numbers on parse errors.

## 5. Usability and features

- **Device discovery**: instead of requiring `/dev/input/eventN` as argv[1], support
  listing keyboards (`--list`) and selecting by device name, since event numbers
  change across reboots.
- **Actually daemonize or integrate with systemd**: today there is no `fork`/`setsid`.
  Simplest modern route: ship a systemd unit file (`Type=exec`) and keep foreground
  operation; add a `--foreground`/`--daemon` flag if self-daemonizing is desired.
- **Structured logging**: replace ad-hoc `std::cout`/`std::cerr` with leveled logging
  and an option to log to syslog/journald when running as a service.
- **Proper CLI parsing**: `--help`, `--version`, `--config`, `--device` instead of a
  single positional argument (`src/main.cpp`).
- **Run with least privilege**: document/support running as a dedicated user in the
  `input` group with a udev rule for uinput access, instead of requiring root.

## 6. Testing and CI

- **Unit tests for the SnapTap logic**: extract `handleKeyDown`/`handleKeyUp`
  (`src/keyboard.cpp`) so they operate on `StateMgr` without real devices, then test
  press/release orderings, group fallback, and 3+-key groups (Catch2 or GoogleTest
  via CMake FetchContent).
- **Config parser tests**: valid/invalid files, missing file, reload semantics.
- **GitHub Actions CI**: build with GCC and Clang, `-Werror`, run tests; add
  clang-format and clang-tidy with checked-in configs.

## 7. Build, packaging, and docs

- **CMake install target** (`install(TARGETS ...)`, config to `/etc/snapdaemon/`,
  systemd unit to the proper prefix) and a versioned project declaration in
  `CMakeLists.txt` shared with `--version`.
- **Fix README drift**: correct the run command/binary name, document signals
  (SIGHUP reload, SIGUSR1 lock toggle) against the real behavior, add build badge
  once CI exists.
- **Add a changelog and tagged releases**; optionally a man page and packaging
  (AUR/deb) once the rename and install target are settled.
