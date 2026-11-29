// ---- 3-as típus: KÖTÉL szó szerint (1000:ce6d kilövés, d2a2/d12c állapot, 6e5a/7092/79c6/70f0/7149/7292 fizika, c68e/b9d6 feltekeredés,
//      cca6/c7c1 letekeredés). A Game osztályon BELÜL szerepel (#include a game.hpp-ban). Lásd NOTES 80-81.
// Változók (DS): c = [208c] (0 nincs, 1 most akadt, 2 lengés, 3 elengedve -> a következő kocka d2a2-je törli), e = [208e] (oldalkötél),
//   ax/ay = [2078]/[207a] horgony, r = [2064] hossz, r2 = [2090] új hossz, theta = [2066] szög (1/64 fél fok), th2 = [2068], omega = [208a],
//   om2 = [2088] (érintő irányú sebességből), th180a = [180a] (előző szög), d1814 = [1814] (szögváltozás), n = [1410] feltekeredési pontok,
//   pts = DS:1412 (x, y, szög, szögváltozás, hossz) - a pts[n] a horgony, a pts[n+1] a játékos.
struct Hook {
    int mode = 0, ax = 0, ay = 0, r = 10, theta = 0, omega = 0;
    int c = 0, e = 0, r2 = 10, th2 = 0, om2 = 0, th180a = 0, d1814 = 0, f182d = 0, f182f = 0, f180e = 0, f1810 = 0, f1812 = 0, f1819 = 0, n = 0, latch = 0;
    int x206a = 0, y206c = 0, s13da = 0, s13e0 = 0, s13e4 = 0, s13ec = 0, s13ee = 0;
    struct P { int x = 0, y = 0, a = 0, d = 0, len = 0; } pts[0x34];
} hook;
int c207c = 0, c207e = 0, p2084 = 0, p2086 = 0;     // a játékos képpont-középe (82f9) és az előző kockai (06ef)
int swim209a = 0;                                      // [209a]: 0 nincs vízben, 1 a felszínen, 2 víz alatt, 3 mélyen (b890)
bool plat26dd = false, spring558b = false;            // [26dd]: mozgó platformon áll (73cf), [558b]: rugó (71ec, nincs vy-korlát)
void syncHookMode() { hook.mode = hook.e ? 2 : (hook.c ? 1 : 0); }
static int s16(long v) { return (int16_t)(uint16_t)(v & 0xffff); }
static int u16(long v) { return (int)(v & 0xffff); }   // a játékos helyzete az eredetiben előjel nélküli szó (2048 képpont széles pályáig: x*32 > 32767)
static int d25e(int a) { a += 0x168; while (a < 0) a += 0x2d0; while (a >= 0x2d0) a -= 0x2d0; return TAB_D25E[a]; }
static int d27f(int a) { a += 0x168; while (a < 0) a += 0x2d0; while (a >= 0x2d0) a -= 0x2d0; return -TAB_CA9F[a]; }

// d2a2 (0639, a kocka elején): 1 -> 2; 3 -> minden törlődik
void ropeFrameStart() {
    if (!hook.c && !hook.e) return;
    if (hook.c == 1) { hook.c = 2; syncHookMode(); return; }
    if (hook.c == 3) { hook.n = 0; hook.c = 0; hook.e = 0; }
    syncHookMode();
}
// d1b1 / 6e95 / 74cf: elengedés - a szögsebességből lövés: v = w*r/0xe8, vx = cos*v/640, vy = -sin*v/640
void ropeLaunch() {
    int v = s16((long)hook.omega * hook.r / 0xe8);
    Player& s = p; s.vx = v; s.vy = v;
    s.vx = s16((long)d27f(hook.theta >> 6) * s.vx / 0x280);
    s.vy = s16((long)(-d25e(hook.theta >> 6)) * s.vy / 0x280);
    hook.c = 3; syncHookMode();
}
// 74c8: platform miatti elengedés
void ropeRelease74c8() { if (hook.c) ropeLaunch(); if (hook.e) { hook.c = 3; syncHookMode(); } }

