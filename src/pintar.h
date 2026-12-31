#include "pantalla.h"
HWND layer;
struct Marker {
    int pick = -1;
    bool busy = false, cpu = false;
};
Marker marks[4], previous[4];
int page = 0;
int activeSlot = 0;
const COLORREF tints[] = {RGB(233, 29, 40), RGB(0, 185, 240), RGB(255, 162, 177), RGB(176, 225, 28)};

HBITMAP picture = nullptr;
vector<int> order;
void loadRoster() {
    FILE *f = nullptr;
    if (fopen_s(&f, "orden50.txt", "r") == 0) {
        int v;
        while (fscanf_s(f, "%d", &v) == 1 && v > 0 && v < 10000)
            order.push_back(v);
        fclose(f);
    }
}

// El fondo de cada página se abre una vez. Sólo se invalidan las celdas afectadas.
static HDC baseDC, menuDC;
// Misma geometría lógica que el juego, a resolución nativa de 1080p.
static HDC canvasHD(HDC parent) {
    HDC ctx = CreateCompatibleDC(parent);
    SetMapMode(ctx, MM_ANISOTROPIC);
    SetWindowExtEx(ctx, 1, 1, nullptr);
    SetViewportExtEx(ctx, 2, 2, nullptr);
    return ctx;
}
static HRGN regionHD(const POINT *points, int count) {
    POINT device[12];
    for (int i = 0; i < count; i++)
        device[i] = {points[i].x * 2, points[i].y * 2};
    return CreatePolygonRgn(device, count, WINDING);
}
static vector<HBITMAP> pagesCached;
static int drawn = -1;
static bool cpuIntro = false, showCpuHint = false;

static DWORD motion = 0, spark[4] = {};
static HDC priorDC = nullptr, mixDC = nullptr;
static int direction = 1;
static bool slide = false, slideFrame = false;
enum Trace { Hover, Choose, Undo, Locked };
static Trace trace[4] = {};
static void markTrace(int i, Trace kind) {
    if (i >= 0 && i < 4) {
        trace[i] = kind;
        spark[i] = GetTickCount();
    }
}
static DWORD sparkDuration(int slot) {
    return trace[slot] == Hover    ? 155u
           : trace[slot] == Undo   ? 235u
           : trace[slot] == Locked ? 350u
                                   : 315u;
}

