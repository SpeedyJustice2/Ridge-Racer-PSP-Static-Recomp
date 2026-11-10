#include "rr_bindings.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <mutex>

namespace rr::bind {
namespace {

constexpr const char *kNames[kActionCount] = {"Up", "Down", "Left", "Right", "Cross", "Circle", "Square", "Triangle", "L", "R", "Start", "Select",
                                              "StickLeft", "StickRight", "StickUp", "StickDown"};
constexpr const char *kLabels[kActionCount] = {
    "D-pad up", "D-pad down", "D-pad left", "D-pad right (steer)",
    "Cross: accelerate, OK", "Circle: back", "Square: brake", "Triangle", "L button", "R button", "Start", "Select",
    "Steer left (stick)", "Steer right (stick)", "Stick up", "Stick down"};
constexpr std::uint32_t kBits[kActionCount] = {0x0010u, 0x0040u, 0x0080u, 0x0020u, 0x4000u, 0x2000u, 0x8000u, 0x1000u, 0x0100u, 0x0200u, 0x0008u, 0x0001u, 0u, 0u, 0u, 0u};

std::mutex g_mu;
Map g_map = defaults();

std::string lower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(const std::string &s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

bool all_digits(const std::string &s) {
    if (s.empty()) return false;
    std::size_t i = (s[0] == '-') ? 1u : 0u;
    if (i >= s.size()) return false;
    for (; i < s.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}

const char *const kPadXbox[kPadInputs] = {"A", "B", "X", "Y", "Back", "Guide", "Start", "L-Stick click", "R-Stick click", "LB", "RB",
                                          "D-Pad up", "D-Pad down", "D-Pad left", "D-Pad right", "Misc", "Paddle 1", "Paddle 2", "Paddle 3", "Paddle 4",
                                          "Touchpad", "LT", "RT"};
const char *const kPadSony[kPadInputs] = {"Cross", "Circle", "Square", "Triangle", "Select", "PS", "Options", "L3", "R3", "L1", "R1",
                                          "D-Pad up", "D-Pad down", "D-Pad left", "D-Pad right", "Mute", "Paddle 1", "Paddle 2", "Paddle 3", "Paddle 4",
                                          "Touchpad", "L2", "R2"};

} // namespace

Map defaults() {
    Map m;
    for (int a = 0; a < kActionCount; ++a) { m.key[a][0] = m.key[a][1] = 0; m.pad[a][0] = m.pad[a][1] = -1; }
    const auto k = [&](int a, int k0, int k1 = 0) { m.key[a][0] = k0; m.key[a][1] = k1; };
    k(Up, 0x26); k(Down, 0x28); k(Left, 0x25); k(Right, 0x27);
    k(Cross, 'Z'); k(Circle, 'X'); k(Square, 'A'); k(Triangle, 'S'); k(L, 'Q'); k(R, 'E');
    k(Start, 0x0D); k(Select, 0xA1, 0x08);
    k(StickLeft, 'J'); k(StickRight, 'L'); k(StickUp, 'I'); k(StickDown, 'K');
    const auto p = [&](int a, int p0, int p1 = -1) { m.pad[a][0] = p0; m.pad[a][1] = p1; };
    p(Up, 11); p(Down, 12); p(Left, 13); p(Right, 14);
    p(Cross, 0, kPadRightTrigger); p(Circle, 1); p(Square, 2, kPadLeftTrigger); p(Triangle, 3);
    p(L, 9); p(R, 10); p(Start, 6); p(Select, 4, 20);
    return m;
}

bool is_default_keys(const Map &m) {
    const Map d = defaults();
    for (int a = 0; a < kActionCount; ++a) for (int s = 0; s < kSlots; ++s) if (m.key[a][s] != d.key[a][s]) return false;
    return true;
}
bool is_default_pad(const Map &m) {
    const Map d = defaults();
    for (int a = 0; a < kButtonActions; ++a) for (int s = 0; s < kSlots; ++s) if (m.pad[a][s] != d.pad[a][s]) return false;
    return true;
}

const char *action_name(int a) { return a >= 0 && a < kActionCount ? kNames[a] : "?"; }
const char *action_label(int a) { return a >= 0 && a < kActionCount ? kLabels[a] : "?"; }
std::uint32_t psp_bit(int a) { return a >= 0 && a < kActionCount ? kBits[a] : 0u; }

std::string key_name(int vk) {
    if (vk <= 0) return {};
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, static_cast<char>(vk));
    if (vk >= 0x60 && vk <= 0x69) return "Num " + std::to_string(vk - 0x60);
    if (vk >= 0x70 && vk <= 0x87) return "F" + std::to_string(vk - 0x70 + 1);
    switch (vk) {
    case 0x08: return "Backspace";
    case 0x09: return "Tab";
    case 0x0D: return "Enter";
    case 0x13: return "Pause";
    case 0x14: return "Caps Lock";
    case 0x1B: return "Esc";
    case 0x20: return "Space";
    case 0x21: return "Page Up";
    case 0x22: return "Page Down";
    case 0x23: return "End";
    case 0x24: return "Home";
    case 0x25: return "Left";
    case 0x26: return "Up";
    case 0x27: return "Right";
    case 0x28: return "Down";
    case 0x2D: return "Insert";
    case 0x2E: return "Delete";
    case 0x6A: return "Num *";
    case 0x6B: return "Num +";
    case 0x6D: return "Num -";
    case 0x6E: return "Num .";
    case 0x6F: return "Num /";
    case 0x91: return "Scroll Lock";
    case 0xA0: return "Left Shift";
    case 0xA1: return "Right Shift";
    case 0xA2: return "Left Ctrl";
    case 0xA3: return "Right Ctrl";
    case 0xA4: return "Left Alt";
    case 0xA5: return "Right Alt";
    case 0xBA: return "Semicolon";
    case 0xBB: return "Equals";
    case 0xBC: return "Comma";
    case 0xBD: return "Minus";
    case 0xBE: return "Period";
    case 0xBF: return "Slash";
    case 0xC0: return "Grave";
    case 0xDB: return "Left Bracket";
    case 0xDC: return "Backslash";
    case 0xDD: return "Right Bracket";
    case 0xDE: return "Quote";
    default: break;
    }
    char b[24];
    std::snprintf(b, sizeof b, "Key %d", vk);
    return b;
}

std::string key_short_name(int vk) {
    switch (vk) {
    case 0x08: return "Bksp";
    case 0x0D: return "Ent";
    case 0x14: return "Caps";
    case 0x20: return "Spc";
    case 0x21: return "PgUp";
    case 0x22: return "PgDn";
    case 0xA0: return "LShft";
    case 0xA1: return "RShft";
    case 0xA2: return "LCtrl";
    case 0xA3: return "RCtrl";
    case 0xA4: return "LAlt";
    case 0xA5: return "RAlt";
    case 0xBA: return ";";
    case 0xBB: return "=";
    case 0xBC: return ",";
    case 0xBD: return "-";
    case 0xBE: return ".";
    case 0xBF: return "/";
    case 0xC0: return "`";
    case 0xDB: return "[";
    case 0xDC: return "\\";
    case 0xDD: return "]";
    case 0xDE: return "'";
    default: break;
    }
    if (vk >= 0x60 && vk <= 0x69) return "N" + std::to_string(vk - 0x60);
    std::string n = key_name(vk);
    if (n.size() > 5) n.resize(5);
    return n;
}

int key_from_name(const std::string &text) {
    const std::string t = lower(trim(text));
    if (t.empty() || t == "none" || t == "-") return 0;
    if (all_digits(t)) { const long v = std::strtol(t.c_str(), nullptr, 10); return v > 0 && v < 256 ? static_cast<int>(v) : 0; }
    for (int vk = 1; vk < 256; ++vk) if (lower(key_name(vk)) == t) return vk;
    return 0;
}

bool key_bindable(int vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return true;
    if (vk >= 0x60 && vk <= 0x6F && vk != 0x6C) return true;     // numpad
    if (vk >= 0x7C && vk <= 0x87) return true;                    // F13-F24 (F1-F12 are the port's hot keys)
    switch (vk) {
    case 0x08: case 0x09: case 0x0D: case 0x14: case 0x20: case 0x21: case 0x22: case 0x23:
    case 0x25: case 0x26: case 0x27: case 0x28:
    case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5:
    case 0xBA: case 0xBB: case 0xBC: case 0xBD: case 0xBE: case 0xBF: case 0xC0: case 0xDB: case 0xDC: case 0xDD: case 0xDE:
        return true;
    default: return false;   // Esc, F1-F12, Home / Insert / Delete / Scroll Lock (developer hot keys), Windows keys, media keys, ...
    }
}

std::string pad_name(int id, int style) {
    if (id < 0 || id >= kPadInputs) return {};
    return style == 1 ? kPadSony[id] : kPadXbox[id];
}

int pad_from_name(const std::string &text) {
    const std::string t = lower(trim(text));
    if (t.empty() || t == "none" || t == "-") return -1;
    if (all_digits(t)) { const long v = std::strtol(t.c_str(), nullptr, 10); return v >= 0 && v < kPadInputs ? static_cast<int>(v) : -1; }
    for (int i = 0; i < kPadInputs; ++i) if (lower(kPadXbox[i]) == t || lower(kPadSony[i]) == t) return i;
    return -1;
}

namespace {

std::string serialize(const Map &m, bool pad) {
    std::string o;
    const int n = pad ? kButtonActions : kActionCount;
    for (int a = 0; a < n; ++a) {
        if (!o.empty()) o += ';';
        o += kNames[a];
        o += '=';
        o += std::to_string(pad ? m.pad[a][0] : m.key[a][0]);
        o += ',';
        o += std::to_string(pad ? m.pad[a][1] : m.key[a][1]);
    }
    return o;
}

void parse(const std::string &s, Map &m, bool pad) {
    std::size_t pos = 0;
    while (pos <= s.size()) {
        std::size_t end = s.find(';', pos);
        if (end == std::string::npos) end = s.size();
        const std::string item = s.substr(pos, end - pos);
        pos = end + 1;
        const auto eq = item.find('=');
        if (eq == std::string::npos) continue;
        const std::string name = trim(item.substr(0, eq));
        int a = -1;
        for (int i = 0; i < kActionCount; ++i) if (lower(name) == lower(kNames[i])) a = i;
        if (a < 0 || (pad && a >= kButtonActions)) continue;
        const std::string rest = item.substr(eq + 1);
        const auto comma = rest.find(',');
        const std::string s0 = comma == std::string::npos ? rest : rest.substr(0, comma);
        const std::string s1 = comma == std::string::npos ? std::string{} : rest.substr(comma + 1);
        if (pad) { m.pad[a][0] = pad_from_name(s0); m.pad[a][1] = pad_from_name(s1); }
        else { m.key[a][0] = key_from_name(s0); m.key[a][1] = key_from_name(s1); }
        if (!pad && m.key[a][0] == 0 && m.key[a][1] != 0) { m.key[a][0] = m.key[a][1]; m.key[a][1] = 0; }
        if (pad && m.pad[a][0] < 0 && m.pad[a][1] >= 0) { m.pad[a][0] = m.pad[a][1]; m.pad[a][1] = -1; }
        if (!pad && m.key[a][0] == 0 && a < kButtonActions) m.key[a][0] = defaults().key[a][0];   // a button always keeps one key
        if (!pad && m.key[a][0] == 0) m.key[a][0] = defaults().key[a][0];
    }
}

} // namespace

std::string serialize_keys(const Map &m) { return serialize(m, false); }
std::string serialize_pad(const Map &m) { return serialize(m, true); }
void parse_keys(const std::string &s, Map &m) { parse(s, m, false); }
void parse_pad(const std::string &s, Map &m) { parse(s, m, true); }

void set(const Map &m) { std::lock_guard<std::mutex> lock(g_mu); g_map = m; }
Map get() { std::lock_guard<std::mutex> lock(g_mu); return g_map; }

std::uint32_t keyboard_buttons(bool (*down)(int vk)) {
    const Map m = get();
    std::uint32_t o = 0;
    for (int a = 0; a < kButtonActions; ++a)
        for (int s = 0; s < kSlots; ++s)
            if (m.key[a][s] != 0 && down(m.key[a][s])) { o |= kBits[a]; break; }
    return o;
}

void keyboard_stick(bool (*down)(int vk), std::uint8_t &lx, std::uint8_t &ly) {
    const Map m = get();
    const auto held = [&](int a) { return (m.key[a][0] != 0 && down(m.key[a][0])) || (m.key[a][1] != 0 && down(m.key[a][1])); };
    if (held(StickLeft)) lx = 0;
    if (held(StickRight)) lx = 255;
    if (held(StickUp)) ly = 0;
    if (held(StickDown)) ly = 255;
}

std::uint32_t pad_buttons(std::uint32_t held, bool triggers) {
    if (!triggers) held &= ~((1u << kPadLeftTrigger) | (1u << kPadRightTrigger));
    const Map m = get();
    std::uint32_t o = 0;
    for (int a = 0; a < kButtonActions; ++a)
        for (int s = 0; s < kSlots; ++s)
            if (m.pad[a][s] >= 0 && (held & (1u << m.pad[a][s])) != 0u) { o |= kBits[a]; break; }
    return o;
}

int find_key(const Map &m, int vk, int except_action, int except_slot) {
    for (int a = 0; a < kActionCount; ++a)
        for (int s = 0; s < kSlots; ++s)
            if (!(a == except_action && s == except_slot) && m.key[a][s] == vk) return a;
    return -1;
}

int find_pad(const Map &m, int id, int except_action, int except_slot) {
    for (int a = 0; a < kButtonActions; ++a)
        for (int s = 0; s < kSlots; ++s)
            if (!(a == except_action && s == except_slot) && m.pad[a][s] == id) return a;
    return -1;
}

} // namespace rr::bind
