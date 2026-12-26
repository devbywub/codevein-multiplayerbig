// coop_partymenu.h — Minimalistic Code Vein Lateral F10 Co-op Menu (Controller-First + Mouse/KB)
// Resolution-scaled LEFT lateral panel (520x840 base -> ~693x1120 at 1440p).
// Authentic Code Vein Matte Black, Warm Beige & White aesthetic: ZERO red (except HP bars), ZERO icons, minimal hairlines, no box clutter.
#pragma once

#define PM_BASE_W 520
#define PM_BASE_H 840
#define PM_MAX_P 4
#define PM_HIT_COUNT 9

typedef struct {
    char name[64];
    int is_host;
    int is_local;
    int hp;
    int max_hp;
    int state; // 0 = alive, 1 = dying, 2 = spectating
    int ping;
} pm_player_t;

typedef struct {
    int multi;
    int is_host;
    int count;
    int max_p;
    int can_summon;
    int diff_preset; // 0=Vanilla, 1=Balanced 3P, 2=Hard 3P, 3=Nightmare 3P, 4=Custom
    int can_diff;    // 1 if solo or host, 0 if guest
    pm_player_t p[PM_MAX_P];
} pm_roster_t;

static volatile LONG g_pm_open = 0;
static volatile LONG g_pm_dirty = 1;
static volatile LONG g_pm_focus = 0; // 0=Difficulty, 1=Volume, 2=Summon All, 3=Unstuck, 4=Close
static volatile LONG g_pm_hover = -1;
static volatile LONG g_pm_thread_started = 0;
static volatile HWND g_pm_game_hwnd = NULL;
static volatile LONG g_pm_win_x = 40;
static volatile LONG g_pm_win_y = 120;
static volatile float g_pm_scale = 1.0f;
static volatile LONG g_pm_diff_override = -1;
static volatile ULONGLONG g_pm_diff_override_until = 0;
static int g_pm_muted_prev = 25;

// Hitboxes in 520x840 base coordinates (scaled dynamically by g_pm_scale for mouse hit-testing)
typedef struct { float x, y, w, h; } pm_rect_t;
static const pm_rect_t g_pm_hit[PM_HIT_COUNT] = {
    {  24, 396,  72, 92 }, // 0: Diff Prev (<)
    {  96, 396, 328, 92 }, // 1: Diff Center (cycle)
    { 424, 396,  72, 92 }, // 2: Diff Next (>)
    {  24, 496, 356, 84 }, // 3: Vol Bar / drag area
    { 380, 496, 116, 84 }, // 4: Mute toggle
    {  24, 592, 472, 58 }, // 5: Summon All Guests
    {  24, 654, 472, 56 }, // 6: Unstuck (F8)
    {  24, 714, 472, 56 }, // 7: Close Menu
    {  28, 548, 344, 24 }, // 8: Exact volume slider track (for precise drag math)
};

static const WCHAR *const g_pm_diff_name[5] = {
    L"Vanilla  (1.0x)",
    L"Balanced 3P",
    L"Hard 3P",
    L"Nightmare 3P",
    L"Custom  (INI)"
};

static const WCHAR *const g_pm_diff_desc[5] = {
    L"3P:  Boss HP 1.0x   \x00B7   DMG 1.0x   \x00B7   Mobs 1.0x",
    L"3P:  Boss HP 2.0x   \x00B7   DMG 1.2x   \x00B7   Mobs 1.7x",
    L"3P:  Boss HP 2.5x   \x00B7   DMG 1.4x   \x00B7   Mobs 2.0x",
    L"3P:  Boss HP 3.0x   \x00B7   DMG 1.6x   \x00B7   Mobs 2.5x",
    L"Custom values from seamless_coop_settings.ini"
};

static int pm_pt_in_base(const pm_rect_t *r, float bx, float by) {
    return bx >= r->x && bx <= (r->x + r->w) && by >= r->y && by <= (r->y + r->h);
}

static void pm_write_action(const char *act) {
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%sCoopNative.partyaction", g_dir);
    FILE *f = fopen(p, "w");
    if (f) { fprintf(f, "%s\n", act); fclose(f); }
    logf_("party menu: action -> %s", act);
}

