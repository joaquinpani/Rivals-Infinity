bool pointerAt(int slot, int &x, int &y) {
    int best = 0;
    DWORD tint = px(17 + 238 * slot, 425);
    for (int b = 0; b < 505; b++)
        for (int a = 0; a < 926; a++) {
            if (!similar(px(a + 3, b + 3), tint, 38) || !similar(px(a + 23, b + 3), tint, 38) ||
                !similar(px(a + 3, b + 22), tint, 38))
                continue;
            int q = 0;
            for (int i = 3; i < 28; i += 2) {
                q += similar(px(a + i, b + 3), tint);
                q += similar(px(a + 3, b + i), tint);
                q += similar(px(a + i, b), 0, 32);
                q += similar(px(a, b + i), 0, 32);
            }
            if (a < 200 && b >= 307 && b <= 325)
                continue;
            if (q > best) {
                best = q;
                x = a;
                y = b;
            }
        }
    return best > 41;
}
void startCPU(Player &c, HWND win) {
    if (ownerOf(c.target) >= 0 || slotType(c.target) == 1) {
        releaseBot(c);
        refresh(win);
        return;
    }
    seq.clear();
    c.aims = 0;
    c.cpuClicks = c.freshCPU ? 1 : 0;
    c.freshCPU = false;
    c.mode = AIM;
    paintMenu(win);
    push(0, 10, 0);
}
void aimCPU(Player &c, HWND win) {
    int x = 0, y = 0;
    int slot = c.target;
    int type = slotType(slot);
    if (c.mode == GRAB) {
        info("CPU %d ficha recogida", slot + 1);
        c.moved = true;
        startPick(c, win);
        return;
    }
    if (c.activating && type == 2) {
        c.activating = false;
        c.freshCPU = true;
        c.mode = CPU_PICK;
        c.entered = GetTickCount();
        c.moved = true;
        info("CPU %d activa", slot + 1);
        refresh(win);
        return;
    }
    if (++c.aims > 23 || ownerOf(slot) >= 0) {
        restore(c, win, "CPU no disponible");
        return;
    }
    if (!pointerAt(c.slot, x, y)) {
        info("CPU %d buscar puntero", slot + 1);
        push(0x4100, 8, 5);
        return;
    }
    bool token = type == 2;
    int tx = 52 + 238 * slot, ty = 335;
    if (token) {

        tx = 506 + 28 * (slot % 2);
        ty = 104 + 34 * (slot / 2);
        if (!c.cpuClicks) {
            int gray = 0;
            for (int i = -10; i <= 10; i++)
                for (int j = -15; j <= 15; j++) {
                    auto col = px(tx + i, ty + j);
                    gray += rr(col) > 68 && rr(col) < 190 && abs(rr(col) - gg(col)) < 14 &&
                            abs(rr(col) - bb(col)) < 14;
                }
            if (gray < 30)
                c.cpuClicks = 1;
            else
                c.cpuClicks = -1;
        }
        if (c.cpuClicks > 0) {
            tx = slot == 0 ? 430 : slot == 2 ? 420 : 458;
            ty = slot == 2 ? 240 : 206 + 46 * (slot / 2);
        }
    }
    int dx = tx - x, dy = ty - y;
    info("CPU%d tipo %d cursor %d %d a %d %d", slot + 1, type, x, y, tx, ty);
    if (abs(dx) > (token ? 6 : 16) || abs(dy) > (token ? 6 : 10)) {
        bool horiz = abs(dx) > abs(dy);
        int delta = horiz ? dx : dy;
        int n = clamp(int(round(abs(delta) / 10.0)), 1, 16);
        push(horiz ? (delta > 0 ? 0x4300 : 0x4400) : (delta > 0 ? 0x4200 : 0x4100), n, 5);
        return;
    }
    if (token) {
        push(OK, 3, 10);
        if (c.cpuClicks < 0)
            push(0x4400, 12, 4);
        c.mode = GRAB;
        return;
    }
    if (++c.cpuClicks > 4) {
        restore(c, win, "CPU cancelada");
        return;
    }
    push(OK, 3, 12);
}
