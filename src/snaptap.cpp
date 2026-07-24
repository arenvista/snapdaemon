#include "snaptap.hpp"

#include <algorithm>

void SnapTap::handleKeyDown(int keyCode) {
    KeyState& key = m_states.getKeyInfo(keyCode);
    GroupState& group = m_states.getGroupInfo(key.group);

    // Only react to the physical press transition; ignore auto-repeat and
    // presses of a key we already consider held.
    if (key.keyDown) return;
    key.keyDown = true;
    group.pressOrder.push_back(keyCode);

    const int previousActive = group.activeKey;
    group.activeKey = keyCode;

    // Emit the new key first, then release whichever key was previously active.
    // This ordering is deliberate and preserved from the original 2-key
    // behavior: down A -> (A,1); down D -> (D,1),(A,0).
    m_emit(keyCode, 1);
    if (previousActive != 0 && previousActive != keyCode) {
        m_emit(previousActive, 0);
    }
}

void SnapTap::handleKeyUp(int keyCode) {
    KeyState& key = m_states.getKeyInfo(keyCode);
    GroupState& group = m_states.getGroupInfo(key.group);

    if (!key.keyDown) return;
    key.keyDown = false;

    auto& order = group.pressOrder;
    order.erase(std::remove(order.begin(), order.end(), keyCode), order.end());

    // If the released key was not the one currently emitted, it was already
    // suppressed by SnapTap; removing it from the press order is all we do.
    if (group.activeKey != keyCode) return;

    m_emit(keyCode, 0);

    // Resume the most-recently pressed key that is still physically held, if any.
    if (!order.empty()) {
        group.activeKey = order.back();
        m_emit(group.activeKey, 1);
    } else {
        group.activeKey = 0;
    }
}
