enum Phase { Normal, ReadyBed, Bridge, Reveal };
static atomic<int> phase{Normal};
static atomic<DWORD> beat{0};
static void stage(Phase p) {
    beat = GetTickCount();
    phase = p;
}
struct NativeFade {
    ComPtr<ISimpleAudioVolume> session;
    float base = 1, last = 1, from = 1, to = 1;
    DWORD start = 0, next = 0, span = 0;
    int mode = Normal;
    bool external = false;
    void restore() {
        float actual = 0;
        if (session && SUCCEEDED(session->GetMasterVolume(&actual)) && abs(actual - last) < .0005f)
            session->SetMasterVolume(base, nullptr);
        session.Reset();
    }
    ~NativeFade() {
        restore();
    }
    void tick(IAudioSessionManager2 *mgr, DWORD now, bool focus) {
        int want = phase.load();
        DWORD age = now - beat.load();
        if (!focus || age > (want == ReadyBed ? 650u : want == Bridge ? 10500u : 5200u))
            want = Normal;
        if (!focus) {
            if (session)
                restore();
            mode = Normal;
            external = false;
            return;
        }
        if (want == Normal && !session) {
            external = false;
            mode = Normal;
            return;
        }
        if (!mgr || external || (next && LONG(now - next) < 0))
            return;
        next = now + 15;
        if (!session) {
            ComPtr<IAudioSessionControl> c;
            ComPtr<IAudioSessionControl2> native;
            DWORD pid = 0;
            if (FAILED(mgr->GetAudioSessionControl(nullptr, 0, &c)) || FAILED(c.As(&native)) ||
                native->GetProcessId(&pid) != S_OK || pid != GetCurrentProcessId() ||
                FAILED(mgr->GetSimpleAudioVolume(nullptr, 0, &session)))
                return;
            if (FAILED(session->GetMasterVolume(&base))) {
                session.Reset();
                return;
            }
            last = base;
        }
        float actual;
        if (FAILED(session->GetMasterVolume(&actual)))
            return;
        if (abs(actual - last) > .0005f) {
            session.Reset();
            external = true;
            info("Mezcla ajuste manual");
            return;
        }
        if (mode != want) {
            mode = want;
            from = actual;
            start = now;
            to = base * (mode == Reveal ? .16f : mode == Normal ? 1.f : .38f);
            span = mode == Reveal ? 225 : mode == Normal ? 430 : 330;
            info("Mezcla fase %d %.3f a %.3f", mode, from, to);
        }
        if (!span)
            return;
        float u = min(1.f, (now - start) / float(span));
        float value = u >= 1 ? to : from + (to - from) * u * u * (3 - 2 * u);
        if (abs(value - last) > .000001f || (!mode && u >= 1)) {
            if (FAILED(session->SetMasterVolume(value, nullptr)))
                return;
            last = value;
        }
        if (u >= 1 && span != 0) {
            info("Mezcla destino %d %.3f", mode, last);
            if (!mode)
                session.Reset();
            else {
                from = to;
                start = now;
                span = 0;
            }
        }
    }
};
