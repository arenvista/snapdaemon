// Unit tests for the SnapTap SOCD core. No external framework: a tiny set of
// macros keeps a running failure count and prints the first mismatch.
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "snaptap.hpp"
#include "states.hpp"

namespace {

int g_failures = 0;
int g_checks = 0;

using Events = std::vector<std::pair<int, int>>;

std::string show(const Events& e) {
    std::string s = "[";
    for (size_t i = 0; i < e.size(); ++i) {
        if (i) s += ", ";
        s += "(" + std::to_string(e[i].first) + "," + std::to_string(e[i].second) + ")";
    }
    return s + "]";
}

// A test fixture: a StateMgr plus a SnapTap that records emitted events.
struct Fixture {
    StateMgr states;
    Events events;
    SnapTap snap;

    Fixture() : snap(states, [this](int c, int v) { events.push_back({c, v}); }) {}

    void reg(int code, int group) {
        KeyState& k = states.getKeyInfo(code);
        k.registered = true;
        k.group = group;
    }
    void down(int code) { snap.handleKeyDown(code); }
    void up(int code) { snap.handleKeyUp(code); }
    void clear() { events.clear(); }
};

void expectEq(const Events& got, const Events& want, const char* what) {
    ++g_checks;
    if (got != want) {
        ++g_failures;
        std::fprintf(stderr, "FAIL: %s\n  got  %s\n  want %s\n", what, show(got).c_str(),
                     show(want).c_str());
    }
}

// Evdev codes for readability.
constexpr int A = 30, D = 32, W = 17, S = 31;

// --- Tests ---------------------------------------------------------------

// The 2-key case must reproduce the exact emit ordering of the original tool.
void test_two_key_ordering() {
    Fixture f;
    f.reg(A, 1);
    f.reg(D, 1);

    f.down(A);
    expectEq(f.events, {{A, 1}}, "down A -> (A down)");
    f.clear();

    f.down(D);
    expectEq(f.events, {{D, 1}, {A, 0}}, "down D -> (D down, A up)");
    f.clear();

    f.up(D);  // A is still physically held, so it resumes
    expectEq(f.events, {{D, 0}, {A, 1}}, "up D -> (D up, A down)");
    f.clear();

    f.up(A);
    expectEq(f.events, {{A, 0}}, "up A -> (A up)");
}

// Releasing the suppressed key emits nothing and leaves the active key held.
void test_release_suppressed_key() {
    Fixture f;
    f.reg(A, 1);
    f.reg(D, 1);

    f.down(A);
    f.down(D);
    f.clear();

    f.up(A);  // A was suppressed by D; nothing should be emitted
    expectEq(f.events, {}, "up suppressed A -> (nothing)");
    f.clear();

    f.up(D);  // no held key remains to resume
    expectEq(f.events, {{D, 0}}, "up D -> (D up only)");
}

// A group with three keys must track the full press order, not just one prior key.
void test_three_key_group() {
    Fixture f;
    f.reg(A, 1);
    f.reg(D, 1);
    f.reg(W, 1);  // contrived 3-key group

    f.down(A);
    f.down(D);
    f.down(W);
    f.clear();

    f.up(W);  // D is the most recent still-held key
    expectEq(f.events, {{W, 0}, {D, 1}}, "up W -> resume D");
    f.clear();

    f.up(D);  // A is the only remaining held key
    expectEq(f.events, {{D, 0}, {A, 1}}, "up D -> resume A");
    f.clear();

    f.up(A);
    expectEq(f.events, {{A, 0}}, "up A -> (A up)");
}

// Auto-repeat (a second down without an intervening up) must be ignored.
void test_autorepeat_ignored() {
    Fixture f;
    f.reg(A, 1);
    f.reg(D, 1);

    f.down(A);
    f.clear();
    f.down(A);  // repeat
    expectEq(f.events, {}, "repeat down A -> (nothing)");
}

// Separate groups resolve independently.
void test_independent_groups() {
    Fixture f;
    f.reg(A, 1);
    f.reg(D, 1);
    f.reg(W, 2);
    f.reg(S, 2);

    f.down(A);
    f.down(W);
    f.clear();

    f.down(D);  // only affects group 1
    expectEq(f.events, {{D, 1}, {A, 0}}, "down D -> group 1 only");
    f.clear();

    f.down(S);  // only affects group 2
    expectEq(f.events, {{S, 1}, {W, 0}}, "down S -> group 2 only");
}

}  // namespace

int main() {
    test_two_key_ordering();
    test_release_suppressed_key();
    test_three_key_group();
    test_autorepeat_ignored();
    test_independent_groups();

    if (g_failures == 0) {
        std::fprintf(stderr, "OK: all %d checks passed\n", g_checks);
        return 0;
    }
    std::fprintf(stderr, "%d of %d checks FAILED\n", g_failures, g_checks);
    return 1;
}
