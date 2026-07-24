#pragma once
#include <string>
#include <vector>

struct InputDevice {
    std::string path;  // e.g. /dev/input/event4
    std::string name;  // human-readable device name from EVIOCGNAME
};

// Enumerate /dev/input/event* devices that report keyboard capability (EV_KEY
// with letter keys). Returns them sorted by event number. Devices that cannot
// be opened (typically a permissions issue) are skipped.
std::vector<InputDevice> listKeyboards();

// Resolve a user-supplied device selector to a device path. If `selector` is an
// existing path it is returned as-is. Otherwise it is matched case-insensitively
// against keyboard device names (substring match). Returns an empty string if
// nothing matches or the match is ambiguous (a message is logged in that case).
std::string resolveDevice(const std::string& selector);
