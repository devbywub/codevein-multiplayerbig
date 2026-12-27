// coop_partymenu.h — Minimalistic Code Vein Lateral Co-op & Mod Settings Menu (Main Menu + In-Game)
// Resolution-scaled LEFT lateral panel (560x880 base -> ~747x1173 at 1440p) + Main Menu "MOD SETTINGS" button.
// Authentic Code Vein Matte Black, Warm Beige & White aesthetic: ZERO red (except HP bars), ZERO icons, minimal hairlines.
#pragma once

#include "coop_settings_ui.h"
#include "coop_weapons.h"

#define PM_BASE_W 560
#define PM_BASE_H 880
#define PM_MAX_P 4
#define PM_HIT_COUNT 10

#define TB_BASE_W 340
#define TB_BASE_H 54

#define MS_LIST_Y 110.0f
#define MS_ROW_H  50.0f
#define MS_VISIBLE_ROWS 11

#define DBG_LIST_Y 206.0f
#define DBG_ROW_H  47.0f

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
    int on_title;    // 1 if currently on Code Vein Main Menu / Title Screen
    pm_player_t p[PM_MAX_P];
} pm_roster_t;

static volatile LONG g_pm_open = 0;
static volatile LONG g_pm_tab = 0;          // 0 = LOBBY, 1 = MOD SETTINGS
static volatile LONG g_pm_dirty = 1;
static volatile LONG g_pm_focus = 0;        // Lobby tab: 0=Difficulty, 1=Volume, 2=Summon, 3=Unstuck, 4=Settings, 5=Close
static volatile LONG g_pm_hover = -1;       // Lobby tab hover
static volatile LONG g_pm_ms_hover = -1;    // Settings tab hover: 0..10 = list visible rows, 100 = Save, 101 = Close, 200/201 = tabs
static volatile LONG g_pm_thread_started = 0;
static volatile HWND g_pm_game_hwnd = NULL;
static volatile LONG g_pm_game_fg = 0;
static volatile LONG g_pm_win_x = 32;
static volatile LONG g_pm_win_y = 100;
static volatile float g_pm_scale = 1.0f;
static volatile LONG g_pm_diff_override = -1;
static volatile ULONGLONG g_pm_diff_override_until = 0;
static volatile LONG g_tb_hover = 0;
static volatile LONG g_tb_dirty = 1;
static volatile LONG g_tb_win_x = 40;
static volatile LONG g_tb_win_y = 960;
static volatile float g_tb_scale = 1.0f;
static int g_pm_muted_prev = 25;

// Hitboxes in 560x880 base coordinates (scaled dynamically by g_pm_scale)
typedef struct { float x, y, w, h; } pm_rect_t;
static const pm_rect_t g_pm_hit[PM_HIT_COUNT] = {
    {  24, 388,  72, 92 }, // 0: Diff Prev (<)
    {  96, 388, 368, 92 }, // 1: Diff Center (cycle)
    { 464, 388,  72, 92 }, // 2: Diff Next (>)
    {  24, 488, 392, 84 }, // 3: Vol Bar / drag area
    { 416, 488, 120, 84 }, // 4: Mute toggle
    {  24, 590, 512, 56 }, // 5: Summon All Guests
    {  24, 650, 512, 54 }, // 6: Unstuck (F8)
    {  24, 708, 512, 54 }, // 7: Mod Settings
    {  24, 766, 512, 54 }, // 8: Close Menu
    {  28, 538, 504, 34 }, // 9: Full-width volume track
};

static const pm_rect_t g_pm_tab_rect[3] = {
    {  28, 60,  98, 38 },  // Tab 0: LOBBY
    { 138, 60, 152, 38 },  // Tab 1: SETTINGS
    { 302, 60, 110, 38 },  // Tab 2: DEBUG (shown when debug_mode = on)
};
static const pm_rect_t g_ms_btn_save  = {  28, 750, 304, 56 };
static const pm_rect_t g_ms_btn_close = { 346, 750, 186, 56 };

static const pm_rect_t g_dbg_btn_give  = {  28, 750, 248, 56 };
static const pm_rect_t g_dbg_btn_clear = { 288, 750, 116, 56 };
static const pm_rect_t g_dbg_btn_close = { 416, 750, 116, 56 };
static const pm_rect_t g_dbg_grind_dec = { 340, 154,  48, 42 };
static const pm_rect_t g_dbg_grind_inc = { 476, 154,  56, 42 };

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
    r->max_p = (int)(g_max_players >= 2 && g_max_players <= 4 ? g_max_players : 3);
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
    int got = sscanf(hdr, "%d|%d|%d|%d|%d|%d|%d|%d",
                     &r->multi, &r->is_host, &r->count, &r->max_p, &r->can_summon, &r->diff_preset, &r->can_diff, &r->on_title);
    if (got < 6) r->diff_preset = 0;
    if (got < 7) r->can_diff = (!r->multi || r->is_host) ? 1 : 0;
    if (got < 8) r->on_title = 0;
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

static void pm_ms_ensure_visible(int sel) {
    int scr = (int)g_ms_scroll;
    // Keep section header visible right above the first item of a section when scrolling up
    if (sel > 0 && g_ms_rows[sel - 1].is_hdr && sel - 1 < scr) scr = sel - 1;
    if (sel < scr) scr = sel;
    if (sel >= scr + MS_VISIBLE_ROWS) scr = sel - MS_VISIBLE_ROWS + 1;
    if (scr < 0) scr = 0;
    if (scr > MS_ROW_COUNT - MS_VISIBLE_ROWS) scr = MS_ROW_COUNT - MS_VISIBLE_ROWS;
    InterlockedExchange(&g_ms_scroll, scr);
}

static void pm_ms_move(int dir) {
    int cur = (int)g_ms_row_sel;
    for (int step = 0; step < MS_ROW_COUNT; step++) {
        cur = (cur + dir + MS_ROW_COUNT) % MS_ROW_COUNT;
        if (!g_ms_rows[cur].is_hdr) {
            InterlockedExchange(&g_ms_row_sel, cur);
            pm_ms_ensure_visible(cur);
            InterlockedExchange(&g_pm_dirty, 1);
            return;
        }
    }
}

static int pm_tab_count(void) {
    return g_ms_cfg.debug_mode ? 3 : 2;
}

