// coop_weapons.h — Verified Code Vein Playable Weapon Catalog & Debug Spawner State
// Asset paths and localized English display names extracted directly from Code Vein 1.53.93354 paks & Game.locres.
#pragma once

enum {
    WCAT_ALL = 0,
    WCAT_SWORD = 1,
    WCAT_GREATSWORD = 2,
    WCAT_HALBERD = 3,
    WCAT_HAMMER = 4,
    WCAT_BAYONET = 5,
    WCAT_COUNT = 6
};

static const WCHAR *const g_wcat_label[WCAT_COUNT] = {
    L"ALL",
    L"1H SWORD",
    L"2H SWORD",
    L"HALBERD",
    L"HAMMER",
    L"BAYONET"
};

static const WCHAR *const g_wcat_short[WCAT_COUNT] = {
    L"ALL", L"1H", L"2H", L"HLB", L"HMR", L"BAY"
};

typedef struct {
    int cat;
    const WCHAR *name;
    const char  *asset_path;
} dbg_weapon_t;

static const dbg_weapon_t g_dbg_weapons[] = {
    // ---- 1-Handed Swords (20) ----
    { WCAT_SWORD, L"Queenslayer Blade",        "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_A.DA_WeaponArticle_Sword_A" },
    { WCAT_SWORD, L"Broadsword",               "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_B.DA_WeaponArticle_Sword_B" },
    { WCAT_SWORD, L"Hanemukuro",               "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_C.DA_WeaponArticle_Sword_C" },
    { WCAT_SWORD, L"Enduring Crimson",         "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_C_Col2.DA_WeaponArticle_Sword_C_Col2" },
    { WCAT_SWORD, L"Machete",                  "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_D.DA_WeaponArticle_Sword_D" },
    { WCAT_SWORD, L"Argent Wolf Blade",        "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_E.DA_WeaponArticle_Sword_E" },
    { WCAT_SWORD, L"Blazing Claw",             "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_F.DA_WeaponArticle_Sword_F" },
    { WCAT_SWORD, L"Iceblood",                 "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_G.DA_WeaponArticle_Sword_G" },
    { WCAT_SWORD, L"Sunset Sword",             "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_K.DA_WeaponArticle_Sword_K" },
    { WCAT_SWORD, L"Inferno Blade",            "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_K_Col2.DA_WeaponArticle_Sword_K_Col2" },
    { WCAT_SWORD, L"Black Saber",              "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_L.DA_WeaponArticle_Sword_L" },
    { WCAT_SWORD, L"Executioner",              "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_L_Col2.DA_WeaponArticle_Sword_L_Col2" },
    { WCAT_SWORD, L"Lost Broadsword",          "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_M.DA_WeaponArticle_Sword_M" },
    { WCAT_SWORD, L"Fulmen Blade",             "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_M_Col2.DA_WeaponArticle_Sword_M_Col2" },
    { WCAT_SWORD, L"Crimson Longsword",        "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_N.DA_WeaponArticle_Sword_N" },
    { WCAT_SWORD, L"Pipe of Thralldom",        "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_IronPipe.DA_WeaponArticle_Sword_IronPipe" },
    { WCAT_SWORD, L"Hellfire Pipe",            "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_IronPipeFire.DA_WeaponArticle_Sword_IronPipeFire" },
    { WCAT_SWORD, L"Pipe of the Unrivaled",    "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_IronPipeGold.DA_WeaponArticle_Sword_IronPipeGold" },
    { WCAT_SWORD, L"Hoarfrost Pipe",           "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_IronPipeIce.DA_WeaponArticle_Sword_IronPipeIce" },
    { WCAT_SWORD, L"Thunderbolt Pipe",         "/Game/Characters/Blueprints/Player/Weapons/Sword/DA_WeaponArticle_Sword_IronPipeThunder.DA_WeaponArticle_Sword_IronPipeThunder" },

    // ---- 2-Handed Greatswords (14) ----
    { WCAT_GREATSWORD, L"Queenslayer Greatsword",   "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_A.DA_WeaponArticle_LargeSword_A" },
    { WCAT_GREATSWORD, L"Zweihander",               "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_B.DA_WeaponArticle_LargeSword_B" },
    { WCAT_GREATSWORD, L"Nagimukuro",               "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_C.DA_WeaponArticle_LargeSword_C" },
    { WCAT_GREATSWORD, L"Oni Bane",                 "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_C_Col2.DA_WeaponArticle_LargeSword_C_Col2" },
    { WCAT_GREATSWORD, L"Warped Blade",             "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_D.DA_WeaponArticle_LargeSword_D" },
    { WCAT_GREATSWORD, L"Black Great Sword",        "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_E.DA_WeaponArticle_LargeSword_E" },
    { WCAT_GREATSWORD, L"Argent Wolf King's Blade", "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_F.DA_WeaponArticle_LargeSword_F" },
    { WCAT_GREATSWORD, L"Judgment Edge",            "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_G.DA_WeaponArticle_LargeSword_G" },
    { WCAT_GREATSWORD, L"Sunset Great Sword",       "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_H.DA_WeaponArticle_LargeSword_H" },
    { WCAT_GREATSWORD, L"Wrathful Balmung",         "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_H_Col2.DA_WeaponArticle_LargeSword_H_Col2" },
    { WCAT_GREATSWORD, L"Lost Zweihander",          "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_I.DA_WeaponArticle_LargeSword_I" },
    { WCAT_GREATSWORD, L"Argent Wolf Brand",        "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_J.DA_WeaponArticle_LargeSword_J" },
    { WCAT_GREATSWORD, L"Azure Greatsword",         "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_J_Col2.DA_WeaponArticle_LargeSword_J_Col2" },
    { WCAT_GREATSWORD, L"Blanched Greatsword",      "/Game/Characters/Blueprints/Player/Weapons/LargeSword/DA_WeaponArticle_LargeSword_K.DA_WeaponArticle_LargeSword_K" },

    // ---- Halberds (14) ----
    { WCAT_HALBERD, L"Queenslayer Halberd",     "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_A.DA_WeaponArticle_Halberd_A" },
    { WCAT_HALBERD, L"Bardiche",                "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_B.DA_WeaponArticle_Halberd_B" },
    { WCAT_HALBERD, L"Impaler",                 "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_C.DA_WeaponArticle_Halberd_C" },
    { WCAT_HALBERD, L"Garnet Splitter",         "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_D.DA_WeaponArticle_Halberd_D" },
    { WCAT_HALBERD, L"Dammerung",               "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_D_Col2.DA_WeaponArticle_Halberd_D_Col2" },
    { WCAT_HALBERD, L"Black Halberd",           "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_E.DA_WeaponArticle_Halberd_E" },
    { WCAT_HALBERD, L"Assassin's Sickle",       "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_F.DA_WeaponArticle_Halberd_F" },
    { WCAT_HALBERD, L"Sunset Halberd",          "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_G.DA_WeaponArticle_Halberd_G" },
    { WCAT_HALBERD, L"Lost Bardiche",           "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_H.DA_WeaponArticle_Halberd_H" },
    { WCAT_HALBERD, L"Lightning Brionac",       "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_H_Col2.DA_WeaponArticle_Halberd_H_Col2" },
    { WCAT_HALBERD, L"Obliterator Axe",         "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_I.DA_WeaponArticle_Halberd_I" },
    { WCAT_HALBERD, L"Argent Wolf Poleaxe",     "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_J.DA_WeaponArticle_Halberd_J" },
    { WCAT_HALBERD, L"Blood Mist Halberd",      "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_J_Col2.DA_WeaponArticle_Halberd_J_Col2" },
    { WCAT_HALBERD, L"Cerulean Spear",          "/Game/Characters/Blueprints/Player/Weapons/Halberd/DA_WeaponArticle_Halberd_K.DA_WeaponArticle_Halberd_K" },

    // ---- Hammers (13) ----
    { WCAT_HAMMER, L"Queenslayer Hammer",       "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_A.DA_WeaponArticle_Hammer_A" },
    { WCAT_HAMMER, L"Juggernaut Sledgehammer",  "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_A_Col2.DA_WeaponArticle_Hammer_A_Col2" },
    { WCAT_HAMMER, L"Heavy Axe",                "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_B.DA_WeaponArticle_Hammer_B" },
    { WCAT_HAMMER, L"Impulse Anchor",           "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_C.DA_WeaponArticle_Hammer_C" },
    { WCAT_HAMMER, L"Hammer of Thralldom",      "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_Concrete.DA_WeaponArticle_Hammer_Concrete" },
    { WCAT_HAMMER, L"Huge Hammer",              "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_D.DA_WeaponArticle_Hammer_D" },
    { WCAT_HAMMER, L"Argent Wolf Warhammer",    "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_E.DA_WeaponArticle_Hammer_E" },
    { WCAT_HAMMER, L"Snowdrift Sharur",         "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_E_Col2.DA_WeaponArticle_Hammer_E_Col2" },
    { WCAT_HAMMER, L"Tyrant's Labrys",          "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_F.DA_WeaponArticle_Hammer_F" },
    { WCAT_HAMMER, L"Sunset Hammer",            "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_G.DA_WeaponArticle_Hammer_G" },
    { WCAT_HAMMER, L"Burned Warhammer",         "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_G_Col2.DA_WeaponArticle_Hammer_G_Col2" },
    { WCAT_HAMMER, L"Hellfire Hammer",          "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_G_Col3.DA_WeaponArticle_Hammer_G_Col3" },
    { WCAT_HAMMER, L"Lost Heavy Axe",           "/Game/Characters/Blueprints/Player/Weapons/Hammer/DA_WeaponArticle_Hammer_H.DA_WeaponArticle_Hammer_H" },

    // ---- Bayonets (13) ----
    { WCAT_BAYONET, L"Queenslayer Bayonet",     "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_A.DA_WeaponArticle_Bayonet_A" },
    { WCAT_BAYONET, L"Brodiaea",                "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_A_Col2.DA_WeaponArticle_Bayonet_A_Col2" },
    { WCAT_BAYONET, L"Riot Breaker",            "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_B.DA_WeaponArticle_Bayonet_B" },
    { WCAT_BAYONET, L"Bayonet",                 "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_C.DA_WeaponArticle_Bayonet_C" },
    { WCAT_BAYONET, L"Rubellite Piercer",       "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_D.DA_WeaponArticle_Bayonet_D" },
    { WCAT_BAYONET, L"Argent Wolf Bayonet",     "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_E.DA_WeaponArticle_Bayonet_E" },
    { WCAT_BAYONET, L"Bloody Snow",             "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_E_Col2.DA_WeaponArticle_Bayonet_E_Col2" },
    { WCAT_BAYONET, L"Burning Disaster",        "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_F.DA_WeaponArticle_Bayonet_F" },
    { WCAT_BAYONET, L"Sunset Bayonet",          "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_G.DA_WeaponArticle_Bayonet_G" },
    { WCAT_BAYONET, L"Black Bayonet",           "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_H.DA_WeaponArticle_Bayonet_H" },
    { WCAT_BAYONET, L"Libertador",              "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_H_Col2.DA_WeaponArticle_Bayonet_H_Col2" },
    { WCAT_BAYONET, L"Lost Bayonet",            "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_I.DA_WeaponArticle_Bayonet_I" },
    { WCAT_BAYONET, L"Thunderbolt",             "/Game/Characters/Blueprints/Player/Weapons/Bayonet/DA_WeaponArticle_Bayonet_I_Col2.DA_WeaponArticle_Bayonet_I_Col2" },
};