static void pm_read_roster(pm_roster_t *r) {
    memset(r, 0, sizeof *r);
    r->max_p = 3;
    r->can_diff = 1;
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%sCoopNative.partydata", g_dir);
    FILE *f = _fsopen(p, "rb", _SH_DENYNO);
    if (!f) return;
    char buf[1536] = "";
    size_t nr = fread(buf, 1, sizeof buf - 1, f);
    buf[nr] = 0;
    fclose(f);

    char *ctx = NULL;
    char *hdr = strtok_s(buf, "\r\n", &ctx);
    if (!hdr) return;
    int got = sscanf(hdr, "%d|%d|%d|%d|%d|%d|%d",
                     &r->multi, &r->is_host, &r->count, &r->max_p, &r->can_summon, &r->diff_preset, &r->can_diff);
    if (got < 6) r->diff_preset = 0;
    if (got < 7) r->can_diff = (!r->multi || r->is_host) ? 1 : 0;
    if (r->diff_preset < 0 || r->diff_preset > 4) r->diff_preset = 0;
    if (r->max_p < 2 || r->max_p > 4) r->max_p = 3;

    if (g_pm_diff_override >= 0 && GetTickCount64() < g_pm_diff_override_until) {
        r->diff_preset = (int)g_pm_diff_override;
    }

    int idx = 0;
    for (char *line = strtok_s(NULL, "\r\n", &ctx); line && idx < PM_MAX_P; line = strtok_s(NULL, "\r\n", &ctx)) {
        char *p1 = strchr(line, '|'); if (!p1) continue; *p1++ = 0;
        char *p2 = strchr(p1, '|');   if (!p2) continue; *p2++ = 0;
        char *p3 = strchr(p2, '|');   if (!p3) continue; *p3++ = 0;
        char *p4 = strchr(p3, '|');   if (!p4) continue; *p4++ = 0;
        char *p5 = strchr(p4, '|');   if (!p5) continue; *p5++ = 0;
        char *p6 = strchr(p5, '|');   if (!p6) continue; *p6++ = 0;
        snprintf(r->p[idx].name, sizeof r->p[idx].name, "%s", line);
        r->p[idx].is_host  = atoi(p1);
        r->p[idx].is_local = atoi(p2);
        r->p[idx].hp       = atoi(p3);
        r->p[idx].max_hp   = atoi(p4);
        r->p[idx].state    = atoi(p5);
        r->p[idx].ping     = atoi(p6);
        idx++;
    }
    r->count = idx;
}

static void pm_fill_rect(void *g, void *br, float x, float y, float w, float h) {
    if (!br || w <= 0.0f || h <= 0.0f) return;
    gp_pointf_t pts[4] = { {x, y}, {x+w, y}, {x+w, y+h}, {x, y+h} };
    g_gp.FillPoly(g, br, pts, 4, 0);
}

