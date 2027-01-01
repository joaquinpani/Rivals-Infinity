#pragma once
// Optional, window-local keyboard controller for the custom selector.
// No global keyboard hooks or operating-system input injection.
namespace keyboard50 {
static bool enabled = false, down[256] = {}, pending[256] = {};
static DWORD packet = 1;
static DWORD slot = 4;
static DWORD available() {
    XINPUT_STATE native = {};
    bool empty = true;
    for (DWORD i = 0; i < 4; i++)
        if (XInputGetState(i, &native) != ERROR_DEVICE_NOT_CONNECTED)
            empty = false;
    if (empty)
        return 0;
    // Prefer an empty slot above zero so connecting a first physical pad later
    // cannot take the keyboard's logical player away.
    for (int i = 1; i <= 3; i++)
        if (XInputGetState(i, &native) == ERROR_DEVICE_NOT_CONNECTED)
            return i;
    return XInputGetState(0, &native) == ERROR_DEVICE_NOT_CONNECTED ? 0 : 4;
}
static void reserve() {
    static bool once = false;
    if (!once) {
        once = true;
        slot = available();
        XINPUT_STATE native = {};
        if (slot == 0 && XInputGetState(1, &native) == ERROR_DEVICE_NOT_CONNECTED) {
            enabled = true;
            info("Keyboard automatic without controller port 0");
        }
    }
}
static void clear() {
    fill_n(down, 256, false);
    fill_n(pending, 256, false);
    ++packet;
}
static bool key(UINT msg, WPARAM vk, LPARAM l) {
    if (msg == WM_KILLFOCUS) {
        clear();
        return false;
    }
    if (vk >= 256 || (msg != WM_KEYDOWN && msg != WM_KEYUP))
        return false;
    if (vk == VK_F6) {
        if (msg == WM_KEYDOWN && !(l & (1L << 30))) {
            if (!enabled)
                slot = available();
            enabled = !enabled && slot < 4;
            clear();
            info("Keyboard F6 enabled %d port %u", enabled, slot);
        }
        return true;
    }
    if (!enabled && vk == 'J' && msg == WM_KEYDOWN && !(l & (1L << 30))) {
        slot = available();
        enabled = slot < 4;
        clear();
        info("Keyboard J port %u", slot);
    }
    if (!enabled)
        return false;
    switch (vk) {
    case 'W':
    case 'A':
    case 'S':
    case 'D':
    case 'J':
    case 'K':
    case 'U':
    case 'I':
    case 'Q':
    case 'E':
    case 'H':
    case 'L':
    case 'O':
    case VK_UP:
    case VK_DOWN:
    case VK_LEFT:
    case VK_RIGHT:
    case VK_RETURN:
    case 'Z':
    case 'X':
#ifdef RITMO_TEST
        info("Play %u %u", UINT(vk), msg);
#endif
        if (msg == WM_KEYDOWN && !down[vk])
            pending[vk] = true;
        down[vk] = msg == WM_KEYDOWN;
        ++packet;
        return true;
    }
    return false;
}
static void read(XINPUT_STATE *st) {
    *st = {};
    st->dwPacketNumber = packet;
    if (!gameWindow())
        return;
    auto &p = st->Gamepad;
    // A key can be pressed and released in the same message pump.
    bool held[256];
    bool consumed = false;
    for (int i = 0; i < 256; i++) {
        held[i] = pending[i] || down[i];
        consumed |= pending[i] && !down[i];
        pending[i] = false;
    }
    if (consumed)
        ++packet;
    int x = int(held['D'] || held[VK_RIGHT]) - int(held['A'] || held[VK_LEFT]);
    int y = int(held['W'] || held[VK_UP]) - int(held['S'] || held[VK_DOWN]);
    p.sThumbLX = SHORT(32767 * x);
    p.sThumbLY = SHORT(32767 * y);
    p.wButtons = ((held['J'] || held['Z']) ? 4096 : 0) | ((held['K'] || held['X']) ? 8192 : 0) |
                 (held['U'] ? 16384 : 0) | (held['I'] ? 32768 : 0) | (held['Q'] ? 256 : 0) |
                 (held['E'] ? 512 : 0) | ((held['H'] || held[VK_RETURN]) ? 16 : 0) |
                 (held['O'] ? 32 : 0);
#ifdef RITMO_TEST
    static DWORD reported = 0;
    if (reported != packet) {
        info("Input %u %d %d", p.wButtons, x, y);
        reported = packet;
    }
#endif
    if (held['L'])
        p.bRightTrigger = 255;
}
} // namespace keyboard50