#define DBG_WEAPON_COUNT ((int)(sizeof(g_dbg_weapons) / sizeof(g_dbg_weapons[0])))
#define DBG_VISIBLE_ROWS 10

static uint8_t g_dbg_checked[DBG_WEAPON_COUNT];
static int     g_dbg_filtered[DBG_WEAPON_COUNT];
static int     g_dbg_filtered_n = 0;
static volatile LONG g_dbg_cat = WCAT_ALL;
static volatile LONG g_dbg_grind = 0;        // +0 .. +10
static volatile LONG g_dbg_sel = 0;          // index in g_dbg_filtered (0 .. g_dbg_filtered_n - 1)
static volatile LONG g_dbg_scroll = 0;       // top index in g_dbg_filtered
static volatile LONG g_dbg_hover = -1;       // 0..9 = list row, 100 = Give, 101 = Clear, 102 = Close, 110..115 = cats, 120/121 = grind -/+
static WCHAR g_dbg_status[128] = L"";
static volatile ULONGLONG g_dbg_status_until = 0;

static void dbg_rebuild_filter(void) {
    int cat = (int)g_dbg_cat;
    int n = 0;
    for (int i = 0; i < DBG_WEAPON_COUNT; i++) {
        if (cat == WCAT_ALL || g_dbg_weapons[i].cat == cat) g_dbg_filtered[n++] = i;
    }
    g_dbg_filtered_n = n;
    if (g_dbg_sel >= n) g_dbg_sel = n > 0 ? n - 1 : 0;
    if (g_dbg_sel < 0) g_dbg_sel = 0;
    int max_scr = n > DBG_VISIBLE_ROWS ? (n - DBG_VISIBLE_ROWS) : 0;
    if (g_dbg_scroll > max_scr) g_dbg_scroll = max_scr;
    if (g_dbg_scroll < 0) g_dbg_scroll = 0;
}

