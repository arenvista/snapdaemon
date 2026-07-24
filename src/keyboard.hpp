#pragma once
#include <string>

#include "daemon.hpp"
#include "snaptap.hpp"

class VirtualKeyboard {
   public:
    VirtualKeyboard();

    // Acquire the single-instance lock (at `pid_path`), load config, grab
    // `device_path` and set up the virtual output device. Returns 0 on success,
    // non-zero on failure.
    int initKeyboard(const std::string& device_path, const std::string& config_path,
                     const std::string& pid_path);
    void Run();

    void Cleanup();

   private:
    void emitKey(int code, int value);
    bool SetupVirtualKeyboard();
    void reloadConfig();

    int m_uinput_fd = -1;
    int m_input_fd = -1;
    std::string m_device_path;
    std::string m_config_path;
    SnapTapDaemon m_daemon;
    SnapTap m_snap;
};
