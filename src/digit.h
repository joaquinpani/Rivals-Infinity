// Recognise the restored 3 by its light upper stroke, outline and lower right stem.
// Called only on fresh, unobscured battle frames. All coordinates are 960 x 540.
template <class Pixel> static bool firstNumber(Pixel pixel) {
    auto light = [](DWORD c) {
        return ((c >> 16) & 255) > 209 && ((c >> 8) & 255) > 223 && (c & 255) > 228;
    };
    for (int y = 92; y < 338; y += 2) {
        for (int x = 272; x < 616;) {
            if (!light(pixel(x, y))) {
                ++x;
                continue;
            }
            int left = x;
            while (x < 690 && light(pixel(x, y)))
                ++x;
            int width = x - left;
            if (width < 24 || width > 205)
                continue;
            int hits = 0;
            auto probe = [&](int dx, int dy, DWORD col, int tol) {
                int xx = left + (dx * width + 200) / 40 - 5, yy = y + (dy * width + 20) / 40;
                if (xx < 1 || xx >= 959 || yy < 1 || yy >= 539)
                    return;
                for (int j = -1; j <= 1; j++)
                    if (similar(pixel(xx, yy + j), col, tol)) {
                        ++hits;
                        return;
                    }
            };
            probe(-3, 0, 0x090928, 34);
            probe(42, 0, 0x090928, 34);
            probe(34, 11, 0xa3f3ff, 48);
            probe(18, 20, 0x528aff, 45);
            int prior = hits;
            probe(28, 33, 0x908dff, 44);
            if (hits == prior)
                continue;
            probe(12, 35, 0x090928, 36);
            probe(7, 43, 0xbe8fff, 43);
            if (hits >= 6)
                return true;
        }
    }
    return false;
}
