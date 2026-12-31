#pragma once
// Title only. A tiny patch of blue on the left edge of the ledge identifies
// the settled foreground. The original foreground stays visible as fallback.
#include "pieJM.h"
void breatheTitle() {
    static HWND panel = nullptr;
    static DWORD due = 0, begin = 0;
    static bool showing = false, failed = false;
    static HANDLE mapping = nullptr;
    static BYTE *pixels = nullptr;
    static int last = -1;
    DWORD now = GetTickCount();
    HWND h = gameWindow();
    DWORD period = inside ? 62
                          : ((pulse::lookForGo || pulse::shutters::seen || pulse::armed) ? 32
                             : pulse::shutters::armed                                    ? 175
                                                                                         : 65);
    monitor50::poll(
        h, (story::active || pulse::shutters::start || pulse::roll || pulse::banner) ? 0 : period);
    if (failed || LONG(now - due) < 0)
        return;
    due = now + (showing ? 32 : creditStrip && IsWindowVisible(creditStrip) ? 65 : 145);
    auto hide = []() {
        if (creditStrip && IsWindowVisible(creditStrip))
            ShowWindow(creditStrip, SW_HIDE);
        if (showing) {
            ShowWindow(panel, SW_HIDE);
            showing = false;
            info("Portada oculta");
        }
    };
    if (!h || inside || pulse::shutters::armed || pulse::armed || story::active ||
        !monitor50::valid(h) || IsIconic(h)) {
        hide();
        return;
    }
    RECT r{};
    GetClientRect(h, &r);
    if (r.right < 480 || r.bottom < 270) {
        hide();
        return;
    }
    double z = min(r.right / 1920., r.bottom / 1080.);
    POINT o = {LONG((r.right - 1920 * z) / 2), LONG((r.bottom - 1080 * z) / 2)};
    ClientToScreen(h, &o);
    auto blue = [](int x, int y) {
        DWORD a = monitor50::px(x, y);
        return ((a >> 16) & 255) < 32 && ((a >> 8) & 255) > 210 && (a & 255) > 220;
    };
    bool settled = similar(monitor50::px(4, 305), 0x1686ab, 4);
    bool title = settled || (blue(850, 26) && blue(880, 30) && !(monitor50::px(44, 524) & 0xffffff));
    if (!title) {
        hide();
        return;
    }
    if (!creditStrip || !IsWindowVisible(creditStrip)) {
        titleCredits(h, o, z);
        info("Pie Infinity 1.0");
    }
    if (!settled)
        return;
    if (!pixels) {
        HANDLE f = CreateFileW(L"aliento.bin", GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0,
                               nullptr);
        if (f == INVALID_HANDLE_VALUE) {
            failed = true;
            return;
        }
        if (GetFileSize(f, nullptr) == 352 * 112 * 4 * 192)
            mapping = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
        CloseHandle(f);
        if (mapping)
            pixels = (BYTE *)MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
        if (!pixels) {
            failed = true;
            return;
        }
    }
    if (!panel) {
        panel = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, h, nullptr,
                                GetModuleHandleW(nullptr), nullptr);
        if (!panel) {
            failed = true;
            return;
        }
    }
    if (!showing) {
        begin = now;
        last = -1;
    }
    int frameNo = ((now - begin) / 50) % 192;
    if (last == frameNo)
        return;
    last = frameNo;
    POINT dst = {o.x + LONG(round(16 * z)), o.y + LONG(round(396 * z))}, src = {};
    SIZE sz = {LONG(round(704 * z)), LONG(round(224 * z))};
    HDC dc = GetDC(nullptr), mem = CreateCompatibleDC(dc);
    auto bmp = CreateCompatibleBitmap(dc, sz.cx, sz.cy);
    auto prev = SelectObject(mem, bmp);
    BITMAPINFO bi = {};
    bi.bmiHeader = {sizeof(BITMAPINFOHEADER), 352, -112, 1, 32, BI_RGB};
    SetStretchBltMode(mem, COLORONCOLOR);
    StretchDIBits(mem, 0, 0, sz.cx, sz.cy, 0, 0, 352, 112, pixels + frameNo * 352 * 112 * 4, &bi,
                  DIB_RGB_COLORS, SRCCOPY);
    BOOL ok = UpdateLayeredWindow(panel, dc, &dst, &sz, mem, &src, 0, nullptr, ULW_OPAQUE);
    SelectObject(mem, prev);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, dc);
    if (ok && !showing) {
        ShowWindow(panel, SW_SHOWNOACTIVATE);
        showing = true;
        info("Portada respiracion");
    }
    if (frameNo == 24 || frameNo == 52)
        info("Aliento %d", frameNo);
}
