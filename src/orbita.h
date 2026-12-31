// The path is rasterised once. Only the colour ramp and glints move.
static void readyOrbit(double t) {
    struct Cell {
        int pos;
        unsigned short phase;
        BYTE distance, speck;
    };
    static vector<Cell> band;
    if (band.empty()) {
        static unsigned short dist[480 * 270], phase[480 * 270];
        fill_n(dist, 480 * 270, 65535);
        for (int k = 0; k < 1600; k++) {
            double a = k * .003926990817;
            double drift = 3.8 * sin(7 * a + .4) + 2.2 * sin(13 * a) + 1.4 * cos(23 * a);
            int x = 240 + int(round((209 + drift) * sin(a))),
                y = 133 + int(round((90 + drift) * sin(2 * a) + 3 * cos(5 * a))) - (x - 240) / 16;
            for (int v = max(0, y - 58); v <= min(269, y + 58); ++v)
                for (int u = max(0, x - 58); u <= min(479, x + 58); u++) {
                    int q = v * 480 + u, d = (u - x) * (u - x) + (v - y) * (v - y);
                    if (d < dist[q]) {
                        dist[q] = d;
                        phase[q] = k;
                    }
                }
        }
        for (int i = 0; i < 480 * 270; i++) {
            int x = i % 480 * 2, y = i / 480 * 2;
            if (dist[i] > 58 * 58 || abs(y - 282 + (x - 480) / 13) < 114)
                continue;
            band.push_back({y * W + x, phase[i], BYTE(round(sqrt(dist[i]))), BYTE(noise(i))});
        }
    }
    static_assert(W == 960 && H == 540, "Ready canvas");
    int pulse[1600], width[1600];
    for (int k = 0; k < 1600; k++) {
        double u = k * .003926990817;
        pulse[k] = int(128 + 126 * sin(4 * u - t * 1.8));
        width[k] =
            int(22 + 2.7 * sin(9 * u - t * .62) + 1.8 * cos(17 * u + t) + 1.1 * sin(31 * u - t * .38));
    }
    for (const auto &c : band) {
        const int a = c.pos, k = c.phase, p = pulse[k], d = c.distance;
        const int grain = (int(c.speck) - 128) / 58;
        int r = d - width[k] + grain;
        DWORD col;
        if (r < 0) {
            int edge = max(0, 14 + r);
            col = blend(0x010107, 0x552346, edge * edge);
            if (r >= -5)
                col = blend(col, 0xc06e56, (r + 5) * (18 + p / 12));
        } else {
            int fade = clamp(58 - width[k], 1, 58);
            int wave = int(18 * sin(.42 * r - k * .035 + t * 2.4));
            col = blend(0x170e2b, 0x76406b, max(0, 164 - 9 * r + wave));
            if (r < 5)
                col = blend(col, 0xffb170, (5 - r) * (20 + p / 14));
            if (c.speck > 246 && r < 23)
                col = blend(col, 0xffd6aa, 45 + p / 3);
            col = blend(col, pix[a], int(256 * smooth(double(d - width[k]) / fade)));
        }
        pix[a] = pix[a + 1] = pix[a + W] = pix[a + W + 1] = col;
    }
    for (int i = 0; i < 136; i++) {
        double a = i * 2.39996 + t * (.14 + .024 * (i % 9));
        int x = 480 + int((418 + 38 * sin(i * 7. + t * .34)) * sin(a)),
            y = 266 + int((180 + 49 * cos(i * 5. + t * .34)) * sin(2 * a)) - (x - 480) / 16;
        if (abs(y - 282 + (x - 480) / 13) < 126 || y < 17 || y > 522)
            continue;
        int r = int(2 + 2 * sin(i + t * 4)) + (i % 6 == 0 ? 4 : 0);
        if (r > 3)
            flare(x, y, r + 2, 0xffcf6a);
        star(x, y, r, i % 2 ? 0xffe294 : 0xc79bde);
    }
}
