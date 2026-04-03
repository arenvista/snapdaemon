#include "daemon.hpp"
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/file.h>
#include <signal.h>
#include <cerrno>

SnapTapDaemon* SnapTapDaemon::instance = nullptr;

void SnapTapDaemon::StaticSignalHandler(int signum) {
    if (instance) instance->SignalHandler(signum);
}

void SnapTapDaemon::SignalHandler(int signum) {
    using std::cout; using std::endl;
    if (signum == SIGINT || signum == SIGTERM) {
        m_running = false;
    } else if (signum == SIGHUP) {
        cout << "[Info] SIGHUP received. Flagging for config reload..." << endl;
        needsReload = true;
    } else if (signum == SIGUSR1) {
        m_isLocked = !m_isLocked;
        cout << "[Info] SnapKey locked state toggled: " << (m_isLocked ? "LOCKED" : "UNLOCKED") << endl;
    }
}

bool SnapTapDaemon::CheckSingleInstance() {
    int pid_file = open("/var/run/snapkey.pid", O_CREAT | O_RDWR, 0666);
    int rc = flock(pid_file, LOCK_EX | LOCK_NB);
    if(rc) {
        if(EWOULDBLOCK == errno) return false; // Already running
    }
    return true; // Lock acquired
}
