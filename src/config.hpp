#pragma once
#include <string>

#include "states.hpp"

// Configuration loading for SnapDaemon.
//
// The config file is a small INI-like format: `[Group]` starts a new group and
// `keyN=<token>` lines register a key into the current group, where <token> is
// anything parseKeyCode() accepts (a name like "A" or a raw evdev code like 30).

// Resolve which config file to use. If `override_path` is non-empty it is used
// verbatim. Otherwise the first existing file among the standard locations is
// returned: $XDG_CONFIG_HOME/snapdaemon/config.cfg (or ~/.config/...),
// /etc/snapdaemon/config.cfg, then ./config.cfg. If none exist, the preferred
// user path is returned so callers can create it.
std::string resolveConfigPath(const std::string& override_path);

// Load `filename` into `states`. Returns true on success. On failure logs a
// message (including the offending line number for parse errors) and returns
// false, leaving `states` in an unspecified partial state — callers reloading a
// live config should load into a fresh StateMgr and swap only on success.
bool loadConfig(const std::string& filename, StateMgr& states);

// Write a default WASD counter-strafing config to `filename`, creating parent
// directories as needed. Returns true on success.
bool writeDefaultConfig(const std::string& filename);
