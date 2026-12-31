#pragma once
namespace story {
using namespace pulse;
static bool active = false, blocked[4] = {};
static WORD previous[4] = {};
static DWORD opened = 0;
// The two frames have the same four jewel colours in opposite orders.
static int button(HWND h) {
    if (!h || inside || pulse::armed || pulse::roll || pulse::shutters::armed ||
        pulse::shutters::start || !monitor50::valid(h))
        return 0;
    auto px = monitor50::px;
    const DWORD c[] = {0x65ecfe, 0xac66fa, 0xffce65, 0xc3faf1};
    for (int y = 98; y < 242; y += 2)
        for (int x = 430; x < 919; x += 3) {
            for (int i : {0, 3}) {
                if (!similar(px(x, y), c[i], 24))
                    continue;
                for (int step : {12, 11, 13, 6}) {
                    if (similar(px(x + step, y), c[i ? 2 : 1], 24) &&
                        similar(px(x + step * 2, y), c[i ? 1 : 2], 24) &&
                        similar(px(x + step * 3, y), c[3 - i], 24))
                        return i ? 2 : 1;
                }
            }
        }
    return 0;
}
// Draw at 480x270, doubling every pixel without texture filtering.
static DWORD scene[W * H], exitAt = 0, lastDraw = 0;
static int dx = 0;
static void rect(int x, int y, int w, int h, DWORD col) {
    box(2 * (dx + x), y * 2, w * 2, h * 2, col);
}
static void glint(int x, int y, int r) {
    if (r < 1)
        return;
    rect(x - r, y, 2 * r + 1, 1, 0xffcf71);
    rect(x, y - r, 1, 2 * r + 1, 0xffcf71);
    rect(x - 1, y - 1, 3, 3, 0xfffce0);
}
static void word(const char *s, int cx, int y, int scale, DWORD col, bool fat = false) {
    int advance = y == 157 ? 11 : 6 * scale + (fat ? 1 : 0),
        x = cx - (int(strlen(s)) * advance - scale) / 2;
    for (; *s; ++s, x += advance) {
        auto k = strchr(letters, *s);
        if (!k)
            continue;
        auto g = glyph[k - letters];
        for (int r = 0; r < 7; r++) {
            char row[] = {g[2 * r], g[2 * r + 1], 0};
            int bits = int(strtol(row, nullptr, 16));
            for (int j = 0; j < 5; j++)
                if (bits & (16 >> j))
                    rect(x + j * scale, y + r * scale, scale + fat, scale, col);
        }
    }
}
static void crest(double t) {
    int x = 89, y = 128;
    for (int j = -54; j <= 54; j++) {
        int r = int(sqrt(54 * 54 - j * j));
        rect(x - r, y + j, 2 * r + 1, 1, 0x090823);
        for (int k : {50, 48, 45, 44, 39}) {
            if (abs(j) > k)
                continue;
            r = int(sqrt(k * k - j * j));
            rect(x - r, y + j, 2 * r + 1, 1,
                 k == 50   ? 0xffc04d
                 : k == 48 ? 0x67346b
                 : k == 45 ? 0xfff2a1
                 : k == 44 ? 0x361b64
                           : blend(0x481e92, 0x15123a, (j + 39) * 3));
        }
    }
    for (int i = 0; i < 32; i++) {
        double a = i * 6.283185 / 32 + t * .15;
        rect(x + int(46 * cos(a)), y + int(46 * sin(a)), 2, 2, i % 4 ? 0x653673 : 0xffec91);
    }
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < 230; i++) {
            double a = i * 6.283185 / 230;
            int u = int(round(33 * sin(a))), v = int(round(15 * sin(2 * a)));
            int r = 5 - k;
            rect(x + u - r, y + v - r + (k == 0 ? 2 : 0), r * 2 + 1, r * 2 + 1,
                 k == 0   ? 0x0b061f
                 : k == 1 ? 0xda602c
                 : k == 2 ? 0xffc134
                 : v < 0  ? 0xfffee4
                          : 0xffdf77);
        }
    glint(x + int(33 * sin(t * 2.7)), y + int(15 * sin(t * 5.4)), 5);
    glint(54, 94, 4);
    glint(122, 163, 3);
}
static void draw(double t, double out) {
    double u = 1 - pow(1 - sat(t / .46), 3), fade = sat(t / .23) * (1 - out);
    int shade = int(172 * fade);
    for (int i = 0; i < W * H; i++)
        pix[i] = blend(scene[i], 0x09051f, shade);
    dx = int((1 - u) * 560 - out * out * 565 - 5 * sin(3.14159 * sat((t - .30) / .24)));
    for (int j = 0; j < 26; j++) {
        int y = 57 + (j * 73) % 143, x = 480 - int(fmod(t * 520 + j * 31, 690.));
        if (t < .48 || out > 0)
            rect(x, y, 12 + (j * 11) % 84, 1 + j % 2, j % 2 ? 0xffcf67 : 0xb680fe);
    }
    // Local's cut corners, flat inks and asymmetric focus tab.
    for (int y = 0; y < 112; y++) {
        int l = max(0, 17 - y), r = max(0, y - 94), left = 27 + l, right = 453 - r;
        int d = min(y, 111 - y);
        rect(left, 73 + y, right - left, 1, 0x090718);
        if (d < 3)
            continue;
        rect(left + 3, 73 + y, right - left - 6, 1, d < 5 ? 0xffcf52 : 0x271043);
        if (d < 6)
            continue;
        rect(left + 5, 73 + y, 182 - l, 1, 0x552896);
        rect(166 - y / 3, 73 + y, 282 - r + y / 3, 1, y < 77 ? 0x37195b : 0x190f32);
        for (int j = 0; j < 3; j++)
            rect(157 + j * 4 - y / 3, 73 + y, 2, 1, j ? 0xc487ff : 0xffdb80);
        if (y % 3 == 0)
            for (int x = 34 + (y % 2) * 2; x < 146 - y / 4; x += 4)
                rect(x, y + 73, 1, 1, 0x9265d5);
    }
    for (int y = 0; y < 21; y++)
        rect(177 - y / 2, 69 + y, 135, 1, y < 2 || y > 18 ? 0x080516 : 0xffcb53);
    word("MODO HISTORIA", 239, 76, 1, 0x150b22, true);
    arcade("INFINITY", dx * 2 + 594, 238, 8, 0xffffff, 0x070516);
    word("DISPONIBLE EN", 220, 157, 2, 0xffffff);
    word("ENERO DE 2027", 371, 157, 2, 0xffd467);
    crest(t);
    glint(425, 91, int(4 + 3 * sin(t * 4)));
    for (int j = 0; j < 32; j++) {
        int x = 189 + (31 - j) / 3;
        rect(x, 186 + j, 94, 1, 0x05061b);
        if (j >= 3 && j < 29)
            rect(x + 3, 186 + j, 88, 1, j < 5 ? 0xfff4b4 : j < 26 ? 0xffcb54 : 0xce7627);
    }
    arcade("OK", dx * 2 + 484, 401, 3, 0x08051a, 0xfff7dd);
    for (int j = -5; j <= 5; j++)
        rect(220 - abs(j) + int(2 * sin(t * 6)), 201 + j, 3, 1, 0x170d26);
    dx = 0;
    if (t < .46 || out > 0) {
        double k = out > 0 ? out : t / .46;
        int tip = int(550 - 700 * k);
        for (int i = 0; i < 68; i++) {
            int x = tip + (i * 1237) % 180, y = (i % 2 ? 67 : 187) + int(((i * 7457) % 41 - 20) * k);
            int w = 1 + (i * 73) % 23;
            rect(x, y, w, 1 + i % 2, i % 2 ? 0xffcf56 : 0xcda3ff);
            if (i % 11 == 0)
                glint(x, y, 3);
        }
    }
}
static void stop() {
    if (active)
        hide();
    active = false;
    exitAt = 0;
}
static void tick(HWND h) {
    if (!active)
        return;
    if (!h) {
        stop();
        return;
    }
    DWORD now = GetTickCount();
    if (now - lastDraw < 16)
        return;
    if (exitAt && now - exitAt >= 340) {
        stop();
        return;
    }
    lastDraw = now;
    draw((now - opened) * .001, exitAt ? sat((now - exitAt) / 340.) : 0);
    if (!show(h, 0, H, 255, true))
        stop();
}
static void open(HWND h) {
    init();
    copy_n(monitor50::view.rgb, W * H, scene);
    opened = GetTickCount();
    exitAt = lastDraw = 0;
    active = true;
    tick(h);
    if (active)
        sonido::play(sonido::Story);
    info("Historia Infinity aviso %d", active);
}
static void dismiss() {
    if (active && !exitAt) {
        exitAt = GetTickCount();
        sonido::play(sonido::StoryClose);
        info("Historia Infinity OK");
    }
}
static bool pad(HWND h, DWORD id, XINPUT_STATE *st) {
    const WORD keys = OK | MENU | BACK;
    WORD b = st->Gamepad.wButtons, edge = b & ~previous[id];
    previous[id] = b;
    if (!h) {
        if (active)
            stop();
        return false;
    }
    if (blocked[id] && !(b & keys))
        blocked[id] = false;
    if (active) {
        if ((edge & keys) && GetTickCount() - opened > 160)
            dismiss();
        blocked[id] = true;
    } else if (!blocked[id] && (edge & (OK | MENU)) && button(h) == 2) {
        blocked[id] = true;
        open(h);
    }
    if (!blocked[id])
        return false;
    st->Gamepad = {};
    st->dwPacketNumber = ++serial;
    return true;
}
static bool input(HWND h, UINT m, WPARAM w, LPARAM l) {
    static bool mouse = false;
    static WPARAM eaten = 0;
    if (m == WM_KILLFOCUS) {
        stop();
        mouse = false;
        eaten = 0;
        return false;
    }
    if (m == WM_LBUTTONUP && mouse) {
        mouse = false;
        return true;
    }
    if (m == WM_KEYUP && w == eaten) {
        eaten = 0;
        return true;
    }
    if (m == WM_KEYDOWN && w == eaten)
        return true;
    if (m != WM_LBUTTONDOWN && m != WM_KEYDOWN)
        return false;
    bool click = m == WM_LBUTTONDOWN;
    RECT r;
    GetClientRect(h, &r);
    double z = min(r.right / 960., r.bottom / 540.);
    if (z <= 0)
        return false;
    int x = int((short(LOWORD(l)) - (r.right - 960 * z) / 2) / z),
        y = int((short(HIWORD(l)) - (r.bottom - 540 * z) / 2) / z);
    if (active) {
        if (click ? (x >= 378 && x < 582 && y >= 374 && y < 429)
                  : (!(l & (1L << 30)) &&
                     (w == VK_RETURN || w == VK_SPACE || w == 'Z' || w == 'X' || w == VK_ESCAPE)))
            dismiss();
    } else {
        if (click) {
            if (x < 485 || x >= 955 || y < 100 || y >= 200 || !button(h))
                return false;
        } else if ((l & (1L << 30)) || (w != VK_RETURN && w != VK_SPACE && w != 'Z' && w != 'X') ||
                   button(h) != 2)
            return false;
        open(h);
    }
    if (click)
        mouse = true;
    else
        eaten = w;
    return true;
}
} // namespace story