static void pm_switch_tab(int tab) {
    int ntabs = pm_tab_count();
    if (tab < 0) tab = 0;
    if (tab >= ntabs) tab = ntabs - 1;
    if (g_ms_edit_active) ms_finish_edit(1);
    if (tab == 1 && !g_ms_unsaved) ms_load(&g_ms_cfg);
    if (tab == 2 && g_dbg_filtered_n == 0) dbg_rebuild_filter();
    InterlockedExchange(&g_pm_tab, tab);
    InterlockedExchange(&g_pm_hover, -1);
    InterlockedExchange(&g_pm_ms_hover, -1);
    InterlockedExchange(&g_dbg_hover, -1);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_step_tab(int delta) {
    int ntabs = pm_tab_count();
    int next = ((int)g_pm_tab + delta + ntabs) % ntabs;
    pm_switch_tab(next);
}

static void pm_open_overlay(int start_tab) {
    em_wheel_force_hide();
    ms_load(&g_ms_cfg);
    dbg_rebuild_filter();
    pm_roster_t r; pm_read_roster(&r);
    int ntabs = pm_tab_count();
    if (start_tab >= ntabs) start_tab = ntabs - 1;
    InterlockedExchange(&g_pm_tab, start_tab);
    InterlockedExchange(&g_pm_focus, r.can_diff ? 0 : 1);
    InterlockedExchange(&g_ms_row_sel, 1);
    InterlockedExchange(&g_ms_scroll, 0);
    InterlockedExchange(&g_pm_hover, -1);
    InterlockedExchange(&g_pm_ms_hover, -1);
    InterlockedExchange(&g_dbg_hover, -1);
    InterlockedExchange(&g_pm_open, 1);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_dbg_move(int dir) {
    if (g_dbg_filtered_n <= 0) return;
    int next = ((int)g_dbg_sel + dir + g_dbg_filtered_n) % g_dbg_filtered_n;
    InterlockedExchange(&g_dbg_sel, next);
    dbg_ensure_visible(next);
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_dbg_toggle_sel(void) {
    if (g_dbg_filtered_n <= 0) return;
    int s = (int)g_dbg_sel;
    if (s < 0 || s >= g_dbg_filtered_n) return;
    int wi = g_dbg_filtered[s];
    g_dbg_checked[wi] = g_dbg_checked[wi] ? 0 : 1;
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_dbg_give_now(void) {
    pm_roster_t r; pm_read_roster(&r);
    if (dbg_write_give_request(r.on_title) > 0) {
        pm_write_action("giveweapons");
    }
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_close_overlay(void) {
    if (g_ms_edit_active) ms_finish_edit(0);
    coop_menu_set_grace(220);
    InterlockedExchange(&g_pm_open, 0);
}

static void pm_save_settings_now(void) {
    if (g_ms_edit_active) ms_finish_edit(1);
    if (ms_save_and_apply(&g_ms_cfg)) {
        pm_write_action("reload_settings");
    }
    InterlockedExchange(&g_pm_dirty, 1);
}

// ---- External input hooks from gs_wndproc (keyboard typing & mouse wheel while menu is open) ----
static int pm_is_editing_text(void) {
    return g_pm_open && g_pm_tab == 1 && g_ms_edit_active;
}

static void pm_on_char(unsigned int ch) {
    if (!pm_is_editing_text()) return;
    if (ch == '\r' || ch == '\n') { ms_finish_edit(1); InterlockedExchange(&g_pm_dirty, 1); return; }
    if (ch == 0x1B)               { ms_finish_edit(0); InterlockedExchange(&g_pm_dirty, 1); return; }
    ms_lock();
    int item = (int)g_ms_edit_item;
    size_t max_len = (item == MS_IT_DISCORD_ID) ? 24 : 48;
    size_t len = strlen(g_ms_edit_buf);
    if (ch == '\b') {
        if (len > 0) g_ms_edit_buf[len - 1] = 0;
    } else if (ch == 0x16) {
        // Ctrl+V paste from Windows clipboard (filtered to allowed ASCII characters)
        if (OpenClipboard(NULL)) {
            HANDLE h = GetClipboardData(CF_TEXT);
            if (h) {
                const char *txt = (const char *)GlobalLock(h);
                if (txt) {
                    for (const char *p = txt; *p && len < max_len; p++) {
                        unsigned char c = (unsigned char)*p;
                        if (item == MS_IT_DISCORD_ID) {
                            if (c >= '0' && c <= '9') g_ms_edit_buf[len++] = (char)c;
                        } else if (c >= 32 && c <= 126 && c != '=' && c != ';') {
                            g_ms_edit_buf[len++] = (char)c;
                        }
                    }
                    g_ms_edit_buf[len] = 0;
                    GlobalUnlock(h);
                }
            }
            CloseClipboard();
        }
    } else if (ch >= 32 && ch <= 126 && len < max_len) {
        int ok = (item == MS_IT_DISCORD_ID) ? (ch >= '0' && ch <= '9') : (ch != '=' && ch != ';');
        if (ok) {
            g_ms_edit_buf[len++] = (char)ch;
            g_ms_edit_buf[len] = 0;
        }
    }
    ms_unlock();
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_on_keydown(UINT vk) {
    if (!pm_is_editing_text()) return;
    if (vk == VK_RETURN) { ms_finish_edit(1); InterlockedExchange(&g_pm_dirty, 1); }
    else if (vk == VK_ESCAPE) { ms_finish_edit(0); InterlockedExchange(&g_pm_dirty, 1); }
    else if (vk == VK_DELETE) {
        ms_lock();
        g_ms_edit_buf[0] = 0;
        ms_unlock();
        InterlockedExchange(&g_pm_dirty, 1);
    }
}

static void pm_on_wheel(int delta) {
    if (!g_pm_open || g_ms_edit_active) return;
    if (g_pm_tab == 1) {
        int scr = (int)g_ms_scroll + (delta > 0 ? -2 : 2);
        if (scr < 0) scr = 0;
        if (scr > MS_ROW_COUNT - MS_VISIBLE_ROWS) scr = MS_ROW_COUNT - MS_VISIBLE_ROWS;
        InterlockedExchange(&g_ms_scroll, scr);
        InterlockedExchange(&g_pm_dirty, 1);
    } else if (g_pm_tab == 2) {
        int max_scr = g_dbg_filtered_n > DBG_VISIBLE_ROWS ? (g_dbg_filtered_n - DBG_VISIBLE_ROWS) : 0;
        int scr = (int)g_dbg_scroll + (delta > 0 ? -2 : 2);
        if (scr < 0) scr = 0;
        if (scr > max_scr) scr = max_scr;
        InterlockedExchange(&g_dbg_scroll, scr);
        InterlockedExchange(&g_pm_dirty, 1);
    }
}

// ---- Main Menu Floating "MOD SETTINGS" Trigger Rendering ----
static void tb_render(HDC memdc, int w_px, int h_px, float s) {
    void *g = NULL;
    if (g_gp.FromHDC(memdc, &g) != 0 || !g) return;
    g_gp.SetSmooth(g, 4);
    g_gp.SetTextHint(g, 4);
    g_gp.Clear(g, 0x00000000u);

    int hov = (int)g_tb_hover;
    void *ff_ui = NULL, *f_lbl = NULL, *f_key = NULL, *sf_l = NULL, *sf_r = NULL;
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff_ui) != 0) g_gp.CreateFF(L"Arial", NULL, &ff_ui);
    if (ff_ui) {
        g_gp.CreateFont(ff_ui, 19.0f * s, 1, 2, &f_lbl);
        g_gp.CreateFont(ff_ui, 13.5f * s, 0, 2, &f_key);
    }
    g_gp.CreateSF(0, 0, &sf_l); if (sf_l) { g_gp.SetSFAlign(sf_l, 0); g_gp.SetSFLineAlign(sf_l, 1); }
    g_gp.CreateSF(0, 0, &sf_r); if (sf_r) { g_gp.SetSFAlign(sf_r, 2); g_gp.SetSFLineAlign(sf_r, 1); }

    void *br_bg = NULL, *br_bar = NULL, *br_line = NULL, *br_txt = NULL, *br_key = NULL;
    g_gp.CreateBrush(hov ? 0xEC1B1916u : 0xD609090Au, &br_bg);
    g_gp.CreateBrush(hov ? 0xFFF5F1E8u : 0xFFD8CBB4u, &br_bar);
    g_gp.CreateBrush(0x66A69C8Cu, &br_line);
    g_gp.CreateBrush(hov ? 0xFFF5F1E8u : 0xFFD8CBB4u, &br_txt);
    g_gp.CreateBrush(hov ? 0xFFD8CBB4u : 0xB8A69C8Cu, &br_key);

    float W = (float)w_px, H = (float)h_px;
    pm_fill_rect(g, br_bg, 0, 0, W, H);
    pm_fill_rect(g, br_bar, 0, 0, 3.5f * s, H);
    pm_fill_rect(g, br_line, 0, 0, W, 1.0f * s);
    pm_fill_rect(g, br_line, 0, H - 1.0f * s, W, 1.0f * s);

    gp_rectf_t r_l = { 18.0f * s, 0, W - 148.0f * s, H };
    gp_rectf_t r_k = { W - 142.0f * s, 0, 126.0f * s, H };
    if (f_lbl) g_gp.DrawStr(g, L"MOD SETTINGS", -1, f_lbl, &r_l, sf_l, br_txt);
    if (f_key) g_gp.DrawStr(g, L"F10  \x00B7  LB+\x25B2", -1, f_key, &r_k, sf_r, br_key);

    void *brs[] = { br_bg, br_bar, br_line, br_txt, br_key };
    for (size_t i = 0; i < sizeof(brs)/sizeof(brs[0]); i++) if (brs[i]) g_gp.DelBrush(brs[i]);
    if (sf_l) g_gp.DelSF(sf_l);
    if (sf_r) g_gp.DelSF(sf_r);
    if (f_lbl) g_gp.DelFont(f_lbl);
    if (f_key) g_gp.DelFont(f_key);
    if (ff_ui) g_gp.DelFF(ff_ui);
    g_gp.DelGfx(g);
}

// ---- Main Lateral Menu Rendering (LOBBY tab + MOD SETTINGS tab) ----
static void pm_render(HDC memdc, const pm_roster_t *r, int w_px, int h_px, float s) {
    void *g = NULL;
    if (g_gp.FromHDC(memdc, &g) != 0 || !g) return;
    g_gp.SetSmooth(g, 4);
    g_gp.SetTextHint(g, 4);
    g_gp.Clear(g, 0x00000000u);

    int tab = (int)g_pm_tab;
    int foc = (int)g_pm_focus;
    int hov = (int)g_pm_hover;
    int mhov = (int)g_pm_ms_hover;
    int vol = (int)g_em_volume;
    if (vol < 0) vol = 0; if (vol > 100) vol = 100;
    int dp = r->diff_preset;
    if (dp < 0 || dp > 4) dp = 0;

    void *ff_serif = NULL, *ff_ui = NULL;
    void *f_title = NULL, *f_sec = NULL, *f_row = NULL, *f_val = NULL, *f_sub = NULL, *f_hint = NULL, *f_srow = NULL;
    void *sf_l = NULL, *sf_r = NULL, *sf_c = NULL, *sf_wrap = NULL;
    if (g_gp.CreateFF(L"Georgia", NULL, &ff_serif) != 0) g_gp.CreateFF(L"Times New Roman", NULL, &ff_serif);
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff_ui) != 0) g_gp.CreateFF(L"Arial", NULL, &ff_ui);
    if (ff_serif) g_gp.CreateFont(ff_serif, 28.0f * s, 0, 2, &f_title);
    else if (ff_ui) g_gp.CreateFont(ff_ui, 28.0f * s, 1, 2, &f_title);
    if (ff_ui) {
        g_gp.CreateFont(ff_ui, 14.0f * s, 1, 2, &f_sec);
        g_gp.CreateFont(ff_ui, 20.5f * s, 1, 2, &f_row);
        g_gp.CreateFont(ff_ui, 18.5f * s, 0, 2, &f_srow);
        g_gp.CreateFont(ff_ui, 22.0f * s, 1, 2, &f_val);
        g_gp.CreateFont(ff_ui, 15.5f * s, 0, 2, &f_sub);
        g_gp.CreateFont(ff_ui, 13.5f * s, 0, 2, &f_hint);
    }
    g_gp.CreateSF(0, 0, &sf_l); if (sf_l) { g_gp.SetSFAlign(sf_l, 0); g_gp.SetSFLineAlign(sf_l, 1); }
    g_gp.CreateSF(0, 0, &sf_r); if (sf_r) { g_gp.SetSFAlign(sf_r, 2); g_gp.SetSFLineAlign(sf_r, 1); }
    g_gp.CreateSF(0, 0, &sf_c); if (sf_c) { g_gp.SetSFAlign(sf_c, 1); g_gp.SetSFLineAlign(sf_c, 1); }
    g_gp.CreateSF(0, 0, &sf_wrap); if (sf_wrap) { g_gp.SetSFAlign(sf_wrap, 0); g_gp.SetSFLineAlign(sf_wrap, 0); }

    // Authentic Minimalistic Code Vein Palette: Matte Black, Warm Parchment Beige, Crisp White (ONLY HP bars use red!)
    void *br_bg = NULL, *br_sel = NULL, *br_sel2 = NULL, *br_track = NULL;
    void *br_white = NULL, *br_beige = NULL, *br_muted = NULL, *br_dim = NULL, *br_line = NULL, *br_edge = NULL;
    void *br_hp = NULL, *br_hp_low = NULL, *br_hp_crit = NULL;
    g_gp.CreateBrush(0xEE09090Au, &br_bg);
    g_gp.CreateBrush(0x2AD8CBB4u, &br_sel);
    g_gp.CreateBrush(0x42D8CBB4u, &br_sel2);
    g_gp.CreateBrush(0xDD1A1917u, &br_track);
    g_gp.CreateBrush(0xFFF5F1E8u, &br_white);
    g_gp.CreateBrush(0xFFD8CBB4u, &br_beige);
    g_gp.CreateBrush(0xC8A69C8Cu, &br_muted);
    g_gp.CreateBrush(0x787E7668u, &br_dim);
    g_gp.CreateBrush(0x5A968A76u, &br_line);
    g_gp.CreateBrush(0xA8C8B99Eu, &br_edge);
    g_gp.CreateBrush(0xECC02634u, &br_hp);
    g_gp.CreateBrush(0xECDC8A24u, &br_hp_low);
    g_gp.CreateBrush(0xF5F02838u, &br_hp_crit);

    float W = (float)w_px, H = (float)h_px;
    float pad = 28.0f * s;
    float iw = W - pad * 2.0f;

    // Single clean matte-black lateral surface + subtle top/bottom/right beige hairlines
    pm_fill_rect(g, br_bg, 0, 0, W, H);
    pm_fill_rect(g, br_edge, 0, 0, W, 1.5f * s);
    pm_fill_rect(g, br_edge, 0, H - 1.5f * s, W, 1.5f * s);
    pm_fill_rect(g, br_edge, W - 2.0f * s, 0, 2.0f * s, H);

    // ---- Header ----
    gp_rectf_t r_tit = { pad, 18.0f * s, 320.0f * s, 38.0f * s };
    const WCHAR *tit = (tab == 2) ? L"DEBUG WEAPONS" : ((tab == 1) ? L"MOD SETTINGS" : L"CO-OP LOBBY");
    if (f_title) g_gp.DrawStr(g, tit, -1, f_title, &r_tit, sf_l, br_white);

    WCHAR wst[64];
    if (r->on_title) wcscpy(wst, L"MAIN MENU");
    else if (r->multi) swprintf(wst, 64, L"%s   %d / %d", r->is_host ? L"HOST" : L"GUEST", r->count, r->max_p);
    else swprintf(wst, 64, L"SOLO   (MAX %dP)", r->max_p);
    gp_rectf_t r_st = { W - pad - 200.0f * s, 22.0f * s, 200.0f * s, 32.0f * s };
    if (f_sec) g_gp.DrawStr(g, wst, -1, f_sec, &r_st, sf_r, br_beige);

    // ---- Minimal Tab Strip (LOBBY | SETTINGS | [DEBUG]) ----
    {
        int t0_h = (mhov == 200);
        int t1_h = (mhov == 201);
        int t2_h = (mhov == 202);
        gp_rectf_t rt0 = { g_pm_tab_rect[0].x * s, g_pm_tab_rect[0].y * s, g_pm_tab_rect[0].w * s, g_pm_tab_rect[0].h * s };
        gp_rectf_t rt1 = { g_pm_tab_rect[1].x * s, g_pm_tab_rect[1].y * s, g_pm_tab_rect[1].w * s, g_pm_tab_rect[1].h * s };
        gp_rectf_t rt2 = { g_pm_tab_rect[2].x * s, g_pm_tab_rect[2].y * s, g_pm_tab_rect[2].w * s, g_pm_tab_rect[2].h * s };
        gp_rectf_t rth = { W - pad - 108.0f * s, 62.0f * s, 108.0f * s, 34.0f * s };
        if (f_sec) {
            g_gp.DrawStr(g, L"LOBBY", -1, f_sec, &rt0, sf_l, (tab == 0 || t0_h) ? br_white : br_muted);
            g_gp.DrawStr(g, g_ms_unsaved ? L"SETTINGS *" : L"SETTINGS", -1, f_sec, &rt1, sf_l, (tab == 1 || t1_h) ? br_white : br_muted);
            if (g_ms_cfg.debug_mode)
                g_gp.DrawStr(g, L"DEBUG", -1, f_sec, &rt2, sf_l, (tab == 2 || t2_h) ? br_white : br_muted);
        }
        if (f_hint) g_gp.DrawStr(g, L"LB / RB", -1, f_hint, &rth, sf_r, br_dim);
        if (tab == 0)      pm_fill_rect(g, br_beige, g_pm_tab_rect[0].x * s, 96.5f * s, 72.0f * s, 2.5f * s);
        else if (tab == 1) pm_fill_rect(g, br_beige, g_pm_tab_rect[1].x * s, 96.5f * s, 108.0f * s, 2.5f * s);
        else               pm_fill_rect(g, br_beige, g_pm_tab_rect[2].x * s, 96.5f * s, 76.0f * s, 2.5f * s);
    }
    pm_fill_rect(g, br_edge, pad, 99.0f * s, iw, 1.2f * s);

    if (tab == 0) {
        // ============================================================
        // TAB 0: CO-OP LOBBY
        // ============================================================
        gp_rectf_t r_slbl = { pad, 110.0f * s, iw, 22.0f * s };
        if (f_sec) g_gp.DrawStr(g, L"PARTY", -1, f_sec, &r_slbl, sf_l, br_beige);

        int slots = r->multi ? r->max_p : 1;
        if (slots > 3) slots = 3;
        float ry = 140.0f * s;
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
                WCHAR wwait[64];
                if (r->on_title) wcscpy(wwait, L"Load a save to start or join a co-op session");
                else swprintf(wwait, 64, L"Slot %d  \x2014  Waiting for player", i + 1);
                gp_rectf_t r_w = { pad, ry + 14.0f * s, iw, 30.0f * s };
                if (f_sub) g_gp.DrawStr(g, wwait, -1, f_sub, &r_w, sf_l, br_dim);
            }
            ry += 72.0f * s;
            if (i + 1 < slots) pm_fill_rect(g, br_line, pad, ry - 8.0f * s, iw, 1.0f * s);
        }

        pm_fill_rect(g, br_line, pad, 374.0f * s, iw, 1.0f * s);

        // Row 0: BOSS & ENEMY DIFFICULTY
        int f0 = (foc == 0) || (hov >= 0 && hov <= 2);
        int d_en = r->can_diff;
        float y0 = 388.0f * s, h0 = 92.0f * s;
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

        // Row 1: AUDIO VOLUME
        int f1 = (foc == 1) || (hov == 3 || hov == 4);
        float y1 = 488.0f * s, h1 = 84.0f * s;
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

        float vbx = pad, vby = y1 + 52.0f * s, vbw = iw, vbh = 8.0f * s;
        pm_fill_rect(g, br_track, vbx, vby, vbw, vbh);
        if (vol > 0) {
            float fw = vbw * ((float)vol / 100.0f);
            pm_fill_rect(g, f1 ? br_white : br_beige, vbx, vby, fw, vbh);
        }

        pm_fill_rect(g, br_line, pad, 582.0f * s, iw, 1.0f * s);

        // Rows 2..5: Action List
        struct { const WCHAR *lbl; const WCHAR *sub; int en; int idx; float y; float h; } acts[4] = {
            { L"Summon All Guests", r->can_summon ? L"HOST" : L"HOST WITH GUESTS", r->can_summon, 2, 590.0f * s, 56.0f * s },
            { L"Unstuck",           L"F8",                                         r->multi,      3, 650.0f * s, 54.0f * s },
            { L"Mod Settings",      L"RB",                                         1,             4, 708.0f * s, 54.0f * s },
            { L"Close Menu",        L"B / F10",                                    1,             5, 766.0f * s, 54.0f * s },
        };
        for (int i = 0; i < 4; i++) {
            int is_f = (foc == acts[i].idx) || (hov == 5 + i);
            if (is_f) {
                pm_fill_rect(g, br_sel, 0, acts[i].y, W, acts[i].h);
                pm_fill_rect(g, br_beige, 0, acts[i].y, 4.0f * s, acts[i].h);
            }
            gp_rectf_t ra = { pad, acts[i].y, iw - 170.0f * s, acts[i].h };
            gp_rectf_t rs = { W - pad - 170.0f * s, acts[i].y, 170.0f * s, acts[i].h };
            void *col = !acts[i].en ? br_dim : (is_f ? br_white : br_beige);
            if (f_row) g_gp.DrawStr(g, acts[i].lbl, -1, f_row, &ra, sf_l, col);
            if (f_sec) g_gp.DrawStr(g, acts[i].sub, -1, f_sec, &rs, sf_r, is_f ? br_beige : br_dim);
        }

        pm_fill_rect(g, br_line, pad, H - 50.0f * s, iw, 1.0f * s);
        gp_rectf_t r_ft = { pad, H - 44.0f * s, iw, 34.0f * s };
        if (f_hint) g_gp.DrawStr(g, L"\x25B2\x25BC Move   \x00B7   \x25C4\x25BA Adjust   \x00B7   A Select   \x00B7   LB/RB Tab   \x00B7   B Close",
                                 -1, f_hint, &r_ft, sf_c, br_muted);
    } else if (tab == 1) {
        // ============================================================
        // TAB 1: MOD SETTINGS (Scrollable, Live Apply)
        // ============================================================
        int sel = (int)g_ms_row_sel;
        int scr = (int)g_ms_scroll;
        if (scr < 0) scr = 0;
        if (scr > MS_ROW_COUNT - MS_VISIBLE_ROWS) scr = MS_ROW_COUNT - MS_VISIBLE_ROWS;

        for (int vi = 0; vi < MS_VISIBLE_ROWS; vi++) {
            int ri = scr + vi;
            if (ri >= MS_ROW_COUNT) break;
            const ms_row_t *row = &g_ms_rows[ri];
            float ry = (MS_LIST_Y + vi * MS_ROW_H) * s;
            float rh = MS_ROW_H * s;

            if (row->is_hdr) {
                gp_rectf_t rhdr = { pad, ry + 14.0f * s, iw - 12.0f * s, rh - 16.0f * s };
                if (f_sec) g_gp.DrawStr(g, row->label, -1, f_sec, &rhdr, sf_l, br_beige);
                pm_fill_rect(g, br_line, pad, ry + rh - 2.0f * s, iw - 12.0f * s, 1.0f * s);
                continue;
            }

            int is_sel = (ri == sel) || (mhov == vi);
            int is_ed  = g_ms_edit_active && (g_ms_edit_item == row->item_id);
            int is_txt = (row->item_id == MS_IT_PASSWORD || row->item_id == MS_IT_DISCORD_ID);

            if (is_ed) {
                pm_fill_rect(g, br_sel2, 0, ry, W - 10.0f * s, rh);
                pm_fill_rect(g, br_white, 0, ry, 4.5f * s, rh);
            } else if (is_sel) {
                pm_fill_rect(g, br_sel, 0, ry, W - 10.0f * s, rh);
                pm_fill_rect(g, br_beige, 0, ry, 4.0f * s, rh);
            }

            gp_rectf_t r_lbl = { pad, ry, 250.0f * s, rh };
            if (f_srow) g_gp.DrawStr(g, row->label, -1, f_srow, &r_lbl, sf_l, (is_sel || is_ed) ? br_white : br_beige);

            WCHAR wval[96];
            ms_format_value(&g_ms_cfg, row->item_id, wval, 96);

            if (is_txt) {
                gp_rectf_t r_tv = { 280.0f * s, ry, 240.0f * s, rh };
                void *vcol = is_ed ? br_white : (is_sel ? br_white : br_muted);
                if (f_srow) g_gp.DrawStr(g, wval, -1, f_srow, &r_tv, sf_r, vcol);
                if (is_ed) pm_fill_rect(g, br_white, 286.0f * s, ry + rh - 6.0f * s, 234.0f * s, 1.5f * s);
            } else {
                gp_rectf_t r_aL = { 284.0f * s, ry, 28.0f * s, rh };
                gp_rectf_t r_v  = { 312.0f * s, ry, 180.0f * s, rh };
                gp_rectf_t r_aR = { 492.0f * s, ry, 28.0f * s, rh };
                if (f_row) {
                    g_gp.DrawStr(g, L"\x2039", -1, f_row, &r_aL, sf_c, is_sel ? br_white : br_dim);
                    g_gp.DrawStr(g, L"\x203A", -1, f_row, &r_aR, sf_c, is_sel ? br_white : br_dim);
                }
                if (f_srow) g_gp.DrawStr(g, wval, -1, f_srow, &r_v, sf_c, is_sel ? br_white : br_beige);
            }
        }

        // Minimal scrollbar on right edge
        float sbx = W - 14.0f * s, sby = (MS_LIST_Y + 6.0f) * s, sbh = (MS_VISIBLE_ROWS * MS_ROW_H - 12.0f) * s;
        pm_fill_rect(g, br_track, sbx, sby, 3.5f * s, sbh);
        float thumb_h = sbh * ((float)MS_VISIBLE_ROWS / (float)MS_ROW_COUNT);
        float thumb_y = sby + (sbh - thumb_h) * ((float)scr / (float)(MS_ROW_COUNT - MS_VISIBLE_ROWS));
        pm_fill_rect(g, br_beige, sbx, thumb_y, 3.5f * s, thumb_h);

        // ---- Pinned Description & Live Status Area ----
        pm_fill_rect(g, br_line, pad, 666.0f * s, iw, 1.0f * s);
        const WCHAR *desc = (sel >= 0 && sel < MS_ROW_COUNT) ? g_ms_rows[sel].desc : L"";
        if (g_ms_edit_active) desc = L"Typing with keyboard  \x00B7  Enter Confirm  \x00B7  Esc Cancel  \x00B7  Ctrl+V Paste";
        gp_rectf_t r_desc = { pad, 674.0f * s, iw, 42.0f * s };
        if (f_sub) g_gp.DrawStr(g, desc, -1, f_sub, &r_desc, sf_wrap, g_ms_edit_active ? br_white : br_muted);

        // Status banner or unsaved hint
        WCHAR st_msg[128] = L"";
        if (g_ms_status_until && GetTickCount64() < g_ms_status_until) {
            ms_lock(); wcsncpy(st_msg, g_ms_status, 127); st_msg[127] = 0; ms_unlock();
        } else if (g_ms_unsaved) {
            wcscpy(st_msg, L"Unsaved changes  \x00B7  Press Save & Apply  (Y)");
        } else {
            wcscpy(st_msg, L"Changes save to seamless_coop_settings.ini and apply live");
        }
        gp_rectf_t r_msg = { pad, 718.0f * s, iw, 24.0f * s };
        if (f_hint) g_gp.DrawStr(g, st_msg, -1, f_hint, &r_msg, sf_l, (g_ms_unsaved || GetTickCount64() < g_ms_status_until) ? br_beige : br_dim);

        // ---- Pinned Action Bar: SAVE & APPLY  |  CLOSE ----
        int h_save  = (mhov == 100);
        int h_close = (mhov == 101);
        float sy = g_ms_btn_save.y * s, sh = g_ms_btn_save.h * s;
        pm_fill_rect(g, (h_save || g_ms_unsaved) ? br_sel2 : br_sel, g_ms_btn_save.x * s, sy, g_ms_btn_save.w * s, sh);
        pm_fill_rect(g, (h_save || g_ms_unsaved) ? br_white : br_beige, g_ms_btn_save.x * s, sy, 4.0f * s, sh);
        gp_rectf_t r_bs = { g_ms_btn_save.x * s, sy, g_ms_btn_save.w * s, sh };
        if (f_row) g_gp.DrawStr(g, L"SAVE & APPLY   [Y]", -1, f_row, &r_bs, sf_c, (h_save || g_ms_unsaved) ? br_white : br_beige);

        pm_fill_rect(g, h_close ? br_sel : br_track, g_ms_btn_close.x * s, sy, g_ms_btn_close.w * s, sh);
        pm_fill_rect(g, br_line, g_ms_btn_close.x * s, sy, g_ms_btn_close.w * s, 1.0f * s);
        pm_fill_rect(g, br_line, g_ms_btn_close.x * s, sy + sh - 1.0f * s, g_ms_btn_close.w * s, 1.0f * s);
        gp_rectf_t r_bc = { g_ms_btn_close.x * s, sy, g_ms_btn_close.w * s, sh };
        if (f_row) g_gp.DrawStr(g, L"CLOSE   [B]", -1, f_row, &r_bc, sf_c, h_close ? br_white : br_muted);

        pm_fill_rect(g, br_line, pad, H - 50.0f * s, iw, 1.0f * s);
        gp_rectf_t r_ft = { pad, H - 44.0f * s, iw, 34.0f * s };
        if (f_hint) g_gp.DrawStr(g, L"\x25B2\x25BC Move   \x00B7   \x25C4\x25BA Change   \x00B7   A Edit/Toggle   \x00B7   Y Save   \x00B7   B Close",
                                 -1, f_hint, &r_ft, sf_c, br_muted);
    } else {
        // ============================================================
        // TAB 2: DEBUG — GIVE SELECTED WEAPONS (74 Verified Weapons)
        // ============================================================
        if (g_dbg_filtered_n == 0) dbg_rebuild_filter();
        int dhov = (int)g_dbg_hover;
        int cur_cat = (int)g_dbg_cat;
        int grind = (int)g_dbg_grind;
        int sel = (int)g_dbg_sel;
        int scr = (int)g_dbg_scroll;
        int nfilt = g_dbg_filtered_n;
        int max_scr = nfilt > DBG_VISIBLE_ROWS ? (nfilt - DBG_VISIBLE_ROWS) : 0;
        if (scr < 0) scr = 0; if (scr > max_scr) scr = max_scr;

        // Category Filter Strip (y = 108..146)
        float cw = iw / (float)WCAT_COUNT;
        for (int c = 0; c < WCAT_COUNT; c++) {
            float cx = pad + c * cw;
            int is_c = (c == cur_cat);
            int is_ch = (dhov == 110 + c);
            if (is_c) pm_fill_rect(g, br_sel, cx, 110.0f * s, cw, 34.0f * s);
            gp_rectf_t rcat = { cx, 110.0f * s, cw, 34.0f * s };
            if (f_hint) g_gp.DrawStr(g, g_wcat_label[c], -1, f_hint, &rcat, sf_c, (is_c || is_ch) ? br_white : br_muted);
            if (is_c) pm_fill_rect(g, br_beige, cx + 6.0f * s, 142.0f * s, cw - 12.0f * s, 2.0f * s);
        }

        // Upgrade Level Strip (y = 152..196)
        gp_rectf_t r_gl = { pad, 154.0f * s, 280.0f * s, 40.0f * s };
        if (f_sec) g_gp.DrawStr(g, L"UPGRADE LEVEL   (\x25C4\x25BA)", -1, f_sec, &r_gl, sf_l, br_beige);
        gp_rectf_t r_gL = { g_dbg_grind_dec.x * s, 154.0f * s, g_dbg_grind_dec.w * s, 40.0f * s };
        gp_rectf_t r_gV = { 388.0f * s, 154.0f * s, 88.0f * s, 40.0f * s };
        gp_rectf_t r_gR = { g_dbg_grind_inc.x * s, 154.0f * s, g_dbg_grind_inc.w * s, 40.0f * s };
        WCHAR wgr[16]; swprintf(wgr, 16, L"+%d", grind);
        if (f_row) {
            g_gp.DrawStr(g, L"\x2039", -1, f_row, &r_gL, sf_c, (dhov == 120) ? br_white : br_beige);
            g_gp.DrawStr(g, wgr,       -1, f_row, &r_gV, sf_c, br_white);
            g_gp.DrawStr(g, L"\x203A", -1, f_row, &r_gR, sf_c, (dhov == 121) ? br_white : br_beige);
        }
        pm_fill_rect(g, br_line, pad, 198.0f * s, iw, 1.0f * s);

        // Scrollable Weapon Multi-Select List (10 visible rows)
        for (int vi = 0; vi < DBG_VISIBLE_ROWS; vi++) {
            int fi = scr + vi;
            if (fi >= nfilt) break;
            int wi = g_dbg_filtered[fi];
            const dbg_weapon_t *wpn = &g_dbg_weapons[wi];
            int checked = g_dbg_checked[wi] ? 1 : 0;
            int is_sel = (fi == sel) || (dhov == vi);
            float ry = (DBG_LIST_Y + vi * DBG_ROW_H) * s;
            float rh = DBG_ROW_H * s;

            if (is_sel) {
                pm_fill_rect(g, checked ? br_sel2 : br_sel, 0, ry, W - 10.0f * s, rh);
                pm_fill_rect(g, checked ? br_white : br_beige, 0, ry, 4.0f * s, rh);
            } else if (checked) {
                pm_fill_rect(g, br_sel, 0, ry, W - 10.0f * s, rh);
            }

            // Minimal geometric checkbox (no icons, pure warm beige hairlines + solid inner fill when selected)
            float bx0 = pad, by0 = ry + (rh - 16.0f * s) * 0.5f, bsz = 16.0f * s;
            void *cb_br = (checked || is_sel) ? br_white : br_muted;
            pm_fill_rect(g, cb_br, bx0, by0, bsz, 1.5f * s);
            pm_fill_rect(g, cb_br, bx0, by0 + bsz - 1.5f * s, bsz, 1.5f * s);
            pm_fill_rect(g, cb_br, bx0, by0, 1.5f * s, bsz);
            pm_fill_rect(g, cb_br, bx0 + bsz - 1.5f * s, by0, 1.5f * s, bsz);
            if (checked) pm_fill_rect(g, br_beige, bx0 + 3.5f * s, by0 + 3.5f * s, bsz - 7.0f * s, bsz - 7.0f * s);

            gp_rectf_t r_wn = { pad + 28.0f * s, ry, iw - 96.0f * s, rh };
            gp_rectf_t r_wt = { W - pad - 62.0f * s, ry, 52.0f * s, rh };
            if (f_srow) g_gp.DrawStr(g, wpn->name, -1, f_srow, &r_wn, sf_l, (is_sel || checked) ? br_white : br_beige);
            if (f_hint) g_gp.DrawStr(g, g_wcat_short[wpn->cat], -1, f_hint, &r_wt, sf_r, is_sel ? br_beige : br_dim);
        }

        // Scrollbar
        if (nfilt > DBG_VISIBLE_ROWS) {
            float sbx = W - 14.0f * s, sby = (DBG_LIST_Y + 4.0f) * s, sbh = (DBG_VISIBLE_ROWS * DBG_ROW_H - 8.0f) * s;
            pm_fill_rect(g, br_track, sbx, sby, 3.5f * s, sbh);
            float thumb_h = sbh * ((float)DBG_VISIBLE_ROWS / (float)nfilt);
            if (thumb_h < 24.0f * s) thumb_h = 24.0f * s;
            float thumb_y = sby + (sbh - thumb_h) * ((float)scr / (float)max_scr);
            pm_fill_rect(g, br_beige, sbx, thumb_y, 3.5f * s, thumb_h);
        }

        // Summary & Status Area
        pm_fill_rect(g, br_line, pad, 682.0f * s, iw, 1.0f * s);
        int ccnt = dbg_checked_count();
        WCHAR wsum[128];
        if (ccnt > 0) swprintf(wsum, 128, L"%d weapon%s selected  \x00B7  Upgrade +%d  \x00B7  Click or [A] to toggle", ccnt, ccnt == 1 ? L"" : L"s", grind);
        else          swprintf(wsum, 128, L"0 selected  \x00B7  [A] Select multiple, or [Y] to give highlighted (+%d)", grind);
        gp_rectf_t r_sum = { pad, 690.0f * s, iw, 24.0f * s };
        if (f_sub) g_gp.DrawStr(g, wsum, -1, f_sub, &r_sum, sf_l, br_muted);

        WCHAR dst[128] = L"";
        int show_dst = (g_dbg_status_until && GetTickCount64() < g_dbg_status_until);
        if (show_dst) { wcsncpy(dst, g_dbg_status, 127); dst[127] = 0; }
        else if (r->on_title) wcscpy(dst, L"Load a save first — weapons are added directly to your inventory");
        else wcscpy(dst, L"Debug option — weapons are added directly to your inventory");
        gp_rectf_t r_dst = { pad, 718.0f * s, iw, 24.0f * s };
        if (f_hint) g_gp.DrawStr(g, dst, -1, f_hint, &r_dst, sf_l, show_dst ? br_white : br_dim);

        // Action Bar: GIVE SELECTED [Y] | CLEAR | CLOSE [B]
        float sy = g_dbg_btn_give.y * s, sh = g_dbg_btn_give.h * s;
        int hg = (dhov == 100), hcl = (dhov == 101), hco = (dhov == 102);
        pm_fill_rect(g, (hg || ccnt > 0) ? br_sel2 : br_sel, g_dbg_btn_give.x * s, sy, g_dbg_btn_give.w * s, sh);
        pm_fill_rect(g, (hg || ccnt > 0) ? br_white : br_beige, g_dbg_btn_give.x * s, sy, 4.0f * s, sh);
        WCHAR wgive[48];
        if (ccnt > 0) swprintf(wgive, 48, L"GIVE (%d)   [Y]", ccnt);
        else          wcscpy(wgive, L"GIVE WEAPON   [Y]");
        gp_rectf_t r_bg = { g_dbg_btn_give.x * s, sy, g_dbg_btn_give.w * s, sh };
        if (f_row) g_gp.DrawStr(g, wgive, -1, f_row, &r_bg, sf_c, r->on_title ? br_dim : ((hg || ccnt > 0) ? br_white : br_beige));

        pm_fill_rect(g, hcl ? br_sel : br_track, g_dbg_btn_clear.x * s, sy, g_dbg_btn_clear.w * s, sh);
        pm_fill_rect(g, br_line, g_dbg_btn_clear.x * s, sy, g_dbg_btn_clear.w * s, 1.0f * s);
        pm_fill_rect(g, br_line, g_dbg_btn_clear.x * s, sy + sh - 1.0f * s, g_dbg_btn_clear.w * s, 1.0f * s);
        gp_rectf_t r_bcl = { g_dbg_btn_clear.x * s, sy, g_dbg_btn_clear.w * s, sh };
        if (f_row) g_gp.DrawStr(g, L"CLEAR", -1, f_row, &r_bcl, sf_c, ccnt > 0 ? (hcl ? br_white : br_beige) : br_dim);

        pm_fill_rect(g, hco ? br_sel : br_track, g_dbg_btn_close.x * s, sy, g_dbg_btn_close.w * s, sh);
        pm_fill_rect(g, br_line, g_dbg_btn_close.x * s, sy, g_dbg_btn_close.w * s, 1.0f * s);
        pm_fill_rect(g, br_line, g_dbg_btn_close.x * s, sy + sh - 1.0f * s, g_dbg_btn_close.w * s, 1.0f * s);
        gp_rectf_t r_bco = { g_dbg_btn_close.x * s, sy, g_dbg_btn_close.w * s, sh };
        if (f_row) g_gp.DrawStr(g, L"CLOSE", -1, f_row, &r_bco, sf_c, hco ? br_white : br_muted);

        pm_fill_rect(g, br_line, pad, H - 50.0f * s, iw, 1.0f * s);
        gp_rectf_t r_ft = { pad, H - 44.0f * s, iw, 34.0f * s };
        if (f_hint) g_gp.DrawStr(g, L"\x25B2\x25BC Move   \x00B7   A Toggle   \x00B7   \x25C4\x25BA +Lvl   \x00B7   X Category   \x00B7   Y Give   \x00B7   B Close",
                                 -1, f_hint, &r_ft, sf_c, br_muted);
    }

    // Cleanup GDI+
    void *brs[] = { br_bg, br_sel, br_sel2, br_track, br_white, br_beige, br_muted, br_dim, br_line, br_edge, br_hp, br_hp_low, br_hp_crit };
    for (size_t i = 0; i < sizeof(brs)/sizeof(brs[0]); i++) if (brs[i]) g_gp.DelBrush(brs[i]);
    if (sf_l) g_gp.DelSF(sf_l);
    if (sf_r) g_gp.DelSF(sf_r);
    if (sf_c) g_gp.DelSF(sf_c);
    if (sf_wrap) g_gp.DelSF(sf_wrap);
    void *fnts[] = { f_title, f_sec, f_row, f_srow, f_val, f_sub, f_hint };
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
    g_ms_cfg.audio_vol = nv;
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_toggle_mute(void) {
    int cur = (int)g_em_volume;
    int nv = (cur > 0) ? 0 : (g_pm_muted_prev > 0 ? g_pm_muted_prev : 25);
    if (cur > 0) g_pm_muted_prev = cur;
    em_audio_set_volume(nv, 1);
    g_ms_cfg.audio_vol = nv;
    InterlockedExchange(&g_pm_dirty, 1);
}

static void pm_activate_lobby_hit(int idx, float bx) {
    if (idx == 0) pm_step_diff(-1);
    else if (idx == 1 || idx == 2) pm_step_diff(+1);
    else if (idx == 3) pm_set_vol_from_base_x(bx);
    else if (idx == 4) pm_toggle_mute();
    else if (idx == 5) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.can_summon) { pm_write_action("summon"); pm_close_overlay(); }
    } else if (idx == 6) {
        pm_roster_t r; pm_read_roster(&r);
        if (r.multi) { pm_write_action("unstuck"); pm_close_overlay(); }
    } else if (idx == 7) {
        pm_switch_tab(1);
    } else if (idx == 8) {
        pm_close_overlay();
    }
}

