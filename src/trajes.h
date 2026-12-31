// Compare the visible CSS sprite with its local source. Copy only consistent
// source-to-screen colour pairs, never the card background or player tint.
namespace suits {
using Map = unordered_map<DWORD, DWORD>;
static Map selected[4];
static DWORD ref[102 * 72];
static int diff(DWORD a, DWORD b) {
    return max({abs(int(a & 255) - int(b & 255)), abs(int(a >> 8 & 255) - int(b >> 8 & 255)),
                abs(int(a >> 16 & 255) - int(b >> 16 & 255))});
}
static void match(int j) {
    auto &out = selected[j];
    out.clear();
    int ox = slot[j] * 238;
    int best = 0, bx = 0, by = 0, total = 0;
    // Native card art is doubled inside each 238-wide player slot.
    for (int i = 0; i < 102 * 72; i += 13)
        total += (ref[i] >> 24) > 245;
    if (total < 16)
        return;
    for (int y = 310; y <= 346; y++)
        for (int x = ox + 8; x <= ox + 26; x++) {
            int score = 0;
            for (int i = 0; i < 102 * 72; i += 13)
                if ((ref[i] >> 24) > 245) {
                    DWORD c = px(x + 2 * (i % 102), y + 2 * (i / 102));
                    if (diff(c, ref[i]) <= 6)
                        score++;
                }
            if (score > best) {
                best = score;
                bx = x;
                by = y;
            }
        }
    if (best * 100 < total * 13)
        return;
    struct Votes {
        int n = 0, balance = 0, hits = 0;
        DWORD candidate = 0;
    };
    unordered_map<DWORD, Votes> bins;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < 102 * 72; i++) {
            DWORD a = ref[i];
            if ((a >> 24) < 246)
                continue;
            DWORD color = px(bx + 2 * (i % 102), by + 2 * (i / 102)) & 0xffffff;
            auto &v = bins[a & 0xffffff];
            if (pass)
                v.hits += diff(v.candidate, color) <= 4;
            else {
                v.n++;
                if (!v.balance)
                    v.candidate = color;
                v.balance += diff(v.candidate, color) <= 4 ? 1 : -1;
            }
        }
    int stable = 0;
    for (auto &b : bins) {
        auto &v = b.second;
        if (v.hits * 5 < v.n * 4 || v.n < 4)
            continue;
        stable += v.hits;
        if (diff(b.first, v.candidate) > 7)
            out[b.first] = v.candidate;
    }
    if (stable < total * 8)
        out.clear();
    int flat = 0;
    for (auto &v : out)
        if (diff(v.second, 0xffffff) < 12 && diff(v.first, 0xffffff) > 40)
            flat++;
    if (flat >= 2 && flat * 2 >= int(out.size()))
        out.clear();
    info("Traje P%d ancla %d,%d coincidencias %d/%d cambios %u", slot[j] + 1, bx - ox, by, best, total,
         (unsigned)out.size());
}
} // namespace suits
// Some CPU cards have no cyan colour button. Check the artwork itself.
static bool loadedCard(int slotIndex, int choice) {
    FILE *f = nullptr;
    if (choice < 0 || fopen_s(&f, "trajes.bin", "rb"))
        return false;
    bool ok = !fseek(f, long(choice * sizeof suits::ref), SEEK_SET) &&
              fread(suits::ref, sizeof suits::ref, 1, f) == 1;
    fclose(f);
    if (!ok)
        return false;
    int hits = 0, visible = 0, bright = 0;
    for (int i = 0; i < 102 * 72; i += 5) {
        auto c = suits::ref[i];
        if ((c >> 24) < 246)
            continue;
        visible++;
        auto p = px(22 + 238 * slotIndex + 2 * (i % 102), 324 + 2 * (i / 102));
        if (suits::diff(p, c) <= 7) {
            hits++;
            bright += suits::diff(c, 0) > 80;
        }
    }
    return bright >= 12 && hits * 5 >= visible && hits >= 32;
}
static void readSuits(HWND win) {
    for (auto &m : suits::selected)
        m.clear();
    if (!frame.capture(win, false) || frame.mark() < 12)
        return;
    FILE *f = nullptr;
    if (fopen_s(&f, "trajes.bin", "rb"))
        return;
    for (int j = 0; j < count; j++) {
        if (!fseek(f, long(pick[j] * sizeof suits::ref), SEEK_SET) &&
            fread(suits::ref, sizeof suits::ref, 1, f) == 1)
            suits::match(j);
    }
    fclose(f);
}
static void applySuit(int j, DWORD *data, int n) {
    auto &m = suits::selected[j];
    if (m.empty())
        return;
    for (int i = 0; i < n; i++)
        if (data[i]) {
            auto it = m.find(data[i] & 0xffffff);
            if (it != m.end())
                data[i] = 0xff000000 | it->second;
        }
}
