#pragma once
namespace nexus {
constexpr int W = 228, H = 214;
struct Gate {
    HWND h = nullptr;
    DWORD start = 0, last = 0, settling = 0, sample = 0;
    int pick = -1, driver = -1, clear = 0;
    bool shown = false, loading = false, confirmed = false;
};
static Gate gate[4];
static vector<DWORD> atlas;
static void build() {
    if (!atlas.empty())
        return;
    atlas.resize(W * H * 40);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            double dx = x - 114, dy = y - 107, r = hypot(dx, dy), a = atan2(dy, dx);
            unsigned key = (x * 737u + y * 1237u + x * y * 151u) % 691;
            for (int f = 0; f < 40; f++) {
                double u = 6.2831853 * f / 40;
                double d = r + 4 * sin(a * 4 - u) + 3 * cos(3 * a + u);
                DWORD col = 0x080c27;
                if (r < 101)
                    col = 0x0b1233;
                if (d < 84)
                    col = 0x122557;
                if (d < 72)
                    col = 0x193d95;
                if (d < 65)
                    col = 0x296eee;
                if (d < 60)
                    col = 0x37dcff;
                if (d < 57)
                    col = 0x1440a1;
                if (d < 50)
                    col = 0x101757;
                if (d < 44)
                    col = 0x080d34;
                if (abs(r - 86) < .72 || abs(r - 91) < .62)
                    col = 0x435cab;
                if (r > 36 && r < 84 && sin(a * 5 - u * 2 + r * .17) > .93)
                    col = r < 64 ? 0xb9ffff : 0x418aec;
                if (key < 4 && r > 39)
                    col = sin(u + key) > .1 ? 0xffdf99 : 0x5979d9;
                if (x == 1 || y == 1 || x == W - 2 || y == H - 2)
                    col = 0x338fdb;
                atlas[(f * H + y) * W + x] = col;
            }
        }
    for (int f = 0; f < 40; f++)
        for (int j = 0; j < 400; j++) {
            double a = j * .015708;
            int x = 114 + int(round(29 * cos(a))), y = 107 + int(round(13 * sin(2 * a)));
            for (int i = -2; i <= 2; i++)
                for (int k = -2; k <= 2; k++)
                    if (abs(i) + abs(k) <= 2)
                        atlas[(f * H + y + k) * W + x + i] =
                            abs(i) + abs(k) == 2 ? 0x689cff
                                                 : (cos(a - 6.283 * f / 40) > .6 ? 0xffdf8d : 0xe0ffff);
        }
}
void hide(int i) {
    auto &g = gate[i];
    g.settling = g.sample = 0;
    g.clear = 0;
    g.loading = g.confirmed = false;
    g.pick = g.driver = -1;
    if (g.shown) {
        ShowWindow(g.h, SW_HIDE);
        g.shown = false;
        portalUp = false;
        for (auto &q : gate)
            portalUp |= q.shown;
    }
}
void clearAll() {
    for (int i = 0; i < 4; i++)
        hide(i);
}
bool loading() {
    for (auto &g : gate)
        if (g.loading)
            return true;
    return false;
}
void update(HWND win, bool active) {
    bool want[4] = {};
    if (win && active && IsWindowVisible(layer) && !IsIconic(win))
        for (auto &p : pads)
            if (p.target >= 0 && p.target < 4 &&
                (p.mode == MOVING || p.mode == LIST || p.mode == VERIFY || p.mode == CONFIRM)) {
                want[p.target] = true;
                auto &g = gate[p.target];
                g.pick = p.choice;
                g.driver = int(&p - pads);
                g.confirmed = p.mode == CONFIRM;
                g.settling = 0;
                g.clear = 0;
            }
    for (int i = 0; i < 4; i++) {
        auto &g = gate[i];
        DWORD now = GetTickCount();
        bool visible = win && active && IsWindowVisible(layer) && !IsIconic(win);
        if (!want[i] && visible && g.loading) {
            // Only a successful confirmation earns a visual tail; Back/cancel clears it.
            bool done = g.driver >= 0 && pads[g.driver].mode == DONE && artPick[i] == g.pick;
            if (g.confirmed && done) {
                if (!g.settling) {
                    g.settling = now;
                    g.sample = monitor50::stamp;
                    g.clear = 0;
                }
                if (monitor50::valid(win) && g.sample != monitor50::stamp) {
                    g.sample = monitor50::stamp;
                    int white = 0, total = 0;
                    for (int y = 332; y < 507; y += 19)
                        for (int x = 23 + 238 * i; x < 218 + 238 * i; x += 21) {
                            DWORD c = monitor50::px(x, y);
                            white +=
                                ((c >> 16) & 255) > 225 && ((c >> 8) & 255) > 225 && (c & 255) > 225;
                            ++total;
                        }
                    g.clear = white * 3 > total ? 0 : g.clear + 1;
                }
                // Readback is asynchronous; never wait on it or retain a stale overlay forever.
                want[i] = now - g.settling < 2500 && (now - g.settling < 250 || g.clear < 3);
            }
            if (!want[i]) {
                g.settling = 0;
                g.confirmed = false;
                g.clear = 0;
            }
        }
        bool border = !want[i] && win && active && IsWindowVisible(layer) && !IsIconic(win);
        if (!want[i] && !border) {
            hide(i);
            continue;
        }
        if (g.shown && g.loading == want[i] && now - g.last < (border ? 55u : 30u))
            continue;
        if (g.loading != want[i]) {
            g.start = now;
            g.loading = want[i];
        }
        if (!border)
            build();
        if (!g.h)
            g.h = CreateWindowExW(
                WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"",
                WS_POPUP, 0, 0, 1, 1, win, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (!g.h)
            continue;
        if (!g.shown)
            g.start = now;
        g.last = now;
        RECT r;
        GetClientRect(win, &r);
        double z = min(r.right / 960., r.bottom / 540.);
        POINT dst = {LONG((r.right - z * 960) / 2 + z * (9 + 238 * i)),
                     LONG((r.bottom - z * 540) / 2 + z * 309)},
              src = {};
        ClientToScreen(win, &dst);
        SIZE size = {LONG(round(z * W)), LONG(round(z * 217))};
        HDC dc = GetDC(nullptr), mem = CreateCompatibleDC(dc);
        auto bmp = CreateCompatibleBitmap(dc, size.cx, size.cy);
        auto prev = SelectObject(mem, bmp);
        BITMAPINFO bi = {};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB};
        int f = ((now - g.start) / 34) % 40;
        if (border) {
            static DWORD rim[W * H];
            DWORD col = pulse::tint(i);
            fill_n(rim, W * H, pulse::key);
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    if (y > 9 && y < H - 10 && x == 3)
                        x = W - 3;
                    int dx = min(x, W - 1 - x), dy = min(y, H - 1 - y), e = min(dx, dy);
                    if (e >= 3 && dx + dy > 9)
                        continue;
                    int a = y < dx            ? x
                            : x > W - 1 - dy  ? W + y
                            : y >= H - 1 - dx ? 2 * W + H - x
                                              : 2 * W + 2 * H - y;
                    int q = (a + 880 - int(now / 9 % 880)) % 220;
                    DWORD c = e == 0   ? 0x070822
                              : e == 1 ? col
                              : e == 3 ? 0x171235
                                       : pulse::blend(0x1b104c, col, 55 + int(95 * (1 + sin(.074 * q))));
                    if (e >= 2 && e < 5 && (q < 3 || q == 22 || q == 49))
                        c = q < 3 ? 0xffffff : 0x89dfff;
                    if (dx + dy == 7)
                        c = 0xffdd96;
                    rim[y * W + x] = c;
                }
            StretchDIBits(mem, 0, 0, size.cx, size.cy, 0, 0, W, H, rim, &bi, DIB_RGB_COLORS, SRCCOPY);
        } else {
            StretchDIBits(mem, 0, 0, size.cx, size.cy, 0, 0, W, H, atlas.data() + f * W * H, &bi,
                          DIB_RGB_COLORS, SRCCOPY);
            RECT stripe = {0, 0, size.cx, max(2L, LONG(2 * z))};
            SetDCBrushColor(mem, tints[i]);
            FillRect(mem, &stripe, (HBRUSH)GetStockObject(DC_BRUSH));
            static HFONT caption =
                CreateFontW(-14, 0, 0, 0, 900, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Arial Black");
            SelectObject(mem, caption);
            SetBkMode(mem, TRANSPARENT);
            SetTextColor(mem, RGB(194, 249, 255));
            SetTextAlign(mem, TA_CENTER);
            TextOutW(mem, size.cx / 2, size.cy * 84 / 100, L"CARGANDO INFINITY", 17);
        }
        BOOL ok =
            UpdateLayeredWindow(g.h, dc, &dst, &size, mem, &src, pulse::key, nullptr, ULW_COLORKEY);
        SelectObject(mem, prev);
        DeleteObject(bmp);
        DeleteDC(mem);
        ReleaseDC(nullptr, dc);
        if (ok && !g.shown) {
            ShowWindow(g.h, SW_SHOWNOACTIVATE);
            g.shown = true;
            portalUp = true;
        }
    }
}
} // namespace nexus
