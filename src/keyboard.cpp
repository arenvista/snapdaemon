#include "keyboard.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <regex>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <sys/file.h>
#include <cstring>
#include <signal.h>

int VirtualKeyboard::initKeyboard(const char* device_path){
    m_device_path = device_path;

    if (!m_daemon.CheckSingleInstance()) { // Fixed inverted logic
        std::cerr << "[Error] SnapKey is already running!" << std::endl;
        return 1;
    }

    if (!LoadConfig("config.cfg")) {
        return 1;
    }

    signal(SIGINT, SnapTapDaemon::StaticSignalHandler);
    signal(SIGTERM, SnapTapDaemon::StaticSignalHandler);
    signal(SIGHUP, SnapTapDaemon::StaticSignalHandler);
    signal(SIGUSR1, SnapTapDaemon::StaticSignalHandler);

    if (!SetupVirtualKeyboard()) {
        return 1;
    }

    m_input_fd = open(m_device_path.c_str(), O_RDONLY);
    if (m_input_fd < 0) {
        std::cerr << "[Error] Failed to open input device: " << m_device_path << std::endl;
        Cleanup();
        return 1;
    }

    ioctl(m_input_fd, EVIOCGRAB, 1);
    std::cout << "[Info] SnapKey started on " << m_device_path << std::endl;
    return 0;
}

void VirtualKeyboard::Run() {
    struct input_event ev;
    while (m_daemon.isRunning() && read(m_input_fd, &ev, sizeof(ev)) > 0) {
        // Safely reload config outside of signal interrupt context
        if (m_daemon.needsReload) {
            m_daemon.clearStates();
            LoadConfig("config.cfg");
            m_daemon.needsReload = false;
        }

        if (ev.type == EV_KEY) {
            KeyState& keyInfo = getKeyInfo(ev.code);
            if (!m_daemon.isLocked() && keyInfo.registered) {
                if (ev.value == 1 || ev.value == 2) {
                    handleKeyDown(ev.code);
                } else if (ev.value == 0) {
                    handleKeyUp(ev.code);
                }
            } else {
                SendKey(ev.code, ev.value);
            }
        } else if (ev.type == EV_SYN) {
            write(m_uinput_fd, &ev, sizeof(ev));
        }
    }
    Cleanup();
}

void VirtualKeyboard::SendKey(int targetKey, int value){
    if (m_uinput_fd < 0) return;

    struct input_event ie;
    memset(&ie, 0, sizeof(ie));
    ie.type = EV_KEY;
    ie.code = targetKey;
    ie.value = value;
    write(m_uinput_fd, &ie, sizeof(ie));

    memset(&ie, 0, sizeof(ie));
    ie.type = EV_SYN;
    ie.code = SYN_REPORT;
    ie.value = 0;
    write(m_uinput_fd, &ie, sizeof(ie));
}

void VirtualKeyboard::handleKeyDown(int keyCode) {
    KeyState& currentKeyInfo = getKeyInfo(keyCode);
    GroupState& currentGroupInfo = getGroupInfo(currentKeyInfo.group);
    
    if (!currentKeyInfo.keyDown) {
        currentKeyInfo.keyDown = true;
        SendKey(keyCode, 1);
        
        if (currentGroupInfo.activeKey == 0 || currentGroupInfo.activeKey == keyCode) {
            currentGroupInfo.activeKey = keyCode;
        } else {
            currentGroupInfo.previousKey = currentGroupInfo.activeKey;
            currentGroupInfo.activeKey = keyCode;
            SendKey(currentGroupInfo.previousKey, 0); // Release previous key (SnapTap behavior)
        }
    }
}

void VirtualKeyboard::handleKeyUp(int keyCode) {
    KeyState& currentKeyInfo = getKeyInfo(keyCode);
    GroupState& currentGroupInfo = getGroupInfo(currentKeyInfo.group);

    if (currentKeyInfo.keyDown) {
        currentKeyInfo.keyDown = false;
        
        if (currentGroupInfo.activeKey == keyCode) {
            SendKey(keyCode, 0); 
            currentGroupInfo.activeKey = 0; 

            // SnapTap: Resume previous key if it is still physically held
            if (currentGroupInfo.previousKey != 0) {
                KeyState& prevKeyInfo = getKeyInfo(currentGroupInfo.previousKey);
                if (prevKeyInfo.keyDown) {
                    currentGroupInfo.activeKey = currentGroupInfo.previousKey;
                    SendKey(currentGroupInfo.activeKey, 1);
                }
                currentGroupInfo.previousKey = 0;
            }
        } else if (currentGroupInfo.previousKey == keyCode) {
            currentGroupInfo.previousKey = 0;
        }
    }
}

bool VirtualKeyboard::SetupVirtualKeyboard() {
    using std::cerr; using std::endl;
    m_uinput_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (m_uinput_fd < 0) {
        cerr << "[Error] Unable to open /dev/uinput. Are you root?" << endl;
        return false;
    }

    ioctl(m_uinput_fd, UI_SET_EVBIT, EV_KEY);
    ioctl(m_uinput_fd, UI_SET_EVBIT, EV_SYN);

    for (int i = 0; i < 256; i++) {
        ioctl(m_uinput_fd, UI_SET_KEYBIT, i);
    }        

    struct uinput_user_dev uidev;
    memset(&uidev, 0, sizeof(uidev));
    snprintf(uidev.name, UINPUT_MAX_NAME_SIZE, "SnapKey Virtual Keyboard");
    uidev.id.bustype = BUS_USB;
    uidev.id.vendor  = 0x1234;
    uidev.id.product = 0x5678;
    uidev.id.version = 1;

    write(m_uinput_fd, &uidev, sizeof(uidev));
    ioctl(m_uinput_fd, UI_DEV_CREATE);
    return true;
}

bool VirtualKeyboard::LoadConfig(const std::string& filename) {
    using namespace std;
    std::ifstream configFile(filename);
    if (!configFile.is_open()) {
        CreateDefaultConfig(filename);
        return false;
    }

    string line;
    int id = 0;
    while (getline(configFile, line)) {
        istringstream iss(line);
        string key;
        int value;
        regex secPat(R"(\s*\[Group\]\s*)");
        
        if (regex_match(line, secPat)) {
            id++;
        } else if (getline(iss, key, '=') && (iss >> value)) {
            if (key.find("key") != string::npos) {
                KeyState& KeyInfo = getKeyInfo(value); // Fixed to reference
                if (!KeyInfo.registered) {
                    KeyInfo.registered = true;
                    KeyInfo.group = id;
                } else {
                    cerr << "[Error] Duplicate keys in config." << endl;
                    return false;
                }
            }
        }
    }
    return true;
}

void VirtualKeyboard::CreateDefaultConfig(const std::string &filename){}

void VirtualKeyboard::Cleanup() {
    if (m_input_fd >= 0) {
        ioctl(m_input_fd, EVIOCGRAB, 0); 
        close(m_input_fd);
    }
    if (m_uinput_fd >= 0) {
        ioctl(m_uinput_fd, UI_DEV_DESTROY);
        close(m_uinput_fd);
    }
    std::cout << "[Info] SnapKey stopped." << std::endl;
}
