// coop_partymenu.h — Native Interactive F10 Co-op Lobby Overlay (Code Vein Aesthetic + Controller-First + Mouse/KB)
// Large 700x566 Code Vein obsidian, blood-crimson & tarnished-gold UI using GDI+ layered window (gp_init() from coop_wheel.h).
// Supports live 3P Boss/Enemy Difficulty Presets (Host), Audio Volume slider, Summon All, Unstuck, and silky-smooth Gamepad nav!
#pragma once

#define PM_W 700
#define PM_H 566
#define PM_MAX_P 4
#define PM_BTN_COUNT 10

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
static volatile LONG g_pm_win_x = 610;
static volatile LONG g_pm_win_y = 250;
static volatile LONG g_pm_diff_override = -1; // optimistic UI value while Lua writes back partydata
static volatile ULONGLONG g_pm_diff_override_until = 0;
static int g_pm_muted_prev = 25;

// Hitboxes in 700x566 overlay-local coordinates (shared between renderer and mouse hit-tester)
typedef struct { float x, y, w, h; } pm_rect_t;
static const pm_rect_t g_pm_btn[PM_BTN_COUNT] = {
    {  24, 296,  52, 44 }, // 0: Diff Prev (<)
    {  84, 296, 532, 44 }, // 1: Diff Preset Plate (click cycles)
    { 624, 296,  52, 44 }, // 2: Diff Next (>)
    {  24, 374,  52, 40 }, // 3: Vol -
    {  84, 374, 404, 40 }, // 4: Vol Slider Bar
    { 496, 374,  52, 40 }, // 5: Vol +
    { 556, 374, 120, 40 }, // 6: Mute / Unmute [X]
    {  24, 428, 652, 44 }, // 7: Summon All Guests Behind Me
    {  24, 480, 320, 42 }, // 8: Unstuck (F8)
    { 356, 480, 320, 42 }, // 9: Close Menu [B]
};

static const WCHAR *const g_pm_diff_name[5] = {
    L"VANILLA  (1.0x)",
    L"BALANCED 3P  (RECOMMENDED)",
    L"HARD 3P  (SOULS-LIKE)",
    L"NIGHTMARE 3P",
    L"CUSTOM  (INI)"
};

static const WCHAR *const g_pm_diff_desc[5] = {
    L"3P Scaling:  Boss HP 1.0x   \x00B7   Boss DMG 1.0x   \x00B7   Mobs 1.0x / 1.0x",
    L"3P Scaling:  Boss HP 2.0x   \x00B7   Boss DMG 1.2x   \x00B7   Mobs 1.7x / 1.2x",
    L"3P Scaling:  Boss HP 2.5x   \x00B7   Boss DMG 1.4x   \x00B7   Mobs 2.0x / 1.3x",
    L"3P Scaling:  Boss HP 3.0x   \x00B7   Boss DMG 1.6x   \x00B7   Mobs 2.5x / 1.5x",
    L"Custom values loaded from seamless_coop_settings.ini  (Adjust to pick preset)"
};

static int pm_pt_in(const pm_rect_t *r, int x, int y) {
    return x >= (int)r->x && x <= (int)(r->x + r->w) && y >= (int)r->y && y <= (int)(r->y + r->h);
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
    if (!br) return;
    gp_pointf_t pts[4] = { {x, y}, {x+w, y}, {x+w, y+h}, {x, y+h} };
    g_gp.FillPoly(g, br, pts, 4, 0);
}

static void pm_draw_rect_border(void *g, gp_argb_t col, float x, float y, float w, float h, float t) {
    void *br = NULL;
    g_gp.CreateBrush(col, &br);
    if (!br) return;
    pm_fill_rect(g, br, x, y, w, t);
    pm_fill_rect(g, br, x, y + h - t, w, t);
    pm_fill_rect(g, br, x, y, t, h);
    pm_fill_rect(g, br, x + w - t, y, t, h);
    g_gp.DelBrush(br);
}

static void pm_draw_diamond(void *g, void *br, float cx, float cy, float rx, float ry) {
    if (!br) return;
    gp_pointf_t pts[4] = { {cx, cy - ry}, {cx + rx, cy}, {cx, cy + ry}, {cx - rx, cy} };
    g_gp.FillPoly(g, br, pts, 4, 0);
}

// Ornate Code Vein corner brackets + filigree diamond divider
static void pm_draw_cv_corners(void *g, void *br_gold, float x, float y, float w, float h, float len, float t) {
    // Top-left
    pm_fill_rect(g, br_gold, x, y, len, t);
    pm_fill_rect(g, br_gold, x, y, t, len);
    // Top-right
    pm_fill_rect(g, br_gold, x + w - len, y, len, t);
    pm_fill_rect(g, br_gold, x + w - t, y, t, len);
    // Bottom-left
    pm_fill_rect(g, br_gold, x, y + h - t, len, t);
    pm_fill_rect(g, br_gold, x, y + h - len, t, len);
    // Bottom-right
    pm_fill_rect(g, br_gold, x + w - len, y + h - t, len, t);
    pm_fill_rect(g, br_gold, x + w - t, y + h - len, t, len);
}

