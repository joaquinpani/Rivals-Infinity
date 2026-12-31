#include "miradas.h"
// Inside pulse. Pixel lettering and full-bleed, slanted player cuts.
struct Hero {
    DWORD image[400 * 350];
    int left, top, width, height, lo, hi;
    int fx, fy, view;
    string name;
    DWORD sample(int x, int y) const {
        return unsigned(x) < 400 && unsigned(y) < 350 ? image[y * 400 + x] : 0;
    }
};
static Hero hero[4];
static const char *letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.%-!&+?'/:";
static const char *glyph[] = {
    "0e11111f111111", "1e11111e11111e", "0f10101010100f", "1e11111111111e", "1f10101e10101f",
    "1f10101e101010", "0f10101711110f", "1111111f111111", "0e04040404040e", "0702020202120c",
    "11121418141211", "1010101010101f", "111b1515111111", "11191915131311", "0e11111111110e",
    "1e11111e101010", "0e11111115120d", "1e11111e141211", "0f10100e01011e", "1f040404040404",
    "1111111111110e", "111111110a0a04", "1111111515150a", "11110a040a1111", "11110a04040404",
    "1f01020408101f", "0e11131519110e", "040c040404040e", "1e01010e10101f", "1e01010e01011e",
    "02060a121f0202", "1f10101e01011e", "0f10101e11110e", "1f010204080808", "0e11110e11110e",
    "0e11110f01011e", "00000000000606", "19190204081313", "0000001f000000", "04040404040004",
    "0c12140815120d", "0004041f040400", "0e110102040004", "04040800000000", "01010204081010",
    "00040000000400"};
