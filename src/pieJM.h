#pragma once
// Match the 480x270 title strip. Keep the original credit and year intact.
static HWND creditStrip;
static void titleCredits(HWND owner, POINT origin, double z) {
    if (!creditStrip)
        creditStrip = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"",
            WS_POPUP, 0, 0, 1, 1, owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!creditStrip)
        return;
    static DWORD data[480 * 16];
    fill_n(data, 480 * 16, 0u);
    const char label[] = "INFINITY 1.0   -   DAN FORNACE 2022   -   JOAQUINMAKER";
    int left = (480 - 6 * (sizeof(label) - 1)) / 2;
    for (int i = 0; label[i]; ++i) {
        auto k = strchr(pulse::letters, label[i]);
        if (!k)
            continue;
        auto g = pulse::glyph[k - pulse::letters];
        DWORD col = i < 12 ? 0xffd68a : i >= 42 ? 0xabecff : 0xffffff;
        for (int y = 0; y < 7; y++) {
            char row[] = {g[y * 2], g[y * 2 + 1], 0};
            int mask = int(strtol(row, nullptr, 16));
            for (int x = 0; x < 5; x++)
                if (mask & (16 >> x))
                    data[(5 + y) * 480 + left + i * 6 + x] = col;
        }
    }
    POINT dst = {origin.x, origin.y + LONG(round(1016 * z))}, src = {};
    SIZE sz = {LONG(round(1920 * z)), LONG(round(1080 * z) - round(1016 * z))};
    HDC dc = GetDC(nullptr), mem = CreateCompatibleDC(dc);
    auto bmp = CreateCompatibleBitmap(dc, sz.cx, sz.cy);
    auto old = SelectObject(mem, bmp);
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), 480, -16, 1, 32, BI_RGB};
    SetStretchBltMode(mem, COLORONCOLOR);
    StretchDIBits(mem, 0, 0, sz.cx, sz.cy, 0, 0, 480, 16, data, &bi, DIB_RGB_COLORS, SRCCOPY);
    if (UpdateLayeredWindow(creditStrip, dc, &dst, &sz, mem, &src, 0, nullptr, ULW_OPAQUE))
        SetWindowPos(creditStrip, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, dc);
}