// 7092: a sebesség érintő irányú összetevője szögsebességgé ([2088]), a sebesség 0
void rope7092() {
    if (!hook.c) return;
    int dx = s16(hook.ax - c207c), dy = s16(hook.ay - c207e);
    int t = s16(-(long)p.vx * dy), a = s16((long)p.vy * dx + t);
    long num = (long)a * 0x168; int bx = s16((long)dx * dx + (long)dy * dy);
    if (bx != 0) { long q = num / bx; hook.om2 = s16(q); }
    p.vx = 0; p.vy = 0;
}
// 70f0: helyzet az új szögből és hosszból; [206a]/[206c] = a kapott helyzet (a 7149 ütközés-figyeléséhez)
void rope70f0() {
    if (!hook.c) return;
    p.xf = u16((long)d25e(hook.th2 >> 6) * hook.r2 / 0x14 + (hook.ax << 5));
    p.yf = u16((long)d27f(hook.th2 >> 6) * hook.r2 / 0x14 + (hook.ay << 5));
    hook.x206a = p.xf; hook.y206c = p.yf;
}
// 7149: ha az ütközés-feloldás elmozdította -> vissza a régi szögre, w = -0,8 w; különben az új szög és hossz érvényes (minden pont hossza is)
void rope7149() {
    if (!hook.c) return;
    if (p.xf != hook.x206a || p.yf != hook.y206c) {
        hook.omega = -s16((long)hook.omega * 0x50 / 0x64);
        p.xf = u16((long)d25e(hook.theta >> 6) * hook.r / 0x14 + (hook.ax << 5));
        p.yf = u16((long)d27f(hook.theta >> 6) * hook.r / 0x14 + (hook.ay << 5));
        hook.f1812 = 1; return;
    }
    hook.f1812 = 0; hook.theta = hook.th2;
    int d = hook.r2 - hook.r;
    for (int k = 0; k <= hook.n; k++) hook.pts[k].len = s16(hook.pts[k].len + d);
    hook.r = hook.r2;
}
// 6e14: oldalkötél - legfeljebb 16 px-re a horgonytól
void rope6e14() {
    if (!hook.e) return;
    int d = (int)((unsigned)(uint16_t)p.xf >> 5) - hook.ax;
    if (d > 0x10) { p.xf = (hook.ax + 0x10) << 5; p.vx = 0; }
    else if (d < -0x10) { p.xf = (hook.ax - 0x10) << 5; p.vx = 0; }
}
// 7731: az első elmozdult (1..3 állapotú) entitás, amelynek RÉGI dobozában a pont van
int movedEntAt(int x, int y) {
    for (int si = BASE; si != END; si += REC) {
        int st = W(si + 0xc); if (st == 0 || st >= 4) continue;
        int dx = W(si + 0x48) - W(si + 0x4c), dy = W(si + 0x4a) - W(si + 0x4e);
        if (std::abs(dx) + std::abs(dy) == 0) continue;
        if (x < W(si + 0x4c) || y < W(si + 0x4e)) continue;
        int f = subOf(si) + 0x46; if (W(f) == -1) continue;
        if (x > W(si + 0x4c) + fw8(f) || y > W(si + 0x4e) + fh(f)) continue;
        return si;
    }
    return 0;
}
// 6e5a: [208e] -> 7045 (a horgony és a játékos az entitással); [208c] -> a kötél pontjai a mozgó entitással (ha mind ugyanazon), különben elengedés
void rope6e5a() {
    if (hook.e) {
        int si = movedEntAt(hook.ax, hook.ay); if (!si) return;
        int di = subOf(si); if (W(di + 6) == 0) return;
        int dx = W(si + 0x48) - W(si + 0x4c), dy = W(si + 0x4a) - W(si + 0x4e);
        hook.ax += dx; p.xf = u16(p.xf + (dx << 5)); hook.ay += dy; p.yf = u16(p.yf + (dy << 5)); return;
    }
    if (!hook.c) return;
    int first = 0; hook.f1810 = -1;
    for (int k = hook.n; k >= 0; k--) {
        int si = movedEntAt(hook.pts[k].x, hook.pts[k].y);
        if (!si) continue;
        if (!first) first = si;
        else if (first != si) ropeLaunch();
        int di = subOf(si); if (W(di + 6) == 0) continue;
        hook.f1810++;
        int dxr = (int)((unsigned)0x1e00 / (unsigned)(uint16_t)hook.r);
        int cx = s16((long)d27f(hook.theta >> 6) * (int16_t)dxr / 0x280);
        int dx = W(si + 0x48) - W(si + 0x4c);
        hook.pts[k].x += dx;
        if (k == hook.n) { hook.ax += dx; hook.theta = s16(hook.theta - s16((long)dx * cx)); }
        int dy = W(si + 0x4a) - W(si + 0x4e);
        hook.pts[k].y += dy;
        if (k == hook.n) hook.ay += dy;
        if (hook.f1812 == 1 && hook.f1819 == 0) ropeLaunch();
    }
    if (hook.f1810 == -1 || hook.f1810 == hook.n) return;
    ropeLaunch();
}
// 7292: a horgony mozgó entitásban -> annak a mozgása rendben; a játékos doboz-sarka egy MÁSIK mozgó szilárd entitásban -> elengedés
void rope7292() {
    hook.f1819 = 0;
    if (hook.e) return;
    auto movedSolid = [&](int x, int y, int& si) { si = solidEntAt(x, y); if (!si) return false; int dx = W(si + 0x48) - W(si + 0x4c), dy = W(si + 0x4a) - W(si + 0x4e); return std::abs(dx) + std::abs(dy) != 0; };
    int bp = 0, si = 0;
    if (movedSolid(hook.ax, hook.ay, si)) bp = si;
    int X = (int)((unsigned)(uint16_t)p.xf >> 5) - 8, Y = (int)((unsigned)(uint16_t)p.yf >> 5) - 8;
    const int cs[4][2] = {{X, Y}, {X + 0x10, Y}, {X + 0x10, Y + 0x10}, {X, Y + 0x10}};
    for (auto& c : cs) {
        bool al = movedSolid(c[0], c[1], si);
        if (si != bp || !si) { if (al) { ropeRelease74c8(); return; } }
        else if (al) hook.f1819 = 1;
    }
}
// 73cf: mozgó, szilárd (0-s típusú) platformon: a láb pontja (Y+8) -> x és y vele; Y+9..13 -> y vele; Y+14..19 -> y fele; felfelé vitelnél a kötél elenged
void platform73cf() {
    plat26dd = false;
    int X = (int)((unsigned)(uint16_t)p.xf >> 5), Y = (int)((unsigned)(uint16_t)p.yf >> 5) + 8;
    for (int k = 0; k <= 11; k++, Y++) {
        int si = solidEntAt(X, Y); if (!si) continue;
        int di = subOf(si); if (W(di + 6) == 0) return;
        plat26dd = true;
        int dx = W(si + 0x48) - W(si + 0x4c), dy = W(si + 0x4a) - W(si + 0x4e);
        if (k == 0) { p.xf = u16(p.xf + (dx << 5)); p.yf = u16(p.yf + (dy << 5)); if (dy < 0) ropeRelease74c8(); }
        else if (k <= 5) p.yf = u16(p.yf + (dy << 5));
        else p.yf = u16(p.yf + (dy << 4));
        return;
    }
}
// 71ec: rugó - a láb alatti (Y+9) 0-s típusú, ártalmatlan entitás alrekordjának +0x37 bájtja -> vy = -300 (FEL-lel -390), [558b] = 1
void spring71ec(const Input& in) {
    int x = (int)((unsigned)(uint16_t)p.xf >> 5), y = (int)((unsigned)(uint16_t)p.yf >> 5) + 9;
    for (int si = BASE; si != END; si += REC) {
        int st = W(si + 0xc); if (st == 0 || st >= 4 || B(si + 1) != 0 || B(si) != 0) continue;
        if (x < W(si + 0x48) || y < W(si + 0x4a)) continue;
        int f = si + W(si + 0x56) * 0x9e + 0xb2; if (W(f) == -1) continue;
        if (x > W(si + 0x48) + fw8(f) || y > W(si + 0x4a) + fh(f)) continue;
        if (B(f - 0x46 + 0x37) == 0) continue;
        p.vy = -0x12c; if (in.jump) p.vy -= 0x5a; spring558b = true; return;
    }
}

