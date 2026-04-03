# SnapKey

**SnapKey** is a lightweight, low-latency Linux daemon that provides hardware-agnostic "Snap Tap" (SOCD - Simultaneous Opposing Cardinal Directions) functionality. 

By intercepting your physical keyboard inputs and routing them through a virtual `uinput` device, SnapKey ensures that rapid alternating keypresses (like counter-strafing in FPS games) are executed flawlessly. It prioritizes the most recently pressed key in a designated group and seamlessly resumes the previously held key upon release.

## Features
* **True Snap Tap / SOCD Resolution:** Never get caught dead-zoning. Prioritizes the last pressed key and resumes the previous key when released.
* **Hardware Agnostic:** Works with any standard keyboard recognized by Linux.
* **Low Latency:** Written in standard C++ and interfaces directly with the Linux input subsystem (`/dev/input/eventX`).
* **Hot-Reloadable Config:** Tweak your key groups on the fly without restarting the daemon.
* **Toggleable Lock State:** Pause and resume input interception instantly via signals.
* **Single-Instance Protection:** Prevents accidental duplicate instances that could cause input looping.

## Prerequisites
To build and run SnapKey, you will need:
* A Linux environment.
* Root privileges (required to read raw input devices and create virtual `uinput` devices).
* A C++ compiler (e.g., `g++` or `clang++`).

## Building

Clone the repository and compile the source files using your preferred C++ compiler. Standard C++17 or higher is recommended.

Using CMake 
```bash
cd build && make
```

Using g++
```bash
# Compile the project
g++ main.cpp keyboard.cpp daemon.cpp -o snapkey -O3
```


## Configuration
SnapKey uses a `config.cfg` file to determine which keys should be grouped together for SOCD resolution. Keys within the same `[Group]` will mutually exclude each other based on the Snap Tap logic.

Create a file named `config.cfg` in the same directory as the executable. You must use standard Linux keycodes (e.g., 30 for 'A', 32 for 'D').

**Example `config.cfg`:**
```ini
# Left / Right Strafe Group
[Group]
key=30  # KEY_A
key=32  # KEY_D

# Forward / Backward Group (Optional)
[Group]
key=17  # KEY_W
key=31  # KEY_S
```
*(Note: You can find standard Linux keycodes using utilities like `evtest` or by checking `/usr/include/linux/input-event-codes.h`)*

## Usage

### 1. Find your Keyboard Device
Find the `/dev/input/eventX` file that corresponds to your keyboard. You can easily find this by running `evtest`:
```bash
sudo evtest
```
Note the event number for your primary keyboard (e.g., `/dev/input/event4`).

### 2. Run SnapKey
Start the daemon as root, passing the target event device as an argument:
```bash
sudo ./snapkey /dev/input/event4
```

*Note: Once started, SnapKey will "grab" your physical keyboard. All standard inputs will be passed through to the virtual keyboard, while grouped keys will be intercepted and processed.*

## Daemon Controls (Signals)

SnapKey is designed to run in the background and can be controlled on the fly using standard Linux signals.

* **Graceful Exit:** `sudo kill -SIGINT <pid>` or `Ctrl+C`
  Safely ungrabs your physical keyboard, destroys the virtual device, and exits.
* **Reload Configuration:**
  `sudo kill -SIGHUP <pid>`
  Reloads `config.cfg` instantly. Perfect for changing binds without interrupting your session.
* **Toggle Lock State (Pause/Resume):**
  `sudo kill -SIGUSR1 <pid>`
  Temporarily disables Snap Tap logic. Standard keypresses will behave normally until toggled back on.

## Troubleshooting
* **"Unable to open /dev/uinput. Are you root?"** You must run the executable with `sudo`. 
* **"SnapKey is already running!"**
  SnapKey detected an existing PID file at `/var/run/snapkey.pid`. If the previous instance crashed unexpectedly, you may need to delete this file manually: `sudo rm /var/run/snapkey.pid`.
* **Keyboard is completely unresponsive:**
  SnapKey successfully grabbed your keyboard but failed to create the virtual output. Kill the process from another TTY or SSH session (`sudo killall snapkey`), which will release the device grab.
