#pragma once
// One outstanding readback. The input thread only swaps completed buffers.
// No PrintWindow, UI calls or shared DC from a worker.
namespace monitor50 {
static DWORD dataA[960 * 540], dataB[960 * 540], *back = dataB;
static Frame view;
static volatile LONG state = 0; // 0 idle, 1 worker owns back, 2 ready
static DWORD stamp = 0, requested = 0, finished = 0;
static HWND target = nullptr, owner = nullptr;
static RECT extent;
static bool valid(HWND h, DWORD maxAge = 260) {
    return h && owner == h && view.rgb && GetTickCount() - stamp < maxAge;
}
static DWORD px(int x, int y) {
    return view.rgb[y * 960 + x];
}
static void CALLBACK readback(PTP_CALLBACK_INSTANCE instance, void *, PTP_WORK) {
    bool ok = false;
    if (target == GetForegroundWindow() && !IsIconic(target)) {
        int w = extent.right - extent.left, h = extent.bottom - extent.top;
        HDC screen = GetDC(nullptr), dc = CreateCompatibleDC(screen);
        BITMAPINFO bi = {};
        bi.bmiHeader = {sizeof(BITMAPINFOHEADER), 960, -540, 1, 32, BI_RGB};
        void *bits = nullptr;
        auto bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bits && dc) {
            auto old = SelectObject(dc, bmp);
            ok = StretchBlt(dc, 0, 0, 960, 540, screen, extent.left, extent.top, w, h, SRCCOPY) != 0;
            GdiFlush();
            if (ok)
                memcpy(back, bits, sizeof(dataA));
            SelectObject(dc, old);
        }
        if (bmp)
            DeleteObject(bmp);
        if (dc)
            DeleteDC(dc);
        ReleaseDC(nullptr, screen);
    }
    finished = GetTickCount();
    InterlockedExchange(&state, ok ? 2 : 0);
}
static void poll(HWND h, DWORD interval) {
    if (!view.rgb)
        view.rgb = dataA;
    DWORD now = GetTickCount();
    if (InterlockedCompareExchange(&state, 2, 2) == 2) {
        if (h && target == h && now - requested < 240) {
            swap(view.rgb, back);
            stamp = finished;
            owner = h;
        }
        InterlockedExchange(&state, 0);
    }
    if (!h) {
        owner = nullptr;
        return;
    }
    if (!interval || now - requested < interval || state != 0)
        return;
    RECT r = {};
    if (!GetClientRect(h, &r) || r.right < 300 || r.bottom < 160 || IsIconic(h))
        return;
    double z = min(r.right / 960., r.bottom / 540.);
    int w = int(z * 960), v = int(z * 540);
    POINT pt = {(r.right - w) / 2, (r.bottom - v) / 2};
    ClientToScreen(h, &pt);
    static auto work = CreateThreadpoolWork(readback, nullptr, nullptr);
    if (!work || InterlockedCompareExchange(&state, 1, 0))
        return;
    target = h;
    extent = {pt.x, pt.y, pt.x + w, pt.y + v};
    requested = now;
    SubmitThreadpoolWork(work);
}
} // namespace monitor50
