// coop_partyhud.h — Native Left-Side Synced Co-op Party HP HUD (Code Vein Crimson & Obsidian style)
// Uses GDI+ flat C API (gp_init() from coop_wheel.h) + WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE.
// Reads plugins\CoopNative.partyhud written by CoopProbe (authoritative host-synced HP for ALL teammates).
#pragma once

#define PH_MAX_SLOTS 4
#define PH_W 310
#define PH_CARD_H 54
#define PH_GAP 8
#define PH_H (PH_MAX_SLOTS * (PH_CARD_H + PH_GAP) + 16)

typedef struct {
    char name[64];
    int is_host;
    int hp;
    int max_hp;
    int state; // 0 = alive, 1 = dying/down, 2 = spectating/no body
} ph_entry_t;

static volatile LONG g_ph_thread_started = 0;

static int ph_read_entries(ph_entry_t out[PH_MAX_SLOTS], char *raw_sig, size_t sig_sz) {
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%sCoopNative.partyhud", g_dir);
    FILE *f = _fsopen(p, "rb", _SH_DENYNO);
    if (!f) { raw_sig[0] = 0; return 0; }
    char buf[1024] = "";
    size_t nr = fread(buf, 1, sizeof buf - 1, f);
    buf[nr] = 0;
    fclose(f);
    snprintf(raw_sig, sig_sz, "%s", buf);

    int n = 0;
    char *ctx = NULL;
    for (char *line = strtok_s(buf, "\r\n", &ctx); line && n < PH_MAX_SLOTS; line = strtok_s(NULL, "\r\n", &ctx)) {
        if (!*line) continue;
        // Format: name|isHost|hp|maxHp|state
        char *p1 = strchr(line, '|'); if (!p1) continue; *p1++ = 0;
        char *p2 = strchr(p1, '|');   if (!p2) continue; *p2++ = 0;
        char *p3 = strchr(p2, '|');   if (!p3) continue; *p3++ = 0;
        char *p4 = strchr(p3, '|');   if (!p4) continue; *p4++ = 0;
        snprintf(out[n].name, sizeof out[n].name, "%s", line);
        out[n].is_host = atoi(p1);
        out[n].hp = atoi(p2);
        out[n].max_hp = atoi(p3);
        out[n].state = atoi(p4);
        if (out[n].max_hp < 1) out[n].max_hp = 1;
        n++;
    }
    return n;
}

