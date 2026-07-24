#include "keynames.hpp"

#include <linux/input-event-codes.h>

#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_map>

namespace {

std::string normalize(const std::string& token) {
    std::string s;
    s.reserve(token.size());
    for (char c : token) {
        if (std::isspace(static_cast<unsigned char>(c))) continue;
        s.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
    }
    // Allow an optional "KEY_" prefix so "KEY_A" and "A" both work.
    if (s.rfind("KEY_", 0) == 0) s.erase(0, 4);
    return s;
}

const std::unordered_map<std::string, int>& nameTable() {
    static const std::unordered_map<std::string, int> table = {
        // Letters
        {"A", KEY_A},
        {"B", KEY_B},
        {"C", KEY_C},
        {"D", KEY_D},
        {"E", KEY_E},
        {"F", KEY_F},
        {"G", KEY_G},
        {"H", KEY_H},
        {"I", KEY_I},
        {"J", KEY_J},
        {"K", KEY_K},
        {"L", KEY_L},
        {"M", KEY_M},
        {"N", KEY_N},
        {"O", KEY_O},
        {"P", KEY_P},
        {"Q", KEY_Q},
        {"R", KEY_R},
        {"S", KEY_S},
        {"T", KEY_T},
        {"U", KEY_U},
        {"V", KEY_V},
        {"W", KEY_W},
        {"X", KEY_X},
        {"Y", KEY_Y},
        {"Z", KEY_Z},
        // Digits (top row)
        {"0", KEY_0},
        {"1", KEY_1},
        {"2", KEY_2},
        {"3", KEY_3},
        {"4", KEY_4},
        {"5", KEY_5},
        {"6", KEY_6},
        {"7", KEY_7},
        {"8", KEY_8},
        {"9", KEY_9},
        // Arrows
        {"UP", KEY_UP},
        {"DOWN", KEY_DOWN},
        {"LEFT", KEY_LEFT},
        {"RIGHT", KEY_RIGHT},
        // Modifiers
        {"LCTRL", KEY_LEFTCTRL},
        {"LEFTCTRL", KEY_LEFTCTRL},
        {"RCTRL", KEY_RIGHTCTRL},
        {"RIGHTCTRL", KEY_RIGHTCTRL},
        {"LSHIFT", KEY_LEFTSHIFT},
        {"LEFTSHIFT", KEY_LEFTSHIFT},
        {"RSHIFT", KEY_RIGHTSHIFT},
        {"RIGHTSHIFT", KEY_RIGHTSHIFT},
        {"LALT", KEY_LEFTALT},
        {"LEFTALT", KEY_LEFTALT},
        {"RALT", KEY_RIGHTALT},
        {"RIGHTALT", KEY_RIGHTALT},
        // Common keys
        {"SPACE", KEY_SPACE},
        {"ENTER", KEY_ENTER},
        {"TAB", KEY_TAB},
        {"ESC", KEY_ESC},
        {"ESCAPE", KEY_ESC},
        {"BACKSPACE", KEY_BACKSPACE},
    };
    return table;
}

}  // namespace

int parseKeyCode(const std::string& token) {
    const std::string s = normalize(token);
    if (s.empty()) return -1;

    // Pure decimal code?
    if (std::all_of(s.begin(), s.end(),
                    [](char c) { return std::isdigit(static_cast<unsigned char>(c)); })) {
        try {
            return std::stoi(s);
        } catch (...) {
            return -1;
        }
    }

    auto it = nameTable().find(s);
    return it == nameTable().end() ? -1 : it->second;
}
