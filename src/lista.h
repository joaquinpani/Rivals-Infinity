#include "pintar.h"
#include <deque>

deque<WORD> steps[4];
#define seq steps[driver]
int driver = 0;
void push(WORD key, int len = 3, int gap = 3) {
    while (len--)
        seq.push_back(key);
    while (gap--)
        seq.push_back(0);
}
#include "icon_match.h"
void initData() {
    if (!order.empty())
        return;
    loadRoster();
    vector<DWORD> icons(order.size() * 225);
    FILE *f = nullptr;
    if (fopen_s(&f, "iconos50.bin", "rb") == 0) {
        if (fread(icons.data(), 4, icons.size(), f) != icons.size())
            fill(icons.begin(), icons.end(), 0);
        fclose(f);
    }
    indexIcons(icons);
}