static void ph_render(HDC memdc, const ph_entry_t *entries, int count) {
    void *g = NULL;
    if (g_gp.FromHDC(memdc, &g) != 0 || !g) return;
    g_gp.SetSmooth(g, 4);
    g_gp.SetTextHint(g, 4);
    g_gp.Clear(g, 0x00000000u);

    void *ff = NULL, *f_name = NULL, *f_tag = NULL, *f_hp = NULL;
    void *sf_left = NULL, *sf_right = NULL, *sf_center = NULL;
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff) != 0) g_gp.CreateFF(L"Arial", NULL, &ff);
    if (ff) {
        g_gp.CreateFont(ff, 11.0f, 1, 2, &f_name);
        g_gp.CreateFont(ff, 8.0f,  1, 2, &f_tag);
        g_gp.CreateFont(ff, 8.5f,  1, 2, &f_hp);
    }
    g_gp.CreateSF(0, 0, &sf_left);   if (sf_left)   { g_gp.SetSFAlign(sf_left, 0);   g_gp.SetSFLineAlign(sf_left, 1); }
    g_gp.CreateSF(0, 0, &sf_right);  if (sf_right)  { g_gp.SetSFAlign(sf_right, 2);  g_gp.SetSFLineAlign(sf_right, 1); }
    g_gp.CreateSF(0, 0, &sf_center); if (sf_center) { g_gp.SetSFAlign(sf_center, 1); g_gp.SetSFLineAlign(sf_center, 1); }

    void *br_bg = NULL, *br_track = NULL, *br_white = NULL, *br_muted = NULL;
    void *br_host = NULL, *br_guest = NULL, *br_hp_ok = NULL, *br_hp_low = NULL, *br_hp_crit = NULL, *br_hp_dead = NULL;
    void *pen_border = NULL;
    g_gp.CreateBrush(0xCC10121Bu, &br_bg);
    g_gp.CreateBrush(0xE01D202Du, &br_track);
    g_gp.CreateBrush(0xF5F2F4FFu, &br_white);
    g_gp.CreateBrush(0xC8A5AEC4u, &br_muted);
    g_gp.CreateBrush(0xFFF2C94Cu, &br_host);     // Gold [HOST]
    g_gp.CreateBrush(0xFFE03A52u, &br_guest);    // Code Vein Crimson [GUEST]
    g_gp.CreateBrush(0xF2CC2842u, &br_hp_ok);    // Crimson HP bar
    g_gp.CreateBrush(0xF2E89B25u, &br_hp_low);   // Amber low HP (<35%)
    g_gp.CreateBrush(0xF5FF2A3Cu, &br_hp_crit);  // Bright red critical (<15%)
    g_gp.CreateBrush(0xD05A2228u, &br_hp_dead);  // Dark red downed
    g_gp.CreatePen(0x90606A82u, 1.2f, 2, &pen_border);

    // Draw using FillPoly rectangles (we already have FillPoly + DrawPie/Ell/Arc/Pen loaded from gdiplus!)
    for (int i = 0; i < count; i++) {
        const ph_entry_t *e = &entries[i];
        float x = 4.0f, y = 4.0f + i * (PH_CARD_H + PH_GAP);
        float w = (float)(PH_W - 8), h = (float)PH_CARD_H;

        // Card background polygon
        gp_pointf_t card[4] = { {x, y}, {x+w, y}, {x+w, y+h}, {x, y+h} };
        if (br_bg) g_gp.FillPoly(g, br_bg, card, 4, 0);

        // Left vertical accent bar (4 px)
        void *acc = (e->state == 1) ? br_hp_crit : (e->state == 2 ? br_muted : (e->is_host ? br_host : br_guest));
        gp_pointf_t strip[4] = { {x, y}, {x+4.5f, y}, {x+4.5f, y+h}, {x, y+h} };
        if (acc) g_gp.FillPoly(g, acc, strip, 4, 0);

        // Top & bottom subtle border lines via thin 1px rect polygons
        void *br_ln = NULL;
        g_gp.CreateBrush(0x70687490u, &br_ln);
        if (br_ln) {
            gp_pointf_t top[4] = { {x, y}, {x+w, y}, {x+w, y+1.0f}, {x, y+1.0f} };
            gp_pointf_t bot[4] = { {x, y+h-1.0f}, {x+w, y+h-1.0f}, {x+w, y+h}, {x, y+h} };
            gp_pointf_t rgt[4] = { {x+w-1.0f, y}, {x+w, y}, {x+w, y+h}, {x+w-1.0f, y+h} };
            g_gp.FillPoly(g, br_ln, top, 4, 0);
            g_gp.FillPoly(g, br_ln, bot, 4, 0);
            g_gp.FillPoly(g, br_ln, rgt, 4, 0);
            g_gp.DelBrush(br_ln);
        }

        // Player Name (left) & Role Badge (right)
        WCHAR wname[64];
        emw_to_wide(e->name, wname, 64);
        gp_rectf_t r_name = { x + 12.0f, y + 4.0f, w - 82.0f, 22.0f };
        if (f_name && br_white) g_gp.DrawStr(g, wname, -1, f_name, &r_name, sf_left, br_white);

        const WCHAR *wtag = e->is_host ? L"HOST" : L"GUEST";
        gp_rectf_t r_tag = { x + w - 70.0f, y + 5.0f, 60.0f, 20.0f };
        if (f_tag) g_gp.DrawStr(g, wtag, -1, f_tag, &r_tag, sf_right, e->is_host ? br_host : br_guest);

        // HP bar track
        float bx = x + 12.0f, by = y + 29.0f, bw = w - 22.0f, bh = 16.0f;
        gp_pointf_t trk[4] = { {bx, by}, {bx+bw, by}, {bx+bw, by+bh}, {bx, by+bh} };
        if (br_track) g_gp.FillPoly(g, br_track, trk, 4, 0);

        float pct = (e->state == 2) ? 0.0f : ((float)e->hp / (float)e->max_hp);
        if (pct < 0.0f) pct = 0.0f; if (pct > 1.0f) pct = 1.0f;
        if (e->state == 1) pct = 1.0f;
        if (pct > 0.005f) {
            float fw = bw * pct;
            gp_pointf_t fill[4] = { {bx, by}, {bx+fw, by}, {bx+fw, by+bh}, {bx, by+bh} };
            void *fbr = (e->state == 1) ? br_hp_dead : (pct < 0.15f ? br_hp_crit : (pct < 0.35f ? br_hp_low : br_hp_ok));
            if (fbr) g_gp.FillPoly(g, fbr, fill, 4, 0);
        }

        // HP text centered on bar
        WCHAR whp[48];
        if (e->state == 1) wcscpy(whp, L"DYING!");
        else if (e->state == 2) wcscpy(whp, L"SPECTATING");
        else swprintf(whp, 48, L"%d / %d", e->hp, e->max_hp);
        gp_rectf_t r_hp = { bx, by - 1.0f, bw, bh + 2.0f };
        if (f_hp && br_white) g_gp.DrawStr(g, whp, -1, f_hp, &r_hp, sf_center, br_white);
    }

    if (br_bg) g_gp.DelBrush(br_bg);
    if (br_track) g_gp.DelBrush(br_track);
    if (br_white) g_gp.DelBrush(br_white);
    if (br_muted) g_gp.DelBrush(br_muted);
    if (br_host) g_gp.DelBrush(br_host);
    if (br_guest) g_gp.DelBrush(br_guest);
    if (br_hp_ok) g_gp.DelBrush(br_hp_ok);
    if (br_hp_low) g_gp.DelBrush(br_hp_low);
    if (br_hp_crit) g_gp.DelBrush(br_hp_crit);
    if (br_hp_dead) g_gp.DelBrush(br_hp_dead);
    if (pen_border) g_gp.DelPen(pen_border);
    if (sf_left) g_gp.DelSF(sf_left);
    if (sf_right) g_gp.DelSF(sf_right);
    if (sf_center) g_gp.DelSF(sf_center);
    if (f_name) g_gp.DelFont(f_name);
    if (f_tag) g_gp.DelFont(f_tag);
    if (f_hp) g_gp.DelFont(f_hp);
    if (ff) g_gp.DelFF(ff);
    g_gp.DelGfx(g);
}