static void pm_render(HDC memdc, const pm_roster_t *r, int w_px, int h_px, float s) {
    void *g = NULL;
    if (g_gp.FromHDC(memdc, &g) != 0 || !g) return;
    g_gp.SetSmooth(g, 4);
    g_gp.SetTextHint(g, 4);
    g_gp.Clear(g, 0x00000000u);

    int foc = (int)g_pm_focus;
    int hov = (int)g_pm_hover;
    int vol = (int)g_em_volume;
    if (vol < 0) vol = 0; if (vol > 100) vol = 100;
    int dp = r->diff_preset;
    if (dp < 0 || dp > 4) dp = 0;

    // Resolution-scaled UnitPixel fonts (large, ultra-clean, zero squinting at 1080p/1440p/4K)
    void *ff_serif = NULL, *ff_ui = NULL;
    void *f_title = NULL, *f_sec = NULL, *f_row = NULL, *f_val = NULL, *f_sub = NULL, *f_hint = NULL;
    void *sf_l = NULL, *sf_r = NULL, *sf_c = NULL;
    if (g_gp.CreateFF(L"Georgia", NULL, &ff_serif) != 0) g_gp.CreateFF(L"Times New Roman", NULL, &ff_serif);
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff_ui) != 0) g_gp.CreateFF(L"Arial", NULL, &ff_ui);
    if (ff_serif) g_gp.CreateFont(ff_serif, 29.0f * s, 0, 2, &f_title);
    else if (ff_ui) g_gp.CreateFont(ff_ui, 29.0f * s, 1, 2, &f_title);
    if (ff_ui) {
        g_gp.CreateFont(ff_ui, 14.5f * s, 1, 2, &f_sec);
        g_gp.CreateFont(ff_ui, 21.5f * s, 1, 2, &f_row);
        g_gp.CreateFont(ff_ui, 23.0f * s, 1, 2, &f_val);
        g_gp.CreateFont(ff_ui, 16.0f * s, 0, 2, &f_sub);
        g_gp.CreateFont(ff_ui, 14.0f * s, 0, 2, &f_hint);
    }
    g_gp.CreateSF(0, 0, &sf_l); if (sf_l) { g_gp.SetSFAlign(sf_l, 0); g_gp.SetSFLineAlign(sf_l, 1); }
    g_gp.CreateSF(0, 0, &sf_r); if (sf_r) { g_gp.SetSFAlign(sf_r, 2); g_gp.SetSFLineAlign(sf_r, 1); }
    g_gp.CreateSF(0, 0, &sf_c); if (sf_c) { g_gp.SetSFAlign(sf_c, 1); g_gp.SetSFLineAlign(sf_c, 1); }

    // Authentic Minimalistic Code Vein Palette: Matte Black, Warm Parchment Beige, Crisp White (ONLY HP bars use red!)
    void *br_bg = NULL, *br_sel = NULL, *br_track = NULL;
    void *br_white = NULL, *br_beige = NULL, *br_muted = NULL, *br_dim = NULL, *br_line = NULL, *br_edge = NULL;
    void *br_hp = NULL, *br_hp_low = NULL, *br_hp_crit = NULL;
    g_gp.CreateBrush(0xEA09090Au, &br_bg);       // Deep matte translucent ink-black
    g_gp.CreateBrush(0x28D8CBB4u, &br_sel);      // Subtle warm-beige selection wash (no boxes!)
    g_gp.CreateBrush(0xDD1A1917u, &br_track);    // Dark neutral bar track
    g_gp.CreateBrush(0xFFF5F1E8u, &br_white);    // Crisp warm off-white
    g_gp.CreateBrush(0xFFD8CBB4u, &br_beige);    // Code Vein warm parchment beige
    g_gp.CreateBrush(0xC8A69C8Cu, &br_muted);    // Soft stone beige
    g_gp.CreateBrush(0x787E7668u, &br_dim);      // Subtle muted disabled text
    g_gp.CreateBrush(0x5A968A76u, &br_line);     // 1px hairline divider
    g_gp.CreateBrush(0xA8C8B99Eu, &br_edge);     // Subtle outer edge line
    g_gp.CreateBrush(0xECC02634u, &br_hp);       // HP bar crimson (only red element)
    g_gp.CreateBrush(0xECDC8A24u, &br_hp_low);
    g_gp.CreateBrush(0xF5F02838u, &br_hp_crit);

    float W = (float)w_px, H = (float)h_px;
    float pad = 28.0f * s;
    float iw = W - pad * 2.0f;

    // Single clean matte-black lateral surface + subtle top/bottom/right beige hairlines (zero nested borders, zero icons)
    pm_fill_rect(g, br_bg, 0, 0, W, H);
    pm_fill_rect(g, br_edge, 0, 0, W, 1.5f * s);
    pm_fill_rect(g, br_edge, 0, H - 1.5f * s, W, 1.5f * s);
    pm_fill_rect(g, br_edge, W - 2.0f * s, 0, 2.0f * s, H);

    // ---- Header (Minimalist typography only — no icons, no badge box) ----
    gp_rectf_t r_tit = { pad, 22.0f * s, 300.0f * s, 38.0f * s };
    if (f_title) g_gp.DrawStr(g, L"CO-OP LOBBY", -1, f_title, &r_tit, sf_l, br_white);

    WCHAR wst[64];
    if (r->multi) swprintf(wst, 64, L"%s   %d / %d", r->is_host ? L"HOST" : L"GUEST", r->count, r->max_p);
    else swprintf(wst, 64, L"SOLO   (MAX %dP)", r->max_p);
    gp_rectf_t r_st = { W - pad - 200.0f * s, 26.0f * s, 200.0f * s, 32.0f * s };
    if (f_sec) g_gp.DrawStr(g, wst, -1, f_sec, &r_st, sf_r, br_beige);

    gp_rectf_t r_sub = { pad, 62.0f * s, iw, 24.0f * s };
    const WCHAR *sub_txt = r->multi
        ? (r->is_host ? L"Seamless 3-Player Session  \x00B7  Hosting" : L"Seamless 3-Player Session  \x00B7  Connected")
        : L"Send a Distress Signal to host, or Search to join";
    if (f_sub) g_gp.DrawStr(g, sub_txt, -1, f_sub, &r_sub, sf_l, br_muted);

    pm_fill_rect(g, br_edge, pad, 96.0f * s, iw, 1.2f * s);

    // ---- Squad Roster (3 borderless rows separated by hairlines; HP bars stay crimson) ----
    gp_rectf_t r_slbl = { pad, 108.0f * s, iw, 22.0f * s };
    if (f_sec) g_gp.DrawStr(g, L"PARTY", -1, f_sec, &r_slbl, sf_l, br_beige);

    int slots = r->multi ? r->max_p : 1;
    if (slots > 3) slots = 3;
    float ry = 138.0f * s;
    for (int i = 0; i < slots; i++) {
        if (i < r->count) {
            const pm_player_t *pl = &r->p[i];
            char nline[96];
            snprintf(nline, sizeof nline, "%s%s", pl->name, pl->is_local ? "  (You)" : "");
            WCHAR wn[96]; emw_to_wide(nline, wn, 96);
            gp_rectf_t r_n = { pad, ry, iw - 170.0f * s, 30.0f * s };
            if (f_row) g_gp.DrawStr(g, wn, -1, f_row, &r_n, sf_l, br_white);

            WCHAR wmeta[64];
            if (!pl->is_local && pl->ping > 0) swprintf(wmeta, 64, L"%s  \x00B7  %d ms", pl->is_host ? L"HOST" : L"GUEST", pl->ping);
            else swprintf(wmeta, 64, L"%s", pl->is_host ? L"HOST" : L"GUEST");
            gp_rectf_t r_m = { W - pad - 170.0f * s, ry + 4.0f * s, 170.0f * s, 24.0f * s };
            if (f_sec) g_gp.DrawStr(g, wmeta, -1, f_sec, &r_m, sf_r, pl->is_host ? br_beige : br_muted);

            // Clean slim HP bar + numeric readout
            float hbw = iw - 132.0f * s;
            float hby = ry + 40.0f * s;
            pm_fill_rect(g, br_track, pad, hby, hbw, 9.0f * s);
            if (pl->max_hp > 0 && pl->hp > 0 && pl->state != 2) {
                float pct = (float)pl->hp / (float)pl->max_hp;
                if (pct > 1.0f) pct = 1.0f;
                void *hbr = (pct < 0.15f) ? br_hp_crit : (pct < 0.35f ? br_hp_low : br_hp);
                pm_fill_rect(g, hbr, pad, hby, hbw * pct, 9.0f * s);
            }
            WCHAR whp[48];
            if (pl->state == 1) wcscpy(whp, L"DYING");
            else if (pl->state == 2) wcscpy(whp, L"SPECTATING");
            else if (pl->max_hp > 0) swprintf(whp, 48, L"%d / %d", pl->hp, pl->max_hp);
            else wcscpy(whp, L"READY");
            gp_rectf_t r_hp = { pad + hbw + 8.0f * s, ry + 32.0f * s, 124.0f * s, 24.0f * s };
            if (f_sub) g_gp.DrawStr(g, whp, -1, f_sub, &r_hp, sf_r, pl->state == 1 ? br_hp_crit : br_beige);
        } else {
            WCHAR wwait[64]; swprintf(wwait, 64, L"Slot %d  \x2014  Waiting for player", i + 1);
            gp_rectf_t r_w = { pad, ry + 14.0f * s, iw, 30.0f * s };
            if (f_sub) g_gp.DrawStr(g, wwait, -1, f_sub, &r_w, sf_l, br_dim);
        }
        ry += 72.0f * s;
        if (i + 1 < slots) pm_fill_rect(g, br_line, pad, ry - 8.0f * s, iw, 1.0f * s);
    }

    // Hairline divider before controls
    pm_fill_rect(g, br_line, pad, 382.0f * s, iw, 1.0f * s);

    // ---- Row 0: BOSS & ENEMY DIFFICULTY (Borderless lateral row with clean beige focus band) ----
    int f0 = (foc == 0) || (hov >= 0 && hov <= 2);
    int d_en = r->can_diff;
    float y0 = 396.0f * s, h0 = 92.0f * s;
    if (f0) {
        pm_fill_rect(g, br_sel, 0, y0, W, h0);
        pm_fill_rect(g, br_beige, 0, y0, 4.0f * s, h0);
    }
    gp_rectf_t r_dl = { pad, y0 + 8.0f * s, 280.0f * s, 22.0f * s };
    gp_rectf_t r_dr = { W - pad - 180.0f * s, y0 + 8.0f * s, 180.0f * s, 22.0f * s };
    if (f_sec) g_gp.DrawStr(g, L"BOSS DIFFICULTY", -1, f_sec, &r_dl, sf_l, f0 ? br_white : br_beige);
    if (f_sec) g_gp.DrawStr(g, d_en ? L"HOST" : L"HOST ONLY", -1, f_sec, &r_dr, sf_r, br_muted);

    gp_rectf_t r_daL = { pad, y0 + 32.0f * s, 44.0f * s, 32.0f * s };
    gp_rectf_t r_daR = { W - pad - 44.0f * s, y0 + 32.0f * s, 44.0f * s, 32.0f * s };
    gp_rectf_t r_dv  = { pad + 44.0f * s, y0 + 30.0f * s, iw - 88.0f * s, 34.0f * s };
    gp_rectf_t r_dd  = { pad, y0 + 64.0f * s, iw, 22.0f * s };
    if (d_en && f_val) {
        g_gp.DrawStr(g, L"\x2039", -1, f_val, &r_daL, sf_l, (hov == 0 || f0) ? br_white : br_muted);
        g_gp.DrawStr(g, L"\x203A", -1, f_val, &r_daR, sf_r, (hov == 2 || f0) ? br_white : br_muted);
    }
    if (f_val) g_gp.DrawStr(g, g_pm_diff_name[dp], -1, f_val, &r_dv, sf_c, d_en ? (f0 ? br_white : br_beige) : br_dim);
    if (f_sub) g_gp.DrawStr(g, g_pm_diff_desc[dp], -1, f_sub, &r_dd, sf_c, br_muted);

    // ---- Row 1: AUDIO VOLUME (Minimal clean thin bar, no boxes!) ----
    int f1 = (foc == 1) || (hov == 3 || hov == 4);
    float y1 = 496.0f * s, h1 = 84.0f * s;
    if (f1) {
        pm_fill_rect(g, br_sel, 0, y1, W, h1);
        pm_fill_rect(g, br_beige, 0, y1, 4.0f * s, h1);
    }
    gp_rectf_t r_vl = { pad, y1 + 10.0f * s, 240.0f * s, 24.0f * s };
    if (f_sec) g_gp.DrawStr(g, L"AUDIO VOLUME", -1, f_sec, &r_vl, sf_l, f1 ? br_white : br_beige);

    WCHAR wvol[48];
    if (vol == 0) wcscpy(wvol, L"MUTED   [X]");
    else swprintf(wvol, 48, L"%d%%   \x00B7   MUTE [X]", vol);
    gp_rectf_t r_vr = { W - pad - 210.0f * s, y1 + 10.0f * s, 210.0f * s, 24.0f * s };
    if (f_sub) g_gp.DrawStr(g, wvol, -1, f_sub, &r_vr, sf_r, (hov == 4 || vol == 0) ? br_white : br_beige);

    // Minimal sleek volume bar (warm beige fill + crisp white tip, zero borders!)
    float vbx = pad, vby = y1 + 52.0f * s, vbw = iw, vbh = 8.0f * s;
    pm_fill_rect(g, br_track, vbx, vby, vbw, vbh);
    if (vol > 0) {
        float fw = vbw * ((float)vol / 100.0f);
        pm_fill_rect(g, f1 ? br_white : br_beige, vbx, vby, fw, vbh);
    }

    pm_fill_rect(g, br_line, pad, 586.0f * s, iw, 1.0f * s);

    // ---- Rows 2, 3, 4: Clean Borderless Code Vein Action List ----
    struct { const WCHAR *lbl; const WCHAR *sub; int en; int idx; float y; float h; } acts[3] = {
        { L"Summon All Guests", r->can_summon ? L"HOST" : L"HOST WITH GUESTS", r->can_summon, 2, 592.0f * s, 58.0f * s },
        { L"Unstuck",           L"F8",                                         r->multi,      3, 654.0f * s, 56.0f * s },
        { L"Close Menu",        L"B / F10",                                    1,             4, 714.0f * s, 56.0f * s },
    };
    for (int i = 0; i < 3; i++) {
        int is_f = (foc == acts[i].idx) || (hov == 5 + i);
        if (is_f) {
            pm_fill_rect(g, br_sel, 0, acts[i].y, W, acts[i].h);
            pm_fill_rect(g, br_beige, 0, acts[i].y, 4.0f * s, acts[i].h);
        }
        gp_rectf_t ra = { pad, acts[i].y, iw - 150.0f * s, acts[i].h };
        gp_rectf_t rs = { W - pad - 160.0f * s, acts[i].y, 160.0f * s, acts[i].h };
        void *col = !acts[i].en ? br_dim : (is_f ? br_white : br_beige);
        if (f_row) g_gp.DrawStr(g, acts[i].lbl, -1, f_row, &ra, sf_l, col);
        if (f_sec) g_gp.DrawStr(g, acts[i].sub, -1, f_sec, &rs, sf_r, is_f ? br_beige : br_dim);
    }

    // ---- Minimal Footer Control Hints ----
    pm_fill_rect(g, br_line, pad, H - 52.0f * s, iw, 1.0f * s);
    gp_rectf_t r_ft = { pad, H - 46.0f * s, iw, 36.0f * s };
    if (f_hint) g_gp.DrawStr(g, L"\x25B2\x25BC Move   \x00B7   \x25C4\x25BA Adjust   \x00B7   A Select   \x00B7   X Mute   \x00B7   B Close",
                             -1, f_hint, &r_ft, sf_c, br_muted);

    // Cleanup GDI+
    void *brs[] = { br_bg, br_sel, br_track, br_white, br_beige, br_muted, br_dim, br_line, br_edge, br_hp, br_hp_low, br_hp_crit };
    for (size_t i = 0; i < sizeof(brs)/sizeof(brs[0]); i++) if (brs[i]) g_gp.DelBrush(brs[i]);
    if (sf_l) g_gp.DelSF(sf_l);
    if (sf_r) g_gp.DelSF(sf_r);
    if (sf_c) g_gp.DelSF(sf_c);
    void *fnts[] = { f_title, f_sec, f_row, f_val, f_sub, f_hint };
    for (size_t i = 0; i < sizeof(fnts)/sizeof(fnts[0]); i++) if (fnts[i]) g_gp.DelFont(fnts[i]);
    if (ff_serif) g_gp.DelFF(ff_serif);
    if (ff_ui) g_gp.DelFF(ff_ui);
    g_gp.DelGfx(g);
}

