#pragma once
#include <string>

// Parse a config key token into a Linux evdev key code.
//
// Accepts, case-insensitively:
//   * a raw decimal code, e.g. "30"
//   * an evdev name, e.g. "KEY_A" or just "A"
//   * common aliases, e.g. "SPACE", "LCTRL", "LEFT", "ESC"
//
// Returns the evdev code, or -1 if the token is not recognized. The names cover
// letters, digits, arrows, modifiers and a handful of common keys; anything not
// in the table can still be given as a raw code (see
// /usr/include/linux/input-event-codes.h for the full list).
int parseKeyCode(const std::string& token);