static LRESULT CALLBACK ph_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hw, msg, wp, lp);
}

static DWORD WINAPI ph_thread(LPVOID unused) {
    (void)unused;
    if (!gp_init()) { logf_("party hud: gdiplus.dll unavailable -> left HP overlay disabled"); return 0; }

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = ph_wndproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"CoopPartyHudClass";
    RegisterClassExW(&wc);

    HWND hw = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"CoopPartyHudClass", L"", WS_POPUP,
        0, 0, PH_W, PH_H, NULL, NULL, wc.hInstance, NULL);
    if (!hw) { logf_("party hud: CreateWindowExW failed (%lu)", GetLastError()); return 0; }

    HDC scrdc = GetDC(NULL);
    HDC memdc = CreateCompatibleDC(scrdc);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = PH_W;
    bi.bmiHeader.biHeight = -PH_H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP hbm = CreateDIBSection(memdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HGDIOBJ oldbm = SelectObject(memdc, hbm);

    logf_("party hud: native left-side HP overlay ready (%dx%d)", PH_W, PH_H);

    int shown = 0;
    char last_sig[1024] = "";
    RECT last_gr = { 0, 0, 0, 0 };
    for (;;) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        HWND fg = GetForegroundWindow();
        DWORD pid = 0;
        if (fg) GetWindowThreadProcessId(fg, &pid);
        int focused = (fg && pid == GetCurrentProcessId() && !IsIconic(fg));

        ph_entry_t entries[PH_MAX_SLOTS];
        char sig[1024] = "";
        int cnt = focused ? ph_read_entries(entries, sig, sizeof sig) : 0;

        if (cnt > 0 && focused) {
            RECT gr = { 0, 0, 1920, 1080 };
            GetWindowRect(fg, &gr);
            int px = gr.left + 24;
            int py = gr.top + (int)((gr.bottom - gr.top) * 0.36f);
            int moved = (gr.left != last_gr.left || gr.top != last_gr.top || gr.bottom != last_gr.bottom);
            int changed = (strcmp(sig, last_sig) != 0);
            if (!shown || moved || changed) {
                if (!shown || changed) {
                    ph_render(memdc, entries, cnt);
                    snprintf(last_sig, sizeof last_sig, "%s", sig);
                }
                last_gr = gr;
                POINT ptDst = { px, py };
                POINT ptSrc = { 0, 0 };
                SIZE sz = { PH_W, PH_H };
                BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
                if (!shown) {
                    ShowWindow(hw, SW_SHOWNOACTIVATE);
                    SetWindowPos(hw, HWND_TOPMOST, px, py, PH_W, PH_H, SWP_NOACTIVATE | SWP_SHOWWINDOW);
                    shown = 1;
                }
                UpdateLayeredWindow(hw, scrdc, &ptDst, &sz, memdc, &ptSrc, 0, &bf, ULW_ALPHA);
            }
        } else if (shown) {
            ShowWindow(hw, SW_HIDE);
            shown = 0;
            last_sig[0] = 0;
        }
        Sleep(120);
    }
    SelectObject(memdc, oldbm);
    DeleteObject(hbm);
    DeleteDC(memdc);
    ReleaseDC(NULL, scrdc);
    return 0;
}

static void ph_start(void) {
    if (InterlockedExchange(&g_ph_thread_started, 1) == 0) {
        HANDLE h = CreateThread(NULL, 0, ph_thread, NULL, 0, NULL);
        if (h) CloseHandle(h);
    }
}
