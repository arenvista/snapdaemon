#include "devices.hpp"

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstring>
#include <string>

#include "log.hpp"

namespace {

constexpr const char* kInputDir = "/dev/input";

bool testBit(const unsigned long* bitmap, int bit) {
    return (bitmap[bit / (8 * sizeof(long))] >> (bit % (8 * sizeof(long)))) & 1UL;
}

// A device is treated as a keyboard if it advertises EV_KEY and at least one of
// the alphabetic keys, which filters out mice, power buttons and the like.
bool looksLikeKeyboard(int fd) {
    unsigned long evbits[(EV_MAX + 8 * sizeof(long)) / (8 * sizeof(long))] = {0};
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0) return false;
    if (!testBit(evbits, EV_KEY)) return false;

    unsigned long keybits[(KEY_MAX + 8 * sizeof(long)) / (8 * sizeof(long))] = {0};
    if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybits)), keybits) < 0) return false;
    return testBit(keybits, KEY_A) && testBit(keybits, KEY_Z);
}

std::string readName(int fd) {
    char name[256] = {0};
    if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) < 0) return "(unknown)";
    return name;
}

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

int eventNumber(const std::string& name) {
    if (name.rfind("event", 0) != 0) return -1;
    try {
        return std::stoi(name.substr(5));
    } catch (...) {
        return -1;
    }
}

}  // namespace

std::vector<InputDevice> listKeyboards() {
    std::vector<InputDevice> devices;
    DIR* dir = ::opendir(kInputDir);
    if (!dir) {
        logError(std::string("Cannot open ") + kInputDir + ": " + std::strerror(errno));
        return devices;
    }

    struct dirent* entry;
    while ((entry = ::readdir(dir)) != nullptr) {
        if (eventNumber(entry->d_name) < 0) continue;
        std::string path = std::string(kInputDir) + "/" + entry->d_name;
        int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;  // usually a permissions issue; skip quietly
        if (looksLikeKeyboard(fd)) {
            devices.push_back({path, readName(fd)});
        }
        ::close(fd);
    }
    ::closedir(dir);

    std::sort(devices.begin(), devices.end(), [](const InputDevice& a, const InputDevice& b) {
        return eventNumber(a.path.substr(a.path.find_last_of('/') + 1)) <
               eventNumber(b.path.substr(b.path.find_last_of('/') + 1));
    });
    return devices;
}

std::string resolveDevice(const std::string& selector) {
    struct stat st{};
    if (::stat(selector.c_str(), &st) == 0 && S_ISCHR(st.st_mode)) {
        return selector;
    }

    const std::string needle = toLower(selector);
    std::string match;
    for (const InputDevice& dev : listKeyboards()) {
        if (toLower(dev.name).find(needle) != std::string::npos) {
            if (!match.empty()) {
                logError("Device name '" + selector +
                         "' matches more than one keyboard; use an explicit /dev/input/eventN path "
                         "or --list");
                return "";
            }
            match = dev.path;
        }
    }
    if (match.empty()) {
        logError("No keyboard matches '" + selector + "'. Try --list.");
    }
    return match;
}
