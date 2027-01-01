#define NOMINMAX
#include <windows.h>
#include <xinput.h>
#include <cstdio>
#include <cstdarg>
#include <vector>
#include <algorithm>
#include <string>
#include <cmath>
using namespace std;
void info(const char *fmt, ...) {
    FILE *file = nullptr;
    if (fopen_s(&file, "versus50.log", "to") == 0) {
        fprintf(file, "%u ", GetTickCount());
        va_list ap;
        va_start(ap, fmt);
        vfprintf(file, fmt, ap);
        va_end(ap);
        fputc(10, file);
        fclose(file);
    }
}
HWND gameWindow() {
    HWND h = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    return pid == GetCurrentProcessId() ? h : nullptr;
}
#include "keyboard50.h"
#include <commctrl.h>
#pragma comment(lib, "Comctl32.lib")
bool startClick(HWND, UINT, WPARAM, LPARAM);
static HICON infinityIcons[2] = {};
static void windowIdentity(HWND h) {
    wchar_t name[MAX_PATH] = {};
    if (!GetModuleFileNameW(nullptr, name, MAX_PATH) || !wcsrchr(name, L'\\'))
        return;
    wstring path(name, wcsrchr(name, L'\\') + 1);
    path += L"Infinity.ico";
    auto shell = LoadLibraryW(L"shell32.dll");
    if (shell) {
        auto appId = reinterpret_cast<HRESULT(WINAPI *)(PCWSTR)>(
            GetProcAddress(shell, "SetCurrentProcessExplicitAppUserModelID"));
        if (appId)
            appId(L"JMStudios.Rivals.Infinity");
        FreeLibrary(shell);
    }
    for (int i = 0; i < 2; i++) {
        int sz = GetSystemMetrics(i ? SM_CXICON : SM_CXSMICON);
        if (!infinityIcons[i])
            infinityIcons[i] =
                (HICON)LoadImageW(nullptr, path.c_str(), IMAGE_ICON, sz, sz, LR_LOADFROMFILE);
        if (infinityIcons[i]) {
            SetClassLongPtrW(h, i ? GCLP_HICON : GCLP_HICONSM, (LONG_PTR)infinityIcons[i]);
            SendMessageW(h, WM_SETICON, i ? ICON_BIG : ICON_SMALL, (LPARAM)infinityIcons[i]);
        }
    }
}
LRESULT CALLBACK monitorSize(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_SETICON && infinityIcons[wp == ICON_BIG])
        lp = (LPARAM)infinityIcons[wp == ICON_BIG];
    if (msg == WM_GETICON && infinityIcons[wp == ICON_BIG])
        return (LRESULT)infinityIcons[wp == ICON_BIG];
    if (keyboard50::key(msg, wp, lp))
        return 0;
    if (startClick(hwnd, msg, wp, lp))
        return 0;
    if (msg == WM_GETMINMAXINFO) {
        auto out = DefSubclassProc(hwnd, msg, wp, lp);
        auto size = reinterpret_cast<MINMAXINFO *>(lp);
        size->ptMaxTrackSize.x = max(size->ptMaxTrackSize.x, GetSystemMetrics(SM_CXSCREEN) + 256L);
        size->ptMaxTrackSize.y = max(size->ptMaxTrackSize.y, GetSystemMetrics(SM_CYSCREEN) + 256L);
        return out;
    }
    if (msg == WM_NCDESTROY)
        RemoveWindowSubclass(hwnd, monitorSize, id);
    return DefSubclassProc(hwnd, msg, wp, lp);
}
void fullscreen50() {
    static DWORD next = GetTickCount() + 5200;
    static bool fitted = false, observed = false;
    DWORD now = GetTickCount();
    if (observed || (LONG)(now - next) < 0)
        return;
    next = now + 750;
    HWND h = gameWindow();
    if (!h || !IsWindowVisible(h) || IsIconic(h) || GetWindow(h, GW_OWNER))
        return;
    wchar_t title[96] = {};
    GetWindowTextW(h, title, 96);
    if (!wcsstr(title, L"Rivals of Aether"))
        return;
    if (wcscmp(title, L"Rivals of Aether"))
        SetWindowTextW(h, L"Rivals of Aether");
    MONITORINFO mi = {sizeof(mi)};
    if (!GetMonitorInfoW(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi))
        return;
    RECT b = mi.rcMonitor, r = {};
    GetClientRect(h, &r);
    if (r.right < 300 || r.bottom < 160)
        return;
    POINT pos = {};
    ClientToScreen(h, &pos);
    int w = b.right - b.left, ht = b.bottom - b.top;
    if (fitted) {
        static int fixes = 0;
        if ((pos.x != b.left || pos.y != b.top) && fixes++ < 3) {
            RECT bounds = {};
            GetWindowRect(h, &bounds);
            SetWindowPos(h, nullptr, bounds.left + b.left - pos.x, bounds.top + b.top - pos.y, 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSENDCHANGING);
            return;
        }
        observed = true;
        info("Stable %ld x %ld at %ld,%ld", r.right, r.bottom, pos.x, pos.y);
        return;
    }
    windowIdentity(h);
    fitted = true;
    info("Adjust bounds %d", SetWindowSubclass(h, monitorSize, 50, 0));
    RECT outer = {};
    GetWindowRect(h, &outer);
    int dx = pos.x - outer.left, dy = pos.y - outer.top;
    int borderX = outer.right - outer.left - r.right, borderY = outer.bottom - outer.top - r.bottom;
    SetWindowPos(h, HWND_TOP, b.left - dx, b.top - dy, w + borderX, ht + borderY,
                 SWP_NOSENDCHANGING | SWP_NOACTIVATE);
    GetClientRect(h, &r);
    info("Screen without borders %ld x %ld, monitor %d x %d", r.right, r.bottom, w, ht);
}
void CALLBACK fitToDisplay(HWND, UINT, UINT_PTR, DWORD) {
    fullscreen50();
}
#include "sound50.h"
#include "gallery50.h"
#include "breathing.h"
extern "C" DWORD WINAPI GameState(DWORD id, XINPUT_STATE *st) {
    if (!id)
        sonido::init();
    if (!st || id > 3)
        return ERROR_BAD_ARGUMENTS;
    static bool seen[4] = {};
    if (!seen[id]) {
        info("XInput real %u", id);
        seen[id] = true;
    }

    static UINT_PTR timer = SetTimer(nullptr, 0, 650, fitToDisplay);
    fullscreen50();
    if (id == 0) {
        static HWND hooked = nullptr;
        HWND h = gameWindow();
        if (h && h != hooked && !GetWindow(h, GW_OWNER) && SetWindowSubclass(h, monitorSize, 50, 0))
            hooked = h;
        breatheTitle();
        story::tick(gameWindow());
    }
    auto result = XInputGetState(id, st);
    keyboard50::reserve();
    if (id == keyboard50::slot) {
        if (result == ERROR_SUCCESS) {
            keyboard50::clear();
            keyboard50::slot = keyboard50::available();
            keyboard50::enabled = keyboard50::enabled && keyboard50::slot < 4;
            info("Port physical restored %u keyboard %u", id, keyboard50::slot);
        } else {
            keyboard50::read(st);
            if (keyboard50::enabled)
                versus(id, st);
            return ERROR_SUCCESS;
        }
    }
    if (result == ERROR_SUCCESS) {
        static bool active[4] = {};
        if (!active[id]) {
            info("Controller physical connected %u", id);
            active[id] = true;
        }
        versus(id, st);
    }
    return result;
}
extern "C" DWORD WINAPI GameCaps(DWORD id, DWORD flags, XINPUT_CAPABILITIES *caps) {
    keyboard50::reserve();
    auto rc = XInputGetCapabilities(id, flags, caps);
    if (id == keyboard50::slot && caps && rc == ERROR_DEVICE_NOT_CONNECTED) {
        *caps = {};
        caps->Type = XINPUT_DEVTYPE_GAMEPAD;
        caps->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
        caps->Gamepad.wButtons = 0xf3ff;
        caps->Gamepad.sThumbLX = caps->Gamepad.sThumbLY = 32767;
        caps->Gamepad.bRightTrigger = 255;
        return ERROR_SUCCESS;
    }
    return rc;
}
extern "C" DWORD WINAPI GameFeedback(DWORD id, XINPUT_VIBRATION *vb) {
    return XInputSetState(id, vb);
}
extern "C" void WINAPI GameEnable(BOOL on) {
    XInputEnable(on);
}