static void pm_draw_divider(void *g, void *br_line, void *br_gold, float x, float y, float w) {
    float cx = x + w * 0.5f;
    pm_fill_rect(g, br_line, x, y, w * 0.5f - 10.0f, 1.5f);
    pm_fill_rect(g, br_line, cx + 10.0f, y, w * 0.5f - 10.0f, 1.5f);
    pm_draw_diamond(g, br_gold, cx, y + 0.75f, 5.5f, 5.5f);
}

static void pm_render(HDC memdc, const pm_roster_t *r) {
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

    // Code Vein Typography: Georgia serif for regal title, Segoe UI Semibold for crisp HUD text
    void *ff_serif = NULL, *ff_ui = NULL;
    void *f_title = NULL, *f_sub = NULL, *f_sec = NULL, *f_row = NULL, *f_btn = NULL, *f_small = NULL, *f_hint = NULL;
    void *sf_l = NULL, *sf_r = NULL, *sf_c = NULL;
    if (g_gp.CreateFF(L"Georgia", NULL, &ff_serif) != 0) g_gp.CreateFF(L"Times New Roman", NULL, &ff_serif);
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff_ui) != 0) g_gp.CreateFF(L"Arial", NULL, &ff_ui);
    if (ff_serif) g_gp.CreateFont(ff_serif, 16.0f, 1, 2, &f_title);
    else if (ff_ui) g_gp.CreateFont(ff_ui, 16.0f, 1, 2, &f_title);
    if (ff_ui) {
        g_gp.CreateFont(ff_ui, 9.2f,  1, 2, &f_sub);
        g_gp.CreateFont(ff_ui, 9.6f,  1, 2, &f_sec);
        g_gp.CreateFont(ff_ui, 12.2f, 1, 2, &f_row);
        g_gp.CreateFont(ff_ui, 11.4f, 1, 2, &f_btn);
        g_gp.CreateFont(ff_ui, 8.8f,  0, 2, &f_small);
        g_gp.CreateFont(ff_ui, 8.8f,  1, 2, &f_hint);
    }
    g_gp.CreateSF(0, 0, &sf_l); if (sf_l) { g_gp.SetSFAlign(sf_l, 0); g_gp.SetSFLineAlign(sf_l, 1); }
    g_gp.CreateSF(0, 0, &sf_r); if (sf_r) { g_gp.SetSFAlign(sf_r, 2); g_gp.SetSFLineAlign(sf_r, 1); }
    g_gp.CreateSF(0, 0, &sf_c); if (sf_c) { g_gp.SetSFAlign(sf_c, 1); g_gp.SetSFLineAlign(sf_c, 1); }

    // Code Vein Obsidian, Blood-Mist Crimson & Tarnished Champagne-Gold Palette
    void *br_bg = NULL, *br_hdr = NULL, *br_ftr = NULL, *br_card = NULL, *br_card_foc = NULL;
    void *br_crimson = NULL, *br_crimson_hi = NULL, *br_crimson_dark = NULL, *br_rose = NULL;
    void *br_gold = NULL, *br_gold_dim = NULL, *br_btn = NULL, *br_btn_hi = NULL, *br_btn_dis = NULL;
    void *br_track = NULL, *br_hp_bg = NULL, *br_white = NULL, *br_muted = NULL, *br_green = NULL, *br_div = NULL;
    g_gp.CreateBrush(0xF20A090Fu, &br_bg);
    g_gp.CreateBrush(0xFA170B11u, &br_hdr);
    g_gp.CreateBrush(0xFA07060Au, &br_ftr);
    g_gp.CreateBrush(0xDF14121Cu, &br_card);
    g_gp.CreateBrush(0xEE22131Cu, &br_card_foc);
    g_gp.CreateBrush(0xF0B81D36u, &br_crimson);
    g_gp.CreateBrush(0xFFDC2C4Au, &br_crimson_hi);
    g_gp.CreateBrush(0xD85E0E1Du, &br_crimson_dark);
    g_gp.CreateBrush(0x68FFB8C6u, &br_rose);
    g_gp.CreateBrush(0xFFD6B472u, &br_gold);
    g_gp.CreateBrush(0x98A88A52u, &br_gold_dim);
    g_gp.CreateBrush(0xEC1B1926u, &br_btn);
    g_gp.CreateBrush(0xF62C2336u, &br_btn_hi);
    g_gp.CreateBrush(0xA013121Au, &br_btn_dis);
    g_gp.CreateBrush(0xF0111018u, &br_track);
    g_gp.CreateBrush(0xE81C1822u, &br_hp_bg);
    g_gp.CreateBrush(0xFFF6F2ECu, &br_white);
    g_gp.CreateBrush(0xCC9C96A8u, &br_muted);
    g_gp.CreateBrush(0xFF5CE08Au, &br_green);
    g_gp.CreateBrush(0x904C3C38u, &br_div);

    // ---- Outer Smoked-Glass Frame + Double Tarnished-Gold / Crimson Border ----
    pm_fill_rect(g, br_bg, 4, 4, PM_W - 8, PM_H - 8);
    pm_fill_rect(g, br_hdr, 4, 4, PM_W - 8, 66);
    pm_fill_rect(g, br_ftr, 4, PM_H - 34, PM_W - 8, 30);
    // Subtle crimson glow strips along header bottom and left edge
    pm_fill_rect(g, br_crimson, 4, 68, PM_W - 8, 2.5f);
    pm_fill_rect(g, br_gold_dim, 4, 70.5f, PM_W - 8, 1.0f);
    pm_draw_rect_border(g, 0xCC745C3Au, 4, 4, PM_W - 8, PM_H - 8, 1.5f);
    pm_draw_rect_border(g, 0x60C8203Cu, 8, 8, PM_W - 16, PM_H - 16, 1.0f);
    pm_draw_cv_corners(g, br_gold, 4, 4, PM_W - 8, PM_H - 8, 20.0f, 2.5f);

    // ---- Header: Blood Crystal Crest Emblem + Title + Session Status Pill ----
    pm_draw_diamond(g, br_gold, 36, 37, 15.5f, 21.5f);
    pm_draw_diamond(g, br_crimson_hi, 36, 37, 13.0f, 18.5f);
    gp_pointf_t facet[3] = { {36, 18.5f}, {36, 37}, {23, 37} };
    g_gp.FillPoly(g, br_rose, facet, 3, 0);

    WCHAR wtitle[96], wsub[96];
    if (r->multi) {
        swprintf(wtitle, 96, L"CO-OP LOBBY   (%d / %d)", r->count, r->max_p);
        swprintf(wsub, 96, r->is_host ? L"REVENANT SQUAD  \x00B7  YOU ARE HOST" : L"REVENANT SQUAD  \x00B7  CONNECTED TO HOST");
    } else {
        swprintf(wtitle, 96, L"CO-OP LOBBY   (SOLO)");
        swprintf(wsub, 96, L"SEAMLESS CO-OP  \x00B7  UP TO %d PLAYERS", r->max_p);
    }
    gp_rectf_t r_tit = { 62, 13, 470, 28 };
    if (f_title) g_gp.DrawStr(g, wtitle, -1, f_title, &r_tit, sf_l, br_white);
    gp_rectf_t r_sub = { 64, 41, 470, 20 };
    if (f_sub) g_gp.DrawStr(g, wsub, -1, f_sub, &r_sub, sf_l, br_gold);

    // Status pill badge on top-right
    const WCHAR *st_txt = !r->multi ? L"SOLO" : (r->count >= r->max_p ? L"FULL SQUAD" : (r->is_host ? L"OPEN LOBBY" : L"CONNECTED"));
    void *st_br = !r->multi ? br_muted : (r->count >= r->max_p ? br_gold : br_green);
    gp_argb_t st_bdr = !r->multi ? 0x90605B6Eu : (r->count >= r->max_p ? 0xCCD6B472u : 0xCC5CE08Au);
    pm_fill_rect(g, br_card, PM_W - 144, 21, 120, 30);
    pm_draw_rect_border(g, st_bdr, PM_W - 144, 21, 120, 30, 1.4f);
    gp_rectf_t r_st = { PM_W - 144, 21, 120, 30 };
    if (f_sub) g_gp.DrawStr(g, st_txt, -1, f_sub, &r_st, sf_c, st_br);

    // ---- Party Roster Plates (3 generous 52px cards with live HP bars!) ----
    int slots = r->multi ? r->max_p : 1;
    if (slots > 3) slots = 3;
    float ry = 82.0f;
    for (int i = 0; i < slots; i++) {
        pm_fill_rect(g, br_card, 24, ry, PM_W - 48, 52);
        pm_draw_rect_border(g, 0x88483E4Eu, 24, ry, PM_W - 48, 52, 1.2f);
        if (i < r->count) {
            const pm_player_t *pl = &r->p[i];
            pm_fill_rect(g, pl->is_host ? br_gold : br_crimson_hi, 24, ry, 5, 52);
            pm_draw_diamond(g, pl->is_host ? br_gold : br_crimson_hi, 42, ry + 26, 5.0f, 5.0f);

            char nline[96];
            snprintf(nline, sizeof nline, "%s%s", pl->name, pl->is_local ? "  (You)" : "");
            WCHAR wn[96]; emw_to_wide(nline, wn, 96);
            gp_rectf_t r_n = { 56, ry + 4, 260, 26 };
            if (f_row) g_gp.DrawStr(g, wn, -1, f_row, &r_n, sf_l, br_white);

            // Role pill + ping underneath name
            WCHAR wrole[64];
            if (!pl->is_local && pl->ping > 0)
                swprintf(wrole, 64, L"%s   \x00B7   %d ms", pl->is_host ? L"HOST" : L"GUEST", pl->ping);
            else
                swprintf(wrole, 64, L"%s", pl->is_host ? L"HOST" : L"GUEST");
            gp_rectf_t r_rl = { 56, ry + 29, 250, 18 };
            if (f_sub) g_gp.DrawStr(g, wrole, -1, f_sub, &r_rl, sf_l, pl->is_host ? br_gold : br_crimson_hi);

            // Live HP Bar + Numeric readout on the right side of the card
            float hbx = 370.0f, hbw = 286.0f;
            WCHAR whp[64];
            if (pl->state == 1) wcscpy(whp, L"DYING — NEEDS REVIVE!");
            else if (pl->state == 2) wcscpy(whp, L"SPECTATING");
            else if (pl->max_hp > 0) swprintf(whp, 64, L"HP  %d / %d", pl->hp, pl->max_hp);
            else wcscpy(whp, L"READY");
            gp_rectf_t r_ht = { hbx, ry + 6, hbw, 20 };
            if (f_sub) g_gp.DrawStr(g, whp, -1, f_sub, &r_ht, sf_r, pl->state == 1 ? br_crimson_hi : br_white);

            pm_fill_rect(g, br_hp_bg, hbx, ry + 31, hbw, 10);
            if (pl->max_hp > 0 && pl->hp > 0 && pl->state != 2) {
                float pct = (float)pl->hp / (float)pl->max_hp;
                if (pct > 1.0f) pct = 1.0f;
                pm_fill_rect(g, pct < 0.28f ? br_crimson_hi : br_crimson, hbx + 1, ry + 32, (hbw - 2) * pct, 8);
            }
            pm_draw_rect_border(g, 0x90645864u, hbx, ry + 31, hbw, 10, 1.0f);
        } else {
            pm_fill_rect(g, br_div, 24, ry, 5, 52);
            WCHAR wwait[64]; swprintf(wwait, 64, L"Slot %d   \x00B7   Waiting for Revenant...", i + 1);
            gp_rectf_t r_w = { 46, ry, 560, 52 };
            if (f_btn) g_gp.DrawStr(g, wwait, -1, f_btn, &r_w, sf_l, br_muted);
        }
        ry += 58.0f;
    }
    if (!r->multi) {
        pm_fill_rect(g, br_card, 24, ry + 4, PM_W - 48, 52);
        pm_draw_rect_border(g, 0x60483E4Eu, 24, ry + 4, PM_W - 48, 52, 1.0f);
        gp_rectf_t r_solo = { 34, ry + 4, PM_W - 68, 52 };
        if (f_small) g_gp.DrawStr(g, L"Send a Distress Signal to host up to 3 players, or Search to join your squad.\nYou can pre-select your 3P Boss & Enemy Difficulty preset below right now.", -1, f_small, &r_solo, sf_c, br_muted);
    }

    // Filigree divider above controls
    pm_draw_divider(g, br_div, br_gold, 24, 261, PM_W - 48);

    // ---- Row 0: 3P BOSS & ENEMY SCALING (Host Live Toggle) ----
    int f0 = (foc == 0);
    int d_en = r->can_diff;
    gp_rectf_t r_dlbl = { 24, 273, 460, 20 };
    if (f_sec) g_gp.DrawStr(g, f0 ? L"\x25B8  BOSS & ENEMY DIFFICULTY" : L"BOSS & ENEMY DIFFICULTY",
                            -1, f_sec, &r_dlbl, sf_l, f0 ? br_gold : br_muted);
    gp_rectf_t r_drole = { 480, 273, 196, 20 };
    if (f_small) g_gp.DrawStr(g, d_en ? L"[ \x25C4 / \x25BA ]  Host Live Control" : L"Controlled by Host",
                              -1, f_small, &r_drole, sf_r, d_en ? br_gold_dim : br_muted);

    // Btn 0: Diff Prev (<)
    void *b0bg = !d_en ? br_btn_dis : ((hov == 0 || f0) ? br_btn_hi : br_btn);
    pm_fill_rect(g, b0bg, g_pm_btn[0].x, g_pm_btn[0].y, g_pm_btn[0].w, g_pm_btn[0].h);
    pm_draw_rect_border(g, (f0 || hov == 0) ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[0].x, g_pm_btn[0].y, g_pm_btn[0].w, g_pm_btn[0].h, (f0 || hov == 0) ? 2.0f : 1.2f);
    gp_rectf_t rb0 = { g_pm_btn[0].x, g_pm_btn[0].y, g_pm_btn[0].w, g_pm_btn[0].h };
    if (f_row) g_gp.DrawStr(g, L"\x25C4", -1, f_row, &rb0, sf_c, d_en ? (f0 ? br_gold : br_white) : br_muted);

    // Btn 1: Diff Center Plate
    void *b1bg = !d_en ? br_btn_dis : ((f0 || hov == 1) ? br_card_foc : br_card);
    pm_fill_rect(g, b1bg, g_pm_btn[1].x, g_pm_btn[1].y, g_pm_btn[1].w, g_pm_btn[1].h);
    // Subtle left/right crimson markers when non-vanilla
    if (dp >= 1 && dp <= 3) {
        pm_fill_rect(g, dp == 3 ? br_crimson_hi : (dp == 2 ? br_crimson : br_gold), g_pm_btn[1].x, g_pm_btn[1].y, 5, g_pm_btn[1].h);
        pm_fill_rect(g, dp == 3 ? br_crimson_hi : (dp == 2 ? br_crimson : br_gold), g_pm_btn[1].x + g_pm_btn[1].w - 5, g_pm_btn[1].y, 5, g_pm_btn[1].h);
    }
    pm_draw_rect_border(g, (f0 || hov == 1) ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[1].x, g_pm_btn[1].y, g_pm_btn[1].w, g_pm_btn[1].h, (f0 || hov == 1) ? 2.2f : 1.2f);
    gp_rectf_t rb1a = { g_pm_btn[1].x + 8, g_pm_btn[1].y + 3, g_pm_btn[1].w - 16, 22 };
    gp_rectf_t rb1b = { g_pm_btn[1].x + 8, g_pm_btn[1].y + 24, g_pm_btn[1].w - 16, 17 };
    void *dp_col = (dp == 0) ? br_white : (dp == 1 ? br_gold : br_crimson_hi);
    if (f_btn) g_gp.DrawStr(g, g_pm_diff_name[dp], -1, f_btn, &rb1a, sf_c, d_en ? dp_col : br_muted);
    if (f_small) g_gp.DrawStr(g, g_pm_diff_desc[dp], -1, f_small, &rb1b, sf_c, br_muted);

    // Btn 2: Diff Next (>)
    void *b2bg = !d_en ? br_btn_dis : ((hov == 2 || f0) ? br_btn_hi : br_btn);
    pm_fill_rect(g, b2bg, g_pm_btn[2].x, g_pm_btn[2].y, g_pm_btn[2].w, g_pm_btn[2].h);
    pm_draw_rect_border(g, (f0 || hov == 2) ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[2].x, g_pm_btn[2].y, g_pm_btn[2].w, g_pm_btn[2].h, (f0 || hov == 2) ? 2.0f : 1.2f);
    gp_rectf_t rb2 = { g_pm_btn[2].x, g_pm_btn[2].y, g_pm_btn[2].w, g_pm_btn[2].h };
    if (f_row) g_gp.DrawStr(g, L"\x25BA", -1, f_row, &rb2, sf_c, d_en ? (f0 ? br_gold : br_white) : br_muted);

    // ---- Row 1: AUDIO VOLUME ----
    int f1 = (foc == 1);
    gp_rectf_t r_vlbl = { 24, 351, 340, 20 };
    if (f_sec) g_gp.DrawStr(g, f1 ? L"\x25B8  AUDIO VOLUME" : L"AUDIO VOLUME", -1, f_sec, &r_vlbl, sf_l, f1 ? br_gold : br_muted);
    gp_rectf_t r_vh = { 420, 351, 256, 20 };
    if (f_small) g_gp.DrawStr(g, L"[ \x25C4 / \x25BA ]  or  [ LB / RB ]  or  Drag", -1, f_small, &r_vh, sf_r, br_gold_dim);

    // Btn 3: Vol -
    pm_fill_rect(g, (hov == 3 || f1) ? br_btn_hi : br_btn, g_pm_btn[3].x, g_pm_btn[3].y, g_pm_btn[3].w, g_pm_btn[3].h);
    pm_draw_rect_border(g, (f1 || hov == 3) ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[3].x, g_pm_btn[3].y, g_pm_btn[3].w, g_pm_btn[3].h, (f1 || hov == 3) ? 2.0f : 1.2f);
    gp_rectf_t rb3 = { g_pm_btn[3].x, g_pm_btn[3].y, g_pm_btn[3].w, g_pm_btn[3].h };
    if (f_title) g_gp.DrawStr(g, L"-", -1, f_title, &rb3, sf_c, f1 ? br_gold : br_white);

    // Btn 4: Vol Slider Bar
    pm_fill_rect(g, br_track, g_pm_btn[4].x, g_pm_btn[4].y, g_pm_btn[4].w, g_pm_btn[4].h);
    if (vol > 0) {
        float fw = (g_pm_btn[4].w - 6.0f) * ((float)vol / 100.0f);
        pm_fill_rect(g, (hov == 4 || f1) ? br_crimson_hi : br_crimson, g_pm_btn[4].x + 3, g_pm_btn[4].y + 3, fw, g_pm_btn[4].h - 6);
        pm_fill_rect(g, br_gold, g_pm_btn[4].x + 3 + fw - 3.0f, g_pm_btn[4].y + 2, 3.0f, g_pm_btn[4].h - 4);
    }
    pm_draw_rect_border(g, (f1 || hov == 4) ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[4].x, g_pm_btn[4].y, g_pm_btn[4].w, g_pm_btn[4].h, (f1 || hov == 4) ? 2.2f : 1.2f);
    WCHAR wvol[32]; swprintf(wvol, 32, vol == 0 ? L"MUTED  (0%%)" : L"%d%%", vol);
    gp_rectf_t rb4 = { g_pm_btn[4].x, g_pm_btn[4].y, g_pm_btn[4].w, g_pm_btn[4].h };
    if (f_btn) g_gp.DrawStr(g, wvol, -1, f_btn, &rb4, sf_c, br_white);

    // Btn 5: Vol +
    pm_fill_rect(g, (hov == 5 || f1) ? br_btn_hi : br_btn, g_pm_btn[5].x, g_pm_btn[5].y, g_pm_btn[5].w, g_pm_btn[5].h);
    pm_draw_rect_border(g, (f1 || hov == 5) ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[5].x, g_pm_btn[5].y, g_pm_btn[5].w, g_pm_btn[5].h, (f1 || hov == 5) ? 2.0f : 1.2f);
    gp_rectf_t rb5 = { g_pm_btn[5].x, g_pm_btn[5].y, g_pm_btn[5].w, g_pm_btn[5].h };
    if (f_title) g_gp.DrawStr(g, L"+", -1, f_title, &rb5, sf_c, f1 ? br_gold : br_white);

    // Btn 6: Mute / Unmute [X]
    pm_fill_rect(g, hov == 6 ? br_btn_hi : br_btn, g_pm_btn[6].x, g_pm_btn[6].y, g_pm_btn[6].w, g_pm_btn[6].h);
    pm_draw_rect_border(g, hov == 6 ? 0xFFD6B472u : 0x90584B5Au, g_pm_btn[6].x, g_pm_btn[6].y, g_pm_btn[6].w, g_pm_btn[6].h, hov == 6 ? 2.0f : 1.2f);
    gp_rectf_t rb6 = { g_pm_btn[6].x, g_pm_btn[6].y, g_pm_btn[6].w, g_pm_btn[6].h };
    if (f_btn) g_gp.DrawStr(g, vol == 0 ? L"UNMUTE [X]" : L"MUTE [X]", -1, f_btn, &rb6, sf_c, vol == 0 ? br_gold : br_white);

    // ---- Row 2: SUMMON ALL GUESTS BEHIND ME (Full-width primary crimson bar) ----
    int f2 = (foc == 2);
    int sum_on = r->can_summon;
    void *b7bg = !sum_on ? br_btn_dis : ((hov == 7 || f2) ? br_crimson_hi : br_crimson);
    pm_fill_rect(g, b7bg, g_pm_btn[7].x, g_pm_btn[7].y, g_pm_btn[7].w, g_pm_btn[7].h);
    if (sum_on && !f2 && hov != 7) pm_fill_rect(g, br_crimson_dark, g_pm_btn[7].x, g_pm_btn[7].y + g_pm_btn[7].h - 6, g_pm_btn[7].w, 6);
    pm_draw_rect_border(g, (f2 || hov == 7) ? 0xFFFFE09Eu : (sum_on ? 0xCCD6B472u : 0x60423B4Cu),
                        g_pm_btn[7].x, g_pm_btn[7].y, g_pm_btn[7].w, g_pm_btn[7].h, (f2 || hov == 7) ? 2.6f : 1.3f);
    gp_rectf_t rb7 = { g_pm_btn[7].x, g_pm_btn[7].y, g_pm_btn[7].w, g_pm_btn[7].h };
    const WCHAR *sum_lbl = !sum_on ? L"SUMMON ALL GUESTS BEHIND ME   (Host with Guests)"
                                   : (f2 ? L"\x25B8   SUMMON ALL GUESTS BEHIND ME   \x25C2" : L"SUMMON ALL GUESTS BEHIND ME");
    if (f_btn) g_gp.DrawStr(g, sum_lbl, -1, f_btn, &rb7, sf_c, sum_on ? br_white : br_muted);

    // ---- Row 3 & 4: UNSTUCK (F8)  |  CLOSE MENU [B] ----
    int f3 = (foc == 3), f4 = (foc == 4);
    int uns_on = r->multi;
    void *b8bg = !uns_on ? br_btn_dis : ((hov == 8 || f3) ? br_card_foc : br_btn);
    pm_fill_rect(g, b8bg, g_pm_btn[8].x, g_pm_btn[8].y, g_pm_btn[8].w, g_pm_btn[8].h);
    pm_draw_rect_border(g, (f3 || hov == 8) ? 0xFFD6B472u : 0x90584B5Au,
                        g_pm_btn[8].x, g_pm_btn[8].y, g_pm_btn[8].w, g_pm_btn[8].h, (f3 || hov == 8) ? 2.4f : 1.2f);
    gp_rectf_t rb8 = { g_pm_btn[8].x, g_pm_btn[8].y, g_pm_btn[8].w, g_pm_btn[8].h };
    if (f_btn) g_gp.DrawStr(g, f3 ? L"\x25B8  UNSTUCK  (F8)  \x25C2" : L"UNSTUCK  (F8)", -1, f_btn, &rb8, sf_c, uns_on ? br_white : br_muted);

    void *b9bg = (hov == 9 || f4) ? br_card_foc : br_btn;
    pm_fill_rect(g, b9bg, g_pm_btn[9].x, g_pm_btn[9].y, g_pm_btn[9].w, g_pm_btn[9].h);
    pm_draw_rect_border(g, (f4 || hov == 9) ? 0xFFD6B472u : 0x90584B5Au,
                        g_pm_btn[9].x, g_pm_btn[9].y, g_pm_btn[9].w, g_pm_btn[9].h, (f4 || hov == 9) ? 2.4f : 1.2f);
    gp_rectf_t rb9 = { g_pm_btn[9].x, g_pm_btn[9].y, g_pm_btn[9].w, g_pm_btn[9].h };
    if (f_btn) g_gp.DrawStr(g, f4 ? L"\x25B8  CLOSE MENU  [B]  \x25C2" : L"CLOSE MENU  [B]", -1, f_btn, &rb9, sf_c, br_white);

    // ---- Code Vein Bottom Control-Prompt Strip ----
    pm_fill_rect(g, br_div, 4, PM_H - 34, PM_W - 8, 1.0f);
    gp_rectf_t r_ft = { 16, PM_H - 33, PM_W - 32, 28 };
    if (f_hint) g_gp.DrawStr(g, L"[\x25B2\x25BC] Navigate    [\x25C4\x25BA] Adjust    [A] Select    [X] Mute    [B / F10 / LB+\x25B2] Close", -1, f_hint, &r_ft, sf_c, br_gold);

    // Cleanup GDI+ objects
    void *brs[] = { br_bg, br_hdr, br_ftr, br_card, br_card_foc, br_crimson, br_crimson_hi, br_crimson_dark,
                    br_rose, br_gold, br_gold_dim, br_btn, br_btn_hi, br_btn_dis, br_track, br_hp_bg,
                    br_white, br_muted, br_green, br_div };
    for (size_t i = 0; i < sizeof(brs)/sizeof(brs[0]); i++) if (brs[i]) g_gp.DelBrush(brs[i]);
    if (sf_l) g_gp.DelSF(sf_l);
    if (sf_r) g_gp.DelSF(sf_r);
    if (sf_c) g_gp.DelSF(sf_c);
    void *fnts[] = { f_title, f_sub, f_sec, f_row, f_btn, f_small, f_hint };
    for (size_t i = 0; i < sizeof(fnts)/sizeof(fnts[0]); i++) if (fnts[i]) g_gp.DelFont(fnts[i]);
    if (ff_serif) g_gp.DelFF(ff_serif);
    if (ff_ui) g_gp.DelFF(ff_ui);
    g_gp.DelGfx(g);
}

