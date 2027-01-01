// Rebuild the lineup from the native cards after returning from maps or a match.
static int identifyCard(int slotIndex) {
    static vector<DWORD> refs;
    if (refs.empty()) {
        FILE *f = nullptr;
        if (fopen_s(&f, "outfits.bin", "rb"))
            return -1;
        refs.resize(order.size() * 7344);
        bool ok = fread(refs.data(), 4, refs.size(), f) == refs.size();
        fclose(f);
        if (!ok) {
            refs.clear();
            return -1;
        }
    }
    // A white transition can match every light pixel of a monochrome card.
    int white = 0;
    for (int y = 324; y < 468; y += 8)
        for (int x = 22; x < 226; x += 8)
            white += suits::diff(px(238 * slotIndex + x, y), 0xffffff) < 17;
    if (white > 390)
        return -1;
    int best = -1, quality = 0, second = 0;
    for (int k = 0; k < int(order.size()); k++) {
        int n = 0, points = 0;
        for (int i = 0; i < 7344; i += 11) {
            auto a = refs[7344 * k + i];
            if ((a >> 24) < 245 || suits::diff(a, 0) < 43)
                continue;
            n++;
            DWORD c = px(22 + 238 * slotIndex + 2 * (i % 102), 324 + 2 * (i / 102));
            if (suits::diff(a, c) < 9)
                points++;
        }
        int score = points * 100 / max(n, 25);
        if (score >= 18) {
            int dark = 0, matched = 0;
            for (int i = 0; i < 7344; i += 19) {
                auto a = refs[7344 * k + i];
                if ((a >> 24) < 245 || suits::diff(a, 0) >= 43)
                    continue;
                ++dark;
                matched +=
                    suits::diff(px(22 + 238 * slotIndex + 2 * (i % 102), 324 + 2 * (i / 102)), a) < 20;
            }
            if (dark > 180 && matched * 2 < dark)
                continue;
        }
        // Prefer the known ID, especially for flat-colour or white Workshop portraits.
        if (k == lastPick[slotIndex] && points >= 10 && score >= 18)
            return k;
        if (score > quality) {
            second = quality;
            quality = score;
            best = k;
        } else
            second = max(second, score);
    }
    return quality >= (lastPick[slotIndex] >= 0 ? 23 : 58) && quality > second + 6 ? best : -1;
}
