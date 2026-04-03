#pragma once
#include "states.hpp"

class SnapTapDaemon {
public:
    static SnapTapDaemon* instance;
    SnapTapDaemon() { instance = this; }

    static void StaticSignalHandler(int signum);
    void SignalHandler(int signum);
    bool CheckSingleInstance();

    GroupState& getGroupInfo(int index) { return m_states.getGroupInfo(index); }
    KeyState& getKeyInfo(int index) { return m_states.getKeyInfo(index); }
    void clearStates() { m_states.clearStates(); }

    bool isRunning() const { return m_running; }
    bool isLocked() const { return m_isLocked; }
    
    bool needsReload = false; // Flag to safely reload in the main loop

private:
    bool m_isLocked = false;
    bool m_running = true;
    StateMgr m_states;
};