static void pm_step_diff(int delta) {
    pm_roster_t r; pm_read_roster(&r);
    if (!r.can_diff) return;
    int cur = r.diff_preset;
    int next = (cur >= 4) ? ((delta > 0) ? 1 : 0) : ((cur + delta + 4) % 4);
    InterlockedExchange(&g_pm_diff_override, next);
    g_pm_diff_override_until = GetTickCount64() + 1800;
    char cmd[32];
    snprintf(cmd, sizeof cmd, "diff %d", next);
    pm_write_action(cmd);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_set_vol_from_base_x(float bx) {
    float x0 = 28.0f, w0 = PM_BASE_W - 56.0f;
    float frac = (bx - x0) / w0;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    int nv = (int)(frac * 20.0f + 0.5f) * 5;
    em_audio_set_volume(nv, 1);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_toggle_mute(void) {
    int cur = (int)g_em_volume;
    if (cur > 0) { g_pm_muted_prev = cur; em_audio_set_volume(0, 1); }
    else em_audio_set_volume(g_pm_muted_prev > 0 ? g_pm_muted_prev : 25, 1);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_activate_hit(int idx, float bx) {
    if (idx == 0) pm_step_diff(-1);
    else if (idx == 1 || idx == 2) pm_step_diff(+1);
    else if (idx == 3) pm_set_vol_from_base_x(bx);
    else if (idx == 4) pm_toggle_mute();
    else if (idx == 5) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.can_summon) { pm_write_action("summon"); coop_menu_set_grace(220); InterlockedExchange(&g_pm_open, 0); }
    } else if (idx == 6) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.multi) { pm_write_action("unstuck"); coop_menu_set_grace(220); InterlockedExchange(&g_pm_open, 0); }
    } else if (idx == 7) {
        coop_menu_set_grace(220);
        InterlockedExchange(&g_pm_open, 0);
    }
}

