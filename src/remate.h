static DWORD lookForGo = 0, goAt = 0, goFrame = 0;
static void finishBurst() {
    if (goAt)
        hide();
    goAt = lookForGo = goFrame = 0;
}
static void goEffect(HWND win, DWORD now) {
    if (!lookForGo || now - goFrame < (goAt ? 16u : 39u))
        return;
    goFrame = now;
    if (!goAt) {
        if (now - lookForGo > 7000) {
            finishBurst();
            return;
        }
        if (now - lookForGo < 650 || !monitor50::valid(win))
            return;
        auto px = monitor50::px;
        for (int y = 245; y < 350 && !goAt; y++)
            for (int x = 388; x <= 545 && !goAt; x += 2) {
                if (!similar(px(x, y), 0x3cdeef, 22))
                    continue;
                for (int step : {12, 11, 13, 10, 14, 16, 18, 20, 22, 24, 8})
                    if (similar(px(x + step, y), 0xcf56ed, 22) &&
                        similar(px(x + step * 2, y), 0xffce65, 22)) {
                        goAt = now;
                        sonido::play(sonido::Burst);
                        info("Infinity combate");
                        break;
                    }
            }
        if (!goAt)
            return;
    }
    double t = (now - goAt) * .001;
    if (t >= .72) {
        finishBurst();
        return;
    }
    double fade = smooth((t - .44) / .28), u = smooth(t / .14);
    fill_n(pix, W * H, key);
    double r = 160 + 89 * u + 28 * fade;
    for (int i = 0; i < 54; i++) {
        double a = i * 2.39996, rad = 100 + u * (100 + i % 9 * 9) + fade * 230;
        int x = 480 + int(cos(a) * rad), y = 252 + int(sin(a) * rad * .55);
        line(x, y, x + int(26 * cos(a)), y + int(14 * sin(a)), i % 2 ? 0x56ddff : 0x9060ff, 1);
    }
    loop(480, 252, r, t * 13);
    for (int i = 0; i < 4; i++) {
        double a = t * 6 + i * 1.570796;
        flare(480 + int(r * sin(a)), 252 + int(r * .44 * sin(2 * a)), 10, 0xffd676);
    }
    int cx = 480 - int(145 * (1 - u));
    for (int y = -63; y <= 63; y++) {
        int x = cx - 294 - y / 2;
        int d = abs(y);
        box(x, 252 + y, 588, 1,
            d > 58   ? 0x07051a
            : d > 54 ? 0xffcf52
            : d > 50 ? 0x120c27
                     : blend(0x281247, 0x54238d, (y + 63) * 2));
        if (d < 50)
            for (int i : {10, 24, 38, 542, 556, 570})
                box(x + i, 252 + y, 7, 1, 0x9e63ea);
    }
    arcade("INFINITY", cx, 250, 8, 0xfffbde, 0x09051a, 1);
    if (fade > 0)
        for (int y = 0; y < H; y++) {
            int x = clamp(int(480 * fade) + int(noise(y / 5) % 51), 0, 480);
            fill_n(pix + y * W, x, key);
            fill_n(pix + (y + 1) * W - x, x, key);
        }
    show(win, 0, H, 255, true);
}
