int lastPick[4] = {-1, -1, -1, -1};
int cpuMenu = -1, cpuState[4] = {}, artPick[4] = {-1, -1, -1, -1};
void drawCpuMenu() {
    auto dc = menuDC;
    auto brush = (HBRUSH)GetStockObject(DC_BRUSH);
    auto oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    static HFONT big = CreateFontW(-24, 0, 0, 0, 900, TRUE, 0, 0, DEFAULT_CHARSET, 0, 0,
                                   ANTIALIASED_QUALITY, 0, L"Arial Black");
    static HFONT captionFont = CreateFontW(-14, 0, 0, 0, 900, TRUE, 0, 0, DEFAULT_CHARSET, 0, 0,
                                           ANTIALIASED_QUALITY, 0, L"Arial");
    static HDC source = canvasHD(dc);
    static vector<HBITMAP> art;
    auto oldFont = SelectObject(dc, big);
    SetBkMode(dc, TRANSPARENT);
    auto label = [&](int x, int y, LPCWSTR str, COLORREF color, HFONT font) {
        SelectObject(dc, font);
        SetTextColor(dc, color);
        RECT rect = {x - 180, y - 18, x + 180, y + 18};
        DrawTextW(dc, str, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    };
    const COLORREF ink = RGB(11, 11, 32), white = RGB(250, 250, 255), muted = RGB(156, 155, 182);
    RECT area = {0, 0, 960, 198};
    SetDCBrushColor(dc, ink);
    FillRect(dc, &area, brush);
    label(480, 39, L"ELIGE UNA CPU", white, big);
    for (int i = 0; i < 4; i++) {
        int x = 8 + i * 240;
        bool lock = cpuState[i] == 1, sel = cpuMenu == i;
        auto base = tints[i];
        int glow = sel ? 54 + int(18 * sin(GetTickCount() * .006)) : 25;
        auto lit = [&](int v) { return v + ((255 - v) * glow) / 255; };
        auto accent =
            lock && !sel ? muted : RGB(lit(GetRValue(base)), lit(GetGValue(base)), lit(GetBValue(base)));
        POINT tile[] = {{x, 68},        {x + 220, 60}, {x + 216, 91}, {x + 224, 88},
                        {x + 209, 169}, {x + 4, 173},  {x + 11, 125}, {x, 130}};
        SetDCBrushColor(dc, RGB(29, 30, 57));
        Polygon(dc, tile, 8);
        int saved = SaveDC(dc);
        auto clip = regionHD(tile, 8);
        ExtSelectClipRgn(dc, clip, RGN_AND);
        DeleteObject(clip);
        int idx = artPick[i] >= 0 ? artPick[i] : lastPick[i];
        if (idx >= 0) {
            int pg = idx / 50;
            if (pg >= int(art.size()))
                art.resize(pg + 1);
            if (!art[pg]) {
                wchar_t path[64];
                swprintf_s(path, L"cpu%d.bmp", pg);
                art[pg] = (HBITMAP)LoadImageW(nullptr, path, IMAGE_BITMAP, 0, 0,
                                              LR_LOADFROMFILE | LR_CREATEDIBSECTION);
            }
            if (art[pg]) {
                SelectObject(source, art[pg]);
                BitBlt(dc, x, 62, 220, 106, source, idx % 5 * 220, (idx % 50 / 5) * 106, SRCCOPY);
            }
        }
        for (int k = 0; k < 13; k++) {
            int u = x + 18 * k;
            POINT stripe[] = {{u, 60}, {u + 6, 60}, {u - 52, 174}, {u - 58, 174}};
            if (idx < 0) {
                SetDCBrushColor(dc, RGB(39, 40, 68));
                Polygon(dc, stripe, 4);
            }
        }
        if (idx < 0 && !lock)
            label(x + 158, 102, L"+", muted, big);
        POINT strip[] = {{x, 137}, {x + 224, 128}, {x + 224, 175}, {x, 175}};
        SetDCBrushColor(dc, sel ? accent : ink);
        Polygon(dc, strip, 4);
        if (sel) {
            // Pixel Infinity follows the focused slot's hue, with a travelling highlight.
            double phase = GetTickCount() * .004;
            for (int k = 0; k < 96; k++) {
                double a = k * 6.2831853 / 96;
                int u = x + 180 + int(17 * cos(a)), v = 110 + int(7 * sin(2 * a));
                SetDCBrushColor(dc, cos(a - phase) > .86 ? white : accent);
                RECT dot = {u - 1, v - 1, u + 2, v + 2};
                FillRect(dc, &dot, brush);
            }
            int shine = int(GetTickCount() / 6 % 320) - 45;
            for (int k = 0; k < 9; k++) {
                int u = shine + k * 3;
                if (u < 12 || u >= 205)
                    continue;
                int v = 139 - u / 25;
                SetDCBrushColor(dc, k == 4 ? white : base);
                RECT gl = {x + u, v, x + u + 2, v + 2};
                FillRect(dc, &gl, brush);
            }
            RECT bar = {x + 11, 164, x + 208, 168};
            SetDCBrushColor(dc, base);
            FillRect(dc, &bar, brush);
        }
        wchar_t title[24];
        swprintf_s(title, L"%s %d", lock ? L"P" : L"CPU", i + 1);
        label(x + 64, 88, title, accent, big);
        label(x + 112, 151,
              lock               ? L"JUGADOR"
              : cpuState[i] == 2 ? L"CAMBIAR PERSONAJE"
                                 : L"ACTIVAR",
              sel ? ink : accent, captionFont);
        RestoreDC(dc, saved);
        auto outline = CreatePen(PS_SOLID, sel ? 5 : 3, tints[i]);
        SelectObject(dc, outline);
        SelectObject(dc, GetStockObject(NULL_BRUSH));
        Polygon(dc, tile, 8);
        SelectObject(dc, brush);
        SelectObject(dc, GetStockObject(NULL_PEN));
        DeleteObject(outline);
        // Trace the polygon itself; the texture and player hue stay on the edge.
        int distance = 0;
        DWORD phase = GetTickCount() / 9;
        for (int z = 0; z < 8; z++) {
            POINT a = tile[z], b = tile[(z + 1) % 8];
            int len = max(abs(a.x - b.x), abs(a.y - b.y));
            for (int d = 0; d < len; d += 3) {
                int px = a.x + (b.x - a.x) * d / len, py = a.y + (b.y - a.y) * d / len;
                int q = (distance + d + 880 - int(phase % 880)) % 220;
                int r = sel ? 2 : 1;
                auto c = tints[i];
                double f = .34 + .28 * sin(.074 * q);
                auto color = RGB(27 + (GetRValue(c) - 27) * f, 16 + (GetGValue(c) - 16) * f,
                                 76 + (GetBValue(c) - 76) * f);
                SetDCBrushColor(dc, q < 4                                ? white
                                    : abs(q - 23) < 2 || abs(q - 50) < 2 ? RGB(137, 223, 255)
                                                                         : color);
                RECT dot = {px - r, py - r, px + r + 1, py + r + 1};
                FillRect(dc, &dot, brush);
            }
            distance += len;
        }
    }

    SelectObject(dc, oldFont);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
}
