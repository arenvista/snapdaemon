#include <fstream>
#include <iostream>
#include <string>

#include "config.hpp"
#include "devices.hpp"
#include "keyboard.hpp"
#include "log.hpp"

#ifndef SNAPDAEMON_VERSION
#define SNAPDAEMON_VERSION "0.0.0-dev"
#endif

namespace {

void printUsage(const char* prog) {
    std::cout
        << "SnapDaemon " SNAPDAEMON_VERSION
           " - Snap Tap / SOCD resolution for Linux\n"
           "\n"
           "Usage: sudo "
        << prog
        << " [options] [device]\n"
           "\n"
           "Options:\n"
           "  -d, --device <path|name>  Keyboard to grab: a /dev/input/eventN path or a\n"
           "                            substring of the device name (see --list).\n"
           "  -c, --config <path>       Config file to use (default: search XDG, /etc,\n"
           "                            then ./config.cfg).\n"
           "  -p, --pidfile <path>      PID/lock file (default: /var/run/snapdaemon.pid).\n"
           "  -l, --list                List available keyboards and exit.\n"
           "  -v, --verbose             Enable debug logging.\n"
           "  -V, --version             Print version and exit.\n"
           "  -h, --help                Show this help and exit.\n"
           "\n"
           "The device may also be given as a positional argument for compatibility.\n"
           "Signals: SIGHUP reloads config, SIGUSR1 toggles pass-through, SIGINT/SIGTERM quit.\n";
}

int listDevices() {
    auto devices = listKeyboards();
    if (devices.empty()) {
        std::cout << "No keyboards found (need read access to /dev/input/event*; try sudo).\n";
        return 0;
    }
    std::cout << "Available keyboards:\n";
    for (const auto& d : devices) {
        std::cout << "  " << d.path << "\t" << d.name << "\n";
    }
    return 0;
}

bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string deviceSelector;
    std::string configOverride;
    std::string pidPath = "/var/run/snapdaemon.pid";
    bool verbose = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        auto next = [&](const char* name) -> std::string {
            if (i + 1 >= argc) {
                logError(std::string("Missing value for ") + name);
                std::exit(1);
            }
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if (arg == "-V" || arg == "--version") {
            std::cout << "snapdaemon " SNAPDAEMON_VERSION "\n";
            return 0;
        } else if (arg == "-l" || arg == "--list") {
            return listDevices();
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        } else if (arg == "-d" || arg == "--device") {
            deviceSelector = next("--device");
        } else if (arg == "-c" || arg == "--config") {
            configOverride = next("--config");
        } else if (arg == "-p" || arg == "--pidfile") {
            pidPath = next("--pidfile");
        } else if (!arg.empty() && arg[0] == '-') {
            logError("Unknown option: " + arg);
            printUsage(argv[0]);
            return 1;
        } else {
            deviceSelector = arg;  // positional device selector
        }
    }

    if (verbose) setLogLevel(LogLevel::Debug);

    if (deviceSelector.empty()) {
        logError("No keyboard specified. Use --device <path|name> or --list.");
        printUsage(argv[0]);
        return 1;
    }

    std::string devicePath = resolveDevice(deviceSelector);
    if (devicePath.empty()) {
        return 1;  // resolveDevice already logged why
    }

    std::string configPath = resolveConfigPath(configOverride);
    if (!fileExists(configPath)) {
        if (!configOverride.empty()) {
            logError("Config file not found: " + configPath);
            return 1;
        }
        logInfo("No config found; writing default to " + configPath);
        if (!writeDefaultConfig(configPath)) {
            return 1;
        }
    }

    logInfo("Initializing SnapDaemon");
    VirtualKeyboard keyboard;
    if (keyboard.initKeyboard(devicePath, configPath, pidPath) != 0) {
        logError("Initialization failed; exiting.");
        return 1;
    }

    keyboard.Run();
    return 0;
}
