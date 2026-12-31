#pragma comment(lib, "Msimg32.lib")
#pragma once
#include <unordered_map>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
namespace pulse {
constexpr int W = 960, H = 540;
constexpr DWORD key = 0x010101;
static HWND overlay, cinema;
static DWORD *pix, born, last, press, armed, roll;
// El selector usa 960 x 540. La banda evita la franja de deteccion en y=266.
static bool returningFromMatch = false;
static bool banner, held[4], click;
static int count, slot[4], pick[4];
static HDC canvas, source;
static HBITMAP cards[4];
static double sat(double t) {
    return clamp(t, 0., 1.);
}
static double smooth(double t) {
    t = sat(t);
    return t * t * (3 - 2 * t);
}
static DWORD tint(int i) {
    auto c = tints[i];
    return RGB(GetBValue(c), GetGValue(c), GetRValue(c));
}
static DWORD blend(DWORD a, DWORD b, int k) {
    k = clamp(k, 0, 256);
    return (((a & 0xff00ff) * (256 - k) + (b & 0xff00ff) * k) >> 8 & 0xff00ff) |
           (((a & 0xff00) * (256 - k) + (b & 0xff00) * k) >> 8 & 0xff00);
}
static void init() {
    if (canvas)
        return;
    canvas = CreateCompatibleDC(nullptr);
    source = CreateCompatibleDC(nullptr);
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB};
    SelectObject(canvas, CreateDIBSection(canvas, &bi, DIB_RGB_COLORS, (void **)&pix, nullptr, 0));
    SetBkMode(canvas, TRANSPARENT);
    SetTextAlign(canvas, TA_CENTER | TA_TOP);
}
static void line(int x, int y, int u, int v, DWORD c, int r = 0) {
    int n = max(1, max(abs(x - u), abs(y - v)));
    for (int j = 0; j <= n; j++) {
        int a = x + (u - x) * j / n, b = y + (v - y) * j / n;
        for (int k = max(b - r, 0); k <= min(H - 1, b + r); k++)
            for (int m = max(a - r, 0); m <= min(W - 1, a + r); m++)
                if (abs(m - a) + abs(k - b) <= r)
                    pix[k * W + m] = c;
    }
}
static void loop(int x, int y, double size, double phase) {
    for (int pass = 0; pass < 4; pass++) {
        int u = x, v = y;
        for (int j = 1; j <= 320; j++) {
            double a = j * .019634954;
            int xx = x + int(size * sin(a)), yy = y + int(.44 * size * sin(2 * a));
            int r = int(min(34., size * .105));
            auto c = blend(0x7851ff, 0x46ecff, int(128 + 126 * sin(phase + a * 2)));
            line(u, v, xx, yy,
                 pass == 0   ? 0x201953
                 : pass == 1 ? c
                 : pass == 2 ? 0xe4ffff
                             : 0xffd980,
                 pass == 0   ? r + 4
                 : pass == 1 ? r + 1
                 : pass == 2 ? r / 2
                             : 0);
            u = xx;
            v = yy;
        }
    }
}
static void star(int x, int y, int r, DWORD c) {
    line(x - r, y, x + r, y, c);
    line(x, y - r * 2, x, y + r * 2, c);
}
static void title(int x, int y, const wchar_t *s, HFONT font, COLORREF color) {
    auto old = SelectObject(canvas, font);
    SetTextColor(canvas, color);
    TextOutW(canvas, x, y, s, lstrlenW(s));
    SelectObject(canvas, old);
}
static void hide() {
    if (overlay)
        ShowWindow(overlay, SW_HIDE);
    if (sonido::phase == sonido::ReadyBed)
        sonido::stage(sonido::Normal);
    sonido::silence(sonido::Hum);
    banner = false;
    readyCover = false;
    last = 0;
}
static bool show(HWND win, int y, int h, BYTE alpha, bool ready = false) {
    HWND &surface = h == H && !ready ? cinema : overlay;
    if (!surface)
        surface = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"",
            WS_POPUP, 0, 0, 1, 1, win, nullptr, GetModuleHandleW(nullptr), nullptr);
    RECT r;
    GetClientRect(win, &r);
    double z = min(r.right / 960., r.bottom / 540.);
    POINT dst = {LONG((r.right - z * 960) / 2), LONG((r.bottom - z * 540) / 2 + z * y)}, src = {};
    ClientToScreen(win, &dst);
    SIZE size = {LONG(round(z * W)), LONG(round(z * h))};
    HDC dc = GetDC(nullptr), mem = CreateCompatibleDC(dc);
    auto bmp = CreateCompatibleBitmap(dc, size.cx, size.cy);
    auto old = SelectObject(mem, bmp);
    StretchBlt(mem, 0, 0, size.cx, size.cy, canvas, 0, 0, W, h, SRCCOPY);
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, alpha, 0};
    bool ok = UpdateLayeredWindow(surface, dc, &dst, &size, mem, &src, key, &bf,
                                  h == H && !ready ? ULW_ALPHA : ULW_COLORKEY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, dc);
    if (ok && !IsWindowVisible(surface))
        SetWindowPos(surface, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    return ok;
}
#include "trajes.h"
#include "prisma.h"
#include "optica.h"
#include "eclipse.h"
static void movie(double clock) {
    if (clock < .53) {
        opening(clock);
        return;
    }
    double t = clock - .53;
    if (clock < 1.455) {
        static DWORD sky[H * W];
        if (!sky[0])
            for (int y = 0; y < H; y++)
                for (int x = 0; x < W; x++) {
                    double d = hypot(x - 480, y - 270), a = atan2(y - 270, x - 480);
                    sky[y * W + x] = blend(0x040619, 0x5133af,
                                           int(240 * exp(-d * .006) * (1 + .4 * sin(4 * a + d * .025))));
                }
        copy_n(sky, W * H, pix);
        for (int i = 0; i < 430; i++) {
            double a = 2.39996 * i,
                   r = fmod(i * 67.7 + t * (30 + i % 123) + 330 * smooth((t - .45) / .5), 610.);
            double l = r * (.014 + .17 * smooth((t - .35) / .5));
            int x = 480 + int(cos(a) * r), y = 270 + int(sin(a) * r);
            line(x, y, x + int(l * cos(a)), y + int(l * sin(a)), i % 7 ? 0x6556bd : 0xa0faff);
            if (i % 19 == 0)
                star(x, y, 2, 0xffe1a5);
        }
        for (int i = 0; i < 80; i++) {
            double a = i * 2.39996 + t * .36,
                   r = 148 + 39 * sin(i * 13 + t * 2) + 320 * smooth((t - .53) / .43);
            int x = 480 + int(cos(a) * r * 1.52), y = 270 + int(sin(a) * r * .71);
            line(x, y, x + int(12 * sin(a)), y - int(5 * cos(a)), i % 4 ? 0x5947ac : 0x79deff);
        }
        if (t < .97) {
            vortex(t);
            double z = smooth(t / .38), rush = sat((t - .48) / .49);
            double radius = 30 + 123 * z + 1130 * pow(rush, 4);
            loop(480, 270, radius, t * 8);
            for (int i = 0; i < 4; i++) {
                double a = t * 4 + i * 1.570796;
                flare(480 + int(radius * sin(a)), 270 + int(radius * .44 * sin(2 * a)), 12, 0xffdc86);
            }
        }
        optics::illuminate(t);
        // Preserve the logo geometry and snap its highlights to the sprite grid.
        for (int y = 0; y < H; y += 3)
            for (int x = 0; x < W; x += 3) {
                DWORD v = pix[(y + 1) * W + x + 1] & 0xf8f8f8;
                for (int j = 0; j < 3; j++)
                    fill_n(pix + (y + j) * W + x, 3, v);
            }
        if (t < .16) {
            int alpha = int(256 * (1 - smooth(t / .16)));
            for (int i = 0; i < W * H; i++)
                pix[i] = blend(pix[i], 0x010108, alpha);
        }
    } else {
        lineup(clock);
        if (clock >= 2.14)
            optics::illuminate(clock - 1.21);
    }
    int glow = int(246 * max(1 - smooth(abs(clock - 1.455) / .16), 1 - smooth(abs(clock - 2.14) / .15)));
    if (glow)
        for (int i = 0; i < W * H; i++)
            pix[i] = blend(pix[i], 0xf4faff, glow);
}
#include "arcade.h"
static void rememberLineup(HWND win) {
    count = 0;
    for (int i = 0; i < 4; i++)
        if (artPick[i] >= 0 && artPick[i] < int(order.size())) {
            slot[count] = i;
            pick[count++] = artPick[i];
        }
    readSuits(win);
    info("READY participantes %d", count);
}
#include "ready.h"
#include "remate.h"
#include "compuertas.h"
#include "recuperar.h"
static void arm(HWND win, DWORD now) {
    if (armed && now - armed < 500)
        return;
    if ((press || mapCover) && count >= 2) {
        armed = now;
        return;
    }
    if (frame.capture(win, false) && frame.mark() >= 12) {
        for (int j = 0; j < 4; j++)
            if (artPick[j] < 0 && slotType(j) == 2) {
                int k = identifyCard(j);
                if (k >= 0)
                    artPick[j] = lastPick[j] = k;
            }
    }
    count = 0;
    for (int i = 0; i < 4; i++)
        if (artPick[i] >= 0) {
            slot[count] = i;
            pick[count++] = artPick[i];
        }
    if (count >= 2) {
        readSuits(win);
        armed = now;
    }
}
// Las tres luces del mapa aparecen a escala 1 o 2, segun el panel.
static bool map(HWND win) {
    if (!frame.capture(win, false, true))
        return false;
    for (int y = 0; y < H; y += 2)
        for (int x = 0; x < W - 52; x += 3)
            if (similar(px(x, y), 0x57eaff, 18) &&
                ((similar(px(x + 24, y), 0xad68ff, 18) && similar(px(x + 48, y), 0xffce65, 18)) ||
                 (similar(px(x + 12, y), 0xad68ff, 18) && similar(px(x + 24, y), 0xffce65, 18))))
                return true;
    return false;
}
static void release() {
    if (roll && GetTickCount() - roll < 4300)
        sonido::silence(sonido::Intro);
    if (cinema)
        ShowWindow(cinema, SW_HIDE);
    hide();
    roll = 0;
    for (auto &b : cards)
        if (b) {
            DeleteObject(b);
            b = nullptr;
        }
}
static BYTE opacity(DWORD elapsed) {
    // Subtract in floating point. Unsigned tick subtraction wraps before the fade-out.
    double ms = double(elapsed);
    return BYTE(round(255. * smooth(ms / 115.) * (1. - smooth((ms - 4310.) / 245.))));
}
// The stage picker also accepts A for paging and options. Let it handle
// the press, then check for the native black wipe with fighter HUD below.
static bool fightWipe(HWND win) {
    // Page buttons stay in the coloured picker. Only read the whole
    // client once the diagonal wipe has reached the centre line.
    if (!monitor50::valid(win))
        return false;
    auto px = monitor50::px;
    int dark = 0;
    for (int x = 20; x < 940; x += 20)
        if (!(px(x, 266) & 0xf0f0f0))
            ++dark;
    if (dark < 42)
        return false;

    int lit = 0, black = 0;
    // Opposite corners of the diagonal wipe. The HUD stays illuminated.
    for (int i = 12; i <= 84; i += 12)
        for (int j = 10; j <= 58; j += 12)
            if ((px(i, j) | px(959 - i, 488 - j)) & 0xf0f0f0)
                return false;
    for (int y = 70; y < 470; y += 40)
        for (int x = 80; x < 880; x += 40)
            if (!(px(x, y) & 0xf0f0f0))
                ++black;
    if (black < 193)
        return false;
    for (int y = 496; y < 536; y += 3)
        for (int x = 12; x < 948; x += 4)
            if (px(x, y) & 0xc0c0c0)
                ++lit;
    return lit > 55;
}
#include "digit.h"
static bool cinematic(HWND win, DWORD id, XINPUT_STATE *st, DWORD now) {
    auto &p = st->Gamepad;
    bool down = (p.wButtons & (OK | MENU)) != 0, edge = down && !held[id];
    held[id] = down;
    static DWORD check = 0, scan = 0;
    static int polls = 0;
    static bool mouse = false;
    bool button = GetAsyncKeyState(VK_LBUTTON) & 0x8000;
    edge |= button && !mouse;
    mouse = button;
    static DWORD tested = 0;

    if (!armed) {
        check = 0;
        if (!shutters::armed || shutters::seen || shutters::start || lookForGo || count < 2 ||
            !monitor50::valid(win) || tested == monitor50::stamp)
            return false;
        tested = monitor50::stamp;
        if (!firstNumber(monitor50::px))
            return false;
        // Reset is already counting down. Do not hold the game or play the intro again.
        goAt = goFrame = 0;
        lookForGo = now;
        sonido::play(sonido::Countdown);
        info("Reinicio Infinity: contador");
        return false;
    } else {
        if (p.wButtons & BACK) {
            check = 0;
            return false;
        }
        if (edge && map(win)) {
            check = now;
            polls = 0;
            info("Accion en mapas");
        }
        if (!check || polls >= 60 || now - check > 12000 || now - scan < 24)
            return false;
        scan = now;
        ++polls;
        if (!fightWipe(win))
            return false;
        check = 0;
    }
    {
        armed = 0;
        init();
        for (int j = 0; j < count; j++) {
            wchar_t path[48];
            swprintf_s(path, L"duelo%d.bmp", pick[j] / 50);
            cards[j] = (HBITMAP)LoadImageW(nullptr, path, IMAGE_BITMAP, 0, 0,
                                           LR_LOADFROMFILE | LR_CREATEDIBSECTION);
            if (!cards[j])
                info("Atlas no disponible P%d", slot[j] + 1);
        }

        prepareHeroes();
        wchar_t cue[48];
        swprintf_s(cue, L"InfinityIntro%d.wav", count);
        sonido::stage(sonido::Reveal);
        sonido::players = count;
        sonido::play(sonido::Intro);
        roll = GetTickCount();
        info("Intro Infinity %d", count);
    }
    // Stay on this native loading frame so gameplay and the countdown
    // cannot advance under the reveal. Never inject another stage input.
    for (;;) {
        DWORD dt = GetTickCount() - roll;
        if (dt >= 4555 || GetForegroundWindow() != win)
            break;
        movie(dt * .001);
        if (!show(win, 0, H, opacity(dt)))
            break;
        DWORD spent = GetTickCount() - roll - dt;
        if (spent < 16)
            Sleep(16 - spent);
    }
    sonido::stage(sonido::Normal);
    if (GetForegroundWindow() == win && GetTickCount() - roll >= 4500)
        sonido::play(sonido::Countdown);
    release();
    returningFromMatch = true;
    shutters::armed = true;
    lookForGo = GetTickCount();
    p = {};
    st->dwPacketNumber = ++serial;
    return true;
}
} // namespace pulse
