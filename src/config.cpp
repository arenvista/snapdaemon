#include "config.hpp"

#include <sys/stat.h>
#include <sys/types.h>

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include "keynames.hpp"
#include "log.hpp"

namespace {

std::string trim(const std::string& s) {
    size_t start = 0, end = s.size();
    while (start < end && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool fileExists(const std::string& path) {
    struct stat st{};
    return ::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

// Create every directory component of `path`'s parent, like `mkdir -p`.
bool makeParentDirs(const std::string& path) {
    size_t slash = path.find_last_of('/');
    if (slash == std::string::npos || slash == 0) return true;
    std::string dir = path.substr(0, slash);

    std::string built;
    std::istringstream iss(dir);
    std::string part;
    if (!dir.empty() && dir[0] == '/') built = "/";
    while (std::getline(iss, part, '/')) {
        if (part.empty()) continue;
        if (built.empty() || built.back() != '/') built += '/';
        built += part;
        if (::mkdir(built.c_str(), 0755) != 0 && errno != EEXIST) return false;
    }
    return true;
}

std::string userConfigPath() {
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && xdg[0]) {
        return std::string(xdg) + "/snapdaemon/config.cfg";
    }
    if (const char* home = std::getenv("HOME"); home && home[0]) {
        return std::string(home) + "/.config/snapdaemon/config.cfg";
    }
    return "";
}

}  // namespace

std::string resolveConfigPath(const std::string& override_path) {
    if (!override_path.empty()) return override_path;

    const std::string user = userConfigPath();
    if (!user.empty() && fileExists(user)) return user;
    if (fileExists("/etc/snapdaemon/config.cfg")) return "/etc/snapdaemon/config.cfg";
    if (fileExists("config.cfg")) return "config.cfg";

    // Nothing exists yet: prefer the per-user path so we can create it there.
    return user.empty() ? "config.cfg" : user;
}

bool loadConfig(const std::string& filename, StateMgr& states) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        logError("Could not open config file: " + filename);
        return false;
    }

    std::string line;
    int lineNo = 0;
    int groupId = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        std::string text = trim(line);
        if (text.empty() || text[0] == '#') continue;

        if (toLower(text) == "[group]") {
            ++groupId;
            continue;
        }

        size_t eq = text.find('=');
        if (eq == std::string::npos) {
            logError("Config line " + std::to_string(lineNo) +
                     ": expected 'keyN=value' or '[Group]'");
            return false;
        }

        std::string keyName = toLower(trim(text.substr(0, eq)));
        std::string value = trim(text.substr(eq + 1));
        if (keyName.rfind("key", 0) != 0) {
            logWarn("Config line " + std::to_string(lineNo) + ": ignoring unknown setting '" +
                    keyName + "'");
            continue;
        }

        if (groupId == 0) {
            logError("Config line " + std::to_string(lineNo) + ": key defined before any [Group]");
            return false;
        }

        int code = parseKeyCode(value);
        if (code < 0) {
            logError("Config line " + std::to_string(lineNo) + ": unrecognized key '" + value +
                     "'");
            return false;
        }

        KeyState& key = states.getKeyInfo(code);
        if (key.registered) {
            logError("Config line " + std::to_string(lineNo) + ": key '" + value +
                     "' is already used in another group");
            return false;
        }
        key.registered = true;
        key.group = groupId;
    }

    if (groupId == 0) {
        logError("Config file has no [Group] sections: " + filename);
        return false;
    }
    return true;
}

bool writeDefaultConfig(const std::string& filename) {
    if (!makeParentDirs(filename)) {
        logError("Could not create directory for config file: " + filename);
        return false;
    }
    std::ofstream out(filename);
    if (!out.is_open()) {
        logError("Could not create config file: " + filename);
        return false;
    }
    out << "# SnapDaemon configuration\n"
           "#\n"
           "# Each [Group] lists keys that oppose one another. When two keys in a\n"
           "# group are held at once, SnapDaemon emits only the most recently\n"
           "# pressed one (last-input-priority SOCD) and restores the other on\n"
           "# release. Keys may be given by name (A, D, W, S, SPACE, LCTRL, LEFT...)\n"
           "# or as a raw Linux evdev code (see /usr/include/linux/input-event-codes.h).\n"
           "\n"
           "# A / D  (strafe left / right)\n"
           "[Group]\n"
           "key1=A\n"
           "key2=D\n"
           "\n"
           "# W / S  (forward / back)\n"
           "[Group]\n"
           "key1=W\n"
           "key2=S\n";
    return out.good();
}
