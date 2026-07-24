#pragma once
#include <unordered_map>
#include <vector>

using std::unordered_map;

struct KeyState {
    bool registered = false;
    bool keyDown = false;
    int group = 0;
};

struct GroupState {
    // Keys in this group that are currently physically held, in the order they
    // were pressed (oldest first, most-recent last). The most-recently pressed
    // still-held key is the one that should be emitted (last-input-priority SOCD).
    std::vector<int> pressOrder;
    // The key currently emitted as "down" (0 if none).
    int activeKey = 0;
};

class StateMgr {
   public:
    GroupState& getGroupInfo(int index) { return m_GroupInfo[index]; }
    KeyState& getKeyInfo(int index) { return m_KeyInfo[index]; }
    void clearStates() {
        m_GroupInfo.clear();
        m_KeyInfo.clear();
    }

   private:
    unordered_map<int, GroupState> m_GroupInfo;
    unordered_map<int, KeyState> m_KeyInfo;
};