static LRESULT CALLBACK tb_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_MOUSEMOVE) {
        if (!g_tb_hover) {
            InterlockedExchange(&g_tb_hover, 1);
            InterlockedExchange(&g_tb_dirty, 1);
            TRACKMOUSEEVENT tme = { sizeof tme, TME_LEAVE, hw, 0 };
            TrackMouseEvent(&tme);
        }
        return 0;
    }
    if (msg == WM_MOUSELEAVE) {
        InterlockedExchange(&g_tb_hover, 0);
        InterlockedExchange(&g_tb_dirty, 1);
        return 0;
    }
    if (msg == WM_LBUTTONDOWN) {
        InterlockedExchange(&g_tb_hover, 0);
        pm_open_overlay(1);
        return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

static LRESULT CALLBACK pm_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    if (msg == WM_MOUSEWHEEL) {
        pm_on_wheel((short)HIWORD(wp));
        return 0;
    }
    if (msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN) {
        float s = g_pm_scale;
        if (s < 0.5f) s = 1.0f;
        float bx = (float)(short)LOWORD(lp) / s;
        float by = (float)(short)HIWORD(lp) / s;

        // Check tab bar clicks/hover first (LOBBY | SETTINGS | [DEBUG])
        int ntabs = pm_tab_count();
        for (int t = 0; t < ntabs; t++) {
            if (pm_pt_in_base(&g_pm_tab_rect[t], bx, by)) {
                int tag = 200 + t;
                if (msg == WM_MOUSEMOVE) {
                    if ((int)g_pm_ms_hover != tag) { InterlockedExchange(&g_pm_ms_hover, tag); InterlockedExchange(&g_pm_dirty, 1); }
                } else {
                    pm_switch_tab(t);
                }
                return 0;
            }
        }

        if (g_pm_tab == 0) {
            // LOBBY tab mouse handling
            if (g_pm_ms_hover != -1) { InterlockedExchange(&g_pm_ms_hover, -1); InterlockedExchange(&g_pm_dirty, 1); }
            int h = -1;
            if (by >= 530.0f && by <= 574.0f && bx >= 20.0f && bx <= PM_BASE_W - 20.0f) {
                h = 3;
            } else {
                for (int i = 0; i < 9; i++) if (pm_pt_in_base(&g_pm_hit[i], bx, by)) { h = i; break; }
            }
            if (msg == WM_MOUSEMOVE) {
                if (h != (int)g_pm_hover) {
                    InterlockedExchange(&g_pm_hover, h);
                    if (h >= 0 && h <= 2) InterlockedExchange(&g_pm_focus, 0);
                    else if (h == 3 || h == 4) InterlockedExchange(&g_pm_focus, 1);
                    else if (h == 5) InterlockedExchange(&g_pm_focus, 2);
                    else if (h == 6) InterlockedExchange(&g_pm_focus, 3);
                    else if (h == 7) InterlockedExchange(&g_pm_focus, 4);
                    else if (h == 8) InterlockedExchange(&g_pm_focus, 5);
                    InterlockedExchange(&g_pm_dirty, 1);
                }
                if ((wp & MK_LBUTTON) && h == 3) pm_set_vol_from_base_x(bx);
            } else if (h >= 0) {
                pm_activate_lobby_hit(h, bx);
            }
        } else if (g_pm_tab == 1) {
            // MOD SETTINGS tab mouse handling
            int mh = -1;
            if (pm_pt_in_base(&g_ms_btn_save, bx, by)) mh = 100;
            else if (pm_pt_in_base(&g_ms_btn_close, bx, by)) mh = 101;
            else if (by >= MS_LIST_Y && by < MS_LIST_Y + MS_VISIBLE_ROWS * MS_ROW_H && bx >= 10.0f && bx <= PM_BASE_W - 18.0f) {
                int vi = (int)((by - MS_LIST_Y) / MS_ROW_H);
                int ri = (int)g_ms_scroll + vi;
                if (vi >= 0 && vi < MS_VISIBLE_ROWS && ri < MS_ROW_COUNT && !g_ms_rows[ri].is_hdr) mh = vi;
            }
            if (msg == WM_MOUSEMOVE) {
                if (mh != (int)g_pm_ms_hover) {
                    InterlockedExchange(&g_pm_ms_hover, mh);
                    if (mh >= 0 && mh < MS_VISIBLE_ROWS && !g_ms_edit_active) {
                        int ri = (int)g_ms_scroll + mh;
                        if (ri < MS_ROW_COUNT && !g_ms_rows[ri].is_hdr) InterlockedExchange(&g_ms_row_sel, ri);
                    }
                    InterlockedExchange(&g_pm_dirty, 1);
                }
            } else if (mh == 100) {
                pm_save_settings_now();
            } else if (mh == 101) {
                pm_close_overlay();
            } else if (mh >= 0 && mh < MS_VISIBLE_ROWS) {
                int ri = (int)g_ms_scroll + mh;
                if (ri < MS_ROW_COUNT && !g_ms_rows[ri].is_hdr) {
                    if (g_ms_edit_active && g_ms_edit_item != g_ms_rows[ri].item_id) ms_finish_edit(1);
                    InterlockedExchange(&g_ms_row_sel, ri);
                    int item = g_ms_rows[ri].item_id;
                    if (item == MS_IT_PASSWORD || item == MS_IT_DISCORD_ID) {
                        if (g_ms_edit_active && g_ms_edit_item == item) ms_finish_edit(1);
                        else ms_begin_edit(item);
                    } else {
                        int delta = (bx >= 280.0f && bx < 360.0f) ? -1 : +1;
                        ms_step_item(&g_ms_cfg, item, delta);
                    }
                    InterlockedExchange(&g_pm_dirty, 1);
                }
            } else if (g_ms_edit_active) {
                ms_finish_edit(1);
                InterlockedExchange(&g_pm_dirty, 1);
            }
        } else {
            // DEBUG WEAPONS tab mouse handling
            if (g_dbg_filtered_n == 0) dbg_rebuild_filter();
            if (g_pm_ms_hover >= 200) { InterlockedExchange(&g_pm_ms_hover, -1); InterlockedExchange(&g_pm_dirty, 1); }
            int dh = -1;
            if (pm_pt_in_base(&g_dbg_btn_give, bx, by)) dh = 100;
            else if (pm_pt_in_base(&g_dbg_btn_clear, bx, by)) dh = 101;
            else if (pm_pt_in_base(&g_dbg_btn_close, bx, by)) dh = 102;
            else if (pm_pt_in_base(&g_dbg_grind_dec, bx, by)) dh = 120;
            else if (pm_pt_in_base(&g_dbg_grind_inc, bx, by)) dh = 121;
            else if (by >= 108.0f && by <= 146.0f && bx >= 28.0f && bx <= PM_BASE_W - 28.0f) {
                float cw = (PM_BASE_W - 56.0f) / (float)WCAT_COUNT;
                int c = (int)((bx - 28.0f) / cw);
                if (c >= 0 && c < WCAT_COUNT) dh = 110 + c;
            } else if (by >= DBG_LIST_Y && by < DBG_LIST_Y + DBG_VISIBLE_ROWS * DBG_ROW_H && bx >= 10.0f && bx <= PM_BASE_W - 18.0f) {
                int vi = (int)((by - DBG_LIST_Y) / DBG_ROW_H);
                int fi = (int)g_dbg_scroll + vi;
                if (vi >= 0 && vi < DBG_VISIBLE_ROWS && fi < g_dbg_filtered_n) dh = vi;
            }
            if (msg == WM_MOUSEMOVE) {
                if (dh != (int)g_dbg_hover) {
                    InterlockedExchange(&g_dbg_hover, dh);
                    if (dh >= 0 && dh < DBG_VISIBLE_ROWS) {
                        int fi = (int)g_dbg_scroll + dh;
                        if (fi < g_dbg_filtered_n) InterlockedExchange(&g_dbg_sel, fi);
                    }
                    InterlockedExchange(&g_pm_dirty, 1);
                }
            } else if (dh == 100) {
                pm_dbg_give_now();
            } else if (dh == 101) {
                dbg_clear_checked();
                InterlockedExchange(&g_pm_dirty, 1);
            } else if (dh == 102) {
                pm_close_overlay();
            } else if (dh == 120) {
                int ng = (int)g_dbg_grind - 1; if (ng < 0) ng = 10;
                InterlockedExchange(&g_dbg_grind, ng);
                InterlockedExchange(&g_pm_dirty, 1);
            } else if (dh == 121) {
                int ng = (int)g_dbg_grind + 1; if (ng > 10) ng = 0;
                InterlockedExchange(&g_dbg_grind, ng);
                InterlockedExchange(&g_pm_dirty, 1);
            } else if (dh >= 110 && dh < 110 + WCAT_COUNT) {
                InterlockedExchange(&g_dbg_cat, dh - 110);
                InterlockedExchange(&g_dbg_sel, 0);
                InterlockedExchange(&g_dbg_scroll, 0);
                dbg_rebuild_filter();
                InterlockedExchange(&g_pm_dirty, 1);
            } else if (dh >= 0 && dh < DBG_VISIBLE_ROWS) {
                int fi = (int)g_dbg_scroll + dh;
                if (fi < g_dbg_filtered_n) {
                    InterlockedExchange(&g_dbg_sel, fi);
                    pm_dbg_toggle_sel();
                }
            }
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

    WNDCLASSEXW wctb;
    memset(&wctb, 0, sizeof wctb);
    wctb.cbSize = sizeof wctb;
    wctb.lpfnWndProc = tb_wndproc;
    wctb.hInstance = wc.hInstance;
    wctb.hCursor = LoadCursorA(NULL, IDC_HAND);
    wctb.lpszClassName = L"CoopTitleBtnClass";
    RegisterClassExW(&wctb);

    HWND hw = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"CoopPartyMenuClass", L"", WS_POPUP,
        0, 0, PM_BASE_W, PM_BASE_H, NULL, NULL, wc.hInstance, NULL);
    HWND hwtb = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"CoopTitleBtnClass", L"", WS_POPUP,
        0, 0, TB_BASE_W, TB_BASE_H, NULL, NULL, wc.hInstance, NULL);
    if (!hw) { logf_("party menu: CreateWindowExW failed (%lu)", GetLastError()); return 0; }

    HDC scrdc = GetDC(NULL);
    HDC memdc = CreateCompatibleDC(scrdc);
    HDC tbdc  = CreateCompatibleDC(scrdc);
    HGDIOBJ oldbm = NULL, oldtb = NULL;
    HBITMAP hbm = NULL, htb = NULL;
    int cur_w = 0, cur_h = 0, tb_w = 0, tb_h = 0;
    float cur_s = 1.0f, cur_tbs = 1.0f;

    logf_("party menu: Code Vein lateral Co-op + Main Menu Mod Settings overlay ready");

    int shown = 0, tb_shown = 0;
    ULONGLONG last_refresh = 0, last_roster_poll = 0;
    pm_roster_t cached_r;
    memset(&cached_r, 0, sizeof cached_r);
    cached_r.max_p = 3;
    cached_r.can_diff = 1;

    for (;;) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        ULONGLONG now = GetTickCount64();
        if (now - last_roster_poll >= (shown ? 500 : 450)) {
            last_roster_poll = now;
            pm_read_roster(&cached_r);
        }

        // ---- Main Menu "MOD SETTINGS" Floating Trigger ----
        int want_tb = (hwtb && cached_r.on_title && !g_pm_open && !g_emw_open && g_pm_game_fg);
        if (want_tb) {
            RECT gr = { 0, 0, 1920, 1080 };
            HWND ghw = g_pm_game_hwnd;
            if (ghw) GetWindowRect(ghw, &gr);
            cur_tbs = cv_ui_scale(&gr);
            g_tb_scale = cur_tbs;
            int ww = (int)(TB_BASE_W * cur_tbs + 0.5f);
            int wh = (int)(TB_BASE_H * cur_tbs + 0.5f);
            int wx = gr.left + (int)(44.0f * cur_tbs);
            int wy = gr.bottom - wh - (int)(52.0f * cur_tbs);
            if (!tb_shown || ww != tb_w || wh != tb_h || wx != (int)g_tb_win_x || wy != (int)g_tb_win_y) {
                if (ww != tb_w || wh != tb_h) {
                    htb = cv_ui_make_dib(tbdc, ww, wh, &oldtb, htb);
                    tb_w = ww; tb_h = wh;
                }
                InterlockedExchange(&g_tb_win_x, wx);
                InterlockedExchange(&g_tb_win_y, wy);
                InterlockedExchange(&g_tb_dirty, 1);
                ShowWindow(hwtb, SW_SHOWNOACTIVATE);
                SetWindowPos(hwtb, HWND_TOPMOST, wx, wy, tb_w, tb_h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
                tb_shown = 1;
            }
            if (InterlockedExchange(&g_tb_dirty, 0) && tb_w > 0) {
                tb_render(tbdc, tb_w, tb_h, cur_tbs);
                POINT ptDst = { (int)g_tb_win_x, (int)g_tb_win_y };
                POINT ptSrc = { 0, 0 };
                SIZE sz = { tb_w, tb_h };
                BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
                UpdateLayeredWindow(hwtb, scrdc, &ptDst, &sz, tbdc, &ptSrc, 0, &bf, ULW_ALPHA);
            }
        } else if (tb_shown && hwtb) {
            ShowWindow(hwtb, SW_HIDE);
            tb_shown = 0;
        }

        // ---- Lateral Co-op & Mod Settings Panel ----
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
            if (want_h > gh - 36 && gh > 400) {
                cur_s = (float)(gh - 36) / (float)PM_BASE_H;
                g_pm_scale = cur_s;
                want_w = (int)(PM_BASE_W * cur_s + 0.5f);
                want_h = (int)(PM_BASE_H * cur_s + 0.5f);
            }
            if (want_w != cur_w || want_h != cur_h) {
                hbm = cv_ui_make_dib(memdc, want_w, want_h, &oldbm, hbm);
                cur_w = want_w; cur_h = want_h;
            }
            int wx = gr.left + (int)(32.0f * cur_s);
            int wy = (gr.top + gr.bottom) / 2 - cur_h / 2;
            InterlockedExchange(&g_pm_win_x, wx);
            InterlockedExchange(&g_pm_win_y, wy);
            InterlockedExchange(&g_pm_hover, -1);
            InterlockedExchange(&g_pm_ms_hover, -1);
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

        ULONGLONG refresh_iv = g_ms_edit_active ? 220 : 600;
        if (shown && cur_w > 0 && (InterlockedExchange(&g_pm_dirty, 0) || now - last_refresh >= refresh_iv)) {
            last_refresh = now;
            pm_read_roster(&cached_r);
            pm_render(memdc, &cached_r, cur_w, cur_h, cur_s);
            POINT ptDst = { (int)g_pm_win_x, (int)g_pm_win_y };
            POINT ptSrc = { 0, 0 };
            SIZE sz = { cur_w, cur_h };
            BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
            UpdateLayeredWindow(hw, scrdc, &ptDst, &sz, memdc, &ptSrc, 0, &bf, ULW_ALPHA);
        }
        Sleep(shown ? 16 : 35);
    }
    if (hbm) { SelectObject(memdc, oldbm); DeleteObject(hbm); }
    if (htb) { SelectObject(tbdc, oldtb); DeleteObject(htb); }
    DeleteDC(memdc);
    DeleteDC(tbdc);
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
    InterlockedExchange(&g_pm_game_fg, 1);

    int kb_all = (kb_bind->n > 0);
    for (int i = 0; i < kb_bind->n && kb_all; i++) kb_all = emw_code_down(kb_bind->code[i], btn, lt, rt);
    int gp_all = (gp_bind->n > 0);
    for (int i = 0; i < gp_bind->n && gp_all; i++) gp_all = emw_code_down(gp_bind->code[i], btn, lt, rt);

    int trig = (kb_all && !kb_was) || (gp_all && !gp_was);
    kb_was = kb_all;
    gp_was = gp_all;

    if (trig && !pm_is_editing_text()) {
        pm_start();
        if (g_pm_open) {
            pm_close_overlay();
        } else {
            pm_roster_t r; pm_read_roster(&r);
            pm_open_overlay(r.on_title ? 1 : 0);
            open_at = now;
            nav_prev = 0xFFFFFFFFu;
            dir_last = 0;
        }
        return;
    }

    if (!g_pm_open) { nav_prev = 0xFFFFFFFFu; dir_last = 0; return; }
    if (now - open_at < 240) { nav_prev = 0xFFFFFFFFu; dir_last = 0; return; }

    // While inline text-editing on keyboard: only honor controller A (confirm) / B (cancel); keyboard goes via gs_wndproc WM_CHAR
    if (pm_is_editing_text()) {
        uint32_t em = 0;
        if (btn & 0x1000) em |= (1u << 4);
        if (btn & 0x2000) em |= (1u << 5);
        uint32_t er = em & ~nav_prev;
        nav_prev = em;
        if (er & (1u << 4)) { ms_finish_edit(1); InterlockedExchange(&g_pm_dirty, 1); }
        else if (er & (1u << 5)) { ms_finish_edit(0); InterlockedExchange(&g_pm_dirty, 1); }
        return;
    }

    // Bits: 0:Up, 1:Down, 2:Left, 3:Right, 4:A/Enter, 5:B/Esc, 6:X/M, 7:LB/Q, 8:RB/E, 9:Y/Ctrl+S
    uint32_t m = 0;
    if ((btn & 0x0001) || ly >  15000 || (GetAsyncKeyState(VK_UP) & 0x8000)) m |= (1u << 0);
    if ((btn & 0x0002) || ly < -15000 || (GetAsyncKeyState(VK_DOWN) & 0x8000)) m |= (1u << 1);
    if ((btn & 0x0004) || lx < -15000 || (GetAsyncKeyState(VK_LEFT) & 0x8000)) m |= (1u << 2);
    if ((btn & 0x0008) || lx >  15000 || (GetAsyncKeyState(VK_RIGHT) & 0x8000)) m |= (1u << 3);
    if ((btn & 0x1000) || (GetAsyncKeyState(VK_RETURN) & 0x8000)) m |= (1u << 4);
    if ((btn & 0x2000) || (GetAsyncKeyState(VK_ESCAPE) & 0x8000)) m |= (1u << 5);
    if ((btn & 0x4000) || (GetAsyncKeyState('M') & 0x8000)) m |= (1u << 6);
    if ((btn & 0x0100) || (GetAsyncKeyState('Q') & 0x8000)) m |= (1u << 7);
    if ((btn & 0x0200) || (GetAsyncKeyState('E') & 0x8000)) m |= (1u << 8);
    if ((btn & 0x8000) || ((GetAsyncKeyState(VK_CONTROL) & 0x8000) && (GetAsyncKeyState('S') & 0x8000))) m |= (1u << 9);

    uint32_t rise = m & ~nav_prev;
    nav_prev = m;

    uint32_t dir_bits = m & 0x0Fu;
    if (dir_bits != dir_last) {
        dir_last = dir_bits;
        dir_hold_at = now;
        dir_rep_at = now;
    } else if (dir_bits && now - dir_hold_at >= 320 && now - dir_rep_at >= 120) {
        dir_rep_at = now;
        rise |= dir_bits;
    }

    if (!rise) return;

    if (rise & (1u << 5)) { pm_close_overlay(); return; }
    if (rise & (1u << 7)) { pm_step_tab(-1); return; }
    if (rise & (1u << 8)) { pm_step_tab(+1); return; }

    if (g_pm_tab == 0) {
        // LOBBY TAB navigation
        int foc = (int)g_pm_focus;
        if (rise & (1u << 6)) { pm_toggle_mute(); return; }
        if (rise & (1u << 0)) {
            foc = (foc > 0) ? (foc - 1) : 5;
            InterlockedExchange(&g_pm_focus, foc);
            InterlockedExchange(&g_pm_dirty, 1);
        } else if (rise & (1u << 1)) {
            foc = (foc < 5) ? (foc + 1) : 0;
            InterlockedExchange(&g_pm_focus, foc);
            InterlockedExchange(&g_pm_dirty, 1);
        } else if (rise & (1u << 2)) {
            if (foc == 0) pm_step_diff(-1);
            else if (foc == 1) { int cur = (int)g_em_volume; int nv = cur >= 5 ? cur - 5 : 0; em_audio_set_volume(nv, 1); g_ms_cfg.audio_vol = nv; InterlockedExchange(&g_pm_dirty, 1); }
        } else if (rise & (1u << 3)) {
            if (foc == 0) pm_step_diff(+1);
            else if (foc == 1) { int cur = (int)g_em_volume; int nv = cur <= 95 ? cur + 5 : 100; em_audio_set_volume(nv, 1); g_ms_cfg.audio_vol = nv; InterlockedExchange(&g_pm_dirty, 1); }
        } else if (rise & (1u << 4)) {
            if (foc == 0) pm_step_diff(+1);
            else if (foc == 1) pm_toggle_mute();
            else if (foc == 2) pm_activate_lobby_hit(5, 0);
            else if (foc == 3) pm_activate_lobby_hit(6, 0);
            else if (foc == 4) pm_activate_lobby_hit(7, 0);
            else if (foc == 5) pm_activate_lobby_hit(8, 0);
        }
    } else if (g_pm_tab == 1) {
        // MOD SETTINGS TAB navigation
        if (rise & (1u << 9)) { pm_save_settings_now(); return; }
        if (rise & (1u << 0)) { pm_ms_move(-1); return; }
        if (rise & (1u << 1)) { pm_ms_move(+1); return; }
        int sel = (int)g_ms_row_sel;
        if (sel < 0 || sel >= MS_ROW_COUNT || g_ms_rows[sel].is_hdr) return;
        int item = g_ms_rows[sel].item_id;
        if (rise & (1u << 6)) {
            if (item == MS_IT_PASSWORD || item == MS_IT_DISCORD_ID) {
                ms_clear_text_item(item);
                InterlockedExchange(&g_pm_dirty, 1);
            }
            return;
        }
        if (rise & (1u << 2)) {
            if (item != MS_IT_PASSWORD && item != MS_IT_DISCORD_ID) {
                ms_step_item(&g_ms_cfg, item, -1);
                InterlockedExchange(&g_pm_dirty, 1);
            }
        } else if (rise & (1u << 3)) {
            if (item != MS_IT_PASSWORD && item != MS_IT_DISCORD_ID) {
                ms_step_item(&g_ms_cfg, item, +1);
                InterlockedExchange(&g_pm_dirty, 1);
            }
        } else if (rise & (1u << 4)) {
            if (item == MS_IT_PASSWORD || item == MS_IT_DISCORD_ID) {
                ms_begin_edit(item);
                InterlockedExchange(&g_pm_dirty, 1);
            } else {
                ms_step_item(&g_ms_cfg, item, +1);
                InterlockedExchange(&g_pm_dirty, 1);
            }
        }
    } else {
        // DEBUG WEAPONS TAB navigation
        if (rise & (1u << 9)) { pm_dbg_give_now(); return; }
        if (rise & (1u << 0)) { pm_dbg_move(-1); return; }
        if (rise & (1u << 1)) { pm_dbg_move(+1); return; }
        if (rise & (1u << 2)) {
            int ng = (int)g_dbg_grind - 1; if (ng < 0) ng = 10;
            InterlockedExchange(&g_dbg_grind, ng);
            InterlockedExchange(&g_pm_dirty, 1);
            return;
        }
        if (rise & (1u << 3)) {
            int ng = (int)g_dbg_grind + 1; if (ng > 10) ng = 0;
            InterlockedExchange(&g_dbg_grind, ng);
            InterlockedExchange(&g_pm_dirty, 1);
            return;
        }
        if (rise & (1u << 4)) { pm_dbg_toggle_sel(); return; }
        if (rise & (1u << 6)) {
            int nc = ((int)g_dbg_cat + 1) % WCAT_COUNT;
            InterlockedExchange(&g_dbg_cat, nc);
            InterlockedExchange(&g_dbg_sel, 0);
            InterlockedExchange(&g_dbg_scroll, 0);
            dbg_rebuild_filter();
            InterlockedExchange(&g_pm_dirty, 1);
            return;
        }
    }
}

static void pm_force_hide(void) {
    InterlockedExchange(&g_pm_game_fg, 0);
    if (g_ms_edit_active) ms_finish_edit(0);
    if (InterlockedExchange(&g_pm_open, 0)) coop_menu_set_grace(150);
}

static int coop_menu_blocks_input(void) {
    if (g_pm_open || g_emw_open) return 1;
    ULONGLONG u = g_menu_unlock_until;
    return u && GetTickCount64() < u;
}