// ---- b9d6: a horgony, a játékos mostani és előző helyzete által kifeszített háromszög letapogatása (az eredeti raszterező szerint);
//      a jelöltek közül a szög-negyed és a forgásirány szerinti szélső (önmódosító kód: cx vagy bp, min vagy max) lesz a feltekeredési pont
int ropeSel = 0;   // 0: min cx, 1: max bp, 2: max cx, 3: min bp
int pixColor(int x, int y) const {   // a lap képpontja (csempe-rövidítés nélkül)
    if (x < 0 || y < 0 || x >= level.w * TILE) return 0;
    if (y >= level.h * TILE) return 1;
    int c = entPixel(x, y); if (c >= 0) return c;
    return ramColor(x, y);
}
void ropeCand(int x, int y, int cxv, int bpv) {
    int col = pixColor(x, y); if (col != 0 && col < level.threshold) return;
    int key = (ropeSel == 0 || ropeSel == 2) ? cxv : bpv;
    bool acc = ropeSel == 0 ? hook.s13da >= key : ropeSel == 1 ? key >= hook.s13da : ropeSel == 2 ? key >= hook.s13da : hook.s13da >= key;
    if (!acc) return;
    int Wb = level.w * 2;
    unsigned addr = (unsigned)(y * Wb + (x >> 3)) & 0xffff;
    int ey = addr / Wb, ex = (addr % Wb) * 8 + (x & 7);
    if (std::abs(hook.ax - ex) + std::abs(hook.ay - ey) <= 4) return;
    int ti = (((unsigned)ey >> 4) * STRIDE + ((unsigned)ex >> 4)) * 2; int ta = cells[ti], tb = cells[ti + 1];
    if (tb == 3) { if (ta <= 4) return; } else if (ta == 0) { if (tb != 0 && tb <= 6) return; } else if (ta == 1) { if (tb >= 4 && tb <= 6) return; }
    int cr = s16(s16((long)(c207c - ex) * (ey - hook.ay)) - s16((long)(ex - hook.ax) * (c207e - ey)));
    if (cr == 0 || (int16_t)(cr ^ hook.d1814) < 0) { hook.f180e = 1; return; }
    hook.s13ec = ex; hook.s13ee = ey; hook.s13da = key; hook.f180e = 0;
}
void ropeScan() {
    hook.s13ec = 0; hook.s13ee = 0; hook.f180e = 0;
    int th = hook.theta;
    auto set = [&](int sel) { ropeSel = sel; hook.s13da = (sel == 0 || sel == 3) ? 0x3e8 : 0; };
    if (hook.d1814 <= 0) {
        set(0); if (th >= -0x4380) { set(1); if (th >= -0x1680) { set(0); if (th >= 0x1680) { set(1); if (th >= 0x4380) set(0); } } }
    } else {
        set(2); if (th >= -0x4380) { set(3); if (th >= -0x1680) { set(2); if (th >= 0x1680) { set(3); if (th >= 0x4380) set(2); } } }
    }
    int bx_ = hook.ax, by_ = hook.ay, mx = c207c, my = c207e, tx = p2084, ty = p2086;   // 13d6/13d8, 26e2/26e4, 26de/26e0
    auto sw = [](int& a, int& b, int& c, int& d) { std::swap(a, c); std::swap(b, d); };
    if (ty > my) sw(tx, ty, mx, my);
    if (my > by_) sw(mx, my, bx_, by_);
    if (ty > my) sw(tx, ty, mx, my);
    auto div8 = [](int num, int den) { return s16((long)(int16_t)num / den); };
    int a2 = 0, a6 = 0, &s0 = hook.s13e0, &s4 = hook.s13e4, baseB = 0, y = 0, dirY = 1; bool right = true;
    auto rows = [&](int bp) {
        do {
            int16_t A2 = (int16_t)a2, A6 = (int16_t)a6;
            int n = ((int16_t)(A6 - A2) >> 8) + 1; if (n <= 0) n = 1;
            int x = baseB * 8 + ((right ? A2 : A6) >> 8);
            for (int cxv = n; cxv >= 1; cxv--) { ropeCand(x, y, cxv, bp); x += right ? 1 : -1; }
            y += dirY; a2 = s16(a2 + s0); a6 = s16(a6 + s4);
        } while (--bp > 0);
    };
    if (th <= 0x4380 && th >= -0x1680) {   // bbcf: lefelé, balról jobbra
        dirY = 1; right = true;
        if (ty == my) {
            if (by_ == ty) { if (mx > tx) sw(tx, ty, mx, my); if (mx > bx_) sw(mx, my, bx_, by_); if (mx > tx) sw(tx, ty, mx, my); }
            baseB = (unsigned)tx >> 3; y = ty;
            a2 = s16(((tx & 7) << 8) + 0x80); a6 = s16(((mx - (tx & ~7)) << 8) + 0x80);
            if ((int16_t)a6 < (int16_t)a2) std::swap(a2, a6);
            if (by_ != ty) s0 = div8((bx_ - tx) << 8, by_ - ty);
            if (by_ != my) s4 = div8((bx_ - mx) << 8, by_ - my);
            if ((int16_t)s4 > (int16_t)s0) std::swap(s0, s4);
            rows(by_ - ty + 1); return;
        }
        baseB = (unsigned)tx >> 3; y = ty; a2 = a6 = s16(((tx & 7) << 8) + 0x80);
        s0 = div8((mx - tx) << 8, my - ty); s4 = div8((bx_ - tx) << 8, by_ - ty);
        if ((int16_t)s4 >= (int16_t)s0) { rows(my - ty); if (by_ == my) return; s0 = div8((bx_ - mx) << 8, by_ - my); rows(by_ - my); }
        else { std::swap(s0, s4); rows(my - ty); if (by_ == my) return; s4 = div8((bx_ - mx) << 8, by_ - my); rows(by_ - my); }
        return;
    }
    dirY = -1; right = false;                // c09c: felfelé, jobbról balra
    if (by_ == my) {
        if (by_ == ty) { if (mx > tx) sw(tx, ty, mx, my); if (mx > bx_) sw(mx, my, bx_, by_); if (mx > tx) sw(tx, ty, mx, my); }
        baseB = (unsigned)mx >> 3; y = by_;
        a2 = s16(((mx & 8) << 7) + 0x80); a6 = s16(((bx_ - (mx & ~7)) << 8) + 0x80);
        if ((int16_t)a6 < (int16_t)a2) std::swap(a2, a6);
        if (by_ != ty) { s0 = div8((tx - mx) << 8, by_ - ty); s4 = div8((tx - bx_) << 8, by_ - ty); }
        if ((int16_t)s4 > (int16_t)s0) std::swap(s0, s4);
        rows(by_ - ty + 1); return;
    }
    baseB = (unsigned)bx_ >> 3; y = by_; a2 = a6 = s16(((bx_ & 7) << 8) + 0x80);
    s0 = div8((mx - bx_) << 8, by_ - my); s4 = div8((tx - bx_) << 8, by_ - ty);
    if ((int16_t)s4 >= (int16_t)s0) { rows(by_ - my); if (my == ty) return; s0 = div8((tx - mx) << 8, my - ty); rows(my - ty); }
    else { std::swap(s0, s4); rows(by_ - my); if (my == ty) return; s4 = div8((tx - mx) << 8, my - ty); rows(my - ty); }
}
static int isqrtLoop(unsigned bx, bool ceilMode) {   // c747 / d09a: a páratlan számok összegével
    if (ceilMode) { unsigned dx = 0xffff, cx = 0, ax = 0xffff; int g = 0; do { dx = (dx + 2) & 0xffff; ax = (ax + dx) & 0xffff; cx++; } while (ax < bx && ++g < 70000); return (int)cx; }
    unsigned dx = 0xffff, cx = 0xffff, ax = 0xffff; int g = 0; do { dx = (dx + 2) & 0xffff; ax = (ax + dx) & 0xffff; cx = (cx + 1) & 0xffff; } while (ax <= bx && ++g < 70000); return (int16_t)cx;
}
// c68e (06e0): a lánc végei frissítve; forgásirány-váltás; feltekeredés (új pont a háromszögben talált sarokban)
void ropeWrap() {
    if (!hook.c && !hook.e) return;
    hook.pts[hook.n + 1].x = c207c; hook.pts[hook.n + 1].y = c207e + (hook.e == 1 ? 3 : 0);
    hook.pts[hook.n].x = hook.ax; hook.pts[hook.n].y = hook.ay;
    if (hook.d1814 == 0) return;
    if (hook.f182d != 0 && (int16_t)(hook.f182d ^ hook.d1814) < 0) hook.f182f ^= 1;
    hook.f182d = hook.d1814;
    ropeScan();
    if (hook.s13ec == 0 && hook.s13ee == 0) { hook.f182f = 1; return; }
    if (hook.f180e == 1) return;
    if (hook.f182f == 0) return;
    if (hook.n >= 0x31) { hook.c = 3; syncHookMode(); return; }
    int old = hook.r;
    int dx = s16(hook.s13ec - c207c), dy = s16(hook.s13ee - c207e);
    unsigned bx = (unsigned)(s16((long)dx * dx) + s16((long)dy * dy)) & 0xffff;
    int cx = isqrtLoop(bx, false);
    if (cx <= 6) return;
    hook.r = cx; hook.n++;
    hook.pts[hook.n + 1].x = c207c; hook.pts[hook.n + 1].y = c207e;
    hook.pts[hook.n] = {hook.s13ec, hook.s13ee, hook.th180a, hook.d1814, old};
    hook.omega = s16((long)hook.omega * old / hook.r);
    hook.ax = hook.s13ec; hook.ay = hook.s13ee;
}
// cdb9 / cbff: letekeredés a pts[n] pontról (a régi szög és hossz vissza)
void ropeUnwrapAt() {
    int k = hook.n; int a = hook.pts[k].a;
    int dd = std::abs(s16(hook.theta - a));
    int th = (unsigned)dd >= 0x1680 ? (hook.theta >= 0 ? s16(hook.theta - 0xb400) : s16(hook.theta + 0xb400)) : hook.theta;
    int d1800 = s16(th - a);
    hook.f182f = 0; hook.n--;
    Hook::P& q = hook.pts[hook.n + 1];
    q.x = c207c; q.y = c207e + (hook.e == 1 ? 3 : 0);
    int rOld = hook.r; hook.r = q.len; hook.theta = q.a;
    hook.ax = hook.pts[hook.n].x; hook.ay = hook.pts[hook.n].y;
    if (hook.r == 0) return;
    hook.omega = s16((long)hook.omega * rOld / hook.r);
    hook.theta = s16(hook.theta + s16((long)d1800 * rOld / hook.r));
    if (hook.theta >= 0x5a00) hook.theta = s16(hook.theta - 0xb400);
    if (hook.theta < -0x5a00) hook.theta = s16(hook.theta + 0xb400);
}
// cca6 (06e3): letekeredés, ha a forgás a feltekeredéskorival ellentétes és a szög visszalépett a feltekeredési szögön
void ropeUnwrapAngle() {
    for (int guard = 0; guard < 64; guard++) {
        if (hook.d1814 == 0 || hook.n == 0) return;
        Hook::P& q = hook.pts[hook.n]; long a = q.a, th = hook.theta;
        if (q.d < 0) { if (hook.d1814 <= 0) return; } else { if (hook.d1814 >= 0) return; }
        long b = a - th;
        if (b >= 0) { if (b - 0x5a00 >= 0) th += 0xb400; } else { if (-b - 0x5a00 >= 0) th -= 0xb400; }
        if (q.d < 0) { if (th - a <= 0) return; if (th - hook.d1814 - a > 0) return; }
        else { if (th - a >= 0) return; if (th - hook.d1814 - a < 0) return; }
        ropeUnwrapAt();
    }
}
// c7c1 (06e6): letekeredés a horgony körüli 24 terep-képpont súlypontja alapján (a játékos átkerült a sarok másik oldalára)
void ropeUnwrapCentroid() {
    if (hook.n == 0) return;
    static const int8_t mv[24][2] = {{1,0},{0,1},{-1,0},{-1,0},{0,-1},{0,-1},{1,0},{1,0},{1,0},{0,1},{0,1},{0,1},{-1,0},{-1,0},{-1,0},{-1,0},{0,-1},{0,-1},{0,-1},{0,-1},{1,0},{1,0},{1,0},{1,0}};
    int x = hook.ax, y = hook.ay, cnt = 0; unsigned sx = 0, sy = 0;
    for (auto& m : mv) { x += m[0]; y += m[1]; if (solid(x, y)) { sx = (sx + 2 * x + 1) & 0xffff; sy = (sy + 2 * y + 1) & 0xffff; cnt++; } }
    if (cnt == 0) return;
    int cxm = (int)(sx / cnt), cym = (int)(sy / cnt);
    Hook::P& pv = hook.pts[hook.n - 1];
    int p4 = 2 * pv.x + 1, p8 = 2 * pv.y + 1, A = 2 * hook.ax + 1, Ay = 2 * hook.ay + 1;
    int c1 = s16(s16((long)(A - p4) * (cym - Ay)) - s16((long)(cxm - A) * (Ay - p8)));
    int c2 = s16(s16((long)(A - p4) * (2 * c207e + 1 - Ay)) - s16((long)(2 * c207c + 1 - A) * (Ay - p8)));
    if ((int16_t)(c2 ^ c1) < 0) ropeUnwrapAt();
}
// 06a3: a szögváltozás (mindkét szög -0x4380 alatt +0xb400), majd a c68e/cca6/c7c1 és 06e9..06f5
void ropeAfterZones() {
    long a = hook.theta, b = hook.th180a;
    if (a + 0x4380 < 0) a += 0xb400;
    if (b + 0x4380 < 0) b += 0xb400;
    hook.d1814 = s16(a - b);
    ropeWrap(); ropeUnwrapAngle(); ropeUnwrapCentroid();
    hook.th180a = hook.theta; p2084 = c207c; p2086 = c207e;
}
// ce6d (0707): kilövés (TŰZ élre), fenntartás / elengedés (TŰZ nélkül, vagy a horgony már nem szilárd, oldalkötélnél 4 px-nél nagyobb függőleges eltérés)
void ropeFire(Input& in) {
    if (!playerOn()) return;
    if (!hook.c && !hook.e) {
        if (furry != 3 || !level.avail[3] || intro > 0 || explode || deathWait || swState || swim209a >= 2) return;
        if (!in.fire) { hook.latch = 0; return; }
        if (hook.latch) return;
        bool restart;
        do {
            restart = false; hook.latch = 1;
            if (p.ground) for (int dir : {9, -9}) {
                int gx = c207c + dir, gy = c207e;
                if (staticSolidEntity(gx, gy)) {
                    hook.ax = gx; hook.ay = gy; hook.e = 1; hook.n = 0;
                    hook.pts[1].x = c207c; hook.pts[1].y = c207e + 3; hook.pts[0].x = hook.ax; hook.pts[0].y = hook.ay;
                    sfx.push_back(0x11); goto attached;
                }
            }
            hook.ax = c207c; hook.ay = c207e;
            for (;;) {
                if (solid(hook.ax, hook.ay)) { hook.c = 1; sfx.push_back(0x10); goto attached; }
                if (--hook.ay < 0) { sfx.push_back(0xf); return; }
                int d = c207e - hook.ay;
                if (in.right) { hook.ax++; if (d >= 0x46) { in.right = in.left = false; restart = true; break; } }
                if (in.left) { hook.ax--; if (d >= 0x46) { in.right = in.left = false; restart = true; break; } }
                if (d >= 0x64 || hook.ax < 0 || hook.ax >= level.w * TILE) { sfx.push_back(0xf); return; }
            }
        } while (restart);
        return;
    attached:
        {
            int dx = s16(c207c - hook.ax), dy = s16(c207e - hook.ay);
            unsigned bx = (unsigned)(s16((long)dx * dx) + s16((long)dy * dy)) & 0xffff;
            int cx = isqrtLoop(bx, true); if (cx < 10) cx = 10;
            hook.r = hook.r2 = cx;
            rope7092();   // d0bd: csak ingánál ([208c] = 1) fut; oldalkötélnél a régi [2088] marad
            hook.omega = hook.om2; hook.f182d = hook.om2;
            hook.theta = 0; if (in.left) hook.theta += 0x1680; if (in.right) hook.theta -= 0x1680;
            hook.th180a = hook.th2 = hook.theta;
            hook.f182f = 1; hook.f182d = 0; hook.d1814 = 0; hook.n = 0;
            hook.pts[1].x = c207c; hook.pts[1].y = c207e; hook.pts[0].x = hook.ax; hook.pts[0].y = hook.ay; hook.pts[0].len = hook.r;
            syncHookMode();
        }
    }
    // d12c: fenntartás
    bool keep = false;
    if (in.fire) {
        if (!hook.e) {
            if (hook.theta < -0x5a00) hook.theta = s16(hook.theta + 0xb400);
            if (hook.theta > 0x5a00) hook.theta = s16(hook.theta - 0xb400);
            keep = solid(hook.ax, hook.ay);
        } else {
            int d = (int)((unsigned)(uint16_t)p.yf >> 5) - hook.ay;
            keep = d <= 4 && d >= -4;
        }
    }
    if (!keep) {
        if (hook.e) { hook.c = 3; syncHookMode(); return; }
        ropeLaunch(); return;
    }
}

