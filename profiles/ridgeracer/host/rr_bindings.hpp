#pragma once

// Key and controller bindings.  Each PSP button (and each direction of the keyboard's stand-in for the analog nub) can be
// reached by two keyboard keys and two controller inputs; the player changes them in Options > Recomp Options > Controls.
//
// Keys are Windows virtual-key codes on every platform (the SDL presenter translates).  Controller inputs are SDL
// controller buttons 0..20 plus the two analog triggers (21, 22); -1 / 0 mean "nothing".  The table is shared by the
// presenters (keyboard), rr_pad.cpp (controllers) and the Options page (editing); the game itself only ever sees PSP bits.

#include <cstdint>
#include <string>

namespace rr::bind {

enum Action : int {
    Up, Down, Left, Right, Cross, Circle, Square, Triangle, L, R, Start, Select,   // PSP buttons
    StickLeft, StickRight, StickUp, StickDown,                                       // keys that push the analog nub (keyboard only)
    kActionCount
};
constexpr int kButtonActions = StickLeft;   // the first 12 actions are PSP buttons
constexpr int kSlots = 2;

constexpr int kPadLeftTrigger = 21, kPadRightTrigger = 22, kPadInputs = 23;

struct Map {
    int key[kActionCount][kSlots]{};   // virtual-key codes, 0 = none
    int pad[kActionCount][kSlots]{};   // controller inputs, -1 = none (only the first kButtonActions rows are used)
};

Map defaults();
bool is_default_keys(const Map &m);
bool is_default_pad(const Map &m);

const char *action_name(int a);                   // "Cross" (ini / command-line names)
const char *action_label(int a);                  // "Accelerate / OK (Cross)" (Options page)
std::uint32_t psp_bit(int a);                     // sceCtrl bit of a button action (0 for the stick keys)

// Keys.
std::string key_name(int vk);                     // "Z", "Left", "Num 0", "Left Shift"; empty for 0
std::string key_short_name(int vk);               // key_name() shortened to fit a button picture ("RShft", "PgUp", ";")
int key_from_name(const std::string &s);          // a name from key_name() or a number; 0 if unknown
bool key_bindable(int vk);                        // false for Esc, F1-F12, Insert / Delete / Home / Scroll Lock (hot keys), Windows keys, ...

// Controller inputs; `style` 0 = Xbox names (A, B, LB, ...), 1 = PlayStation names (Cross, Circle, L1, ...).
std::string pad_name(int id, int style);
int pad_from_name(const std::string &s);          // "A", "LT", ... or a number; -1 if unknown

// ini / command line.  Format "Cross=90,0;Square=65,-" style lists (numbers in the command line, names in the ini).
std::string serialize_keys(const Map &m);         // numbers, e.g. "Up=38,0;Down=40,0;..."
std::string serialize_pad(const Map &m);
void parse_keys(const std::string &s, Map &m);    // unknown names are ignored; missing ones keep their value
void parse_pad(const std::string &s, Map &m);

// The table in use.
void set(const Map &m);
Map get();

// ---- reading ----
// `down(vk)` tells whether a key is held.  Returns PSP bits / nub position.
std::uint32_t keyboard_buttons(bool (*down)(int vk));
void keyboard_stick(bool (*down)(int vk), std::uint8_t &lx, std::uint8_t &ly);
// `held` = bit i set while controller input i is held (see kPadInputs); `triggers` = the "Triggers as pedals" setting.
std::uint32_t pad_buttons(std::uint32_t held, bool triggers);

// The action that currently uses a key / controller input (not counting `except_action`/`except_slot`); -1 if none.
int find_key(const Map &m, int vk, int except_action, int except_slot);
int find_pad(const Map &m, int id, int except_action, int except_slot);

} // namespace rr::bind
