#include "lista.h"
const WORD OK = 4096, BACK = 8192, NEXT = 512, PREV = 256, UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8;

const WORD MENU = 16, VIEW = 32, XKEY = 16384, YKEY = 32768;
enum Mode {
    FREE,
    JOIN,
    GRID,
    MOVING,
    LIST,
    VERIFY,
    CONFIRM,
    DONE,
    PLAYTEST,
    MANUAL,
    CPU_PICK,
    AIM,
    GRAB,
    SLOTS
};
struct Player {
    int slot = -1, target = -1, choice = 0, homeChoice = 0, tries = 0, attempts = 0, cpuClicks = 0,
        aims = 0;
    Mode mode = FREE;
    DWORD entered = 0, prev = 0, repeat = 0, poll = 0, check = 0, menuAt = 0;
    WORD old = 0;
    XINPUT_GAMEPAD last = {};
    bool activating = false, freshCPU = false, moved = false, parked = false, seenArena = false;
    int gone = 0, confirmRetries = 0;
};
Player pads[4];

DWORD serial = 0, scanAt = 0, fastUntil = 0;
int leader = 0, robots = -1, misses = 0;
bool inside = false;
int savedSlot[4] = {-1, -1, -1, -1}, chosen[4] = {0, 2, 4, 6};
#include "pulso.h"
#include "portal.h"
#include "historia.h"
bool canStart();
bool startClick(HWND h, UINT msg, WPARAM wp, LPARAM l) {
    if (story::input(h, msg, wp, l))
        return true;
    static bool eaten = false;
    if (msg == WM_LBUTTONUP && eaten) {
        eaten = false;
        return true;
    }
    if (!inside)
        return false;
    if ((msg == WM_KEYDOWN || msg == WM_KEYUP) && wp == VK_RETURN && (pulse::banner || canStart())) {
        if (msg == WM_KEYDOWN && !(l & (1L << 30))) {
            if (pulse::banner)
                pulse::click = true;
            else
                pulse::request = true;
        }
        return true;
    }
    if (pulse::banner && (msg == WM_KEYDOWN || msg == WM_KEYUP)) {
        if (wp == 'B' && msg == WM_KEYDOWN)
            pulse::leaveReady(false, GetTickCount());
        return true;
    }
    if (msg != WM_LBUTTONDOWN)
        return false;
    if (pulse::banner)
        pulse::click = true;
    else {
        if (!canStart())
            return false;
        int x = int((short(LOWORD(l)) - frame.ox) / frame.z),
            y = int((short(HIWORD(l)) - frame.oy) / frame.z);
        if (x < 290 || x > 670 || y < 272 || y > 303)
            return false;
        pulse::request = true;
    }
    eaten = true;
    return true;
}
bool canStart() {
    if (cpuMenu >= 0 || robots >= 0 || !inside || !IsWindowVisible(layer))
        return false;
    for (auto &c : pads)
        if (c.slot >= 0 && c.mode != DONE)
            return false;
    return count_if(artPick, artPick + 4, [](int p) { return p >= 0; }) >= 2;
}
int ownerOf(int i) {
    for (int j = 0; j < 4; j++)
        if (pads[j].slot == i)
            return j;
    return -1;
}
bool cpuBusy() {
    return robots >= 0 && (pads[robots].mode == AIM || pads[robots].mode == GRAB);
}
void refresh(HWND win) {
    int p1 = ownerOf(0);
    if (p1 < 0)
        p1 = leader;
    showCpuHint = p1 >= 0 && pads[p1].mode == DONE && robots < 0;
    for (auto &m : marks)
        m = {};
    for (auto &c : pads)
        if (c.slot >= 0 && c.mode != FREE && c.mode != JOIN && c.mode != MANUAL) {
            marks[c.slot] = {c.homeChoice, false, false};
            bool busy = c.mode == MOVING || c.mode == LIST || c.mode == VERIFY || c.mode == CONFIRM;
            marks[c.target] = {c.choice, busy, c.target != c.slot};
        }
    if (!cpuBusy() && inside && win)
        paintMenu(win);
    if (!pulse::banner)
        nexus::update(win, inside);
}
void depart() {
    pulse::resetReady();
    nexus::clearAll();
    if (!inside)
        return;
    if (pulse::returningFromMatch && !mapCover && GetTickCount() - pads[leader].entered > 1500)
        pulse::returningFromMatch = false;
    if (inside)
        sonido::play(sonido::Exit);
    inside = false;
    cpuMenu = -1;
    robots = -1;
    misses = 0;
    scanAt = GetTickCount();
    for (auto &c : pads)
        c = {};
    for (auto &q : steps)
        q.clear();
    hideGallery();
}
static void watchRoom() {
    if (hiding || !inside) {
        pulse::hide();
        nexus::clearAll();
        return;
    }
    HWND h = gameWindow();
    if (!h) {
        pulse::hide();
        nexus::clearAll();
        hideGallery();
        return;
    }
    static DWORD cpuFrame = 0;
    if (cpuMenu >= 0 && GetTickCount() - cpuFrame >= 48) {
        cpuFrame = GetTickCount();
        drawCpuMenu();
        InvalidateRect(layer, nullptr, FALSE);
    }
    pulse::bar(h, canStart());
    if (pulse::banner) {
        nexus::clearAll();
        return;
    }
    nexus::update(h, inside);
    static DWORD lastStrip = 0;
    DWORD now = GetTickCount();
    if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
        fastUntil = now + 450;
    if (!misses && LONG(now - fastUntil) >= 0 && now - lastStrip < 58)
        return;
    lastStrip = now;
    if (!mapCover && !portalUp && monitor50::valid(h)) {
        static DWORD checked;
        if (checked == monitor50::stamp)
            return;
        checked = monitor50::stamp;
        if (monitor50::view.mark() >= 12) {
            if (misses) {
                misses = 0;
                refresh(h);
            }
            return;
        }
    }
    if (!frame.capture(h, true) || frame.mark() < 12) {
        if (!misses++)
            ShowWindow(layer, SW_HIDE);
        else
            depart();
    } else if (misses) {
        misses = 0;
        refresh(h);
    }
}
bool inArena() {
    // Playtest se dibuja dentro de Versus. El piso y las opciones CPU / Quit
    // siguen visibles incluso cuando el luchador salta o cambia de animaci�n.
    int floorPixels = 0, letters = 0;
    for (int y = 475; y <= 485; y += 2)
        for (int x = 27; x < 223; x += 3) {
            DWORD v = frame.rgb[y * 960 + x + shiftX()];
            int r = (v >> 16) & 255, g = (v >> 8) & 255, b = v & 255;
            floorPixels += r > 90 && r < 222 && abs(r - g) < 32 && b > r + 16 && b > 140;
        }
    for (int y = 498; y < 516; y++)
        for (int x = 132; x <= 219; x++) {
            DWORD v = frame.rgb[y * 960 + x + shiftX()];
            letters += (v & 255) > 180 && ((v >> 8) & 255) > 180 && ((v >> 16) & 255) > 180;
        }

    return floorPixels > 145 && letters > 42;
}
bool cardPresent() {
    // El bot�n de colores adicional aparece en la tarjeta de un luchador elegido.
    int cyan = 0;
    for (int y = 495; y < 516; y++)
        for (int x = 127; x < 151; x++) {
            DWORD c = frame.rgb[y * 960 + x + shiftX()];
            if ((c & 255) > 155 && ((c >> 8) & 255) > 145 && ((c >> 16) & 255) > 65 &&
                ((c >> 16) & 255) < 160)
                cyan++;
        }
    return cyan > 38;
}
int pageScore(int page) {
    int score = 0;
    for (int i = 0; i < (int)order.size(); i++)
        if (order[i] / 4 == page)
            score += matchIcon(i, order[i] % 4);
    return score;
}
int attempts = 0;
int identify(int expected) {
    int best = -1, score = -1;
    for (int j = 0; j <= int(order.size()) / 4; j++) {
        int entries = min(4, int(order.size()) + 1 - 4 * j) - (j == 0 ? 1 : 0);
        int q = pageScore(j) * 4 / entries;
        if (j == expected)
            q += 9;
        if (q > score) {
            best = j;
            score = q;
        }
    }
    info("Pagina detectada %d calidad %d", best + 1, score);
    return best;
}
void pulsePages(int from, int to) {
    int diff = to - from;
    int pages = int(order.size()) / 4 + 1;
    if (diff > pages / 2)
        diff -= pages;
    if (diff < -(pages / 2))
        diff += pages;
    for (int i = 0; i < abs(diff); ++i)
        push(diff > 0 ? NEXT : PREV, 2, 2);
}
bool capturePanel(HWND win, bool all = false) {
    layerForCapture = all && cpuBusy();
    bool ok = frame.capture(win, false, all);
    layerForCapture = false;
    if (!ok || frame.mark() < 12) {
        depart();
        return false;
    }
    return true;
}
void assignPad(int id, int slot, DWORD now, bool joining) {
    Player &c = pads[id];
    c = {};
    c.slot = c.target = slot;
    c.choice = c.homeChoice = clamp(chosen[slot], 0, int(order.size()) - 1);
    c.mode = joining ? JOIN : GRID;
    c.entered = now;
    c.old = 0xffff;
    c.moved = joining;
    c.check = now + 210;
    savedSlot[id] = slot;
    info("Mando %d -> P%d%s", id, slot + 1, joining ? " entrar" : "");
}
bool enterRoom(HWND win, int id, DWORD now, WORD keys) {
    if (keys & (OK | MENU))
        leader = id;
    if (now - scanAt < 55)
        return false;
    scanAt = now;
    if (!monitor50::valid(win) || monitor50::view.mark() < 16)
        return false;
    initData();
    if (order.empty() || !capturePanel(win))
        return false;
    bool returning = pulse::returningFromMatch;
    pulse::shutters::close();
    pulse::finishBurst();
    pulse::resetReady();
    pulse::armed = 0;
    fill_n(pulse::held, 4, false);
    if (returning) {
        for (auto &c : pads)
            c = {};
        for (auto &queue : steps)
            queue.clear();
        cpuMenu = robots = -1;
        pulse::ignoreBack = 0;
        info("Retorno Versus: selector reactivado");
    }
    for (int i = 0; i < 4; i++) {
        activeSlot = i;
        const bool present = slotType(i) && cardPresent();
        int found = slotType(i) ? pulse::identifyCard(i) : -1;
        if (returning && !present && found != lastPick[i])
            found = -1;
        if (found < 0 && present && returning)
            found = lastPick[i];
        if (found >= 0)
            artPick[i] = chosen[i] = found;
        else if (!present)
            artPick[i] = -1;
    }
    activeSlot = 0;
    inside = true;
    sonido::play(sonido::Enter);
    misses = 0;
    page = 0;
    robots = -1;
    for (int i = 0; i < 4; i++) {
        int j = savedSlot[i];
        if (j >= 0 && slotType(j) == 1 && ownerOf(j) < 0)
            assignPad(i, j, now, false);
    }
    if (returning && pads[leader].slot < 0) {
        for (int k = 0; k < 4; k++)
            if (pads[k].slot >= 0) {
                leader = k;
                break;
            }
    }
    if (pads[leader].slot < 0) {
        int first = -1;
        for (int j = 0; j < 4; j++)
            if (slotType(j) == 1 && ownerOf(j) < 0) {
                first = j;
                break;
            }
        // The keyboard may be the second native player even if it opened Versus.
        if (first < 0 && ownerOf(0) < 0) {
            first = 0;
            if (keyboard50::enabled && keyboard50::slot == leader) {
                for (int j = 0; j < leader; j++) {
                    XINPUT_STATE other = {};
                    if (XInputGetState(j, &other) == ERROR_SUCCESS)
                        ++first;
                }
            }
        }
        if (first >= 0 && ownerOf(first) < 0)
            assignPad(leader, first, now, false);
    }
    for (auto &c : pads)
        if (c.slot >= 0) {
            page = c.choice / 50;
            if (returning && artPick[c.slot] >= 0) {
                c.mode = DONE;
                c.moved = c.parked = true;
                c.check = 0;
            }
        }
    info("Versus %ux%u", frame.w, frame.h);
    refresh(win);
    return true;
}
void setPage(Player &c, int pg) {
    page = pg;
    for (auto &q : pads)
        if (&q == &c || q.mode == GRID || q.mode == CPU_PICK) {
            q.choice = min(int(order.size()) - 1, pg * 50 + q.choice % 50);
            if (q.mode == GRID)
                q.homeChoice = q.choice;
        }
}
void pickBot(Player &c, int slot) {
    robots = driver;
    c.mode = CPU_PICK;
    c.target = slot;
    c.choice = clamp(lastPick[slot] >= 0 ? lastPick[slot] : page * 50 + chosen[slot] % 50, 0,
                     int(order.size()) - 1);
    if (lastPick[slot] >= 0)
        setPage(c, c.choice / 50);
    info("P%d configura CPU %d", c.slot + 1, slot + 1);
}
void releaseBot(Player &c) {
    cpuMenu = -1;
    c.activating = c.freshCPU = false;
    c.target = c.slot;
    c.mode = DONE;
    c.choice = c.homeChoice;
    c.moved = true;
    robots = -1;
    seq.clear();
}
void readSlots() {
    for (int i = 0; i < 4; i++) {
        cpuState[i] = ownerOf(i) >= 0 ? 1 : slotType(i);
        if (!cpuState[i])
            artPick[i] = -1;
    }
}
void advanceBot(Player &c, HWND win) {
    if ((robots >= 0 && robots != driver) || !capturePanel(win))
        return;
    readSlots();
    static int last = 1;
    if (c.mode == CPU_PICK)
        last = c.target;
    sonido::play(sonido::Enter);
    cpuMenu = last;
    for (int i = 0; i < 4 && cpuState[cpuMenu] == 1; i++)
        cpuMenu = (cpuMenu + 1) % 4;
    robots = driver;
    c.target = c.slot;
    c.mode = SLOTS;
    c.choice = c.homeChoice;
    c.freshCPU = c.activating = false;
    refresh(win);
}
void restore(Player &c, HWND win, const char *why) {
    info("P%d: %s", c.target + 1, why);
    seq.clear();
    if (c.target != c.slot)
        releaseBot(c);
    else
        c.mode = GRID;
    c.moved = true;
    c.parked = false;
    c.entered = GetTickCount();
    refresh(win);
}
void reposition(Player &c) {
    // El cursor se envuelve horizontalmente. Arriba se detiene, sin cambiar de columna.
    ++c.tries;
    seq.clear();
    push(0x4100, 56, 5);
    push(0x4200, 13, 5);
    push(OK, 3, 14);
    c.mode = MOVING;
}
void startPick(Player &c, HWND win) {
    c.attempts = c.tries = c.confirmRetries = 0;
    seq.clear();
    info("P%d elegir %d -> %d", c.target + 1, c.choice, order[c.choice]);
    if (c.moved)
        reposition(c);
    else {
        if (!c.parked)
            push(0x4100, 10, 5);
        else
            push(0, 4, 0);
        push(OK, 3, 14);
        c.mode = MOVING;
    }
    refresh(win);
}
void enterArena(Player &c, DWORD now, bool seen) {
    seq.clear();
    c.mode = PLAYTEST;
    c.entered = c.poll = now;
    c.menuAt = 0;
    c.gone = 0;
    c.seenArena = seen;
    info("P%d Playtest", c.slot + 1);
    if (c.slot == 0)
        refresh(gameWindow());
}
void arena(Player &c, HWND win, DWORD now, WORD edge) {
    if (edge & MENU)
        c.menuAt = now;
    if (now - c.poll < 110)
        return;
    c.poll = now;
    if (!capturePanel(win))
        return;
    if (inArena()) {
        c.seenArena = true;
        c.gone = 0;
        return;
    }
    // B jam�s cambia de estado. Solo el retorno de la tarjeta de jugador
    // despu�s de Menu, o de una salida nativa ya confirmada, devuelve el control.
    bool ready = cardPresent();
    if ((c.menuAt && now - c.menuAt >= 80) || (ready && (c.seenArena || now - c.entered > 1600))) {
        if (++c.gone >= (c.menuAt ? 2 : 5)) {
            c.mode = ready ? DONE : GRID;
            c.parked = ready;
            c.moved |= !ready;
            c.entered = now;
            c.repeat = now + 180;
            info("P%d fin Playtest", c.slot + 1);
            refresh(win);
        }
    } else
        c.gone = 0;
}
#include "cpu50.h"
void navigate(Player &c, HWND win, DWORD now, WORD k, WORD edge, XINPUT_GAMEPAD &p) {
    if (c.mode == SLOTS) {
        p = {};
        if (edge & BACK) {
            pulse::ignoreBack = now + 350;
            releaseBot(c);
            refresh(win);
            return;
        }
        if (!(edge & (15 | OK | XKEY)))
            return;
        if (!capturePanel(win))
            return;
        readSlots();
        if (edge & (15 | XKEY)) {
            sonido::play(sonido::Focus);
            cpuMenu = (cpuMenu + ((edge & (LEFT | UP)) ? 3 : 1)) % 4;
        } else if (cpuState[cpuMenu] != 1) {
            int slot = cpuMenu;
            cpuMenu = -1;
            sonido::play(cpuState[slot] ? sonido::Change : sonido::Assign);
            pickBot(c, slot);
            if (cpuState[slot] == 0) {
                c.activating = true;
                startCPU(c, win);
                return;
            }
            c.choice = clamp(chosen[slot], 0, int(order.size()) - 1);
            setPage(c, c.choice / 50);
        }
        refresh(win);
        return;
    }
    bool bot = c.mode == CPU_PICK;
    if (!bot && (k & (BACK | MENU)))
        return;
    p = {};
    if (bot && (edge & BACK)) {
        advanceBot(c, win);
        return;
    }
    if (bot && (edge & XKEY)) {
        advanceBot(c, win);
        return;
    }
    if (!bot && (edge & VIEW)) {
        c.mode = MANUAL;
        c.moved = true;
        refresh(win);
        return;
    }
    if (now - c.entered < 170)
        return;
    int n = int(order.size()), pages = (n + 49) / 50, was = c.choice, pg = page;
    if (edge & (NEXT | PREV))
        setPage(c, (page + ((edge & NEXT) ? 1 : pages - 1)) % pages);
    else if ((k & 15) && ((edge & 15) || LONG(now - c.repeat) >= 0)) {
        c.repeat = now + ((edge & 15) ? 220 : 82);
        int pos = c.choice % 50, count = min(n - page * 50, 50), cols = min(10, count - 10 * (pos / 10));
        if (k & LEFT)
            pos = pos / 10 * 10 + (pos % 10 + cols - 1) % cols;
        else if (k & RIGHT)
            pos = pos / 10 * 10 + (pos % 10 + 1) % cols;
        else if (k & UP)
            pos = pos >= 10 ? pos - 10 : pos + 10 * ((count - 1 - pos) / 10);
        else
            pos = pos + 10 < count ? pos + 10 : pos % 10;
        c.choice = min(n - 1, page * 50 + pos);
    }
    if (!bot)
        c.homeChoice = c.choice;
    if (was != c.choice || pg != page) {
        if (pg != page)
            sonido::play(edge & PREV ? sonido::Prev : sonido::Page);
        else {
            static DWORD lastTap = 0;
            if ((edge & 15) || now - lastTap >= 145) {
                lastTap = now;
                sonido::play(sonido::Cursor);
            }
        }
        refresh(win);
    }
    if (edge & OK) {
        sonido::play(sonido::Pick);
        sonido::play(sonido::Confirm);
        markTrace(c.target, bot ? Choose : Locked);
        if (layer) {
            InvalidateRect(layer, nullptr, FALSE);
            UpdateWindow(layer);
        }
        if (!capturePanel(win))
            return;
        if (bot)
            startCPU(c, win);
        else if (inArena()) {
            enterArena(c, now, true);
            p.wButtons = OK;
        } else if (cardPresent()) {
            c.mode = DONE;
            c.moved = true;
            c.parked = true;
            refresh(win);
        } else
            startPick(c, win);
    }
}
void progress(Player &c, HWND win, XINPUT_GAMEPAD &p, WORD edge) {
    p = {};
    if (edge & BACK) {
        if (capturePanel(win) && rowActive() >= 0)
            p.wButtons = BACK;
        if (inside) {
            sonido::play(sonido::Back);
            restore(c, win, "cancelado");
        }
        return;
    }
    if (seq.empty()) {
        if (!capturePanel(win, c.mode == AIM || c.mode == GRAB))
            return;
        if (c.mode == AIM || c.mode == GRAB) {
            aimCPU(c, win);
            return;
        }
        int goal = order[c.choice], pg = goal / 4, row = goal % 4, cur = rowActive();
        info("P%d fase %d fila %d", c.target + 1, c.mode, cur);
        if (c.mode == MOVING) {
            if (cur < 0) {
                if (!c.tries) {
                    reposition(c);
                    return;
                }
                restore(c, win, "sin lista");
                return;
            }
            c.parked = true;
            c.moved = false;
            int from = identify(-1);
            pulsePages(from, pg);
            push(0, 7, 0);
            c.mode = LIST;
        } else if (c.mode == LIST) {
            if (cur < 0) {
                restore(c, win, "lista fuera de foco");
                return;
            }
            int got = identify(pg);
            if (got != pg) {
                if (++c.attempts > 2) {
                    p.wButtons = BACK;
                    restore(c, win, "pagina no identificada");
                    return;
                }
                pulsePages(got, pg);
                push(0, 9, 0);
                return;
            }
            for (int i = 0; i < abs(cur - row); i++)
                push(cur < row ? DOWN : UP, 2, 3);
            push(0, 6, 0);
            c.mode = VERIFY;
        } else if (c.mode == VERIFY) {
            // Rivals puede ignorar A mientras carga los sprites de otro jugador.
            // Esperar sin gastar reintentos y verificar de nuevo la fila al continuar.
            static DWORD lastConfirm = 0;
            if (lastConfirm && GetTickCount() - lastConfirm < 850) {
                push(0, 6, 0);
                return;
            }
            int q = pageScore(pg);
            if (cur != row || q < 25 * (min(4, int(order.size()) + 1 - 4 * pg) - (pg == 0 ? 1 : 0))) {
                if (cur >= 0)
                    p.wButtons = BACK;
                restore(c, win, "fila no verificada");
                return;
            }
            lastConfirm = GetTickCount();
            c.poll = 0;
            push(OK, 4, 25);
            c.mode = CONFIRM;
        } else if (c.mode == CONFIRM) {
            if (cur >= 0) {
                if (cur == row && c.confirmRetries++ < 6 && identify(pg) == pg) {
                    push(0, 6, 0);
                    c.mode = VERIFY;
                    return;
                }
                p.wButtons = BACK;
                restore(c, win, "confirmacion pendiente");
                return;
            }
            c.poll = 0;
            info("P%d confirmado %d", c.target + 1, goal);
            chosen[c.target] = c.choice;
            artPick[c.target] = lastPick[c.target] = c.choice;
            if (c.target != c.slot)
                releaseBot(c);
            else {
                c.mode = DONE;
                c.homeChoice = c.choice;
            }
            refresh(win);
            return;
        }
    }
    if (!seq.empty()) {
        WORD v = seq.front();
        seq.pop_front();
        if (v == 0x4100)
            p.sThumbLY = 32767;
        else if (v == 0x4200)
            p.sThumbLY = -32767;
        else if (v == 0x4300)
            p.sThumbLX = 32767;
        else if (v == 0x4400)
            p.sThumbLX = -32767;
        else
            p.wButtons = v;
    }
}
void versus(DWORD id, XINPUT_STATE *st) {
    HWND win = gameWindow();
    if (story::pad(win, id, st))
        return;
    if (!win) {
        if (pulse::shutters::start)
            pulse::shutters::close();
        pulse::crossing(nullptr, 0);
        pulse::finishBurst();
        if (pulse::roll)
            pulse::release();
        else
            pulse::hide();
        nexus::clearAll();
        if (layer && IsWindowVisible(layer))
            hideGallery();
        return;
    }
    DWORD now = GetTickCount();
    auto &p = st->Gamepad;
    if (mapCover) {
        pulse::crossing(win, now);
        if (mapCover && !inside) {
            p = {};
            st->dwPacketNumber = ++serial;
            return;
        }
    }
    if (!inside && pulse::cinematic(win, id, st, now))
        return;
    if (!inside && pulse::lookForGo)
        pulse::goEffect(win, now);
    if (!inside && !pulse::lookForGo)
        pulse::shutters::update(win, now);
    if (pulse::shutters::start) {
        p = {};
        st->dwPacketNumber = ++serial;
        return;
    }
    if (!inside && pulse::shutters::seen)
        return;
    if (!inside && !enterRoom(win, id, now, p.wButtons))
        return;
    driver = id;
    auto &c = pads[id];
    if (now - c.prev < 7) {
        p = c.last;
        st->dwPacketNumber = serial;
        return;
    }
    c.prev = now;
    if (pulse::banner) {
        bool back = (p.wButtons & BACK) || (GetAsyncKeyState(0x42) & 0x8000);
        bool go = (p.wButtons & ~c.old & (OK | MENU)) || pulse::click;
        if (back || (p.wButtons & XKEY))
            pulse::leaveReady(false, now);
        else if (go)
            pulse::leaveReady(true, now);
        pulse::click = false;
        c.old = p.wButtons;
        p = {};
        c.last = p;
        st->dwPacketNumber = ++serial;
        return;
    }
    if (LONG(pulse::ignoreBack - now) > 0)
        p.wButtons &= ~BACK;
    if (now - scanAt >= 230) {
        scanAt = now;
        if (!mapCover && !portalUp && cpuMenu < 0 && robots < 0 && monitor50::valid(win, 140) &&
            monitor50::view.mark() >= 16) {
            copy_n(monitor50::view.rgb + 264 * 960, 255 * 960, frame.rgb + 264 * 960);
        } else if (!capturePanel(win))
            return;
        if (!IsWindowVisible(layer) && !cpuBusy())
            refresh(win);
        if (!mapCover && !pulse::press && robots < 0 && cpuMenu < 0) {
            for (int q = 0; q < 4; q++) {
                int owner = ownerOf(q);
                if (owner >= 0 && pads[owner].mode != GRID && pads[owner].mode != DONE)
                    continue;
                int state = slotType(q);
                if (!state) {
                    if (owner < 0)
                        artPick[q] = -1;
                    continue;
                }
                if (artPick[q] < 0) {
                    int previousSlot = activeSlot;
                    activeSlot = q;
                    bool present = cardPresent();
                    activeSlot = previousSlot;
                    int found = pulse::identifyCard(q);
                    if (pulse::returningFromMatch) {
                        if (!present && found != lastPick[q])
                            continue;
                        if (present && found < 0)
                            found = lastPick[q];
                    }
                    if (found >= 0) {
                        chosen[q] = artPick[q] = found;
                        if (owner >= 0 && pads[owner].mode == GRID && !pads[owner].check) {
                            auto &who = pads[owner];
                            who.mode = DONE;
                            who.homeChoice = who.choice = found;
                        }

                        info("Ficha recuperada P%d indice %d", q + 1, found);
                    }
                }
            }
        }
        for (auto &j : pads)
            if (j.mode == DONE || j.mode == GRID || j.mode == MANUAL) {
                activeSlot = j.slot;
                if (inArena())
                    enterArena(j, now, true);
            }
    }
    if (pulse::returningFromMatch && !pulse::press && (p.wButtons & MENU) && !(c.old & MENU)) {
        info("Retorno Start listo=%d fichas=%d,%d,%d,%d modos=%d,%d,%d,%d", int(canStart()), artPick[0],
             artPick[1], artPick[2], artPick[3], pads[0].mode, pads[1].mode, pads[2].mode, pads[3].mode);
    }
    if (!pulse::press && (p.wButtons & MENU) && canStart()) {
        if (!(c.old & MENU))
            pulse::request = true;
        c.old = p.wButtons;
        p = {};
        c.last = p;
        st->dwPacketNumber = ++serial;
        return;
    }
    if (id == (ownerOf(0) >= 0 ? ownerOf(0) : leader) && pulse::press) {
        DWORD age = now - pulse::press;
        if (age < 170 || (age >= 600 && age < 780 && canStart()))
            p.wButtons |= MENU;
        if (age >= 780)
            pulse::press = 0;
    }
    if ((p.wButtons & MENU) && robots < 0 && cpuMenu < 0) {
        pulse::arm(win, now);
        pulse::held[id] = true;
    }
    WORD k = p.wButtons;
    if (k & (BACK | MENU | OK))
        fastUntil = now + 450;
    if (p.sThumbLX < -17000)
        k |= LEFT;
    if (p.sThumbLX > 17000)
        k |= RIGHT;
    if (p.sThumbLY < -17000)
        k |= DOWN;
    if (p.sThumbLY > 17000)
        k |= UP;
    WORD edge = k & ~c.old;
    c.old = k;
    if (c.mode == FREE) {
        if ((edge & (OK | MENU)) && capturePanel(win)) {
            for (int i = 0; i < 4; i++)
                if (ownerOf(i) < 0 && slotType(i) != 2 && !(robots >= 0 && pads[robots].target == i)) {
                    assignPad(id, i, now, true);
                    p = {};
                    p.wButtons = OK;
                    break;
                }
        }
    } else if (c.mode == JOIN) {
        p = {};
        if (now - c.entered < 65)
            p.wButtons = OK;
        if (now - c.entered >= 220 && capturePanel(win)) {
            if (slotType(c.slot) == 1) {
                c.mode = GRID;
                c.check = 0;
                c.choice = c.homeChoice = min((int)order.size() - 1, page * 50 + c.choice % 50);
                refresh(win);
            } else if (now - c.entered > 650) {
                savedSlot[id] = -1;
                c = {};
            }
        }
    } else {
        activeSlot = c.target;
        if (c.check && LONG(now - c.check) >= 0) {
            c.check = 0;
            if (!capturePanel(win))
                return;
            if (inArena())
                enterArena(c, now, true);
            else if (cardPresent() || artPick[c.slot] >= 0) {
                c.mode = DONE;
                c.moved = c.parked = true;
                refresh(win);
            }
        }
        if (c.mode == PLAYTEST)
            arena(c, win, now, edge);
        else if (c.mode == GRID || c.mode == CPU_PICK || c.mode == SLOTS)
            navigate(c, win, now, k, edge, p);
        else if (c.mode == DONE || c.mode == MANUAL) {
            if ((k & 15) || abs(p.sThumbLX) > 6000 || abs(p.sThumbLY) > 6000)
                c.moved = true;
            if (edge & YKEY)
                enterArena(c, now, false);
            else if ((edge & XKEY) && c.mode == DONE &&
                     (c.slot == 0 || (ownerOf(0) < 0 && id == leader))) {
                advanceBot(c, win);
                p = {};
            } else if (edge & BACK) {
                sonido::play(sonido::Back);
                markTrace(c.slot, Undo);
                if (layer) {
                    InvalidateRect(layer, nullptr, FALSE);
                    UpdateWindow(layer);
                }
                if (!capturePanel(win))
                    return;
                if (inArena())
                    enterArena(c, now, true);
                else {
                    artPick[c.slot] = -1;
                    c.mode = GRID;
                    c.entered = now;
                    c.check = now + 220;
                    setPage(c, c.choice / 50);
                    refresh(win);
                }
            } else if (edge & VIEW) {
                if (c.mode == MANUAL) {
                    c.mode = GRID;
                    c.check = now + 120;
                    c.moved = true;
                } else
                    c.mode = MANUAL;
                p = {};
                refresh(win);
            }
        } else
            progress(c, win, p, edge);
    }
    c.last = p;
    st->dwPacketNumber = ++serial;
}
