// Full-screen Ready. Colour key leaves the selector visible behind the moving edge.
static DWORD closing = 0, ignoreBack = 0;
static bool request = false, proceed = false;
static void resetReady() {
    closing = request = proceed = click = false;
    press = 0;
    hide();
}
static void leaveReady(bool start, DWORD now) {
    if (!banner || closing)
        return;
    sonido::silence(sonido::Hum);
    sonido::play(start ? sonido::Launch : sonido::Yes);
    closing = now;
    proceed = start;
    if (!start)
        sonido::stage(sonido::Normal);
    else
        sonido::stage(sonido::Bridge);
    if (!start)
        ignoreBack = now + 380;
    info("Ready %s", start ? "seguir" : "volver");
}
#include "orbita.h"
static void nebula(double t, double reveal, bool exit) {
    static DWORD sky[270][480];
    if (!sky[0][0]) {
        for (int y = 0; y < 270; y++)
            for (int x = 0; x < 480; x++) {
                double u = x * .018, v = y * .029;
                double warp = sin(u * .73 + v * .58) + .36 * cos(2 * u - v) + .14 * sin(4 * u + 2 * v);
                double cloud = 0, amp = .54;
                for (int k = 0; k < 5; k++) {
                    cloud += amp * sin(u + warp + cos(v)) * cos(v + .73 * warp);
                    double a = u;
                    u = 1.67 * u + 1.24 * v + 3;
                    v = -1.24 * a + 1.67 * v;
                    amp *= .54;
                }
                double d = abs(y - 170 + .21 * x + warp * 47 + cloud * 39);
                int p = int(205 * exp(-d * .026) + 48 * cloud + 18);
                sky[y][x] = blend(
                    0x06051a, blend(0x823ccd, 0x0975db, int(125 + 118 * cos(x * .022 + y * .016))), p);
                if (d < 11)
                    sky[y][x] = blend(sky[y][x], 0x90efff, int((11 - d) * 9));
            }
    }
    int sweep = int(fmod(t * 410, 1550)) - 280;
    for (int y = 0; y < H; y += 2) {
        int shift = int(12 * sin(.8 * t + y * .014) + 6 * cos(t + y * .034));
        for (int x = 0; x < W; x += 2) {
            int q = x / 2 + shift;
            if (q < 0)
                q = -q;
            if (q >= 480)
                q = 958 - q;
            DWORD c = sky[y / 2][q];
            int d = abs(y - 282 + (x - 480) / 13);
            if (d < 113)
                c = d > 108   ? 0x05061a
                    : d > 104 ? 0xffce7e
                    : d > 99  ? 0x492480
                    : d > 97  ? 0x65f4ff
                              : blend(0x09061e, c, 68 + (x + y) % 14);
            if (d < 99 && abs(x + y / 3 - sweep) < 54)
                c = blend(c, 0x733ef1, 42 - abs(x + y / 3 - sweep) * 3 / 4);
            int i = y * W + x;
            pix[i] = pix[i + 1] = pix[i + W] = pix[i + W + 1] = c;
        }
    }
    for (int j = 0; j < 540; j++) {
        unsigned h = noise(j + 61);
        int x = 959 - int(fmod(h % 960 + t * (13 + j % 63), 960.));
        int y = int((h >> 12) % 540);
        if (abs(y - 282 + (x - 480) / 13) < 100)
            continue;
        if (j % 25 == 0)
            flare(x, y, 4 + int(3 * (1 + sin(t * 3 + j))), 0xffdda1);
        else
            box(x, y, j % 11 ? 2 : 9, 2, j % 4 ? 0x849de0 : 0xd2faff);
    }
    for (int j = 0; j < 2; j++) {
        for (int i = 0; i < 26; i++) {
            int x = 959 - int(fmod(i * 157 + t * (430 + j * 200), 960.));
            int y = 282 - (x - 480) / 13 + (j ? 1 : -1) * (114 + i % 5 * 4);
            line(x, y, x + 30 + i * 3, y - (30 + i * 3) / 13, i % 2 ? 0x5279ff : 0xb386ff, 1);
            if (i % 5 == 0)
                flare(x, y, 6, 0xffda91);
        }
    }
    readyOrbit(t);
    int offset = int(340 * pow(1 - reveal, 3)) * (exit ? -1 : 1);
    arcade("READY?", 480 + offset, 275, 16, 0xffffff, 0x06071d, 2, 12);
    for (int j = 0; j < 4; j++)
        if (artPick[j] >= 0) {
            int x = 408 + j * 48;
            box(x, 393, 36, 6, tint(j));
            box(x + 5, 393, 26, 2, 0xf5fcff);
        }
    if (reveal < 1.) {
        for (int y = 0; y < H; y++) {
            int edge =
                int(1270 * (exit ? reveal : 1 - reveal)) - 150 + (270 - y) / 3 + int(noise(y / 6) % 19);
            int left = clamp(edge, 0, W);
            if (exit)
                fill(pix + y * W + left, pix + (y + 1) * W, key);
            else
                fill(pix + y * W, pix + y * W + left, key);
            if (edge > 0 && edge < W) {
                int dir = exit ? -1 : 1;
                for (int i = 0; i < 85; i++) {
                    int x = edge + dir * i;
                    if (x >= 0 && x < W)
                        pix[y * W + x] = blend(pix[y * W + x], i < 7 ? 0xffffff : 0x53cfff, 256 - 3 * i);
                }
            }
        }
    }
}
// Keep the transition above the native card teardown until the stage tiles arrive.
static bool map(HWND win);
static DWORD bridgeAt = 0, bridgeFrame = 0, bridgeCheck = 0, bridgeEnd = 0;
static int stableTiles = 0;
static void crossing(HWND win, DWORD now) {
    if (!mapCover)
        return;
    DWORD age = now - bridgeAt;
    if (win && !inside && now - bridgeCheck >= 72 && !bridgeEnd) {
        bridgeCheck = now;
        stableTiles = map(win) ? stableTiles + 1 : 0;
        if (stableTiles >= 2) {
            bridgeEnd = now;
            sonido::stage(sonido::Normal);
            info("Mapa estable %lu", age);
        }
    }
    // Fail open on lost focus, cancelled native transition or failed capture.
    if (!win || (bridgeEnd && now - bridgeEnd >= 180) || (inside && age > 1900) || age >= 10000) {
        if (cinema)
            ShowWindow(cinema, SW_HIDE);
        sonido::stage(sonido::Normal);
        mapCover = false;
        return;
    }
    if (now - bridgeFrame < 22)
        return;
    bridgeFrame = now;
    fill_n(pix, W * H, 0x05041b);
    for (int i = 0; i < 290; i++) {
        int x = 959 - int(fmod(noise(i) % 960 + (i % 8 + 1) * age * .08, 960.));
        int y = noise(i + 732) % 540;
        line(x, y, x + i % 9, y, i % 5 ? 0x403272 : 0x72cdff);
    }
    loop(480, 270, 60 + 9 * sin(age * .006), age * .012);
    show(win, 0, H, BYTE(255 * (1 - smooth((bridgeEnd ? double(now - bridgeEnd) : 0.) / 180.))));
}
static void bar(HWND win, bool ready) {
    DWORD now = GetTickCount();
    if (!ready && !closing) {
        request = false;
        if (banner)
            hide();
        return;
    }
    if (!banner) {
        if (!request || press)
            return;
        request = click = false;
        rememberLineup(win);
        init();
        sonido::stage(sonido::ReadyBed);
        sonido::play(sonido::Ready);
        sonido::play(sonido::Hum);
        born = now;
        info("Ready pantalla completa");
    }
    if (closing && now - closing >= 230) {
        if (proceed) {
            mapCover = true;
            bridgeEnd = bridgeCheck = stableTiles = 0;
            bridgeAt = now;
            bridgeFrame = 0;
            crossing(win, now);
        }
        hide();
        closing = 0;
        if (proceed) {
            press = now;
            if (returningFromMatch && count >= 2) {
                armed = now;
                returningFromMatch = false;
                info("Retorno READY: entrada preparada %d", count);
            }
        }
        proceed = false;
        return;
    }
    if (!closing)
        sonido::stage(sonido::ReadyBed);
    sonido::heart = now;
    if (banner && now - last < 22)
        return;
    last = now;
    double v = closing ? 1 - smooth((now - closing) / 230.) : smooth((now - born) / 435.);
    nebula((now - born) * .001, v, closing != 0);
    if (proceed && closing) {
        for (int k = 0; k < W * H; k++)
            if (pix[k] == key)
                pix[k] = 0x05041b;
        if (v < .34)
            loop(480, 270, 60 * (1 - v / .34), tanh(1 - v));
    }
    banner = show(win, 0, H, 255, true);
    readyCover = banner;
}
