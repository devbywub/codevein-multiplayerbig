// coop_partymenu.h — Native Interactive F10 Co-op Lobby Overlay (Mouse + Keyboard + Gamepad)
// Clean Code Vein obsidian & crimson UI using GDI+ layered window (gp_init() from coop_wheel.h).
// Zero UE4 dialog popups, zero focus steal. Supports clickable buttons, volume slider, Summon All, Unstuck, and Gamepad nav!
#pragma once

#define PM_W 540
#define PM_H 416
#define PM_MAX_P 4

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
    pm_player_t p[PM_MAX_P];
} pm_roster_t;

static volatile LONG g_pm_open = 0;
static volatile LONG g_pm_dirty = 1;
static volatile LONG g_pm_focus = 0; // 0 = Volume row, 1 = Summon All, 2 = Unstuck, 3 = Close
static volatile LONG g_pm_hover = -1; // -1 none, 0 Vol-, 1 VolBar, 2 Vol+, 3 Mute, 4 Summon, 5 Unstuck, 6 Close
static volatile LONG g_pm_thread_started = 0;
static volatile HWND g_pm_game_hwnd = NULL;
static volatile LONG g_pm_win_x = 690;
static volatile LONG g_pm_win_y = 330;
static int g_pm_muted_prev = 25;

