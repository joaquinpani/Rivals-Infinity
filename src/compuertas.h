#pragma once
namespace shutters {
static DWORD metal[W * H], start = 0, scan = 0, lastFrame = 0;
static bool armed = false, seen = false;
static void forge() {
    if (metal[0])
        return;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int u = abs(480 - x), v = abs(270 - y);
            float edge = float(v) + .47f * u;
            int stripe = int(noise(y * 17 + (x / 38)) % 11);
            int shine =
                clamp(int(150 + 75 * cos((x + y * 2) * .014) + 26 * sin(y * .078) + stripe), 0, 255);
            DWORD c = blend(0x080e20, 0x3d5067, shine);
            if (v > 215)
                c = blend(0x080b16, 0x263250, shine);
            if (v > 249)
                c = 0x06091a;
            if (u > 345 && v < 165)
                c = blend(0x060a19, 0x152445, shine);
            if (u > 369 && v < 115) {
                int z = (u + v / 2) % 24;
                c = z < 4 ? 0x475574 : z < 17 ? 0x020618 : z < 19 ? 0x13213d : 0x293651;
            }
            for (int ridge : {191, 202, 280, 302, 314, 364, 392, 405}) {
                int d = int(edge) - ridge;
                if (abs(d) < 5)
                    c = d < -2 ? 0x7488a2 : d < 1 ? 0x02051a : d == 1 ? 0x6c8ad8 : 0x1c2846;
            }
            if (edge > 366 && edge < 391)
                c = (int(u * .55 + v) % 28) < 14 ? 0x161828 : 0xe39a4a;
            if (v > 227 && v < 233)
                c = v == 229 ? 0xeaffff : 0x5175c9;
            if (u <= 8)
                c = u < 3 ? 0x020412 : u < 5 ? 0x79bfee : 0x0a0c21;
            double r = hypot(u, v);
            if (r < 210)
                c = blend(0x0a0c22, 0x333d66, shine);
            if (r < 201)
                c = 0x040420;
            if (r < 195)
                c = blend(0x142044, 0x788bb7, shine);
            if (r < 184)
                c = 0x0a0e24;
            if (r < 175)
                c = blend(0x08081f, 0x4f2d8e, int(165 * exp(-r / 123) + 12 * sin(y * .24)));
            if (r > 176 && r < 179)
                c = 0x6bd8ff;
            if (u < 3)
                c = 0x030312;
            if (u == 3)
                c = 0x687aa6;
            pix[y * W + x] = c;
        }
    for (int i = 0; i < 88; i++) {
        double a = i * 6.283185 / 88;
        int x = 480 + int(189 * cos(a)), y = 270 + int(189 * sin(a));
        if (!(i % 11)) {
            box(x - 5, y - 5, 11, 11, 0x080921);
            box(x - 3, y - 3, 7, 7, 0x97bcce);
            box(x - 2, y, 6, 2, 0x1b2040);
        } else
            line(x, y, x + int(4 * cos(a)), y + int(4 * sin(a)), 0x202141, 1);
    }
    for (int sign : {-1, 1})
        for (int side : {-1, 1}) {
            int x = 480 + sign * 333, y = 270 + side * 169;
            for (int j = 0; j < 5; j++) {
                box(x - 10 + j * 5, y, 3, 9, 0x030618);
                box(x - 10 + j * 5, y, 3, 7, j < 3 ? 0x72e8ff : 0x6b58cb);
            }
            for (int k = 0; k < 4; k++) {
                int u = 480 + sign * (235 + k * 22);
                line(u, 270, u + sign * 16, 270 + side * 25, 0x0a1224, 6);
                line(u, 270, u + sign * 16, 270 + side * 25, k % 2 ? 0x657baf : 0x8cb6ee, 2);
            }
        }
    // Original title art, split together with the metal.
    static DWORD art[345 * 187];
    FILE *f = nullptr;
    fopen_s(&f, "InfinityLogo.bgra", "rb");
    if (f) {
        bool valid = fread(art, 4, 345 * 187, f) == 345 * 187;
        fclose(f);
        if (valid)
            for (int shadow = 1; shadow >= 0; --shadow)
                for (int y = 0; y < 444; y++)
                    for (int x = 0; x < 820; x++) {
                        DWORD c = art[(y * 187 / 444) * 345 + x * 345 / 820];
                        if (c >> 24)
                            pix[(48 + y + shadow * 9) * W + 70 + x] = shadow ? 0x040319 : c & 0xffffff;
                    }
    }
    copy_n(pix, W * H, metal);
}
static void render(double t) {
    forge();
    double dur = t - .57;
    double split = t < .57 ? 1 - pow(t / .57, 1.65) : smooth((t - 1.93) / .74);
    if (dur >= 0 && dur < .18)
        split += .018 * sin(3.14159 * dur / .18);
    int gap = int(481 * split), impact = int(7 * sin(dur * 91) * exp(-max(0., dur) * 10)) * (dur > 0);
    fill_n(pix, W * H, key);
    if (gap >= 480)
        return;
    for (int y = 0; y < H; y++) {
        int v = clamp(y + impact, 0, H - 1);
        copy_n(metal + v * W + gap, 480 - gap, pix + y * W);
        copy_n(metal + v * W + 480, 480 - gap, pix + y * W + 480 + gap);
    }
    for (int side : {-1, 1}) {
        int cx = 480 + side * gap;
        int edge = cx + side * 3;
        if (gap > 0)
            line(edge, 0, edge, H - 1, 0x83baff, 1);
        for (int k = 0; k < 8; k++) {
            int x = cx + side * (240 + k * 24);
            box(x - 6, 35, 12, 4, cos(k * .63 - t * 9) > .05 ? 0x5adbff : 0x343760);
            box(x - 6, H - 38, 12, 4, cos(k * .63 - t * 9) > .05 ? 0x5adbff : 0x343760);
        }
    }
    if (dur >= 0 && dur < .9) {
        int glow = int(203 * exp(-dur * 12));
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                DWORD &c = pix[y * W + x];
                if (c != key)
                    c = blend(c, 0xd2faff, glow * 130 / (130 + abs(x - 480)));
            }
        for (int i = 0; i < 216; i++) {
            unsigned h = noise(i * 73);
            double dt = dur - (h % 90) * .001;
            if (dt < 0 || dt > .36 + (h % 36) * .012)
                continue;
            double vx = (i % 2 ? -1. : 1.) * (131. + double(h % 920)), vy = int(h >> 19) % 730 - 480;
            int x = 480 + int(vx * dt), y = int(h % 500) + 20 + int(vy * dt + 540 * dt * dt);
            line(x, y, x + int(vx * .024), y + int((vy + 1080 * dt) * .024), i % 3 ? 0xffb446 : 0x8dfaff,
                 i % 6 == 0);
        }
    }
    if (!gap && dur > .15 && dur < 1.28) {
        int cx = int((dur - .15) * 1140);
        for (int y = 48; y < 492; y++)
            for (int i = -40; i <= 40; i++) {
                int x = cx - y / 2 + i;
                if (x < 70 || x >= 890)
                    continue;
                DWORD &c = pix[y * W + x];
                c = blend(c, 0xfffaff, (40 - abs(i)) * 2);
            }
    }
}
static bool results() {
    if (!monitor50::view.rgb)
        return false;
    auto px = monitor50::px;
    // Small four-colour lights under each podium position, unique to results.
    for (int y = 0; y < 535; y += 2)
        for (int x = 0; x < 930; x += 3) {
            if (!similar(px(x, y), 0x79fcff, 20))
                continue;
            for (int step : {8, 4, 6, 12, 16})
                if (x + 3 * step < W && similar(px(x + step, y), 0xb451f5, 20) &&
                    similar(px(x + 2 * step, y), 0xffcf66, 20) &&
                    similar(px(x + 3 * step, y), 0x3388ee, 20))
                    return true;
        }
    return false;
}
static void close() {
    if (start) {
        hide();
        sonido::silence(sonido::Door);
    }
    start = 0;
    armed = seen = false;
}
static void update(HWND win, DWORD now) {
    if (!armed && !start)
        return;
    if (!start) {
        if (!seen) {
            if (now - scan < 180)
                return;
            scan = now;
            if (monitor50::valid(win, 420) && results()) {
                seen = true;
                init();
                forge();
                info("Podio Infinity");
            }
            return;
        }
        // Rivals clears the podium to black after the last Continue.
        // The player strips are still sliding out, before the selector loads.
        if (now - scan < 16)
            return;
        scan = now;
        if (!monitor50::valid(win))
            return;
        auto px = monitor50::px;
        int dark = 0;
        for (int x = 10; x < 960; x += 20)
            if (!(px(x, 266) & 0xf8f8f8))
                ++dark;
        if (dark < 38) {
            if (monitor50::view.mark() >= 16) {
                seen = armed = false;
                info("Salida directa sin cierre tardio");
            }
            return;
        }

        dark = 0;
        for (int y = 12; y < 510; y += 36)
            for (int x = 10; x < 960; x += 40)
                if (!(px(x, y) & 0xf8f8f8))
                    ++dark;
        if (dark < 256)
            return;
        armed = seen = false;
        sonido::play(sonido::Door);
        start = GetTickCount();
        now = start;
        info("Cierre resultados Infinity");
    }
    if (now - start >= 2800) {
        hide();
        start = 0;
        return;
    }
    if (now - lastFrame >= 16) {
        lastFrame = now;
        render((now - start) * .001);
        show(win, 0, H, 255, true);
    }
}
} // namespace shutters