// b890: úszás - a (L+7, T+6) pont víz-téglalapban: a felszín sorában (fölötte nincs víz) 1, különben 2 (két sorral feljebb is víz: 3);
//   belépéskor csobbanás (44ea); nem a felszínen: felhajtóerő (vy -= 3); BAL/JOBB +-9, nem a felszínen FEL: vy -= 8, 4-es típus LE: vy += 8;
//   0,8-es fékezés; utána a kötélhossz-állítás (797c, a [2090] = [2064] nélkül). A 77fe ilyenkor nem fut.
void swimB890(const Input& in) {
    int x = c207c - 8 + 7, y = c207e - 8 + 6;
    const Rect* wr = nullptr; for (auto& z : level.noSwitch) if (x >= z.x0 && x <= z.x1 && y >= z.y0 && y <= z.y1) { wr = &z; break; }
    if (!wr) { swim209a = 0; return; }
    int old = swim209a;
    if (y == wr->y0 && !inWater(x, y - 1)) swim209a = 1;
    else { swim209a = 2; if (inWater(x, y - 2)) swim209a = 3; }
    i18a1 = 0x258;   // b8ce / b8dc
    if (old == 0) splash(p.vy, c207c - 8, wr->y0, 0);   // b904: [1999] = a víz y0, [5591] = a doboz bal széle
    if (swim209a != 1) p.vy -= 3;
    if (!(furry == 1 && in.fire)) {
        if (in.right) p.vx += 9;
        if (in.left) p.vx -= 9;
        if (swim209a != 1 && in.jump) p.vy -= 8;
        if (furry == 4 && level.avail[4] && in.down) p.vy += 8;
    }
    p.vx = p.vx * 0x50 / 0x64; p.vy = p.vy * 0x50 / 0x64;
    if (in.jump && hook.r > 10) hook.r2--;
    if (swim209a == 0 && in.down && hook.pts[0].len < 0x64) hook.r2++;
}

