#pragma once
// Light only is filtered. Sprite samples and lettering retain their original coordinates.
namespace optics {
constexpr int A = W / 4, B = H / 4;
struct Light {
    float r, g, b;
    Light operator+(Light q) const {
        return {r + q.r, g + q.g, b + q.b};
    }
    Light operator*(float k) const {
        return {r * k, g * k, b * k};
    }
};
static Light grid[B + 1][A + 1], tmp[B][A];
static Light rgb(DWORD c) {
    return {float(c >> 16 & 255), float(c >> 8 & 255), float(c & 255)};
}
static void glow(float x, float y, float rx, float ry, Light c, float power) {
    x *= .25f;
    y *= .25f;
    rx *= .25f;
    ry *= .25f;
    int l = max(0, int(x - rx)), r = min(A - 1, int(x + rx));
    for (int j = max(0, int(y - ry)); j <= min(B - 1, int(y + ry)); j++) {
        float v = (j - y) / ry;
        for (int i = l; i <= r; i++) {
            float u = (i - x) / rx, d = u * u + v * v;
            if (d < 1)
                grid[j][i] = grid[j][i] + c * (power * (1 - d) * (1 - d) / (1 + 7 * d));
        }
    }
}
static void lens(float x, float y, Light c, float power) {
    glow(x, y, 114, 98, c, .56f * power);
    glow(x, y, 183, 8, c, .64f * power);
    glow(x, y, 28, 25, {242, 250, 255}, .95f * power);
    for (float k : {.36f, .72f, 1.33f}) {
        float r = 17 + 26 * k;
        glow(x + (480 - x) * k, y + (270 - y) * k, r, r, c, .115f * power);
    }
}
static void illuminate(double t) {
    // Bright-pass with a separable tent filter.
    for (int j = 0; j < B; j++)
        for (int i = 0; i < A; i++) {
            Light total = {};
            for (int y = 0; y < 4; y += 2)
                for (int x = 0; x < 4; x += 2) {
                    Light c = rgb(pix[(4 * j + y) * W + 4 * i + x]);
                    total = total + c * (max(0.f, max(c.r, max(c.g, c.b)) - 180.f) * .00135f);
                }
            grid[j][i] = total;
        }
    for (int j = 0; j < B; j++)
        for (int i = 0; i < A; i++) {
            Light c = {};
            for (int k = -4; k <= 4; k++)
                c = c + grid[j][clamp(i + k, 0, A - 1)] * float(5 - abs(k));
            tmp[j][i] = c * .04f;
        }
    for (int j = 0; j < B; j++)
        for (int i = 0; i < A; i++) {
            Light c = {};
            for (int k = -4; k <= 4; k++)
                c = c + tmp[clamp(j + k, 0, B - 1)][i] * float(5 - abs(k));
            grid[j][i] = c * .04f;
        }
    if (t < .93) {
        double r = 30 + 123 * smooth(t / .38) + 1130 * pow(sat((t - .48) / .49), 4);
        for (int i = 0; i < 2; i++) {
            double a = t * 4 + i * 3.14159;
            lens(float(480 + r * sin(a)), float(270 + .44 * r * sin(2 * a)),
                 i ? Light{122, 75, 255} : Light{66, 204, 255}, .92f);
        }
        glow(480, 270, 414, 236, {84, 98, 255}, .48f);
    } else {
        int w = W / count;
        for (int j = 0; j < count; j++) {
            Light c = rgb(tint(slot[j]));
            float x = float(w * j + w / 2);
            float shift = float(68 * sin(t * 2 + j * 3));
            glow(x + shift, 54, w * .73f, 266, c, .34f);
            glow(x - shift, 391, w * .66f, 105, c, .42f);
            float sweep = float((t - 1.12 - .065 * j) * .88);
            if (sweep > 0 && sweep < 1) {
                for (int k = 0; k < 12; k++)
                    glow(x + (sweep - .5f) * w * 1.6f + (6 - k) * 8, 58.f + k * 32, 59, 87,
                         {142, 206, 255}, .075f);
            }
            if (j) {
                float y = float(fmod((t - .93) * 539 + j * 121, 540.));
                lens(w * j + (270 - y) / 9.f, y, {72, 165, 255}, float(.68 + .18 * cos(t * 9 + j)));
                for (int k = 0; k < 18; k++)
                    glow(float(w * j + 30 - 3 * k), float(k * 30), 54, 78, {92, 78, 255}, .23f);
            }
        }
    }
    // Deterministic sparks, projected at different depths, with drag and gravity.
    for (int i = 0; i < 196; i++) {
        unsigned seed = noise(i + 422);
        double phase = (seed % 1000) * .001;
        bool intro = t < .925;
        double age = intro ? t - phase * .52 : t - .93 - phase * 1.54;
        if (age < 0 || age > 1.25)
            continue;
        double a = i * 2.39996, depth = .48 + ((seed >> 12) % 160) * .01;
        double vx = cos(a) * (140 + seed % 380) / depth, vy = (sin(a) * 280 - 110) / depth;
        double drag = exp(-1.6 * age), travel = (1 - drag) / 1.6;
        int base = intro ? 480 : (1 + i % (count - 1)) * (W / count);
        int y0 = intro ? 270 : ((seed >> 9) & 1 ? 378 : 82);
        int x = int(base + (270 - y0) / 5 + vx * travel),
            y = int(y0 + vy * travel + age * age * 204 / depth);
        if (x < 0 || x >= W || y < 0 || y >= H)
            continue;
        float fade = float(smooth(age * 15) * smooth((1.25 - age) * 1.8));
        DWORD c = i % 3 ? 0x68ddff : 0xffaf52;
        if (depth < .68)
            glow(float(x), float(y), 19, 19, rgb(c), fade * .69f);
        else {
            glow(float(x), float(y), 10, 10, rgb(c), fade * .55f);
            line(x, y, x - int(vx * drag * .023), y - int((vy * drag + 408 * age / depth) * .023),
                 blend(pix[y * W + x], c, int(220 * fade)));
        }
    }
    for (int j = 0; j < B; j++)
        grid[j][A] = grid[j][A - 1];
    copy_n(grid[B - 1], A + 1, grid[B]);
    for (int y = 0; y < H; y++) {
        int j = y / 4;
        float v = (y % 4) * .25f;
        Light left = grid[j][0] * (1 - v) + grid[j + 1][0] * v;
        for (int i = 0; i < A; i++) {
            Light right = grid[j][i + 1] * (1 - v) + grid[j + 1][i + 1] * v;
            for (int k = 0; k < 4; k++) {
                Light q = left * (1 - k * .25f) + right * (k * .25f);
                DWORD &p = pix[y * W + i * 4 + k];
                auto expose = [](unsigned c, float l) {
                    return c + ((255 - c) * min(255, int(l)) >> 8);
                };
                p = (expose(p >> 16 & 255, q.r) << 16) | (expose(p >> 8 & 255, q.g) << 8) |
                    expose(p & 255, q.b);
            }
            left = right;
        }
    }
}
} // namespace optics