static bool hiding = false;
static void animateGallery(bool cpu) {
    if (!layer)
        return;
    slideFrame = false;
    cpuIntro = cpu;
    motion = GetTickCount();
    SetTimer(layer, 1, 10, nullptr);
}
static void hideGallery() {
    if (!layer)
        return;
    KillTimer(layer, 1);
    KillTimer(layer, 2);
    motion = 0;
    hiding = false;
    drawn = -1;
    slide = false;
    ShowWindow(layer, SW_HIDE);
}
static RECT cell(int i) {
    int x = 10 + 94 * (i % 10), y = 1 + 37 * (i % 50 / 10);
    return {x - 9, y - 1, x + 104, y + 38};
}
static void watchRoom();
static LRESULT CALLBACK galleryProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    static POINT pointer = {-100, -100};
    if (msg == WM_MOUSEMOVE || msg == WM_MOUSELEAVE) {
        RECT old = {pointer.x, pointer.y, pointer.x + 72, pointer.y + 84};
        if (pointer.x >= 0)
            InvalidateRect(h, &old, FALSE);
        pointer = {-100, -100};
        if (msg == WM_MOUSEMOVE) {
            CURSORINFO ci = {sizeof(ci)};
            if (GetCursorInfo(&ci) && !(ci.flags & CURSOR_SHOWING)) {
                pointer = {LOWORD(lp), HIWORD(lp)};
                RECT now = {pointer.x, pointer.y, pointer.x + 72, pointer.y + 84};
                InvalidateRect(h, &now, FALSE);
                TRACKMOUSEEVENT tracking = {sizeof(tracking), TME_LEAVE, h, 0};
                TrackMouseEvent(&tracking);
            }
        }
        return 0;
    }
    if (msg == WM_TIMER) {
        if (wp == 2) {
            watchRoom();
            for (int i = 0; i < 4; i++)
                if (spark[i]) {
                    if (GetTickCount() - spark[i] >= sparkDuration(i))
                        spark[i] = 0;
                    if (marks[i].pick < 0 || marks[i].pick / 50 != page || cpuIntro)
                        continue;
                    RECT b = cell(marks[i].pick);
                    RECT z = {LONG((b.left - 4) * frame.z), LONG(b.top * frame.z),
                              LONG((b.right + 4) * frame.z), LONG(b.bottom * frame.z)};
                    InvalidateRect(h, &z, FALSE);
                }
            return 0;
        }
        if (wp == 1) {
            if (GetTickCount() - motion >= (slide ? 255u : 185u)) {
                KillTimer(h, 1);
                motion = 0;
                if (hiding) {
                    hideGallery();
                    return 0;
                }
            }
            InvalidateRect(h, nullptr, FALSE);
            UpdateWindow(h);
            return 0;
        }
    }
    if (msg == WM_ERASEBKGND)
        return 1;
    if (msg == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (msg == WM_SETCURSOR) {
        SetCursor(LoadCursor(nullptr, IDC_ARROW));
        return TRUE;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps = {};
        HDC dc = BeginPaint(h, &ps);
        RECT r = {};
        GetClientRect(h, &r);
        if (motion && menuDC) {
            int elapsed = int(GetTickCount() - motion);
            double u = clamp(elapsed / (slide ? 255. : 185.), 0., 1.);
            int shift = int(round(960 * (1 - u * u * u * (10 + u * (-15 + 6 * u))))) * direction;
            if (slide) {
                // GDI clips the offscreen parts of both pages.
                BitBlt(mixDC, shift - 960 * direction, 0, 960, 186, priorDC, 0, 0, SRCCOPY);
                BitBlt(mixDC, shift, 0, 960, 186, menuDC, 0, 0, SRCCOPY);
                slideFrame = true;
                // Footer is a fixed plane. Blend only the selected diamond in place.
                BitBlt(mixDC, 0, 186, 960, 12, menuDC, 0, 186, SRCCOPY);
                int pages = int((order.size() + 49) / 50);
                if (pages <= 27) {
                    int x = 480 + (2 * page - pages + 1) * 7;
                    int w = int(5 * sin(u * 3.14159265));
                    SelectObject(mixDC, GetStockObject(NULL_PEN));
                    SelectObject(mixDC, GetStockObject(DC_BRUSH));
                    SetDCBrushColor(mixDC, RGB(155, 244, 255));
                    POINT d[] = {{x - w, 192}, {x, 192 - w}, {x + w, 192}, {x, 192 + w}};
                    if (w)
                        Polygon(mixDC, d, 4);
                }
            } else {
                int gap = int((1 - u) * (1 - u) * 22);
                RECT fill = {0, 0, 960, 198};
                SetDCBrushColor(mixDC, RGB(10, 10, 30));
                FillRect(mixDC, &fill, (HBRUSH)GetStockObject(DC_BRUSH));
                StretchBlt(mixDC, 0, gap, 960, 198 - 2 * gap, menuDC, 0, 0, 960, 198, SRCCOPY);
            }
            StretchBlt(dc, 0, 0, r.right, r.bottom, mixDC, 0, 0, 960, 198, SRCCOPY);
        } else if (menuDC)
            StretchBlt(dc, 0, 0, r.right, r.bottom, menuDC, 0, 0, 960, 198, SRCCOPY);
        if (!motion && !cpuIntro)
            for (int i = 0; i < 4; i++)
                if (spark[i] && marks[i].pick >= 0 && marks[i].pick / 50 == page) {
                    RECT a = cell(marks[i].pick);
                    double u = min(1., (GetTickCount() - spark[i]) / double(sparkDuration(i)));
                    int z = max(1, int(frame.z));
                    Trace kind = trace[i];
                    double e = 1 - (1 - u) * (1 - u);
                    double spread = kind == Choose   ? 1.4 - .48 * e
                                    : kind == Undo   ? .5 + .95 * e
                                    : kind == Locked ? 1 + .14 * sin(6.283 * u)
                                                     : .8;
                    int count = kind == Hover ? 6 : kind == Locked ? 48 : 24;
                    for (int k = 0; k < count; k++) {
                        double q = 6.2831853 * (k / double(count) + (kind == Undo ? -u * .23 : e * .46));
                        double radius = spread * (kind == Undo ? (.72 + .08 * (k % 5)) : 1.);
                        int x = int((.5 * (a.left + a.right) + 30 * radius * sin(q)) * frame.z);
                        int y = int((.5 * (a.top + a.bottom) + 9 * radius * sin(q * 2)) * frame.z);
                        int w = int((1 - u * u) * (kind == Hover ? 1.1 : k % 4 ? 1.55 : 2.2) * z);
                        if (w < 1 || y + w >= int(186 * frame.z))
                            continue;
                        RECT dot = {x - w, y - w, x + w, y + w};
                        auto c = tints[i];
                        double f = (.64 + .09 * (k % 5)) * (1 - .4 * u);
                        SetDCBrushColor(dc, RGB(int(GetRValue(c) * f), int(GetGValue(c) * f),
                                                int(GetBValue(c) * f)));
                        FillRect(dc, &dot, (HBRUSH)GetStockObject(DC_BRUSH));
                    }
                }
        if (pointer.x >= 0) {
            int z = clamp(int(frame.z), 1, 4), x = pointer.x, y = pointer.y;
            POINT arrow[] = {
                {x, y}, {x + 16 * z, y + 7 * z}, {x + 9 * z, y + 10 * z}, {x + 6 * z, y + 17 * z}};
            auto pen = CreatePen(PS_SOLID, z, RGB(16, 25, 48));
            auto prev = SelectObject(dc, pen);
            auto brush = SelectObject(dc, GetStockObject(WHITE_BRUSH));
            Polygon(dc, arrow, 4);
            SelectObject(dc, prev);
            SelectObject(dc, brush);
            DeleteObject(pen);
        }
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
static void dirty(RECT r) {
    r.left = int(r.left * frame.z) - 2;
    r.top = int(r.top * frame.z) - 2;
    r.right = int(r.right * frame.z) + 2;
    r.bottom = int(r.bottom * frame.z) + 2;
    InvalidateRect(layer, &r, FALSE);
}
static void badge(RECT box, int slot, int count, int n) {
    int selected = marks[slot].pick;
    bool busy = marks[slot].busy;
    COLORREF color = tints[slot];
    auto brush = (HBRUSH)GetStockObject(DC_BRUSH);
    int x = box.left + 9, y = box.top + 1, r = selected % 50 / 10, c = selected % 10,
        d = (r % 2) ? -1 : 1;
    x -= 5 * d;
    POINT shape[] = {{x + 10, y + 1},  {x + 84, y + 1}, {x + 93, y + 18}, {x + 84, y + 35},
                     {x + 10, y + 35}, {x + 1, y + 18}, {x + 10, y + 1}};
    if (slot == 0 && !busy) {
        static HDC focusDC = canvasHD(menuDC);
        static vector<HBITMAP> ribbons;
        int pg = selected / 50;
        if (pg >= int(ribbons.size()))
            ribbons.resize(pg + 1);
        if (!ribbons[pg]) {
            wchar_t path[64];
            swprintf_s(path, L"foco%d.bmp", pg);
            ribbons[pg] = (HBITMAP)LoadImageW(nullptr, path, IMAGE_BITMAP, 0, 0,
                                              LR_LOADFROMFILE | LR_CREATEDIBSECTION);
        }
        if (ribbons[pg]) {
            SelectObject(focusDC, ribbons[pg]);
            POINT band[] = {{x - 9, y + 25}, {x + 104, y + 25}, {x + 104, y + 36}, {x - 9, y + 36}};
            int saved = SaveDC(menuDC);
            auto reg = regionHD(band, 4);
            ExtSelectClipRgn(menuDC, reg, RGN_AND);
            DeleteObject(reg);
            reg = regionHD(shape, 6);
            ExtSelectClipRgn(menuDC, reg, RGN_AND);
            DeleteObject(reg);
            SelectObject(menuDC, brush);
            SetDCBrushColor(menuDC, RGB(99, 255, 241));
            Polygon(menuDC, shape, 6);
            BitBlt(menuDC, x, y + 24, 94, 13, focusDC, c * 94, r * 14, SRCCOPY);
            RestoreDC(menuDC, saved);
        }
    }
    auto line = CreatePen(
        PS_SOLID, 2,
        marks[slot].cpu ? color : (busy ? RGB(105, 255, 240) : (slot == 0 ? RGB(99, 255, 241) : color)));
    auto saved = SelectObject(menuDC, line);
    Polyline(menuDC, shape, 7);
    SelectObject(menuDC, saved);
    DeleteObject(line);
    x += 9 + (n % 2) * 54;
    y += n / 2 * 11;
    auto old = SelectObject(menuDC, brush);
    auto pen = SelectObject(menuDC, GetStockObject(BLACK_PEN));
    SetDCBrushColor(menuDC, color);
    POINT tab[] = {{x + 2, y + 2}, {x + 23, y + 2}, {x + 19, y + 15}, {x - 3, y + 15}};
    Polygon(menuDC, tab, 4);
    SelectObject(menuDC, old);
    SelectObject(menuDC, pen);
    // Letras de píxeles para mantener el contraste incluso a escala 1.
    const int digits[][7] = {
        {2, 6, 2, 2, 2, 2, 7}, {7, 1, 1, 7, 4, 4, 7}, {7, 1, 1, 7, 1, 1, 7}, {5, 5, 5, 7, 1, 1, 1}};
    const int left[] = {14, 9, 9, 14, 8, 8, 8}, cpu[] = {7, 8, 8, 8, 8, 8, 7};
    for (int j = 0; j < 7; ++j) {
        int mask = ((marks[slot].cpu ? cpu[j] : left[j]) << 4) | digits[slot][j];
        for (int i = 0; i < 8; ++i)
            if (mask & (128 >> i)) {
                RECT pixel = {x + 6 + i, y + 6 + j, x + 7 + i, y + 7 + j};
                SetDCBrushColor(menuDC, 0xffffff);
                FillRect(menuDC, &pixel, brush);
                OffsetRect(&pixel, 0, -1);
                SetDCBrushColor(menuDC, 0x110800);
                FillRect(menuDC, &pixel, brush);
            }
    }
}
#include "menuCPU.h"
void paintMenu(HWND win) {
    int pg = page;
    if (!menuDC) {
        HDC dc = GetDC(win);
        baseDC = canvasHD(dc);
        menuDC = canvasHD(dc);
        priorDC = canvasHD(dc);
        mixDC = canvasHD(dc);
        SelectObject(priorDC, CreateCompatibleBitmap(dc, 1920, 396));
        SelectObject(mixDC, CreateCompatibleBitmap(dc, 1920, 396));
        picture = CreateCompatibleBitmap(dc, 1920, 396);
        SelectObject(menuDC, picture);
        ReleaseDC(win, dc);
        WNDCLASSW wc = {};
        wc.lpfnWndProc = galleryProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"Versus50Galeria";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassW(&wc);
        layer = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, nullptr, WS_POPUP,
                                0, 0, 1, 1, win, nullptr, wc.hInstance, nullptr);
    }
    if (!layer)
        return;
    if (pg >= (int)pagesCached.size())
        pagesCached.resize(pg + 1);
    if (!pagesCached[pg]) {
        wchar_t path[100];
        swprintf_s(path, L"pagina%d.bmp", pg);
        pagesCached[pg] = (HBITMAP)LoadImageW(nullptr, path, IMAGE_BITMAP, 0, 0,
                                              LR_LOADFROMFILE | LR_CREATEDIBSECTION);
        if (!pagesCached[pg])
            return;
    }
    bool showing = !IsWindowVisible(layer) || hiding;
    static bool oldHint = false;
    bool hint = showCpuHint && cpuMenu < 0;
    bool all = showing || drawn != pg || cpuMenu >= 0 || oldHint != hint;
    oldHint = hint;
    if (!showing && cpuMenu < 0 && drawn >= 0 && drawn != pg) {
        if (!motion || !slide || slideFrame)
            BitBlt(priorDC, 0, 0, 960, 198, motion && slide ? mixDC : menuDC, 0, 0, SRCCOPY);
        direction = pg > drawn ? 1 : -1;
        if (abs(pg - drawn) > 1)
            direction = -direction;
    }
    if (all) {
        SelectObject(baseDC, pagesCached[pg]);
        BitBlt(menuDC, 0, 0, 960, 198, baseDC, 0, 0, SRCCOPY);
    } else {
        for (auto &m : previous)
            if (m.pick >= 0 && m.pick / 50 == pg) {
                RECT r = cell(m.pick);
                BitBlt(menuDC, r.left, r.top, r.right - r.left, r.bottom - r.top, baseDC, r.left, r.top,
                       SRCCOPY);
                dirty(r);
            }
    }
    for (int i = 0; i < 4; i++) {
        if (previous[i].pick != marks[i].pick || previous[i].busy != marks[i].busy) {
            if (spark[i] && trace[i] != Hover && GetTickCount() - spark[i] < sparkDuration(i) &&
                marks[i].pick == previous[i].pick) {
            } else if (marks[i].busy && !previous[i].busy)
                markTrace(i, Choose);
            else if (previous[i].pick != marks[i].pick)
                markTrace(i, Hover);
        }
        previous[i] = marks[i];
        int idx = marks[i].pick;
        if (idx < 0 || idx / 50 != pg)
            continue;
        int overlaps = 0, rank = 0;
        for (int j = 0; j < 4; j++)
            if (marks[j].pick == idx) {
                overlaps++;
                rank += j < i;
            }
        RECT r = cell(idx);
        badge(r, i, overlaps, rank);
        dirty(r);
    }
    static bool wasCPU = false;
    bool cpu = cpuMenu >= 0;
    if (showing || wasCPU != cpu || (!cpu && drawn != pg)) {
        slide = !showing && !cpu && !wasCPU && drawn >= 0;
        animateGallery(cpu);
    }
    wasCPU = cpu;
    if (showing)
        SetTimer(layer, 2, 16, nullptr);
    if (cpuMenu >= 0)
        drawCpuMenu();
    else if (hint && all) {
        static HFONT hintFont = CreateFontW(-11, 0, 0, 0, 800, FALSE, 0, 0, DEFAULT_CHARSET, 0, 0,
                                            ANTIALIASED_QUALITY, 0, L"Arial");
        auto old = SelectObject(menuDC, hintFont);
        SetBkMode(menuDC, TRANSPARENT);
        RECT key = {12, 187, 27, 198}, caption = {31, 186, 163, 198};
        SetDCBrushColor(menuDC, RGB(99, 255, 241));
        FillRect(menuDC, &key, (HBRUSH)GetStockObject(DC_BRUSH));
        SetTextColor(menuDC, RGB(11, 11, 32));
        DrawTextW(menuDC, L"X", -1, &key, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
        SetTextColor(menuDC, RGB(230, 248, 255));
        DrawTextW(menuDC, L"PARA ELEGIR CPU", -1, &caption, DT_SINGLELINE | DT_VCENTER);
        SelectObject(menuDC, old);
    }
    drawn = cpuMenu >= 0 ? -1 : pg;
    POINT pos = {};
    ClientToScreen(win, &pos);
    RECT b = {};
    GetWindowRect(layer, &b);
    int x = pos.x + frame.ox, y = pos.y + frame.oy + int(frame.z * 66), w = int(960 * frame.z),
        h = int(198 * frame.z);
    if (!IsWindowVisible(layer) || x != b.left || y != b.top || w != b.right - b.left ||
        h != b.bottom - b.top) {
        SetWindowPos(layer, HWND_TOP, x, y, w, h, SWP_SHOWWINDOW | SWP_NOACTIVATE);
        all = true;
    }
    if (all)
        InvalidateRect(layer, nullptr, FALSE);
    UpdateWindow(layer);
}

int shiftX() {
    return activeSlot * 238;
}
int rr(DWORD v) {
    return (v >> 16) & 255;
}
int gg(DWORD v) {
    return (v >> 8) & 255;
}
int bb(DWORD v) {
    return v & 255;
}
bool similar(DWORD a, DWORD b, int d = 36) {
    return abs(rr(a) - rr(b)) < d && abs(gg(a) - gg(b)) < d && abs(bb(a) - bb(b)) < d;
}
DWORD px(int x, int y) {
    return frame.rgb[y * 960 + x];
}
int slotType(int slot) {
    int x = slot * 238 + 17, gray = 0, color = 0;
    for (int y = 360; y < 486; y += 6) {
        auto c = px(x, y);
        if (max({rr(c), gg(c), bb(c)}) < 90)
            continue;
        if (abs(rr(c) - gg(c)) < 20 && abs(gg(c) - bb(c)) < 20)
            gray++;
        else
            color++;
    }
    return gray >= 10 ? 2 : color >= 10 ? 1 : 0;
}
int rowActive() {
    int pos = -1, mx = 0, X = shiftX();
    int text = 0;
    for (int y = 310; y < 320; y++)
        for (int x = 40; x < 78; x++) {
            auto c = px(X + x, y);
            text += (rr(c) > 205 && gg(c) > 205 && bb(c) > 205);
        }
    if (text < 25)
        return -1;
    DWORD line = px(X + 17, 410);
    if (max({rr(line), gg(line), bb(line)}) < 85)
        return -1;
    for (int r = 0; r < 4; ++r) {
        int n = 0;
        for (int y = 332 + 42 * r; y < 365 + 42 * r; y++)
            for (int x : {26, 27, 28, 219, 220, 221})
                n += similar(px(x + X, y), line, 18);
        if (n > mx) {
            mx = n;
            pos = r;
        }
    }
    return mx >= 38 ? pos : -1;
}