static LRESULT CALLBACK pm_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN) {
        float s = g_pm_scale;
        if (s < 0.5f) s = 1.0f;
        float bx = (float)(short)LOWORD(lp) / s;
        float by = (float)(short)HIWORD(lp) / s;
        int h = -1;
        // Check volume bar bottom half first so full-width dragging works effortlessly!
        if (by >= 538.0f && by <= 580.0f && bx >= 20.0f && bx <= PM_BASE_W - 20.0f) {
            h = 3;
        } else {
            for (int i = 0; i < 8; i++) if (pm_pt_in_base(&g_pm_hit[i], bx, by)) { h = i; break; }
        }
        if (msg == WM_MOUSEMOVE) {
            if (h != (int)g_pm_hover) {
                InterlockedExchange(&g_pm_hover, h);
                if (h >= 0 && h <= 2) InterlockedExchange(&g_pm_focus, 0);
                else if (h == 3 || h == 4) InterlockedExchange(&g_pm_focus, 1);
                else if (h == 5) InterlockedExchange(&g_pm_focus, 2);
                else if (h == 6) InterlockedExchange(&g_pm_focus, 3);
                else if (h == 7) InterlockedExchange(&g_pm_focus, 4);
                InterlockedExchange(&g_pm_dirty, 1);
            }
            if ((wp & MK_LBUTTON) && h == 3) pm_set_vol_from_base_x(bx);
        } else if (h >= 0) {
            pm_activate_hit(h, bx);
        }
        return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

static DWORD WINAPI pm_thread(LPVOID unused) {
    (void)unused;
    if (!gp_init()) { logf_("party menu: gdiplus.dll unavailable"); return 0; }

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = pm_wndproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.lpszClassName = L"CoopPartyMenuClass";
    RegisterClassExW(&wc);

    HWND hw = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"CoopPartyMenuClass", L"", WS_POPUP,
        0, 0, PM_BASE_W, PM_BASE_H, NULL, NULL, wc.hInstance, NULL);
    if (!hw) { logf_("party menu: CreateWindowExW failed (%lu)", GetLastError()); return 0; }

    HDC scrdc = GetDC(NULL);
    HDC memdc = CreateCompatibleDC(scrdc);
    HGDIOBJ oldbm = NULL;
    HBITMAP hbm = NULL;
    int cur_w = 0, cur_h = 0;
    float cur_s = 1.0f;

    logf_("party menu: minimalistic Code Vein lateral F10 overlay ready");

    int shown = 0;
    ULONGLONG last_refresh = 0;
    for (;;) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        int want = (int)g_pm_open;
        if (want && !shown) {
            RECT gr = { 0, 0, 1920, 1080 };
            HWND ghw = g_pm_game_hwnd;
            if (ghw) GetWindowRect(ghw, &gr);
            cur_s = cv_ui_scale(&gr);
            g_pm_scale = cur_s;
            int want_w = (int)(PM_BASE_W * cur_s + 0.5f);
            int want_h = (int)(PM_BASE_H * cur_s + 0.5f);
            int gh = gr.bottom - gr.top;
            if (want_h > gh - 40 && gh > 400) {
                cur_s = (float)(gh - 40) / (float)PM_BASE_H;
                g_pm_scale = cur_s;
                want_w = (int)(PM_BASE_W * cur_s + 0.5f);
                want_h = (int)(PM_BASE_H * cur_s + 0.5f);
            }
            if (want_w != cur_w || want_h != cur_h) {
                hbm = cv_ui_make_dib(memdc, want_w, want_h, &oldbm, hbm);
                cur_w = want_w; cur_h = want_h;
            }
            // Dock cleanly as a LEFT LATERAL panel so character stays visible on the right!
            int wx = gr.left + (int)(32.0f * cur_s);
            int wy = (gr.top + gr.bottom) / 2 - cur_h / 2;
            InterlockedExchange(&g_pm_win_x, wx);
            InterlockedExchange(&g_pm_win_y, wy);
            InterlockedExchange(&g_pm_hover, -1);
            InterlockedExchange(&g_pm_dirty, 1);
            ShowWindow(hw, SW_SHOWNOACTIVATE);
            SetWindowPos(hw, HWND_TOPMOST, wx, wy, cur_w, cur_h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
            ClipCursor(NULL);
            pm_write_action("cursor_on");
            shown = 1;
            last_refresh = 0;
        } else if (!want && shown) {
            ShowWindow(hw, SW_HIDE);
            pm_write_action("cursor_off");
            shown = 0;
        }

        ULONGLONG now = GetTickCount64();
        if (shown && cur_w > 0 && (InterlockedExchange(&g_pm_dirty, 0) || now - last_refresh >= 650)) {
            last_refresh = now;
            pm_roster_t r;
            pm_read_roster(&r);
            pm_render(memdc, &r, cur_w, cur_h, cur_s);
            POINT ptDst = { (int)g_pm_win_x, (int)g_pm_win_y };
            POINT ptSrc = { 0, 0 };
            SIZE sz = { cur_w, cur_h };
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            UpdateLayeredWindow(hw, scrdc, &ptDst, &sz, memdc, &ptSrc, 0, &bf, ULW_ALPHA);
        }
        Sleep(shown ? 16 : 35);
    }
    if (hbm) { SelectObject(memdc, oldbm); DeleteObject(hbm); }
    DeleteDC(memdc);
    ReleaseDC(NULL, scrdc);
    return 0;
}