// Button hitboxes in overlay-local coordinates (shared between renderer and mouse hit-tester)
typedef struct { float x, y, w, h; } pm_rect_t;
static const pm_rect_t g_pm_btn[7] = {
    {  22, 260,  36, 32 }, // 0: Vol -
    {  64, 260, 290, 32 }, // 1: Vol Slider bar
    { 360, 260,  36, 32 }, // 2: Vol +
    { 408, 260, 110, 32 }, // 3: Mute / Unmute
    {  22, 312, 240, 38 }, // 4: Summon All Behind Me
    { 274, 312, 122, 38 }, // 5: Unstuck (F8)
    { 408, 312, 110, 38 }, // 6: Close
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
    sscanf(hdr, "%d|%d|%d|%d|%d", &r->multi, &r->is_host, &r->count, &r->max_p, &r->can_summon);
    if (r->max_p < 2 || r->max_p > 4) r->max_p = 3;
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

    void *ff = NULL, *f_title = NULL, *f_sub = NULL, *f_row = NULL, *f_btn = NULL, *f_hint = NULL;
    void *sf_l = NULL, *sf_r = NULL, *sf_c = NULL;
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff) != 0) g_gp.CreateFF(L"Arial", NULL, &ff);
    if (ff) {
        g_gp.CreateFont(ff, 13.5f, 1, 2, &f_title);
        g_gp.CreateFont(ff, 9.0f,  1, 2, &f_sub);
        g_gp.CreateFont(ff, 10.5f, 1, 2, &f_row);
        g_gp.CreateFont(ff, 10.0f, 1, 2, &f_btn);
        g_gp.CreateFont(ff, 8.2f,  0, 2, &f_hint);
    }
    g_gp.CreateSF(0, 0, &sf_l); if (sf_l) { g_gp.SetSFAlign(sf_l, 0); g_gp.SetSFLineAlign(sf_l, 1); }
    g_gp.CreateSF(0, 0, &sf_r); if (sf_r) { g_gp.SetSFAlign(sf_r, 2); g_gp.SetSFLineAlign(sf_r, 1); }
    g_gp.CreateSF(0, 0, &sf_c); if (sf_c) { g_gp.SetSFAlign(sf_c, 1); g_gp.SetSFLineAlign(sf_c, 1); }

    void *br_bg = NULL, *br_hdr = NULL, *br_card = NULL, *br_crimson = NULL, *br_crimson_hi = NULL;
    void *br_btn = NULL, *br_btn_hi = NULL, *br_btn_dis = NULL, *br_track = NULL;
    void *br_white = NULL, *br_muted = NULL, *br_gold = NULL, *br_green = NULL, *br_cyan = NULL;
    g_gp.CreateBrush(0xEE0E101Au, &br_bg);
    g_gp.CreateBrush(0xF51A101Au, &br_hdr);
    g_gp.CreateBrush(0xD8171A28u, &br_card);
    g_gp.CreateBrush(0xF0C4243Cu, &br_crimson);
    g_gp.CreateBrush(0xFFE03A54u, &br_crimson_hi);
    g_gp.CreateBrush(0xE823283Au, &br_btn);
    g_gp.CreateBrush(0xF2343D56u, &br_btn_hi);
    g_gp.CreateBrush(0xA81A1D28u, &br_btn_dis);
    g_gp.CreateBrush(0xE81B1E2Cu, &br_track);
    g_gp.CreateBrush(0xFFF2F4FFu, &br_white);
    g_gp.CreateBrush(0xC89AA3BCu, &br_muted);
    g_gp.CreateBrush(0xFFF2C94Cu, &br_gold);
    g_gp.CreateBrush(0xFF4AD27Eu, &br_green);
    g_gp.CreateBrush(0xFF5AD8FFu, &br_cyan);

    // Main panel background + border
    pm_fill_rect(g, br_bg, 2, 2, PM_W - 4, PM_H - 4);
    pm_fill_rect(g, br_hdr, 2, 2, PM_W - 4, 58);
    pm_fill_rect(g, br_crimson, 2, 58, PM_W - 4, 3);
    pm_draw_rect_border(g, 0xCC56607Cu, 2, 2, PM_W - 4, PM_H - 4, 1.5f);

    // Blood diamond icon in header
    gp_pointf_t dia[4] = { {28, 16}, {38, 30}, {28, 44}, {18, 30} };
    g_gp.FillPoly(g, br_crimson_hi, dia, 4, 0);

    // Header Title + Status Badge
    WCHAR wtitle[96];
    if (r->multi) swprintf(wtitle, 96, L"SEAMLESS CO-OP LOBBY  (%d / %d)", r->count, r->max_p);
    else swprintf(wtitle, 96, L"SEAMLESS CO-OP  (SOLO  -  MAX %dP)", r->max_p);
    gp_rectf_t r_tit = { 48, 12, 355, 36 };
    if (f_title) g_gp.DrawStr(g, wtitle, -1, f_title, &r_tit, sf_l, br_white);

    const WCHAR *st_txt = !r->multi ? L"SOLO" : (r->count >= r->max_p ? L"FULL" : (r->is_host ? L"OPEN" : L"CONNECTED"));
    void *st_br = !r->multi ? br_muted : (r->count >= r->max_p ? br_gold : br_green);
    pm_fill_rect(g, br_card, PM_W - 118, 17, 96, 26);
    pm_draw_rect_border(g, r->multi ? 0xAA4AD27Eu : 0x8066708Au, PM_W - 118, 17, 96, 26, 1.2f);
    gp_rectf_t r_st = { PM_W - 118, 17, 96, 26 };
    if (f_sub) g_gp.DrawStr(g, st_txt, -1, f_sub, &r_st, sf_c, st_br);

    // Player Roster Cards (up to max_p slots, max 3-4 compact cards)
    int slots = r->multi ? r->max_p : 1;
    if (slots > 3) slots = 3;
    float ry = 74.0f;
    for (int i = 0; i < slots; i++) {
        pm_fill_rect(g, br_card, 22, ry, PM_W - 44, 42);
        pm_draw_rect_border(g, 0x80384058u, 22, ry, PM_W - 44, 42, 1.0f);
        if (i < r->count) {
            const pm_player_t *pl = &r->p[i];
            pm_fill_rect(g, pl->is_host ? br_gold : br_crimson_hi, 22, ry, 4, 42);
            char nline[96];
            snprintf(nline, sizeof nline, "%d. %s%s", i + 1, pl->name, pl->is_local ? "  (You)" : "");
            WCHAR wn[96]; emw_to_wide(nline, wn, 96);
            gp_rectf_t r_n = { 34, ry, 230, 42 };
            if (f_row) g_gp.DrawStr(g, wn, -1, f_row, &r_n, sf_l, br_white);

            const WCHAR *tag = pl->is_host ? L"[HOST]" : L"[GUEST]";
            gp_rectf_t r_t = { 265, ry, 72, 42 };
            if (f_sub) g_gp.DrawStr(g, tag, -1, f_sub, &r_t, sf_c, pl->is_host ? br_gold : br_crimson_hi);

            WCHAR whp[64];
            if (pl->state == 1) wcscpy(whp, L"DYING!");
            else if (pl->state == 2) wcscpy(whp, L"SPECTATING");
            else if (pl->max_hp > 0) {
                if (!pl->is_local && pl->ping > 0) swprintf(whp, 64, L"HP %d/%d  (%dms)", pl->hp, pl->max_hp, pl->ping);
                else swprintf(whp, 64, L"HP %d/%d", pl->hp, pl->max_hp);
            } else wcscpy(whp, L"Ready");
            gp_rectf_t r_h = { 340, ry, 168, 42 };
            if (f_sub) g_gp.DrawStr(g, whp, -1, f_sub, &r_h, sf_r, pl->state == 1 ? br_crimson_hi : br_muted);
        } else {
            WCHAR wwait[64]; swprintf(wwait, 64, L"%d.  < Waiting for player... >", i + 1);
            gp_rectf_t r_w = { 34, ry, 450, 42 };
            if (f_sub) g_gp.DrawStr(g, wwait, -1, f_sub, &r_w, sf_l, br_muted);
        }
        ry += 48.0f;
    }
    if (!r->multi) {
        gp_rectf_t r_solo = { 26, ry + 8, PM_W - 52, 34 };
        if (f_hint) g_gp.DrawStr(g, L"Send a Distress Signal to host, or Search to join your squad.", -1, f_hint, &r_solo, sf_c, br_muted);
    }

    // Divider line
    pm_fill_rect(g, br_track, 22, 226, PM_W - 44, 2);

    // ---- Row 0: Audio Volume Section ----
    gp_rectf_t r_vlbl = { 22, 234, 250, 22 };
    if (f_sub) g_gp.DrawStr(g, foc == 0 ? L">> AUDIO VOLUME" : L"AUDIO VOLUME", -1, f_sub, &r_vlbl, sf_l, foc == 0 ? br_cyan : br_muted);

    // Vol - button (btn 0)
    pm_fill_rect(g, hov == 0 ? br_btn_hi : br_btn, g_pm_btn[0].x, g_pm_btn[0].y, g_pm_btn[0].w, g_pm_btn[0].h);
    pm_draw_rect_border(g, (hov == 0 || foc == 0) ? 0xDD5AD8FFu : 0x9048526Cu, g_pm_btn[0].x, g_pm_btn[0].y, g_pm_btn[0].w, g_pm_btn[0].h, 1.4f);
    gp_rectf_t rb0 = { g_pm_btn[0].x, g_pm_btn[0].y, g_pm_btn[0].w, g_pm_btn[0].h };
    if (f_title) g_gp.DrawStr(g, L"-", -1, f_title, &rb0, sf_c, br_white);

    // Vol slider bar (btn 1)
    pm_fill_rect(g, br_track, g_pm_btn[1].x, g_pm_btn[1].y, g_pm_btn[1].w, g_pm_btn[1].h);
    if (vol > 0) {
        float fw = (g_pm_btn[1].w - 4.0f) * ((float)vol / 100.0f);
        pm_fill_rect(g, (hov == 1 || foc == 0) ? br_crimson_hi : br_crimson, g_pm_btn[1].x + 2, g_pm_btn[1].y + 2, fw, g_pm_btn[1].h - 4);
    }
    pm_draw_rect_border(g, (hov == 1 || foc == 0) ? 0xDD5AD8FFu : 0x9048526Cu, g_pm_btn[1].x, g_pm_btn[1].y, g_pm_btn[1].w, g_pm_btn[1].h, 1.4f);
    WCHAR wvol[32]; swprintf(wvol, 32, vol == 0 ? L"MUTED (0%%)" : L"%d%%", vol);
    gp_rectf_t rb1 = { g_pm_btn[1].x, g_pm_btn[1].y, g_pm_btn[1].w, g_pm_btn[1].h };
    if (f_btn) g_gp.DrawStr(g, wvol, -1, f_btn, &rb1, sf_c, br_white);

    // Vol + button (btn 2)
    pm_fill_rect(g, hov == 2 ? br_btn_hi : br_btn, g_pm_btn[2].x, g_pm_btn[2].y, g_pm_btn[2].w, g_pm_btn[2].h);
    pm_draw_rect_border(g, (hov == 2 || foc == 0) ? 0xDD5AD8FFu : 0x9048526Cu, g_pm_btn[2].x, g_pm_btn[2].y, g_pm_btn[2].w, g_pm_btn[2].h, 1.4f);
    gp_rectf_t rb2 = { g_pm_btn[2].x, g_pm_btn[2].y, g_pm_btn[2].w, g_pm_btn[2].h };
    if (f_title) g_gp.DrawStr(g, L"+", -1, f_title, &rb2, sf_c, br_white);

    // Mute button (btn 3)
    pm_fill_rect(g, hov == 3 ? br_btn_hi : br_btn, g_pm_btn[3].x, g_pm_btn[3].y, g_pm_btn[3].w, g_pm_btn[3].h);
    pm_draw_rect_border(g, hov == 3 ? 0xDD5AD8FFu : 0x9048526Cu, g_pm_btn[3].x, g_pm_btn[3].y, g_pm_btn[3].w, g_pm_btn[3].h, 1.4f);
    gp_rectf_t rb3 = { g_pm_btn[3].x, g_pm_btn[3].y, g_pm_btn[3].w, g_pm_btn[3].h };
    if (f_btn) g_gp.DrawStr(g, vol == 0 ? L"Unmute [X]" : L"Mute [X]", -1, f_btn, &rb3, sf_c, vol == 0 ? br_gold : br_white);

    // ---- Action Buttons Row (Summon All / Unstuck / Close) ----
    // Btn 4: Summon All (focus 1)
    int sum_on = r->can_summon;
    void *b4bg = !sum_on ? br_btn_dis : ((hov == 4 || foc == 1) ? br_crimson_hi : br_crimson);
    pm_fill_rect(g, b4bg, g_pm_btn[4].x, g_pm_btn[4].y, g_pm_btn[4].w, g_pm_btn[4].h);
    pm_draw_rect_border(g, (foc == 1 || hov == 4) ? 0xFF9AF4FFu : (sum_on ? 0xCCE85A74u : 0x60384054u),
                        g_pm_btn[4].x, g_pm_btn[4].y, g_pm_btn[4].w, g_pm_btn[4].h, (foc == 1 || hov == 4) ? 2.2f : 1.2f);
    gp_rectf_t rb4 = { g_pm_btn[4].x, g_pm_btn[4].y, g_pm_btn[4].w, g_pm_btn[4].h };
    if (f_btn) g_gp.DrawStr(g, foc == 1 ? L">> Summon All Guests" : L"Summon All Guests", -1, f_btn, &rb4, sf_c, sum_on ? br_white : br_muted);

    // Btn 5: Unstuck (focus 2)
    int uns_on = r->multi;
    void *b5bg = !uns_on ? br_btn_dis : ((hov == 5 || foc == 2) ? br_btn_hi : br_btn);
    pm_fill_rect(g, b5bg, g_pm_btn[5].x, g_pm_btn[5].y, g_pm_btn[5].w, g_pm_btn[5].h);
    pm_draw_rect_border(g, (foc == 2 || hov == 5) ? 0xFF9AF4FFu : 0x9048526Cu,
                        g_pm_btn[5].x, g_pm_btn[5].y, g_pm_btn[5].w, g_pm_btn[5].h, (foc == 2 || hov == 5) ? 2.2f : 1.2f);
    gp_rectf_t rb5 = { g_pm_btn[5].x, g_pm_btn[5].y, g_pm_btn[5].w, g_pm_btn[5].h };
    if (f_btn) g_gp.DrawStr(g, foc == 2 ? L">> Unstuck" : L"Unstuck", -1, f_btn, &rb5, sf_c, uns_on ? br_white : br_muted);

    // Btn 6: Close (focus 3)
    void *b6bg = (hov == 6 || foc == 3) ? br_btn_hi : br_btn;
    pm_fill_rect(g, b6bg, g_pm_btn[6].x, g_pm_btn[6].y, g_pm_btn[6].w, g_pm_btn[6].h);
    pm_draw_rect_border(g, (foc == 3 || hov == 6) ? 0xFF9AF4FFu : 0x9048526Cu,
                        g_pm_btn[6].x, g_pm_btn[6].y, g_pm_btn[6].w, g_pm_btn[6].h, (foc == 3 || hov == 6) ? 2.2f : 1.2f);
    gp_rectf_t rb6 = { g_pm_btn[6].x, g_pm_btn[6].y, g_pm_btn[6].w, g_pm_btn[6].h };
    if (f_btn) g_gp.DrawStr(g, foc == 3 ? L">> Close [B]" : L"Close [B]", -1, f_btn, &rb6, sf_c, br_white);

    // Footer Control Hints
    gp_rectf_t r_ft = { 18, 362, PM_W - 36, 42 };
    if (f_hint) g_gp.DrawStr(g, L"Mouse Click  or  D-Pad / Stick + [A]   |   LB / RB or - / + : Volume\nOpen / Close:  F10  (Keyboard)   or   LB + D-Pad Up  (Controller)", -1, f_hint, &r_ft, sf_c, br_muted);

    if (br_bg) g_gp.DelBrush(br_bg);
    if (br_hdr) g_gp.DelBrush(br_hdr);
    if (br_card) g_gp.DelBrush(br_card);
    if (br_crimson) g_gp.DelBrush(br_crimson);
    if (br_crimson_hi) g_gp.DelBrush(br_crimson_hi);
    if (br_btn) g_gp.DelBrush(br_btn);
    if (br_btn_hi) g_gp.DelBrush(br_btn_hi);
    if (br_btn_dis) g_gp.DelBrush(br_btn_dis);
    if (br_track) g_gp.DelBrush(br_track);
    if (br_white) g_gp.DelBrush(br_white);
    if (br_muted) g_gp.DelBrush(br_muted);
    if (br_gold) g_gp.DelBrush(br_gold);
    if (br_green) g_gp.DelBrush(br_green);
    if (br_cyan) g_gp.DelBrush(br_cyan);
    if (sf_l) g_gp.DelSF(sf_l);
    if (sf_r) g_gp.DelSF(sf_r);
    if (sf_c) g_gp.DelSF(sf_c);
    if (f_title) g_gp.DelFont(f_title);
    if (f_sub) g_gp.DelFont(f_sub);
    if (f_row) g_gp.DelFont(f_row);
    if (f_btn) g_gp.DelFont(f_btn);
    if (f_hint) g_gp.DelFont(f_hint);
    if (ff) g_gp.DelFF(ff);
    g_gp.DelGfx(g);
}

