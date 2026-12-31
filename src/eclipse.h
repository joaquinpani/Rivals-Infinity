static void lineup(double t) {
    const int w = W / count;
    const bool dark = t < 2.14;
    const double age = max(0., t - 2.14);
    const double kick = exp(-age * 8);
    const int lean = 9;
    for (int j = 0; j < count; j++) {
        auto &a = hero[j];
        int mid = w * j + w / 2;
        DWORD ink = tint(slot[j]), light = blend(ink, 0xffffff, 126);
        double entry = 1 - smooth((t - 1.43 - .047 * j) / .27);
        double zoom = dark ? .81 - entry * .15 : 1 + .14 * kick - .026 * age;
        double scale = 540. / a.view * zoom * (count == 2 ? 1.09 : count == 4 ? .93 : 1.);
        int ex = mid + (j % 2 ? 1 : -1) * int(entry * w * .95) + int(7 * sin(j * 3 + age));
        int ey = 209 + (j * 19) % 45 + int(22 * entry);
        int shake = dark ? 0 : int(9 * kick * sin(age * 90));
        int sx[960];
        for (int x = max(0, mid - w / 2 - 32); x < min(W, mid + w / 2 + 32); x++)
            sx[x] = a.fx + int(floor((x - ex - shake) / scale));
        double hit = (t - 1.685 - j * .049) / .145;
        double intensity = sat(1 - abs(hit) * .56);
        intensity = intensity * intensity * (3 - 2 * intensity) * smooth((.32 - entry) / .31);
        int spark = ex + int(clamp(hit, -1., 1.) * w * .075);
        for (int y = 0; y < H; y += 2) {
            int skew = 2 * ((270 - y) / (lean * 2));
            int l = j ? j * w + skew : 0, r = j + 1 < count ? (j + 1) * w + skew : W;
            int v = a.fy + int(floor((y - ey - shake) / scale));
            int dy = abs(y - ey);
            int band = dark ? int(255 * intensity * exp(-dy * .19)) : 0;
            DWORD sky = blend(0x080620, ink, clamp(252 - y * 2 / 5, 32, 235));
            if (dark)
                sky = blend(sky, 0x02020a, clamp((y - 130) * 2, 12, 256));
            for (int x = l; x < r; x += 2) {
                int dx = abs(x - mid - skew);
                DWORD bg = blend(sky, 0x070415, dx * 110 / w);
                DWORD c = a.sample(sx[x], v);
                if (dark) {
                    if (c)
                        bg = 0x010108;
                    if (dy < 72) {
                        int dist = abs(x - spark);
                        int value = int(143 * intensity * (72 - dy) /
                                        (72. + dist * 1.8 + dy * dy * .6 + dist * dist * .06));
                        bg = blend(bg, light, value);
                    }
                    if (band) {
                        int d = abs(x - spark);
                        int power = band * (127 + 11000 / (d + 86)) / 256;
                        bg = blend(bg, light, power);
                        if (dy <= 2)
                            bg = blend(bg, 0xffffff, int(intensity * (298 - d * 135 / w)));
                    }
                } else {
                    if ((x + y * 2 + int(age * 98)) % 83 < 9)
                        bg = blend(bg, light, 44);
                    if (((x / 4 + y / 4) & 3) == 0)
                        bg = blend(bg, 0x0a0323, 30);
                    if (c)
                        bg = c;
                    if (y > 454)
                        bg = blend(bg, 0x0a0928, (y - 454) * 2);
                }
                box(x, y, 2, 2, bg);
            }
        }
        if (dark) {
            if (intensity > .08) {
                int width = int(intensity * w * .46);
                for (int d = -width; d <= width; d++) {
                    int h = int(1 + intensity * 13 * exp(-abs(d) * .085));
                    if (h > 1)
                        box(spark + d, ey - h, 1, 2 * h, blend(light, 0xffffff, int(256 * intensity)));
                }
                flare(spark, ey, int(15 * intensity), 0xffffff);
            }
            continue;
        }
        int hx = mid + (j == 0 ? 7 : j == count - 1 ? 18 : 26);
        for (int x = j * w + (j ? 24 : 0); x < (j + 1) * w + (j + 1 < count ? 24 : 0); x++) {
            int h = 68 - (x - mid) / 18;
            box(x, 0, 1, h, 0x07051a);
            box(x, h, 1, 3, ink);
            if ((x + j * 19) % 59 < 26)
                box(x, h + 4, 1, 1, light);
        }
        int labelX = hx + 18;
        int fs = min(34, max(20, (w - 64) * 8 / int(a.name.size() * 5)));
        int shine = int(age * 1440 - 100);
        size_t split = a.name.find(' ', a.name.size() / 3);
        if (a.name.size() > size_t(w / 22) && split != string::npos && split + 1 < a.name.size()) {
            type(a.name.substr(0, split), labelX, 6, w - 84, 22, ink, shine);
            type(a.name.substr(split + 1), labelX, 34, w - 84, 22, ink, shine);
        } else
            type(a.name, labelX, (64 - fs) / 2, w - 84, fs, ink, shine);
        type("P" + to_string(slot[j] + 1), j * w + (j ? 49 : 28), 14, 32, 17, ink, shine);
        box(j * w + (j ? 36 : 12), 37, 30, 4, ink);
        for (int n = 0; n < 49; n++) {
            unsigned k = noise(233 * j + n);
            int y = 537 - int(fmod(k % 425 + age * (60 + k % 160), 450.));
            int x = j * w + int((k >> 12) % (w - 52)) + 26;
            if (y < 328 && abs(x - ex) < w * .34)
                continue;
            if (n % 13 == 0)
                flare(x, y, 4, light);
            else
                box(x, y, 2, 4, n % 2 ? light : 0xffd995);
        }
    }
    for (int j = 1; j < count; j++) {
        for (int y = 0; y < H; y += 2) {
            int x = j * w + 2 * ((270 - y) / (lean * 2));
            box(x - 2, y, 4, 2, 0x030419);
            if (!dark) {
                int d = int(noise(y / 17 + int(age * 11)) % 5) - 2;
                box(x - 3, y, 6, 2, 0x442ca5);
                box(x + d - 1, y, 2, 2, 0xaefaff);
            }
        }
        if (!dark) {
            int y = int(fmod(age * 539 + 121 * j, 540.));
            flare(w * j + (270 - y) / lean, y, 10, 0xb0faff);
        }
    }
}
static void opening(double t) {
    fill_n(pix, W * H, 0x010108);
    if (t < .33) {
        double u = sat(t / .33);
        int front = int(1230 * (1 - u) - 140);
        for (int i = 0; i < 164; i++) {
            int y = int(270 + (int(noise(i) % 700) - 350) * (1 - smooth(u)));
            int x = front + int(noise(i + 17) % 630) - 380;
            line(x, y, x + int(200 + u * 260), y + (270 - y) / 4, i % 4 == 0 ? 0x498aff : 0x301d66,
                 i % 3);
        }
        line(0, 270, 959, 270, 0x54cfff, 1);
        for (int y = 120; y < 420; y++) {
            int gain = int(226 * exp(-abs(270 - y) / 16.));
            for (int x = 0; x < W; x++) {
                int v = gain * 220 / (220 + abs(x - front));
                pix[y * W + x] = blend(pix[y * W + x], 0x35cfff, v);
            }
        }
        flare(clamp(front, 0, 959), 270, 34, 0xffffff);
    }
    if (t > .22) {
        loop(906, 501, 24, 9 * t);
        double a = t * 10;
        flare(906 + int(33 * cos(a)), 501 + int(17 * sin(a)), 4, 0xffdb90);
    }
}
