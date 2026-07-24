#pragma once
#include <iostream>
#include <string>

// Minimal leveled logging. All output goes to stderr, which systemd/journald
// captures automatically when SnapDaemon runs as a service. The level prefixes
// match the syslog severities journald understands via SyslogLevelPrefix.
enum class LogLevel { Error = 0, Warn = 1, Info = 2, Debug = 3 };

namespace detail {
inline LogLevel& minLevel() {
    static LogLevel level = LogLevel::Info;
    return level;
}
inline const char* prefix(LogLevel level) {
    switch (level) {
        case LogLevel::Error:
            return "[Error] ";
        case LogLevel::Warn:
            return "[Warn] ";
        case LogLevel::Info:
            return "[Info] ";
        case LogLevel::Debug:
            return "[Debug] ";
    }
    return "";
}
}  // namespace detail

inline void setLogLevel(LogLevel level) { detail::minLevel() = level; }

inline void logMsg(LogLevel level, const std::string& msg) {
    if (static_cast<int>(level) > static_cast<int>(detail::minLevel())) return;
    std::cerr << detail::prefix(level) << msg << std::endl;
}

inline void logError(const std::string& msg) { logMsg(LogLevel::Error, msg); }
inline void logWarn(const std::string& msg) { logMsg(LogLevel::Warn, msg); }
inline void logInfo(const std::string& msg) { logMsg(LogLevel::Info, msg); }
inline void logDebug(const std::string& msg) { logMsg(LogLevel::Debug, msg); }
