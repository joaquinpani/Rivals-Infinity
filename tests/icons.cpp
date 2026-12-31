#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <vector>
#include <chrono>
#include <random>
using namespace std;
struct {
    DWORD *rgb;
} frame;
static int slot;
int shiftX() {
    return slot * 238;
}
#include "../src/icon_match.h"
static vector<DWORD> icons;
int reference(int idx, int row) {

    if (idx < 0 || icons.size() < 225 * (idx + 1u))
        return -1;

    int score = 0;

    for (int dx = -4; dx <= 4; dx++)
        for (int dy = -5; dy <= 5; dy++) {

            int count = 0, n = 0;

            for (int j = 0; j < 225; j++) {

                DWORD v = icons[225 * idx + j];
                if ((v >> 24) < 160)
                    continue;

                auto c = frame.rgb[960 * (349 + 42 * row + dy + 2 * (j / 15 - 7)) + 46 + shiftX() + dx +
                                   2 * (j % 15 - 7)];

                int w = (max({GetRValue(v), GetGValue(v), GetBValue(v)}) > 95) ? 3 : 1;

                n += w;
                if (abs(GetRValue(c) - GetRValue(v)) < 68 && abs(GetGValue(c) - GetGValue(v)) < 68 &&
                    abs(GetBValue(c) - GetBValue(v)) < 68)
                    count += w;
            }

            score = max(score, count * 100 / max(n, 1));
        }

    return score;
}

int main() {
    mt19937 rng(463);
    vector<DWORD> fb(960 * 540);
    frame.rgb = fb.data();
    for (auto &c : fb)
        c = rng();
    icons.resize(64 * 225);
    for (auto &c : icons)
        c = rng();
    fill_n(icons.begin(), 225, 0);
    for (int k = 0; k < 225; k++)
        icons[225 + k] = 0xff000000u | fb[960 * (349 + 42 + 2 * (k / 15 - 7)) + 46 + 2 * (k % 15 - 7)];
    indexIcons(icons);
    if (matchIcon(-1, 0) != -1 || matchIcon(64, 0) != -1 || matchIcon(0, 0) != 0 ||
        matchIcon(1, 1) != 100)
        return 1;
    for (slot = 0; slot < 4; slot++)
        for (int i = 0; i < 64; i++)
            for (int row = 0; row < 4; row++)
                if (reference(i, row) != matchIcon(i, row))
                    return 2;
    auto timeMs = [](auto fn) {
        volatile int sum = 0;
        auto begin = chrono::steady_clock::now();
        for (int i = 0; i < 1280; i++) {
            slot = i % 4;
            sum += fn(i % 64, (i / 4) % 4);
        }
        return chrono::duration<double, milli>(chrono::steady_clock::now() - begin).count();
    };
    double a = timeMs(reference), b = timeMs(matchIcon);
    printf("1024 scores identical. Baseline %.2f ms, indexed %.2f ms, %.2fx\n", a, b, a / b);
}