static void pm_step_diff(int delta) {
    pm_roster_t r; pm_read_roster(&r);
    if (!r.can_diff) return;
    int cur = r.diff_preset;
    int next;
    if (cur >= 4) next = (delta > 0) ? 1 : 0;
    else next = (cur + delta + 4) % 4;
    InterlockedExchange(&g_pm_diff_override, next);
    g_pm_diff_override_until = GetTickCount64() + 1800;
    char cmd[32];
    snprintf(cmd, sizeof cmd, "diff %d", next);
    pm_write_action(cmd);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_activate_btn(int btn_idx, int click_x) {
    if (btn_idx == 0) {
        pm_step_diff(-1);
    } else if (btn_idx == 1 || btn_idx == 2) {
        pm_step_diff(+1);
    } else if (btn_idx == 3) {
        int cur = (int)g_em_volume;
        em_audio_set_volume(cur >= 5 ? cur - 5 : 0, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 4) {
        float frac = ((float)click_x - g_pm_btn[4].x) / g_pm_btn[4].w;
        if (frac < 0.0f) frac = 0.0f; if (frac > 1.0f) frac = 1.0f;
        int nv = (int)(frac * 20.0f + 0.5f) * 5;
        em_audio_set_volume(nv, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 5) {
        int cur = (int)g_em_volume;
        em_audio_set_volume(cur <= 95 ? cur + 5 : 100, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 6) {
        int cur = (int)g_em_volume;
        if (cur > 0) { g_pm_muted_prev = cur; em_audio_set_volume(0, 1); }
        else em_audio_set_volume(g_pm_muted_prev > 0 ? g_pm_muted_prev : 25, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 7) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.can_summon) {
            pm_write_action("summon");
            coop_menu_set_grace(220);
            InterlockedExchange(&g_pm_open, 0);
        }
    } else if (btn_idx == 8) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.multi) {
            pm_write_action("unstuck");
            coop_menu_set_grace(220);
            InterlockedExchange(&g_pm_open, 0);
        }
    } else if (btn_idx == 9) {
        coop_menu_set_grace(220);
        InterlockedExchange(&g_pm_open, 0);
    }
}

static LRESULT CALLBACK pm_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_MOUSEMOVE) {
        int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        int h = -1;
        for (int i = 0; i < PM_BTN_COUNT; i++) if (pm_pt_in(&g_pm_btn[i], x, y)) { h = i; break; }
        if (h != (int)g_pm_hover) {
            InterlockedExchange(&g_pm_hover, h);
            // Sync focus row with hovered section for unified mouse + controller feel
            if (h >= 0 && h <= 2) InterlockedExchange(&g_pm_focus, 0);
            else if (h >= 3 && h <= 6) InterlockedExchange(&g_pm_focus, 1);
            else if (h == 7) InterlockedExchange(&g_pm_focus, 2);
            else if (h == 8) InterlockedExchange(&g_pm_focus, 3);
            else if (h == 9) InterlockedExchange(&g_pm_focus, 4);
            InterlockedExchange(&g_pm_dirty, 1);
        }
        if ((wp & MK_LBUTTON) && h == 4) pm_activate_btn(4, x);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) {
        int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        for (int i = 0; i < PM_BTN_COUNT; i++) {
            if (pm_pt_in(&g_pm_btn[i], x, y)) { pm_activate_btn(i, x); break; }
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
        0, 0, PM_W, PM_H, NULL, NULL, wc.hInstance, NULL);
    if (!hw) { logf_("party menu: CreateWindowExW failed (%lu)", GetLastError()); return 0; }

    HDC scrdc = GetDC(NULL);
    HDC memdc = CreateCompatibleDC(scrdc);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = PM_W;
    bi.bmiHeader.biHeight = -PM_H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP hbm = CreateDIBSection(memdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    HGDIOBJ oldbm = SelectObject(memdc, hbm);

    logf_("party menu: Code Vein F10 overlay ready (%dx%d)", PM_W, PM_H);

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
            if (ghw && GetWindowRect(ghw, &gr)) {
                int wx = (gr.left + gr.right) / 2 - PM_W / 2;
                int wy = (gr.top + gr.bottom) / 2 - PM_H / 2;
                InterlockedExchange(&g_pm_win_x, wx);
                InterlockedExchange(&g_pm_win_y, wy);
            }
            InterlockedExchange(&g_pm_hover, -1);
            InterlockedExchange(&g_pm_dirty, 1);
            ShowWindow(hw, SW_SHOWNOACTIVATE);
            SetWindowPos(hw, HWND_TOPMOST, (int)g_pm_win_x, (int)g_pm_win_y, PM_W, PM_H, SWP_NOACTIVATE | SWP_SHOWWINDOW);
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
        if (shown && (InterlockedExchange(&g_pm_dirty, 0) || now - last_refresh >= 650)) {
            last_refresh = now;
            pm_roster_t r;
            pm_read_roster(&r);
            pm_render(memdc, &r);
            POINT ptDst = { (int)g_pm_win_x, (int)g_pm_win_y };
            POINT ptSrc = { 0, 0 };
            SIZE sz = { PM_W, PM_H };
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            UpdateLayeredWindow(hw, scrdc, &ptDst, &sz, memdc, &ptSrc, 0, &bf, ULW_ALPHA);
        }
        Sleep(shown ? 16 : 35);
    }
    SelectObject(memdc, oldbm);
    DeleteObject(hbm);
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

// Controller-first + Keyboard navigation with smooth hold-to-repeat on D-Pad & Left Stick!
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

    // Bit 0: Up, Bit 1: Down, Bit 2: Left, Bit 3: Right, Bit 4: Confirm (A/Enter), Bit 5: Close (B/Esc), Bit 6: Mute (X/M), Bit 7: LB/Vol-, Bit 8: RB/Vol+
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

    // Smooth hold-to-repeat on directional bits (Up/Down/Left/Right/LB/RB) after 320ms initial delay, every 135ms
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
    if (rise & (1u << 6)) { pm_activate_btn(6, 0); return; }
    if (rise & (1u << 7)) { pm_activate_btn(3, 0); return; }
    if (rise & (1u << 8)) { pm_activate_btn(5, 0); return; }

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
        else if (foc == 1) pm_activate_btn(3, 0);
        else if (foc == 4) { InterlockedExchange(&g_pm_focus, 3); InterlockedExchange(&g_pm_dirty, 1); }
    } else if (rise & (1u << 3)) {
        if (foc == 0) pm_step_diff(+1);
        else if (foc == 1) pm_activate_btn(5, 0);
        else if (foc == 3) { InterlockedExchange(&g_pm_focus, 4); InterlockedExchange(&g_pm_dirty, 1); }
    } else if (rise & (1u << 4)) {
        if (foc == 0) pm_step_diff(+1);
        else if (foc == 1) pm_activate_btn(6, 0);
        else if (foc == 2) pm_activate_btn(7, 0);
        else if (foc == 3) pm_activate_btn(8, 0);
        else if (foc == 4) pm_activate_btn(9, 0);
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