static void pm_start(void) {
    if (InterlockedExchange(&g_pm_thread_started, 1) == 0) {
        HANDLE h = CreateThread(NULL, 0, pm_thread, NULL, 0, NULL);
        if (h) CloseHandle(h);
    }
}

// Pure Vertical Controller-First + Keyboard Navigation with smooth hold-to-repeat
static void pm_poll(HWND game_hwnd, const uk_bind_t *kb_bind, const uk_bind_t *gp_bind,
                    WORD btn, BYTE lt, BYTE rt, SHORT lx, SHORT ly, ULONGLONG now) {
    static int kb_was = 1, gp_was = 1;
    static uint32_t nav_prev = 0xFFFFFFFFu;
    static ULONGLONG open_at = 0;
    static ULONGLONG dir_hold_at = 0, dir_rep_at = 0;
    static uint32_t dir_last = 0;

    g_pm_game_hwnd = game_hwnd;

    int kb_all = (kb_bind->n > 0);
    for (int i = 0; i < kb_bind->n && kb_all; i++) kb_all = emw_code_down(kb_bind->code[i], btn, lt, rt);
    int gp_all = (gp_bind->n > 0);
    for (int i = 0; i < gp_bind->n && gp_all; i++) gp_all = emw_code_down(gp_bind->code[i], btn, lt, rt);

    int trig = (kb_all && !kb_was) || (gp_all && !gp_was);
    kb_was = kb_all;
    gp_was = gp_all;

    if (trig) {
        pm_start();
        if (g_pm_open) {
            coop_menu_set_grace(220);
            InterlockedExchange(&g_pm_open, 0);
        } else {
            em_wheel_force_hide();
            pm_roster_t r; pm_read_roster(&r);
            InterlockedExchange(&g_pm_focus, r.can_diff ? 0 : 1);
            open_at = now;
            nav_prev = 0xFFFFFFFFu;
            dir_last = 0;
            InterlockedExchange(&g_pm_open, 1);
            InterlockedExchange(&g_pm_dirty, 1);
        }
        return;
    }

    if (!g_pm_open) { nav_prev = 0xFFFFFFFFu; dir_last = 0; return; }
    if (now - open_at < 240) { nav_prev = 0xFFFFFFFFu; dir_last = 0; return; }

    // 0:Up, 1:Down, 2:Left, 3:Right, 4:Confirm(A/Enter), 5:Close(B/Esc), 6:Mute(X/M), 7:LB/Vol-, 8:RB/Vol+
    uint32_t m = 0;
    if ((btn & 0x0001) || ly >  15000 || (GetAsyncKeyState(VK_UP) & 0x8000)) m |= (1u << 0);
    if ((btn & 0x0002) || ly < -15000 || (GetAsyncKeyState(VK_DOWN) & 0x8000)) m |= (1u << 1);
    if ((btn & 0x0004) || lx < -15000 || (GetAsyncKeyState(VK_LEFT) & 0x8000)) m |= (1u << 2);
    if ((btn & 0x0008) || lx >  15000 || (GetAsyncKeyState(VK_RIGHT) & 0x8000)) m |= (1u << 3);
    if ((btn & 0x1000) || (GetAsyncKeyState(VK_RETURN) & 0x8000)) m |= (1u << 4);
    if ((btn & 0x2000) || (GetAsyncKeyState(VK_ESCAPE) & 0x8000)) m |= (1u << 5);
    if ((btn & 0x4000) || (GetAsyncKeyState('M') & 0x8000)) m |= (1u << 6);
    if ((btn & 0x0100) || (GetAsyncKeyState(VK_OEM_MINUS) & 0x8000) || (GetAsyncKeyState(VK_SUBTRACT) & 0x8000)) m |= (1u << 7);
    if ((btn & 0x0200) || (GetAsyncKeyState(VK_OEM_PLUS) & 0x8000)  || (GetAsyncKeyState(VK_ADD) & 0x8000)) m |= (1u << 8);

    uint32_t rise = m & ~nav_prev;
    nav_prev = m;

    uint32_t dir_bits = m & 0x18Fu;
    if (dir_bits != dir_last) {
        dir_last = dir_bits;
        dir_hold_at = now;
        dir_rep_at = now;
    } else if (dir_bits && now - dir_hold_at >= 320 && now - dir_rep_at >= 135) {
        dir_rep_at = now;
        rise |= dir_bits;
    }

    if (!rise) return;

    int foc = (int)g_pm_focus;
    if (rise & (1u << 5)) { coop_menu_set_grace(220); InterlockedExchange(&g_pm_open, 0); return; }
    if (rise & (1u << 6)) { pm_toggle_mute(); return; }
    if (rise & (1u << 7)) { int cur = (int)g_em_volume; em_audio_set_volume(cur >= 5 ? cur - 5 : 0, 1); InterlockedExchange(&g_pm_dirty, 1); return; }
    if (rise & (1u << 8)) { int cur = (int)g_em_volume; em_audio_set_volume(cur <= 95 ? cur + 5 : 100, 1); InterlockedExchange(&g_pm_dirty, 1); return; }

    if (rise & (1u << 0)) {
        foc = (foc > 0) ? (foc - 1) : 4;
        InterlockedExchange(&g_pm_focus, foc);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (rise & (1u << 1)) {
        foc = (foc < 4) ? (foc + 1) : 0;
        InterlockedExchange(&g_pm_focus, foc);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (rise & (1u << 2)) {
        if (foc == 0) pm_step_diff(-1);
        else if (foc == 1) { int cur = (int)g_em_volume; em_audio_set_volume(cur >= 5 ? cur - 5 : 0, 1); InterlockedExchange(&g_pm_dirty, 1); }
    } else if (rise & (1u << 3)) {
        if (foc == 0) pm_step_diff(+1);
        else if (foc == 1) { int cur = (int)g_em_volume; em_audio_set_volume(cur <= 95 ? cur + 5 : 100, 1); InterlockedExchange(&g_pm_dirty, 1); }
    } else if (rise & (1u << 4)) {
        if (foc == 0) pm_step_diff(+1);
        else if (foc == 1) pm_toggle_mute();
        else if (foc == 2) pm_activate_hit(5, 0);
        else if (foc == 3) pm_activate_hit(6, 0);
        else if (foc == 4) pm_activate_hit(7, 0);
    }
}

static void pm_force_hide(void) {
    if (InterlockedExchange(&g_pm_open, 0)) coop_menu_set_grace(150);
}

static int coop_menu_blocks_input(void) {
    if (g_pm_open || g_emw_open) return 1;
    ULONGLONG u = g_menu_unlock_until;
    return u && GetTickCount64() < u;
}
