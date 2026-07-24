#include "daemon.hpp"

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstring>
#include <string>

#include "log.hpp"

SnapTapDaemon* SnapTapDaemon::instance = nullptr;
volatile std::sig_atomic_t SnapTapDaemon::s_stop = 0;
volatile std::sig_atomic_t SnapTapDaemon::s_reload = 0;
volatile std::sig_atomic_t SnapTapDaemon::s_toggleLock = 0;

SnapTapDaemon::~SnapTapDaemon() {
    if (m_pidFd >= 0) {
        ::close(m_pidFd);  // releases the flock
        ::unlink(m_pidPath.c_str());
    }
}

void SnapTapDaemon::StaticSignalHandler(int signum) {
    // Async-signal-safe: only set flags, never log or allocate here.
    switch (signum) {
        case SIGINT:
        case SIGTERM:
            s_stop = 1;
            break;
        case SIGHUP:
            s_reload = 1;
            break;
        case SIGUSR1:
            s_toggleLock = 1;
            break;
        default:
            break;
    }
}

void SnapTapDaemon::installSignalHandlers() {
    struct sigaction sa{};
    sa.sa_handler = &SnapTapDaemon::StaticSignalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;  // no SA_RESTART: let blocking read() return EINTR on signal
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGHUP, &sa, nullptr);
    sigaction(SIGUSR1, &sa, nullptr);
}

bool SnapTapDaemon::consumeLockToggle() {
    if (s_toggleLock == 0) return false;
    s_toggleLock = 0;
    m_isLocked = !m_isLocked;
    return true;
}

bool SnapTapDaemon::consumeReload() {
    if (s_reload == 0) return false;
    s_reload = 0;
    return true;
}

bool SnapTapDaemon::CheckSingleInstance(const std::string& pidPath) {
    int fd = ::open(pidPath.c_str(), O_CREAT | O_RDWR, 0644);
    if (fd < 0) {
        logError("Cannot open PID file " + pidPath + ": " + std::strerror(errno));
        return false;
    }

    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
        ::close(fd);
        if (errno == EWOULDBLOCK) {
            logError("SnapDaemon is already running (PID file locked: " + pidPath + ")");
            return false;  // another instance holds the lock
        }
        logError("Cannot lock PID file " + pidPath + ": " + std::strerror(errno));
        return false;
    }

    // We hold the lock; record our PID and keep the fd open for the process
    // lifetime so the lock persists.
    if (::ftruncate(fd, 0) != 0) {
        logWarn("Could not truncate PID file " + pidPath + ": " + std::strerror(errno));
    }
    std::string pid = std::to_string(::getpid()) + "\n";
    if (::write(fd, pid.c_str(), pid.size()) < 0) {
        logWarn("Could not write PID to " + pidPath + ": " + std::strerror(errno));
    }

    m_pidFd = fd;
    m_pidPath = pidPath;
    return true;
}
