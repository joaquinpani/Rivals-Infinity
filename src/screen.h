static bool mapCover = false, layerForCapture = false, portalUp = false, readyCover = false;
struct Frame {
    DWORD w = 0, h = 0;
    int ox = 0, oy = 0;
    double z = 1;
    HDC scratch = 0;
    HBITMAP bmp = 0;
    HGDIOBJ old = nullptr;
    DWORD *rgb = nullptr;
    bool capture(HWND hwnd, bool strip = false, bool full = false) {
        RECT r = {};
        GetClientRect(hwnd, &r);
        w = r.right;
        h = r.bottom;
        if (w < 300 || h < 160)
            return false;
        z = min(w / 960., h / 540.);
        ox = (w - (int)(960 * z)) / 2;
        oy = (h - (int)(540 * z)) / 2;
        POINT pt = {ox, oy};
        ClientToScreen(hwnd, &pt);
        HDC screen = GetDC(nullptr);
        if (!scratch) {
            scratch = CreateCompatibleDC(screen);
            BITMAPINFO bi = {};
            auto &head = bi.bmiHeader;
            head.biSize = sizeof(head);
            head.biWidth = 960;
            head.biHeight = -540;
            head.biPlanes = 1;
            head.biBitCount = 32;
            bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, (void **)&rgb, nullptr, 0);
            old = SelectObject(scratch, bmp);
        }
        bool useStrip = strip;
        int y0 = full ? 0 : 264, rows = full ? 540 : (useStrip ? 6 : 255);
        int width = 960;
        HDC input = screen;
        static HDC nativeDC = nullptr;
        static HBITMAP nativeBitmap = nullptr;
        static int width0 = 0, height0 = 0;
        if (mapCover || readyCover || (portalUp && !strip) || (full && layerForCapture)) {
            if (!nativeDC)
                nativeDC = CreateCompatibleDC(screen);
            if (width0 != w || height0 != h) {
                auto replacement = CreateCompatibleBitmap(screen, w, h);
                SelectObject(nativeDC, replacement);
                if (nativeBitmap)
                    DeleteObject(nativeBitmap);
                nativeBitmap = replacement;
                width0 = w;
                height0 = h;
            }
            if (PrintWindow(hwnd, nativeDC, PW_CLIENTONLY | 2)) {
                input = nativeDC;
                pt = {ox, oy};
            }
        }
        bool ok = rgb && StretchBlt(scratch, 0, y0, width, rows, input, pt.x, pt.y + int(z * y0),
                                    (int)(z * 960), (int)(z * rows), SRCCOPY);
        GdiFlush();
        ReleaseDC(nullptr, screen);
        return ok;
    }
    bool red(int x, int y) {
        auto c = rgb[y * 960 + x];
        return ((c >> 16) & 255) > 170 && ((c >> 8) & 255) < 85 && (c & 255) < 85;
    }
    int mark() {
        int score = 0;
        for (int a : {15, 235, 455, 675, 895}) {
            int cyan = 0, yellow = 0;
            for (int x : {6, 12, 22, 29})
                for (int y : {266, 267}) {
                    auto v = rgb[y * 960 + a + x];
                    int r = (v >> 16) & 255, g = (v >> 8) & 255, b = v & 255;
                    if (g > 146 && ((x < 18 && b > 165 && r < 150) || (x >= 18 && r > 175 && b < 120))) {
                        if (x < 18)
                            ++cyan;
                        else
                            ++yellow;
                    }
                }
            score += 2 * min(cyan, yellow);
        }
        return score;
    }
};
Frame frame;

#include "monitor50.h"
