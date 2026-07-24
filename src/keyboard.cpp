#include "keyboard.hpp"

#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

#include "config.hpp"
#include "log.hpp"

VirtualKeyboard::VirtualKeyboard()
    : m_snap(m_daemon.states(), [this](int code, int value) { emitKey(code, value); }) {}

int VirtualKeyboard::initKeyboard(const std::string& device_path, const std::string& config_path,
                                  const std::string& pid_path) {
    m_device_path = device_path;
    m_config_path = config_path;

    // CheckSingleInstance logs the specific reason (already running, or a
    // permission/open error) so we don't add a misleading message here.
    if (!m_daemon.CheckSingleInstance(pid_path)) {
        return 1;
    }

    if (!loadConfig(m_config_path, m_daemon.states())) {
        return 1;
    }

    m_daemon.installSignalHandlers();

    if (!SetupVirtualKeyboard()) {
        return 1;
    }

    m_input_fd = ::open(m_device_path.c_str(), O_RDONLY);
    if (m_input_fd < 0) {
        logError("Failed to open input device " + m_device_path + ": " + std::strerror(errno));
        Cleanup();
        return 1;
    }

    if (::ioctl(m_input_fd, EVIOCGRAB, 1) < 0) {
        logError("Failed to grab input device " + m_device_path + ": " + std::strerror(errno));
        Cleanup();
        return 1;
    }

    logInfo("SnapDaemon started on " + m_device_path);
    return 0;
}

void VirtualKeyboard::reloadConfig() {
    // Load into a fresh state map and adopt it only if parsing succeeds, so a
    // broken edit leaves the running configuration untouched.
    StateMgr fresh;
    if (loadConfig(m_config_path, fresh)) {
        m_daemon.states() = std::move(fresh);
        logInfo("Reloaded config from " + m_config_path);
    } else {
        logWarn("Config reload failed; keeping previous configuration");
    }
}

void VirtualKeyboard::Run() {
    struct input_event ev;
    while (m_daemon.isRunning()) {
        if (m_daemon.consumeLockToggle()) {
            logInfo(std::string("SnapDaemon ") +
                    (m_daemon.isLocked() ? "LOCKED (passthrough)" : "UNLOCKED"));
        }
        if (m_daemon.consumeReload()) {
            reloadConfig();
        }

        ssize_t n = ::read(m_input_fd, &ev, sizeof(ev));
        if (n < 0) {
            if (errno == EINTR) continue;  // interrupted by a signal; re-check flags
            logError(std::string("read from input device failed: ") + std::strerror(errno));
            break;
        }
        if (n == 0) {
            logWarn("Input device closed; exiting");
            break;
        }
        if (static_cast<size_t>(n) < sizeof(ev)) continue;  // ignore short reads

        if (ev.type == EV_KEY) {
            KeyState& keyInfo = m_daemon.states().getKeyInfo(ev.code);
            if (!m_daemon.isLocked() && keyInfo.registered) {
                if (ev.value == 1 || ev.value == 2) {
                    m_snap.handleKeyDown(ev.code);
                } else if (ev.value == 0) {
                    m_snap.handleKeyUp(ev.code);
                }
            } else {
                emitKey(ev.code, ev.value);
            }
        } else if (ev.type == EV_SYN) {
            // Forward the source sync; it batches whatever key events we emitted
            // for this input report, so emitKey never needs to sync on its own.
            if (::write(m_uinput_fd, &ev, sizeof(ev)) < 0) {
                logError(std::string("write SYN to uinput failed: ") + std::strerror(errno));
            }
        }
    }
    Cleanup();
}

void VirtualKeyboard::emitKey(int code, int value) {
    if (m_uinput_fd < 0) return;

    struct input_event ie;
    std::memset(&ie, 0, sizeof(ie));
    ie.type = EV_KEY;
    ie.code = static_cast<__u16>(code);
    ie.value = value;
    if (::write(m_uinput_fd, &ie, sizeof(ie)) < 0) {
        logError(std::string("write key to uinput failed: ") + std::strerror(errno));
    }
}

bool VirtualKeyboard::SetupVirtualKeyboard() {
    m_uinput_fd = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (m_uinput_fd < 0) {
        logError(std::string("Unable to open /dev/uinput (are you root or in the input group?): ") +
                 std::strerror(errno));
        return false;
    }

    if (::ioctl(m_uinput_fd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ::ioctl(m_uinput_fd, UI_SET_EVBIT, EV_SYN) < 0) {
        logError(std::string("uinput UI_SET_EVBIT failed: ") + std::strerror(errno));
        return false;
    }

    for (int i = 0; i < KEY_MAX; i++) {
        if (::ioctl(m_uinput_fd, UI_SET_KEYBIT, i) < 0) {
            logError(std::string("uinput UI_SET_KEYBIT failed: ") + std::strerror(errno));
            return false;
        }
    }

    struct uinput_user_dev uidev;
    std::memset(&uidev, 0, sizeof(uidev));
    std::snprintf(uidev.name, UINPUT_MAX_NAME_SIZE, "SnapDaemon Virtual Keyboard");
    uidev.id.bustype = BUS_USB;
    uidev.id.vendor = 0x1234;
    uidev.id.product = 0x5678;
    uidev.id.version = 1;

    if (::write(m_uinput_fd, &uidev, sizeof(uidev)) < 0) {
        logError(std::string("uinput device write failed: ") + std::strerror(errno));
        return false;
    }
    if (::ioctl(m_uinput_fd, UI_DEV_CREATE) < 0) {
        logError(std::string("uinput UI_DEV_CREATE failed: ") + std::strerror(errno));
        return false;
    }
    return true;
}

void VirtualKeyboard::Cleanup() {
    if (m_input_fd >= 0) {
        ::ioctl(m_input_fd, EVIOCGRAB, 0);
        ::close(m_input_fd);
        m_input_fd = -1;
    }
    if (m_uinput_fd >= 0) {
        ::ioctl(m_uinput_fd, UI_DEV_DESTROY);
        ::close(m_uinput_fd);
        m_uinput_fd = -1;
    }
    logInfo("SnapDaemon stopped.");
}