static void pm_activate_btn(int btn_idx, int click_x) {
    if (btn_idx == 0) {
        int cur = (int)g_em_volume;
        em_audio_set_volume(cur >= 10 ? cur - 10 : 0, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 1) {
        float frac = ((float)click_x - g_pm_btn[1].x) / g_pm_btn[1].w;
        if (frac < 0.0f) frac = 0.0f; if (frac > 1.0f) frac = 1.0f;
        int nv = (int)(frac * 20.0f + 0.5f) * 5; // snap cleanly to 5% steps
        em_audio_set_volume(nv, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 2) {
        int cur = (int)g_em_volume;
        em_audio_set_volume(cur <= 90 ? cur + 10 : 100, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 3) {
        int cur = (int)g_em_volume;
        if (cur > 0) { g_pm_muted_prev = cur; em_audio_set_volume(0, 1); }
        else em_audio_set_volume(g_pm_muted_prev > 0 ? g_pm_muted_prev : 25, 1);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (btn_idx == 4) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.can_summon) {
            pm_write_action("summon");
            coop_menu_set_grace(200);
            InterlockedExchange(&g_pm_open, 0);
        }
    } else if (btn_idx == 5) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.multi) {
            pm_write_action("unstuck");
            coop_menu_set_grace(200);
            InterlockedExchange(&g_pm_open, 0);
        }
    } else if (btn_idx == 6) {
        coop_menu_set_grace(200);
        InterlockedExchange(&g_pm_open, 0);
    }
}

