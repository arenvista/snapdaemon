#pragma once
#include <unordered_map>

using std::unordered_map;

struct KeyState {
  bool registered = false;
  bool keyDown = false;
  int group = 0;
  bool simulated = false;
};

struct GroupState {
  int previousKey = 0;
  int activeKey = 0;
};

class StateMgr {
public:
    GroupState& getGroupInfo(int index) { return m_GroupInfo[index]; }
    KeyState& getKeyInfo(int index) { return m_KeyInfo[index]; }
    void clearStates() { m_GroupInfo.clear(); m_KeyInfo.clear(); }
private:
    unordered_map<int, GroupState> m_GroupInfo;
    unordered_map<int, KeyState> m_KeyInfo;
};
