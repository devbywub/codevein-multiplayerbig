// coop_partyhud.h — Minimalistic Code Vein Left-Side Party HP HUD (Resolution-Scaled, Beige/White/Black + Red HP)
// Uses GDI+ flat C API (gp_init() / cv_ui_scale() from coop_wheel.h) + WS_EX_LAYERED | WS_EX_TRANSPARENT.
// Reads plugins\CoopNative.partyhud written by CoopProbe (authoritative host-synced HP for ALL teammates).
#pragma once

#define PH_MAX_SLOTS 4
#define PH_BASE_W 400
#define PH_BASE_ROW_H 74
#define PH_BASE_GAP 10
#define PH_BASE_H (PH_MAX_SLOTS * (PH_BASE_ROW_H + PH_BASE_GAP) + 16)

typedef struct {
    char name[64];
    int is_host;
    int hp;
    int max_hp;
    int state; // 0 = alive, 1 = dying/down, 2 = spectating/no body
} ph_entry_t;

static volatile LONG g_ph_thread_started = 0;
static volatile LONG g_pm_open;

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

static void ph_fill_rect(void *g, void *br, float x, float y, float w, float h) {
    if (!br || w <= 0.0f || h <= 0.0f) return;
    gp_pointf_t pts[4] = { {x, y}, {x+w, y}, {x+w, y+h}, {x, y+h} };
    g_gp.FillPoly(g, br, pts, 4, 0);
}

