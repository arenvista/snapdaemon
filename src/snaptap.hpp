#pragma once
#include <functional>

#include "states.hpp"

// SnapTap implements the SOCD (Simultaneous Opposing Cardinal Directions)
// resolution logic in isolation from any real input/output device. It reads and
// mutates key/group state through a StateMgr and reports the key events it wants
// emitted through a callback, which lets the logic be unit-tested without root,
// /dev/uinput, or a physical keyboard.
class SnapTap {
   public:
    // Called with (evdev key code, value) where value is 1 for press, 0 for
    // release. SnapTap only emits presses and releases, never auto-repeat.
    using EmitFn = std::function<void(int code, int value)>;

    SnapTap(StateMgr& states, EmitFn emit) : m_states(states), m_emit(std::move(emit)) {}

    void handleKeyDown(int keyCode);
    void handleKeyUp(int keyCode);

   private:
    StateMgr& m_states;
    EmitFn m_emit;
};