static LRESULT CALLBACK pm_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_MOUSEMOVE) {
        int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        int h = -1;
        for (int i = 0; i < 7; i++) if (pm_pt_in(&g_pm_btn[i], x, y)) { h = i; break; }
        if (h != (int)g_pm_hover) { InterlockedExchange(&g_pm_hover, h); InterlockedExchange(&g_pm_dirty, 1); }
        // Support dragging on volume slider!
        if ((wp & MK_LBUTTON) && h == 1) pm_activate_btn(1, x);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) {
        int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        for (int i = 0; i < 7; i++) {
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

    // Interactive (NO WS_EX_TRANSPARENT!) so mouse clicks work directly on buttons, while WS_EX_NOACTIVATE keeps game focused!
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

    logf_("party menu: native interactive F10 overlay ready (%dx%d)", PM_W, PM_H);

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
            // Tell Lua to show mouse cursor & flush held movement keys cleanly while F10 is open
            pm_write_action("cursor_on");
            shown = 1;
            last_refresh = 0;
        } else if (!want && shown) {
            ShowWindow(hw, SW_HIDE);
            pm_write_action("cursor_off");
            shown = 0;
        }

        ULONGLONG now = GetTickCount64();
        if (shown && (InterlockedExchange(&g_pm_dirty, 0) || now - last_refresh >= 700)) {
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

// Called from uk_thread when game window is focused:
// Toggles on F10 (keyboard) OR LB + D-Pad Up (gamepad), and handles full D-Pad/Stick/Buttons + Keyboard nav while open!
static void pm_poll(HWND game_hwnd, const uk_bind_t *kb_bind, const uk_bind_t *gp_bind,
                    WORD btn, BYTE lt, BYTE rt, SHORT lx, SHORT ly, ULONGLONG now) {
    static int kb_was = 1, gp_was = 1;
    static uint32_t nav_prev = 0xFFFFFFFFu;
    static ULONGLONG open_at = 0;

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
            coop_menu_set_grace(200);
            InterlockedExchange(&g_pm_open, 0);
        } else {
            // Close radial wheel if open
            em_wheel_force_hide();
            pm_roster_t r; pm_read_roster(&r);
            InterlockedExchange(&g_pm_focus, r.can_summon ? 1 : 0);
            open_at = now;
            nav_prev = 0xFFFFFFFFu;
            InterlockedExchange(&g_pm_open, 1);
            InterlockedExchange(&g_pm_dirty, 1);
        }
        return;
    }

    if (!g_pm_open) { nav_prev = 0xFFFFFFFFu; return; }

    // Grace period after LB + D-Pad Up open so releasing combo doesn't immediately adjust volume or move cursor
    if (now - open_at < 240) { nav_prev = 0xFFFFFFFFu; return; }

    // Bit 0: Up, Bit 1: Down, Bit 2: Left/Vol-, Bit 3: Right/Vol+, Bit 4: Confirm (A/Enter), Bit 5: Close (B/Esc), Bit 6: Mute (X/M)
    uint32_t m = 0;
    if ((btn & 0x0001) || ly >  18000 || (GetAsyncKeyState(VK_UP) & 0x8000)) m |= (1u << 0);
    if ((btn & 0x0002) || ly < -18000 || (GetAsyncKeyState(VK_DOWN) & 0x8000)) m |= (1u << 1);
    if ((btn & 0x0004) || (btn & 0x0100) || lx < -18000 || (GetAsyncKeyState(VK_LEFT) & 0x8000) || (GetAsyncKeyState(VK_OEM_MINUS) & 0x8000) || (GetAsyncKeyState(VK_SUBTRACT) & 0x8000)) m |= (1u << 2);
    if ((btn & 0x0008) || (btn & 0x0200) || lx >  18000 || (GetAsyncKeyState(VK_RIGHT) & 0x8000) || (GetAsyncKeyState(VK_OEM_PLUS) & 0x8000) || (GetAsyncKeyState(VK_ADD) & 0x8000)) m |= (1u << 3);
    if ((btn & 0x1000) || (GetAsyncKeyState(VK_RETURN) & 0x8000)) m |= (1u << 4);
    if ((btn & 0x2000) || (GetAsyncKeyState(VK_ESCAPE) & 0x8000)) m |= (1u << 5);
    if ((btn & 0x4000) || (GetAsyncKeyState('M') & 0x8000)) m |= (1u << 6);

    uint32_t rise = m & ~nav_prev;
    nav_prev = m;
    if (!rise) return;

    int foc = (int)g_pm_focus;
    if (rise & (1u << 5)) { coop_menu_set_grace(200); InterlockedExchange(&g_pm_open, 0); return; }
    if (rise & (1u << 6)) { pm_activate_btn(3, 0); return; }

    // Volume always adjusts directly on LB/RB or -/+, or Left/Right when focus == 0!
    int direct_vol_minus = ((btn & 0x0100) != 0) || ((GetAsyncKeyState(VK_OEM_MINUS) & 0x8000) != 0) || ((GetAsyncKeyState(VK_SUBTRACT) & 0x8000) != 0);
    int direct_vol_plus  = ((btn & 0x0200) != 0) || ((GetAsyncKeyState(VK_OEM_PLUS) & 0x8000) != 0)  || ((GetAsyncKeyState(VK_ADD) & 0x8000) != 0);
    if ((rise & (1u << 2)) && (foc == 0 || direct_vol_minus)) { pm_activate_btn(0, 0); return; }
    if ((rise & (1u << 3)) && (foc == 0 || direct_vol_plus))  { pm_activate_btn(2, 0); return; }

    if (rise & (1u << 0)) { foc = (foc > 0) ? (foc - 1) : 3; InterlockedExchange(&g_pm_focus, foc); InterlockedExchange(&g_pm_dirty, 1); }
    else if (rise & (1u << 1)) { foc = (foc < 3) ? (foc + 1) : 0; InterlockedExchange(&g_pm_focus, foc); InterlockedExchange(&g_pm_dirty, 1); }
    else if (rise & (1u << 2)) { foc = (foc > 1) ? (foc - 1) : 3; InterlockedExchange(&g_pm_focus, foc); InterlockedExchange(&g_pm_dirty, 1); }
    else if (rise & (1u << 3)) { foc = (foc < 3) ? (foc + 1) : 1; InterlockedExchange(&g_pm_focus, foc); InterlockedExchange(&g_pm_dirty, 1); }
    else if (rise & (1u << 4)) {
        if (foc == 0) pm_activate_btn(3, 0);      // Mute/Unmute when Confirm on Volume row
        else if (foc == 1) pm_activate_btn(4, 0); // Summon All
        else if (foc == 2) pm_activate_btn(5, 0); // Unstuck
        else if (foc == 3) pm_activate_btn(6, 0); // Close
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
