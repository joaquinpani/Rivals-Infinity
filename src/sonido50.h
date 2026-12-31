#pragma once
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <wrl/client.h>
#include <atomic>
#pragma comment(lib, "ole32.lib")
namespace sonido {
using Microsoft::WRL::ComPtr;
enum Cue {
    Burst,
    Page,
    Focus,
    Exit,
    Enter,
    Pick,
    Back,
    Assign,
    Change,
    Ready,
    Yes,
    Prev,
    Hum,
    Intro,
    Door,
    Confirm,
    Cursor,
    Story,
    Launch,
    StoryClose,
    Countdown,
    CueCount
};
static atomic<DWORD> event[CueCount], heart;
static atomic<int> players;
static void play(int id) {
    event[id] = GetTickCount() | 1;
}
static void silence(int id) {
    event[id] = 0;
}
#include "mezcla.h"
static void loop() {
    NativeFade fade;
    FILE *file = nullptr;
    fopen_s(&file, "Nebula.bank", "rb");
    if (!file)
        return;
    vector<short> bank[45];
    for (int i = 0; i < 45; i++) {
        unsigned n = 0;
        if (fread(&n, 4, 1, file) != 1 || n > 480000 || n == 0) {
            fclose(file);
            return;
        }
        bank[i].resize(n * 2);
        if (fread(bank[i].data(), 4, n, file) != n) {
            fclose(file);
            return;
        }
    }
    fclose(file);
    ComPtr<IMMDeviceEnumerator> en;
    ComPtr<IMMDevice> dev;
    ComPtr<IAudioClient> client;
    ComPtr<IAudioRenderClient> render;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&en))) ||
        FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) ||
        FAILED(dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client)))
        return;
    GUID session = {0x59f21b7f, 0x7278, 0x4ce2, {0xa9, 0x33, 0x72, 0xf1, 0x91, 0xe3, 0xbd, 0x77}};
    WAVEFORMATEX format = {WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 384000, 8, 32, 0};
    UINT32 size;
    if (FAILED(client->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                  AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                                      AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY,
                                  220000, 0, &format, &session)) ||
        FAILED(client->GetBufferSize(&size)) || FAILED(client->GetService(IID_PPV_ARGS(&render))) ||
        FAILED(client->Start()))
        return;
    ComPtr<IAudioSessionManager2> mgr;
    dev->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, &mgr);
    struct Gate {
        ComPtr<ISimpleAudioVolume> vol;
        void reset() {
            if (vol && SUCCEEDED(vol->SetMute(FALSE, nullptr)))
                vol.Reset();
        }
        ~Gate() {
            reset();
        }
    } gate;
    auto mute = [&]() {
        ComPtr<IAudioSessionControl> ctrl;
        ComPtr<IAudioSessionControl2> own;
        DWORD pid = 0;
        BOOL muted = TRUE;
        ComPtr<ISimpleAudioVolume> level;
        if (mgr && SUCCEEDED(mgr->GetAudioSessionControl(nullptr, 0, &ctrl)) &&
            SUCCEEDED(ctrl.As(&own)) && own->GetProcessId(&pid) == S_OK &&
            pid == GetCurrentProcessId() && SUCCEEDED(mgr->GetSimpleAudioVolume(nullptr, 0, &level)) &&
            SUCCEEDED(level->GetMute(&muted)) && !muted && SUCCEEDED(level->SetMute(TRUE, nullptr))) {
            gate.vol = level;
            info("Cierre audio nativo");
        }
    };
    struct Voice {
        int sample = -1, pos = 0;
        float gain = 0;
    };
    Voice voices[12];
    int next = 0, variation[CueCount] = {};
    DWORD seen[CueCount] = {}, last = 0;
    float level = 0;
    unsigned h = 0;
    bool heldBed = false;
    bool closed = false;
    float gain = min(100u, GetPrivateProfileIntW(L"Infinity", L"FX", 85, L".\\Infinity.ini")) * .01f;
    info("Nebula FX listo");
    while (true) {
        Sleep(5);
        DWORD now = GetTickCount(), door = event[Door], age = now - door, pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        bool active = pid == GetCurrentProcessId();
        fade.tick(mgr.Get(), now, active);
        bool lock = active && door && age >= 570 && age < 1930;
        if (lock && !closed)
            mute();
        if (!lock && gate.vol) {
            gate.reset();
            if (!gate.vol)
                info("Audio nativo restaurado");
        }
        closed = lock;
        UINT32 pad;
        if (FAILED(client->GetCurrentPadding(&pad)))
            break;
        if (pad >= size)
            continue;
        for (int i = 0; i < CueCount; i++) {
            DWORD at = event[i];
            if (!at || seen[i] == at || i == Hum)
                continue;
            seen[i] = at;
            if (!active || now - at > 300 && now >= at)
                continue;
            if (i == Focus) {
                if (now - last < 74)
                    continue;
                last = now;
            }
            int idx = i == Countdown    ? 44
                      : i == StoryClose ? 43
                      : i == Story      ? 41
                      : i == Launch     ? 42
                      : i == Cursor     ? 17
                      : i == Pick       ? 15
                      : i == Confirm    ? 16
                      : i == Door       ? 40
                      : i == Intro      ? 37 + (variation[Intro]++ % 3)
                                        : i * 3 + (variation[i]++ % 3);
            voices[next++ % 12] = {idx, 0, 1};
            static DWORD logged[CueCount] = {};
            if (!logged[i] || now - logged[i] > 30000) {
                logged[i] = now;
                info("FX mixer cue=%d sample=%d delay=%ld", i, idx, max(0L, LONG(now - at)));
            }
        }
        BYTE *data;
        auto n = size - pad;
        if (FAILED(render->GetBuffer(n, &data)))
            break;
        auto p = (float *)data;
        bool sustain = active && event[Hum] && now - heart < 270;
        if (heldBed != sustain) {
            heldBed = sustain;
            if (sustain && level == 0)
                h = 0;
            info("READY ambiente %d", int(sustain));
        }
        for (unsigned k = 0; k < n; k++) {
            level += clamp((sustain ? 1.f : 0.f) - level, -.00013f, .000046f);
            float lr[2] = {};
            for (auto &v : voices)
                if (v.sample >= 0) {
                    if ((v.sample >= 27 && v.sample <= 29 && !sustain) || !active ||
                        (v.sample == 40 && !event[Door]) ||
                        (v.sample >= 37 && v.sample < 40 && !event[Intro]))
                        v.gain = max(0.f, v.gain - .001f);
                    auto &buf = bank[v.sample];
                    for (auto &x : lr)
                        x += buf[v.pos++] * v.gain;
                    if (v.pos >= int(buf.size()) || !v.gain)
                        v.sample = -1;
                }
            for (auto x : lr) {
                float a = (x + bank[36][h++] * level) * gain / 32768.f;
                *p++ = a / (1 + .25f * abs(a));
            }
            if (h >= bank[36].size())
                h = 0;
        }
        if (FAILED(render->ReleaseBuffer(n, 0)))
            break;
    }
}
static DWORD WINAPI mixer(void *) {
    if (SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
        loop();
        CoUninitialize();
    }
    return 0;
}
static void init() {
    static bool started = false;
    if (!started) {
        started = true;
        HANDLE thread = CreateThread(nullptr, 0, mixer, nullptr, 0, nullptr);
        if (thread)
            CloseHandle(thread);
    }
}
} // namespace sonido