static int dbg_checked_count(void) {
    int c = 0;
    for (int i = 0; i < DBG_WEAPON_COUNT; i++) if (g_dbg_checked[i]) c++;
    return c;
}

static void dbg_clear_checked(void) {
    memset(g_dbg_checked, 0, sizeof g_dbg_checked);
}

static void dbg_ensure_visible(int sel) {
    int scr = (int)g_dbg_scroll;
    if (sel < scr) scr = sel;
    if (sel >= scr + DBG_VISIBLE_ROWS) scr = sel - DBG_VISIBLE_ROWS + 1;
    int max_scr = g_dbg_filtered_n > DBG_VISIBLE_ROWS ? (g_dbg_filtered_n - DBG_VISIBLE_ROWS) : 0;
    if (scr < 0) scr = 0;
    if (scr > max_scr) scr = max_scr;
    InterlockedExchange(&g_dbg_scroll, scr);
}

static void dbg_set_status(const WCHAR *msg, ULONGLONG dur_ms) {
    wcsncpy(g_dbg_status, msg, 127);
    g_dbg_status[127] = 0;
    g_dbg_status_until = GetTickCount64() + dur_ms;
}

static int dbg_write_give_request(int on_title) {
    if (on_title) {
        dbg_set_status(L"Load a save first to receive weapons", 3500);
        return 0;
    }
    if (g_dbg_filtered_n == 0) dbg_rebuild_filter();
    int grind = (int)g_dbg_grind;
    if (grind < 0) grind = 0;
    if (grind > 10) grind = 10;

    int cnt = dbg_checked_count();
    int indices[DBG_WEAPON_COUNT];
    int n = 0;
    if (cnt > 0) {
        for (int i = 0; i < DBG_WEAPON_COUNT; i++) if (g_dbg_checked[i]) indices[n++] = i;
    } else if (g_dbg_filtered_n > 0) {
        int s = (int)g_dbg_sel;
        if (s >= 0 && s < g_dbg_filtered_n) indices[n++] = g_dbg_filtered[s];
    }
    if (n == 0) return 0;

    char path[MAX_PATH + 32];
    snprintf(path, sizeof path, "%sCoopNative.giveweapons", g_dir);
    FILE *f = fopen(path, "w");
    if (!f) {
        dbg_set_status(L"Failed to write weapon request", 3500);
        return 0;
    }
    for (int k = 0; k < n; k++) {
        const dbg_weapon_t *w = &g_dbg_weapons[indices[k]];
        char aname[96];
        WideCharToMultiByte(CP_UTF8, 0, w->name, -1, aname, sizeof aname, NULL, NULL);
        fprintf(f, "%d|%s|%s\n", grind, w->asset_path, aname);
    }
    fclose(f);

    if (n == 1) {
        WCHAR msg[128];
        swprintf(msg, 128, L"Granted %s (+%d)", g_dbg_weapons[indices[0]].name, grind);
        dbg_set_status(msg, 3500);
    } else {
        WCHAR msg[128];
        swprintf(msg, 128, L"Granted %d selected weapons (+%d)", n, grind);
        dbg_set_status(msg, 3500);
    }
    return n;
}
