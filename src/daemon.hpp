#pragma once
#include <csignal>
#include <string>

#include "states.hpp"

// SnapTapDaemon owns process-level concerns: signal handling, the single-
// instance lock, and the shared key/group state. Signal handlers only set
// async-signal-safe flags; all real work (logging, reloading, toggling) happens
// in the main loop via the consume*/poll methods below.
class SnapTapDaemon {
   public:
    SnapTapDaemon() { instance = this; }
    ~SnapTapDaemon();

    // Install handlers for SIGINT, SIGTERM, SIGHUP and SIGUSR1.
    void installSignalHandlers();

    // Acquire an exclusive lock and record our PID. Returns false if another
    // instance already holds the lock, or on an unexpected error.
    bool CheckSingleInstance(const std::string& pidPath = "/var/run/snapdaemon.pid");

    // True until SIGINT/SIGTERM has been received.
    bool isRunning() const { return s_stop == 0; }

    // True while suspended via SIGUSR1.
    bool isLocked() const { return m_isLocked; }

    // If SIGUSR1 arrived since the last call, toggle the lock and return true.
    bool consumeLockToggle();

    // If SIGHUP arrived since the last call, return true (config should reload).
    bool consumeReload();

    StateMgr& states() { return m_states; }
    void clearStates() { m_states.clearStates(); }

   private:
    static SnapTapDaemon* instance;
    static void StaticSignalHandler(int signum);

    // Set only inside the signal handler; sig_atomic_t + volatile keeps access
    // async-signal-safe.
    static volatile std::sig_atomic_t s_stop;
    static volatile std::sig_atomic_t s_reload;
    static volatile std::sig_atomic_t s_toggleLock;

    bool m_isLocked = false;
    int m_pidFd = -1;
    std::string m_pidPath;
    StateMgr m_states;
};