static void ph_render(HDC memdc, const ph_entry_t *entries, int count, float s) {
    void *g = NULL;
    if (g_gp.FromHDC(memdc, &g) != 0 || !g) return;
    g_gp.SetSmooth(g, 4);
    g_gp.SetTextHint(g, 4);
    g_gp.Clear(g, 0x00000000u);

    void *ff = NULL, *f_name = NULL, *f_tag = NULL, *f_hp = NULL;
    void *sf_left = NULL, *sf_right = NULL;
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff) != 0) g_gp.CreateFF(L"Arial", NULL, &ff);
    if (ff) {
        g_gp.CreateFont(ff, 21.0f * s, 1, 2, &f_name);
        g_gp.CreateFont(ff, 14.5f * s, 1, 2, &f_tag);
        g_gp.CreateFont(ff, 15.5f * s, 1, 2, &f_hp);
    }
    g_gp.CreateSF(0, 0, &sf_left);  if (sf_left)  { g_gp.SetSFAlign(sf_left, 0);  g_gp.SetSFLineAlign(sf_left, 1); }
    g_gp.CreateSF(0, 0, &sf_right); if (sf_right) { g_gp.SetSFAlign(sf_right, 2); g_gp.SetSFLineAlign(sf_right, 1); }

    // Minimalistic Code Vein Palette: translucent ink-black, warm beige, crisp white (HP bar stays red!)
    void *br_bg = NULL, *br_track = NULL, *br_white = NULL, *br_beige = NULL, *br_muted = NULL, *br_line = NULL;
    void *br_hp_ok = NULL, *br_hp_low = NULL, *br_hp_crit = NULL, *br_hp_dead = NULL;
    g_gp.CreateBrush(0xB809090Au, &br_bg);
    g_gp.CreateBrush(0xDC181715u, &br_track);
    g_gp.CreateBrush(0xFFF4EFE6u, &br_white);
    g_gp.CreateBrush(0xFFD8CBB4u, &br_beige);
    g_gp.CreateBrush(0xAA9E9484u, &br_muted);
    g_gp.CreateBrush(0x70A89B86u, &br_line);
    g_gp.CreateBrush(0xF0C02634u, &br_hp_ok);
    g_gp.CreateBrush(0xF0DC8A24u, &br_hp_low);
    g_gp.CreateBrush(0xF8F02838u, &br_hp_crit);
    g_gp.CreateBrush(0xCC5A1E24u, &br_hp_dead);

    float row_h = PH_BASE_ROW_H * s;
    float gap   = PH_BASE_GAP * s;
    float w     = (PH_BASE_W - 12.0f) * s;

    for (int i = 0; i < count; i++) {
        const ph_entry_t *e = &entries[i];
        float x = 4.0f * s;
        float y = 4.0f * s + i * (row_h + gap);

        // Minimal borderless translucent dark wash + thin left warm-beige bar (no outer boxes!)
        ph_fill_rect(g, br_bg, x, y, w, row_h);
        ph_fill_rect(g, e->is_host ? br_beige : br_muted, x, y, 3.5f * s, row_h);
        ph_fill_rect(g, br_line, x, y + row_h - 1.0f * s, w, 1.0f * s);

        // Top row: Name (left) + Role & numeric HP (right)
        WCHAR wname[64];
        emw_to_wide(e->name, wname, 64);
        gp_rectf_t r_name = { x + 14.0f * s, y + 6.0f * s, w - 160.0f * s, 30.0f * s };
        if (f_name && br_white) g_gp.DrawStr(g, wname, -1, f_name, &r_name, sf_left, br_white);

        WCHAR wright[64];
        if (e->state == 1) wcscpy(wright, L"DYING");
        else if (e->state == 2) wcscpy(wright, L"SPECTATING");
        else swprintf(wright, 64, L"%s  %d / %d", e->is_host ? L"HOST  \x00B7" : L"", e->hp, e->max_hp);
        gp_rectf_t r_rt = { x + w - 196.0f * s, y + 10.0f * s, 184.0f * s, 24.0f * s };
        if (f_hp) g_gp.DrawStr(g, wright, -1, f_hp, &r_rt, sf_right, e->state == 1 ? br_hp_crit : br_beige);

        // Slim clean Code Vein crimson HP bar (only red element)
        float bx = x + 14.0f * s, by = y + 46.0f * s, bw = w - 26.0f * s, bh = 13.0f * s;
        ph_fill_rect(g, br_track, bx, by, bw, bh);

        float pct = (e->state == 2) ? 0.0f : ((float)e->hp / (float)e->max_hp);
        if (pct < 0.0f) pct = 0.0f; if (pct > 1.0f) pct = 1.0f;
        if (e->state == 1) pct = 1.0f;
        if (pct > 0.005f) {
            void *fbr = (e->state == 1) ? br_hp_dead : (pct < 0.15f ? br_hp_crit : (pct < 0.35f ? br_hp_low : br_hp_ok));
            ph_fill_rect(g, fbr, bx, by, bw * pct, bh);
        }
        // Subtle beige hairline along bottom of HP bar
        ph_fill_rect(g, br_line, bx, by + bh, bw, 1.0f * s);
    }

    void *brs[] = { br_bg, br_track, br_white, br_beige, br_muted, br_line, br_hp_ok, br_hp_low, br_hp_crit, br_hp_dead };
    for (size_t i = 0; i < sizeof(brs)/sizeof(brs[0]); i++) if (brs[i]) g_gp.DelBrush(brs[i]);
    if (sf_left) g_gp.DelSF(sf_left);
    if (sf_right) g_gp.DelSF(sf_right);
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
        0, 0, PH_BASE_W, PH_BASE_H, NULL, NULL, wc.hInstance, NULL);
    if (!hw) { logf_("party hud: CreateWindowExW failed (%lu)", GetLastError()); return 0; }

    HDC scrdc = GetDC(NULL);
    HDC memdc = CreateCompatibleDC(scrdc);
    HGDIOBJ oldbm = NULL;
    HBITMAP hbm = NULL;
    int cur_w = 0, cur_h = 0;

    logf_("party hud: minimalistic left-side HP overlay ready");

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

        if (cnt > 0 && focused && !g_pm_open) {
            RECT gr = { 0, 0, 1920, 1080 };
            GetWindowRect(fg, &gr);
            float s = cv_ui_scale(&gr);
            int want_w = (int)(PH_BASE_W * s + 0.5f);
            int want_h = (int)(PH_BASE_H * s + 0.5f);
            int px = gr.left + (int)(28.0f * s);
            int py = gr.top + (int)((gr.bottom - gr.top) * 0.34f);
            int resized = (want_w != cur_w || want_h != cur_h);
            int moved = (gr.left != last_gr.left || gr.top != last_gr.top || gr.bottom != last_gr.bottom || resized);
            int changed = (strcmp(sig, last_sig) != 0) || resized;
            if (resized) {
                hbm = cv_ui_make_dib(memdc, want_w, want_h, &oldbm, hbm);
                cur_w = want_w; cur_h = want_h;
            }
            if (!shown || moved || changed) {
                if (!shown || changed) {
                    ph_render(memdc, entries, cnt, s);
                    snprintf(last_sig, sizeof last_sig, "%s", sig);
                }
                last_gr = gr;
                POINT ptDst = { px, py };
                POINT ptSrc = { 0, 0 };
                SIZE sz = { cur_w, cur_h };
                BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
                if (!shown) {
                    ShowWindow(hw, SW_SHOWNOACTIVATE);
                    SetWindowPos(hw, HWND_TOPMOST, px, py, cur_w, cur_h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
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
    if (hbm) { SelectObject(memdc, oldbm); DeleteObject(hbm); }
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
