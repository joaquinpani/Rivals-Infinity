#pragma once
// Cache the opaque pixels and weights once per roster load.
// The offsets below use the selector's 960-pixel scanline, not the display width.
struct IconPixel {
    short offset;
    unsigned char weight;
    DWORD color;
};
struct IconSignature {
    vector<IconPixel> pixels;
    int total = 0;
};
static vector<IconSignature> signatures;
static void indexIcons(const vector<DWORD> &icons) {
    signatures.clear();
    signatures.resize(icons.size() / 225);
    for (size_t i = 0; i < signatures.size(); ++i) {
        auto &sig = signatures[i];
        for (int j = 0; j < 225; ++j) {
            DWORD v = icons[i * 225 + j];
            if ((v >> 24) < 160)
                continue;
            int weight = max({GetRValue(v), GetGValue(v), GetBValue(v)}) > 95 ? 3 : 1;
            const int offset = 1920 * (j / 15 - 7) + 2 * (j % 15 - 7);
            sig.pixels.push_back({static_cast<short>(offset), static_cast<unsigned char>(weight), v});
            sig.total += weight;
        }
    }
}
int matchIcon(int idx, int row) {
    if (idx < 0 || size_t(idx) >= signatures.size() || row < 0 || row >= 4 || !frame.rgb)
        return -1;
    const auto &sig = signatures[idx];
    if (!sig.total)
        return 0;
    const int center = 960 * (349 + 42 * row) + 46 + shiftX();
    int best = 0;
    for (int dx = -4; dx <= 4; ++dx)
        for (int dy = -5; dy <= 5; ++dy) {
            auto origin = frame.rgb + center + dx + 960 * dy;
            int score = 0;
            for (const auto &p : sig.pixels) {
                const DWORD c = origin[p.offset], v = p.color;
                if (abs(GetRValue(c) - GetRValue(v)) < 68 && abs(GetGValue(c) - GetGValue(v)) < 68 &&
                    abs(GetBValue(c) - GetBValue(v)) < 68)
                    score += p.weight;
            }
            if (score == sig.total)
                return 100;
            best = max(best, score);
        }
    return best * 100 / sig.total;
}