static void prepareHeroes() {
    vector<string> names;
    vector<unsigned long long> ids;
    FILE *f = nullptr;
    if (!fopen_s(&f, "Posiciones.txt", "rb")) {
        char row[4096];
        bool start = false;
        while (fgets(row, sizeof row, f)) {
            if (!start) {
                start = strstr(row, "ID de Workshop") != nullptr;
                continue;
            }
            string s(row);
            auto stop = s.find(" \xc2\xb7 ");
            if (stop == string::npos)
                continue;
            ids.push_back(strtoull(s.c_str() + stop + 4, nullptr, 10));
            s.resize(stop);
            wchar_t wide[4096] = {};
            char ascii[4096] = {};
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, wide, 4096);
            CharUpperBuffW(wide, (DWORD)wcslen(wide));
            WideCharToMultiByte(20127, 0, wide, -1, ascii, 4096, "?", nullptr);
            names.emplace_back(ascii);
        }
        fclose(f);
    }
    for (int j = 0; j < count; j++) {
        auto &a = hero[j];
        int idx = pick[j];
        a.name = idx < (int)names.size() ? names[idx] : "";
        if (a.name.empty())
            a.name = "P" + to_string(slot[j] + 1);
        if (a.name.size() > 25)
            a.name = a.name.substr(0, 22) + "...";
        // Read the selected tile directly, never the previous frame or a failed GDI blit.
        DIBSECTION ds = {};
        bool atlas = cards[j] && GetObjectW(cards[j], sizeof ds, &ds) == sizeof ds && ds.dsBm.bmBits &&
                     ds.dsBm.bmWidth == 2000 && ds.dsBm.bmHeight == 3500 && ds.dsBm.bmBitsPixel == 24;
        if (!atlas) {
            FILE *fp = nullptr;
            fill_n(suits::ref, 7344, 0);
            if (!fopen_s(&fp, "trajes.bin", "rb")) {
                if (fseek(fp, long(idx * sizeof suits::ref), SEEK_SET) ||
                    fread(suits::ref, sizeof suits::ref, 1, fp) != 1)
                    fill_n(suits::ref, 7344, 0);
                fclose(fp);
            }
        }
        int l = 400, r = 0, u = 350, b = 0;
        a.lo = 480;
        a.hi = 0;
        for (int y = 0; y < 350; y++)
            for (int x = 0; x < 400; x++) {
                DWORD c = 0x090b20;
                if (atlas) {
                    int row = idx % 50 / 5 * 350 + y;
                    if (ds.dsBmih.biHeight > 0)
                        row = 3499 - row;
                    auto raw =
                        (BYTE *)ds.dsBm.bmBits + row * ds.dsBm.bmWidthBytes + 3 * (idx % 5 * 400 + x);
                    c = raw[0] | (raw[1] << 8) | (raw[2] << 16);
                } else if (y >= 42 && y < 307) {
                    DWORD ref = suits::ref[((y - 42) * 72 / 265) * 102 + x * 102 / 400];
                    if ((ref >> 24) > 127)
                        c = ref & 0xffffff;
                }
                a.image[y * 400 + x] = c == 0x090b20 ? 0 : c | 0xff000000;
                if (c != 0x090b20) {
                    l = min(l, x);
                    r = max(r, x);
                    u = min(u, y);
                    b = max(b, y);
                    a.lo = min(a.lo, x + y / 5);
                    a.hi = max(a.hi, x + y / 5);
                }
            }
        applySuit(j, a.image, 400 * 350);
        int painted = 0, white = 0;
        for (auto c : a.image)
            if (c) {
                ++painted;
                white += suits::diff(c, 0xffffff) < 10;
            }
        info("Retrato P%d indice %d atlas %d pixeles %d blancos %d", slot[j] + 1, idx, atlas, painted,
             white);
        if (!painted) {
            l = 0;
            r = 399;
            u = 0;
            b = 349;
        }
        a.left = l;
        a.top = u;
        a.width = max(1, r - l + 1);
        a.height = max(1, b - u + 1);
        a.fy = u + a.height / 4;
        a.fx = l + a.width / 2;
        a.view = max(50, a.height * 2 / 3);
        int sum = 0, weight = 0;
        for (int y = a.fy - a.height / 10; y <= a.fy + a.height / 10; y++)
            for (int x = l; x <= r; x++)
                if (a.sample(x, y)) {
                    sum += x;
                    weight++;
                }
        if (weight)
            a.fx = sum / weight;
        if (atlas && idx < (int)ids.size())
            for (auto &q : anchors)
                if (ids[idx] == q.id) {
                    a.fx = q.x;
                    a.fy = q.y;
                    a.view = q.h;
                    break;
                }
    }
}
static void box(int x, int y, int w, int h, DWORD color) {
    int l = max(0, x), r = min(W, x + w);
    if (l >= r)
        return;
    for (int k = max(0, y); k < min(H, y + h); k++)
        fill(pix + k * W + l, pix + k * W + r, color);
}
static void type(const string &s, int cx, int y, int width, int height, DWORD tone, int shine) {
    int n = int(s.size()) * 6 - 1;
    int w = min(width, n * height / 7);
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < (int)s.size(); i++) {
            if (s[i] == ' ')
                continue;
            auto k = strchr(letters, s[i]);
            auto g = glyph[k ? k - letters : 42];
            for (int r = 0; r < 7; r++) {
                int bits =
                    (g[2 * r] - 48) * 16 + (g[2 * r + 1] <= '9' ? g[2 * r + 1] - 48 : g[2 * r + 1] - 87);
                int v = y + r * height / 7, h = (r + 1) * height / 7 - r * height / 7;
                for (int x = 0; x < 5; x++)
                    if (bits & (16 >> x)) {
                        int a = i * 6 + x, u = cx - w / 2 + a * w / n + (3 - r) * height / 30;
                        int dx = (a + 1) * w / n - a * w / n + 1;
                        if (!pass)
                            box(u - 3, v - 3, dx + 6, h + 9, 0x06051a);
                        if (pass == 1)
                            box(u, v + 3, dx, h, blend(0x271452, tone, 85));
                        if (pass == 2)
                            box(u, v, dx, h,
                                abs(u - shine) < 26 ? 0xffefae
                                : r < 3             ? 0xffffff
                                                    : blend(0xf3faff, tone, 28 * (r - 2)));
                    }
            }
        }
}
static unsigned noise(unsigned n) {
    n ^= n >> 16;
    n *= 0x7feb352d;
    n ^= n >> 15;
    n *= 0x846ca68b;
    return n ^ (n >> 16);
}
static void flare(int x, int y, int n, DWORD c) {
    for (int r = 0; r < n; r += 2) {
        int a = 2 + 2 * (n - r) * (n - r) / (3 * n);
        box(x - a, y + r, 2 * a, 2, c);
        box(x - a, y - r, 2 * a, 2, c);
    }
    box(x - n, y, 2 * n, 2, c);
    box(x - 2, y - 2, 6, 6, 0xffffff);
}
static void vortex(double t) {
    double rush = smooth((t - .43) / .55);
    for (int layer = 0; layer < 4; layer++) {
        double r = 100 + layer * 54 + 360 * rush;
        double speed = (layer % 2 ? 1 : -1) * t * (.3 + layer * .13);
        for (int n = 0; n < 450; n++) {
            double a = n * .013962634 + speed;
            int x = 480 + int(cos(a) * r * 1.42), y = 270 + int(sin(a) * r * .82);
            if (n % 75 > 56)
                continue;
            DWORD c = layer % 2 ? 0x7340dc : 0x1c72c3;
            if (n % 75 < 15)
                c = layer % 2 ? 0xc68dff : 0x77edff;
            box(x, y, layer % 2 ? 2 : 4, 2, c);
            if (n % 75 == 0)
                flare(x, y, layer == 2 ? 12 : 6, 0xffdc99);
            if (n % 9 == 0)
                line(x, y, x + int(cos(a) * 6), y + int(sin(a) * 4), c);
        }
    }
    for (int i = 0; i < 260; i++) {
        unsigned seed = noise(i);
        double a = i * 2.39996 + t * .23;
        double r = fmod(500 + seed % 500 - t * (24 + i % 96) + rush * 380, 500.) + 35;
        int x = 480 + int(cos(a) * r * 1.38), y = 270 + int(sin(a) * r * .81);
        if (i % 12 == 0)
            flare(x, y, 4 + int(4 * (1 + sin(t * 8 + i))), 0xaccfff);
        else
            box(x, y, 2, 2, i % 3 ? 0x736bcc : 0xffde99);
    }
    for (int j = 0; j < 2; j++) {
        int prevX = 0, prevY = 0;
        for (int i = 0; i <= 240; i++) {
            double a = i * .02617994 + t * 4 + j * 3.141593;
            double r = (195 + 26 * cos(a * 3 - t * 5)) * (1 + rush * 3);
            int x = 480 + int(r * sin(a)), y = 270 + int(r * .46 * sin(a * 2) + 18 * cos(a + t * 4));
            if (i && i < 150)
                line(prevX, prevY, x, y, blend(0x211352, j ? 0x57efff : 0xbd80ff, i * 256 / 150),
                     i > 130);
            if (i == 149)
                flare(x, y, 8, 0xc6faff);
            prevX = x;
            prevY = y;
        }
    }
}