// ---- kimászás a vízből (582f indítás, 83ee / 846a animáció): a felszínen ([209a] == 1), BAL (vx < 0) / JOBB (vx >= 0) nyomva,
//      ha a fej sorában (Y-2) 5 egymás melletti képpont (X-8..X-12 / X+8..X+12) szilárd és fölöttük (Y-3) szabad.
//      12 kocka: az első 7-ben a sprite 1 px-t lép átlósan fel; a végén a játékos a sprite helyén (y - 3), talajon, vx = -/+ 0x20.
int climbPose = 0, climbT = 0, climbSX = 0, climbSY = 0;
void climbStart(const Input& in) {
    if (swim209a != 1) return;
    int X = (int)((unsigned)(uint16_t)p.xf >> 5), Y = (int)((unsigned)(uint16_t)p.yf >> 5);
    int dir; if (p.vx < 0) { if (!in.left) return; dir = -1; } else { if (!in.right) return; dir = 1; }
    for (int k = 8; k <= 12; k++) { int x = X + dir * k; if (!solid(x, Y - 2) || solid(x, Y - 3)) return; }
    climbPose = dir < 0 ? 0x56 : 0x57; climbT = 0; climbSX = c207c - 8; climbSY = c207e - 8;
}
void climbStep() {
    climbT++;
    if (climbT == 12) {
        p.xf = (climbSX + 7) << 5; climbSY -= 3; p.yf = (climbSY + 7) << 5;
        p.vx = climbPose == 0x56 ? -0x20 : 0x20; p.vy = 0; swim209a = 0; p.ground = true; climbPose = 0;
        c207c = climbSX + 8; c207e = climbSY + 8; return;
    }
    if (climbT < 8) { climbSX += climbPose == 0x56 ? -1 : 1; climbSY -= 1; }
}
// a kimászás sprite-je (8318): v = [2190] + 3*[2096], x = ((v % 0x500) / 3) * 16, y = (v / 0x500) * 32
void climbFrame(int& sx, int& sy) const {
    int i = (std::max(climbT, 1) - 1) >> 1, v;
    if (climbPose == 0x56) v = 0x3c03 + 3 * i; else v = i == 5 ? 0x3c00 : 0x3718 + 3 * i;
    sx = ((v % 0x500) / 3) * 16; sy = (v / 0x500) * 32;
}

// ---- az ásó póz (84f4 jobbra / 8539 balra / 857e lefelé): 1. kocka [2190] 0x67c6/0x67cc/0x67d2, a sprite 8 px-re előre;
//      2. kocka +3, 4 px-re. A >= 0x4ec0 kódok a lap 480. sorától: x = ((v-0x4ec0) % 0x500 / 3) * 16, y = (v-0x4ec0) / 0x500 * 32 + 472
int digPose = 0, digStep = 0;
void digFrame(int& sx, int& sy, int& ox, int& oy) const {
    int base = digPose == 0x54 ? 0x67c6 : digPose == 0x55 ? 0x67cc : 0x67d2, v = base + (digStep == 2 ? 3 : 0) - 0x4ec0;
    sx = ((v % 0x500) / 3) * 16; sy = (v / 0x500) * 32 + 472;   // a lapon a pózsorok 472+32k-tól (mérve)
    int d = digStep == 2 ? 4 : 8; ox = digPose == 0x54 ? d : digPose == 0x55 ? -d : 0; oy = digPose == 0x53 ? d : 0;
}
