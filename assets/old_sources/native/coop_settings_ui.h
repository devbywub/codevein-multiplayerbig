// coop_settings_ui.h — Live Mod Settings state, INI parser/writer, and inline text editor
// Shared by the Main Menu entry trigger and the F10 / LB+Up lateral Co-op menu.
#pragma once

static void coop_apply_and_reload_settings(int *need_restart_story);

typedef struct {
    int  max_players;          // 2..4
    char password[64];         // cooperative_password
    int  auto_host;            // 0=auto, 1=always, 2=off
    int  remember_session;     // 0/1
    int  teleport_vote;        // 0/1
    int  memory_vote;          // 0/1
    int  partner_vote;         // 0/1
    int  rest_resets_enemies;  // 0/1
    int  guest_story_progress; // 0/1
    int  shared_boss_rewards;  // 0/1
    int  story_mode;           // 0=host, 1=off
    int  story_scene_gate;     // 0=block, 1=warn, 2=off
    int  boss_hp;              // 0..300
    int  boss_dmg;             // 0..200
    int  enemy_hp;             // 0..300
    int  enemy_dmg;            // 0..200
    int  discord_rp;           // 0/1
    char discord_app_id[32];   // numeric Discord Application ID
    int  audio_vol;            // 0..100
    int  menu_key_idx;         // index into g_ms_menu_keys (-1 if custom)
    char menu_key_raw[32];     // preserved key string
    int  unstuck_key_idx;      // index into g_ms_unstuck_keys (-1 if custom)
    char unstuck_key_raw[32];  // preserved key string
    int  debug_mode;           // 0=off, 1=on (shows DEBUG tab with weapon spawner)
} coop_ms_t;

enum {
    MS_IT_MAX_PLAYERS = 0,
    MS_IT_PASSWORD,
    MS_IT_AUTO_HOST,
    MS_IT_REMEMBER,
    MS_IT_TP_VOTE,
    MS_IT_MEM_VOTE,
    MS_IT_PARTNER_VOTE,
    MS_IT_REST_RESET,
    MS_IT_GUEST_PROG,
    MS_IT_SHARED_REWARDS,
    MS_IT_STORY_MODE,
    MS_IT_SCENE_GATE,
    MS_IT_DIFF_PRESET,
    MS_IT_BOSS_HP,
    MS_IT_BOSS_DMG,
    MS_IT_ENEMY_HP,
    MS_IT_ENEMY_DMG,
    MS_IT_DISCORD_RP,
    MS_IT_DISCORD_ID,
    MS_IT_AUDIO_VOL,
    MS_IT_MENU_KEY,
    MS_IT_UNSTUCK_KEY,
    MS_IT_DEBUG_MODE,
    MS_IT_COUNT
};

typedef struct {
    int is_hdr;       // 1 = section header, 0 = setting item
    int item_id;      // MS_IT_* when is_hdr == 0
    const WCHAR *label;
    const WCHAR *desc;
} ms_row_t;

#define MS_ROW_COUNT 28
static const ms_row_t g_ms_rows[MS_ROW_COUNT] = {
    { 1, -1,                  L"SESSION",              L"" },
    { 0, MS_IT_MAX_PLAYERS,   L"Max Players",          L"Lobby size including host (2 to 4 players). Applied on next lobby." },
    { 0, MS_IT_PASSWORD,      L"Co-op Password",       L"Matchmaking password shared with friends. Empty = public lobby. [Enter] Edit · [X] Clear" },
    { 0, MS_IT_AUTO_HOST,     L"Auto Re-Host",         L"Re-open distress signal automatically after boss kills or area travel." },
    { 0, MS_IT_REMEMBER,      L"Remember Session",     L"Remember your host/guest role across crashes or restarts." },

    { 1, -1,                  L"VOTES & WORLD",        L"" },
    { 0, MS_IT_TP_VOTE,       L"Teleport Vote",        L"Ask everyone before a Mistle teleport or trip to Home Base." },
    { 0, MS_IT_MEM_VOTE,      L"Memory Vote",          L"Ask everyone before starting a vestige memory sequence." },
    { 0, MS_IT_PARTNER_VOTE,  L"Partner Vote",         L"Ask everyone before changing the active AI partner." },
    { 0, MS_IT_REST_RESET,    L"Mistle Resets Enemies",L"Resting at a Mistle respawns enemies for everyone, like solo play." },

    { 1, -1,                  L"PROGRESS & STORY",     L"" },
    { 0, MS_IT_GUEST_PROG,    L"Guest Story Progress", L"Boss kills and story milestones also advance guests' own worlds." },
    { 0, MS_IT_SHARED_REWARDS,L"Shared Boss Rewards",  L"Guests receive boss drops and Blood Codes once per boss." },
    { 0, MS_IT_STORY_MODE,    L"Story Mode",           L"Host = keep NPC dialogues for guests; Off = guests follow host directly." },
    { 0, MS_IT_SCENE_GATE,    L"Story Scene Gate",     L"Wait for guests before a dialogue triggers a major story cutscene." },

    { 1, -1,                  L"DIFFICULTY  (HOST)",   L"" },
    { 0, MS_IT_DIFF_PRESET,   L"Difficulty Preset",    L"Quick 3-player scaling preset. Updates the 4 values below immediately." },
    { 0, MS_IT_BOSS_HP,       L"Boss HP / Guest",      L"Extra boss health percent added per guest (+50% = 2.0x with 2 guests)." },
    { 0, MS_IT_BOSS_DMG,      L"Boss DMG / Guest",     L"Extra boss damage percent added per guest (+10% = 1.2x with 2 guests)." },
    { 0, MS_IT_ENEMY_HP,      L"Enemy HP / Guest",     L"Extra regular enemy health percent added per guest." },
    { 0, MS_IT_ENEMY_DMG,     L"Enemy DMG / Guest",    L"Extra regular enemy damage percent added per guest." },

    { 1, -1,                  L"DISCORD & CONTROLS",   L"" },
    { 0, MS_IT_DISCORD_RP,    L"Discord Presence",     L"Show live co-op status on Discord and enable one-click invites." },
    { 0, MS_IT_DISCORD_ID,    L"Discord App ID",       L"Numeric Discord Application ID shared by your group. [Enter] Edit · [X] Clear" },
    { 0, MS_IT_AUDIO_VOL,     L"Audio Volume",         L"In-game custom audio volume (0% to 100%)." },
    { 0, MS_IT_MENU_KEY,      L"Menu Key",             L"Keyboard key to open this overlay menu (gamepad: LB + D-Pad Up)." },
    { 0, MS_IT_UNSTUCK_KEY,   L"Unstuck Key",          L"Keyboard key to bring a stuck guest next to the host." },
    { 0, MS_IT_DEBUG_MODE,    L"Debug Mode",           L"Unlock the DEBUG tab in this menu (give selected weapons). Off by default." },
};

static const char *const g_ms_menu_keys[6]    = { "F10", "F9", "F11", "F12", "Insert", "Home" };
static const char *const g_ms_unstuck_keys[7] = { "F8", "F6", "F9", "F11", "F12", "Home", "off" };

static coop_ms_t g_ms_cfg;
static volatile LONG g_ms_loaded = 0;
static volatile LONG g_ms_unsaved = 0;
static volatile LONG g_ms_row_sel = 1;       // index into g_ms_rows (always a non-header row)
static volatile LONG g_ms_scroll = 0;        // top visible row index in g_ms_rows
static volatile LONG g_ms_edit_lock = 0;
static volatile LONG g_ms_edit_active = 0;
static volatile LONG g_ms_edit_item = -1;
static char g_ms_edit_buf[64];
static WCHAR g_ms_status[128] = L"";
static volatile ULONGLONG g_ms_status_until = 0;

static void ms_lock(void)   { while (InterlockedCompareExchange(&g_ms_edit_lock, 1, 0) != 0) Sleep(0); }
static void ms_unlock(void) { InterlockedExchange(&g_ms_edit_lock, 0); }

static void ms_win64_settings_path(char *out, size_t n) {
    char win64[MAX_PATH];
    snprintf(win64, sizeof win64, "%s", g_dir);
    size_t len = strlen(win64);
    if (len && win64[len - 1] == '\\') win64[--len] = 0;
    char *bs = strrchr(win64, '\\');
    if (bs) bs[1] = 0;
    snprintf(out, n, "%sseamless_coop_settings.ini", win64);
}

static void ms_set_defaults(coop_ms_t *c) {
    memset(c, 0, sizeof *c);
    c->max_players          = 3;
    c->password[0]          = 0;
    c->auto_host            = 0; // auto
    c->remember_session     = 1;
    c->teleport_vote        = 1;
    c->memory_vote          = 1;
    c->partner_vote         = 1;
    c->rest_resets_enemies  = 1;
    c->guest_story_progress = 1;
    c->shared_boss_rewards  = 1;
    c->story_mode           = 0; // host
    c->story_scene_gate     = 0; // block
    c->boss_hp              = 0;
    c->boss_dmg             = 0;
    c->enemy_hp             = 0;
    c->enemy_dmg            = 0;
    c->discord_rp           = 1;
    c->discord_app_id[0]    = 0;
    c->audio_vol            = (int)g_em_volume;
    if (c->audio_vol < 0) c->audio_vol = 25;
    if (c->audio_vol > 100) c->audio_vol = 100;
    c->menu_key_idx         = 0;
    strcpy(c->menu_key_raw, "F10");
    c->unstuck_key_idx      = 0;
    strcpy(c->unstuck_key_raw, "F8");
    c->debug_mode           = 0;
}

static int ms_parse_bool(const char *v, int def) {
    if (!_stricmp(v, "on") || !_stricmp(v, "1") || !_stricmp(v, "yes") || !_stricmp(v, "true")) return 1;
    if (!_stricmp(v, "off") || !_stricmp(v, "0") || !_stricmp(v, "no") || !_stricmp(v, "false")) return 0;
    return def;
}

static int ms_clamp_step(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int ms_diff_preset_of(const coop_ms_t *c) {
    if (c->boss_hp == 0   && c->boss_dmg == 0  && c->enemy_hp == 0  && c->enemy_dmg == 0)  return 0;
    if (c->boss_hp == 50  && c->boss_dmg == 10 && c->enemy_hp == 35 && c->enemy_dmg == 10) return 1;
    if (c->boss_hp == 75  && c->boss_dmg == 20 && c->enemy_hp == 50 && c->enemy_dmg == 15) return 2;
    if (c->boss_hp == 100 && c->boss_dmg == 30 && c->enemy_hp == 75 && c->enemy_dmg == 25) return 3;
    return 4;
}

static void ms_apply_preset_to_cfg(coop_ms_t *c, int preset) {
    static const int bh[4] = { 0, 50, 75, 100 };
    static const int bd[4] = { 0, 10, 20,  30 };
    static const int eh[4] = { 0, 35, 50,  75 };
    static const int ed[4] = { 0, 10, 15,  25 };
    if (preset < 0 || preset > 3) preset = 0;
    c->boss_hp   = bh[preset];
    c->boss_dmg  = bd[preset];
    c->enemy_hp  = eh[preset];
    c->enemy_dmg = ed[preset];
}

static void ms_load(coop_ms_t *c) {
    ms_set_defaults(c);
    char path[MAX_PATH];
    ms_win64_settings_path(path, sizeof path);
    FILE *f = _fsopen(path, "r", _SH_DENYNO);
    if (!f) { InterlockedExchange(&g_ms_loaded, 1); return; }

    char line[600];
    while (fgets(line, sizeof line, f)) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        char *e = s + strlen(s);
        while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
        if (!*s || *s == ';' || *s == '#' || *s == '[') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = 0;
        char *k = s;
        char *ke = k + strlen(k);
        while (ke > k && (ke[-1] == ' ' || ke[-1] == '\t')) *--ke = 0;
        char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;

        if (!_stricmp(k, "max_players"))               c->max_players = ms_clamp_step(atoi(v), 2, 4);
        else if (!_stricmp(k, "cooperative_password")) snprintf(c->password, sizeof c->password, "%s", v);
        else if (!_stricmp(k, "auto_host"))            c->auto_host = !_stricmp(v, "always") ? 1 : (!_stricmp(v, "off") ? 2 : 0);
        else if (!_stricmp(k, "remember_session"))     c->remember_session = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "teleport_vote"))        c->teleport_vote = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "memory_vote"))          c->memory_vote = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "partner_vote"))         c->partner_vote = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "rest_resets_enemies"))  c->rest_resets_enemies = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "guest_story_progress")) c->guest_story_progress = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "shared_boss_rewards"))  c->shared_boss_rewards = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "story_mode"))           c->story_mode = !_stricmp(v, "off") ? 1 : 0;
        else if (!_stricmp(k, "story_scene_gate"))     c->story_scene_gate = !_stricmp(v, "warn") ? 1 : (!_stricmp(v, "off") ? 2 : 0);
        else if (!_stricmp(k, "boss_health_per_player"))  c->boss_hp   = ms_clamp_step(atoi(v), 0, 300);
        else if (!_stricmp(k, "boss_damage_per_player"))  c->boss_dmg  = ms_clamp_step(atoi(v), 0, 200);
        else if (!_stricmp(k, "enemy_health_per_player")) c->enemy_hp  = ms_clamp_step(atoi(v), 0, 300);
        else if (!_stricmp(k, "enemy_damage_per_player")) c->enemy_dmg = ms_clamp_step(atoi(v), 0, 200);
        else if (!_stricmp(k, "discord_rich_presence")) c->discord_rp = ms_parse_bool(v, 1);
        else if (!_stricmp(k, "discord_app_id"))       snprintf(c->discord_app_id, sizeof c->discord_app_id, "%s", v);
        else if (!_stricmp(k, "emote_volume"))         c->audio_vol = ms_clamp_step(atoi(v), 0, 100);
        else if (!_stricmp(k, "party_menu_key")) {
            snprintf(c->menu_key_raw, sizeof c->menu_key_raw, "%s", *v ? v : "F10");
            c->menu_key_idx = -1;
            for (int i = 0; i < 6; i++) if (!_stricmp(c->menu_key_raw, g_ms_menu_keys[i])) { c->menu_key_idx = i; break; }
        } else if (!_stricmp(k, "unstuck_key")) {
            snprintf(c->unstuck_key_raw, sizeof c->unstuck_key_raw, "%s", *v ? v : "F8");
            c->unstuck_key_idx = -1;
            for (int i = 0; i < 7; i++) if (!_stricmp(c->unstuck_key_raw, g_ms_unstuck_keys[i])) { c->unstuck_key_idx = i; break; }
        } else if (!_stricmp(k, "debug_mode")) {
            c->debug_mode = ms_parse_bool(v, 0);
        }
    }
    fclose(f);
    InterlockedExchange(&g_ms_loaded, 1);
    InterlockedExchange(&g_ms_unsaved, 0);
}

static void ms_set_status(const WCHAR *msg, ULONGLONG dur_ms) {
    ms_lock();
    wcsncpy(g_ms_status, msg, 127);
    g_ms_status[127] = 0;
    g_ms_status_until = GetTickCount64() + dur_ms;
    ms_unlock();
}

static int ms_save_and_apply(const coop_ms_t *c) {
    char path[MAX_PATH], tmp[MAX_PATH + 8];
    ms_win64_settings_path(path, sizeof path);
    snprintf(tmp, sizeof tmp, "%s.new", path);

    static char inbuf[32768], outbuf[40960];
    inbuf[0] = 0;
    FILE *rf = _fsopen(path, "rb", _SH_DENYNO);
    if (rf) {
        size_t nr = fread(inbuf, 1, sizeof inbuf - 1, rf);
        inbuf[nr] = 0;
        fclose(rf);
    }

    char s_maxp[16], s_bhp[16], s_bdmg[16], s_ehp[16], s_edmg[16], s_vol[16];
    snprintf(s_maxp, sizeof s_maxp, "%d", c->max_players);
    snprintf(s_bhp,  sizeof s_bhp,  "%d", c->boss_hp);
    snprintf(s_bdmg, sizeof s_bdmg, "%d", c->boss_dmg);
    snprintf(s_ehp,  sizeof s_ehp,  "%d", c->enemy_hp);
    snprintf(s_edmg, sizeof s_edmg, "%d", c->enemy_dmg);
    snprintf(s_vol,  sizeof s_vol,  "%d", c->audio_vol);

    const char *v_ah = (c->auto_host == 1) ? "always" : ((c->auto_host == 2) ? "off" : "auto");
    const char *v_sm = (c->story_mode == 1) ? "off" : "host";
    const char *v_sg = (c->story_scene_gate == 1) ? "warn" : ((c->story_scene_gate == 2) ? "off" : "block");

    struct { const char *k; const char *v; int seen; } kvs[22] = {
        { "max_players",             s_maxp, 0 },
        { "cooperative_password",    c->password, 0 },
        { "auto_host",               v_ah, 0 },
        { "remember_session",        c->remember_session ? "on" : "off", 0 },
        { "teleport_vote",           c->teleport_vote ? "on" : "off", 0 },
        { "memory_vote",             c->memory_vote ? "on" : "off", 0 },
        { "partner_vote",            c->partner_vote ? "on" : "off", 0 },
        { "rest_resets_enemies",     c->rest_resets_enemies ? "on" : "off", 0 },
        { "guest_story_progress",    c->guest_story_progress ? "on" : "off", 0 },
        { "shared_boss_rewards",     c->shared_boss_rewards ? "on" : "off", 0 },
        { "story_mode",              v_sm, 0 },
        { "story_scene_gate",        v_sg, 0 },
        { "boss_health_per_player",  s_bhp, 0 },
        { "boss_damage_per_player",  s_bdmg, 0 },
        { "enemy_health_per_player", s_ehp, 0 },
        { "enemy_damage_per_player", s_edmg, 0 },
        { "discord_rich_presence",   c->discord_rp ? "on" : "off", 0 },
        { "discord_app_id",          c->discord_app_id, 0 },
        { "emote_volume",            s_vol, 0 },
        { "party_menu_key",          c->menu_key_raw, 0 },
        { "unstuck_key",             c->unstuck_key_raw, 0 },
        { "debug_mode",              c->debug_mode ? "on" : "off", 0 },
    };

    const char *nl = strstr(inbuf, "\r\n") ? "\r\n" : "\n";
    size_t out_n = 0;
    const char *p = inbuf;
    while (p && *p) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        size_t clen = len;
        if (clen > 0 && p[clen - 1] == '\r') clen--;

        // Check if this line is an uncommented "key = ..."
        const char *q = p;
        while (q < p + clen && (*q == ' ' || *q == '\t')) q++;
        int matched = -1;
        if (q < p + clen && *q != ';' && *q != '#' && *q != '[') {
            const char *eq = memchr(q, '=', (size_t)(p + clen - q));
            if (eq) {
                const char *ke = eq;
                while (ke > q && (ke[-1] == ' ' || ke[-1] == '\t')) ke--;
                size_t klen = (size_t)(ke - q);
                for (int i = 0; i < 22; i++) {
                    if (strlen(kvs[i].k) == klen && _strnicmp(q, kvs[i].k, klen) == 0) {
                        matched = i;
                        break;
                    }
                }
            }
        }

        if (matched >= 0) {
            kvs[matched].seen = 1;
            if (kvs[matched].v[0])
                out_n += (size_t)snprintf(outbuf + out_n, sizeof outbuf - out_n, "%s = %s%s", kvs[matched].k, kvs[matched].v, e ? nl : "");
            else
                out_n += (size_t)snprintf(outbuf + out_n, sizeof outbuf - out_n, "%s =%s", kvs[matched].k, e ? nl : "");
        } else {
            if (out_n + clen + 4 < sizeof outbuf) {
                memcpy(outbuf + out_n, p, clen);
                out_n += clen;
                if (e) {
                    size_t nll = strlen(nl);
                    memcpy(outbuf + out_n, nl, nll);
                    out_n += nll;
                }
                outbuf[out_n] = 0;
            }
        }
        p = e ? e + 1 : NULL;
    }

    // Append any missing keys cleanly
    for (int i = 0; i < 22; i++) {
        if (!kvs[i].seen && out_n + 128 < sizeof outbuf) {
            if (out_n > 0 && outbuf[out_n - 1] != '\n')
                out_n += (size_t)snprintf(outbuf + out_n, sizeof outbuf - out_n, "%s", nl);
            if (kvs[i].v[0])
                out_n += (size_t)snprintf(outbuf + out_n, sizeof outbuf - out_n, "%s = %s%s", kvs[i].k, kvs[i].v, nl);
            else
                out_n += (size_t)snprintf(outbuf + out_n, sizeof outbuf - out_n, "%s =%s", kvs[i].k, nl);
        }
    }

    FILE *wf = fopen(tmp, "wb");
    if (!wf) {
        ms_set_status(L"Failed to write seamless_coop_settings.ini", 4000);
        return 0;
    }
    fwrite(outbuf, 1, out_n, wf);
    fclose(wf);
    if (!MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileA(tmp);
        ms_set_status(L"Failed to replace seamless_coop_settings.ini", 4000);
        return 0;
    }

    // Apply immediately across CoopNative, CoopSeamless, CoopProgress, and CoopProbe
    em_audio_set_volume(c->audio_vol, 0);
    int need_restart_story = 0;
    coop_apply_and_reload_settings(&need_restart_story);
    InterlockedExchange(&g_ms_unsaved, 0);
    if (need_restart_story)
        ms_set_status(L"Saved  \x00B7  Restart game for Story Mode: Host", 5000);
    else
        ms_set_status(L"Settings saved & applied live", 3500);
    logf_("mod settings: saved seamless_coop_settings.ini and reloaded live");
    return 1;
}

static void ms_format_value(const coop_ms_t *c, int item_id, WCHAR *out, size_t n) {
    if (g_ms_edit_active && g_ms_edit_item == item_id) {
        ms_lock();
        WCHAR wbuf[72];
        emw_to_wide(g_ms_edit_buf, wbuf, 64);
        int blink = ((GetTickCount64() / 420) & 1) == 0;
        swprintf(out, n, L"%s%s", wbuf, blink ? L"_" : L" ");
        ms_unlock();
        return;
    }
    switch (item_id) {
    case MS_IT_MAX_PLAYERS:    swprintf(out, n, L"%d Players", c->max_players); break;
    case MS_IT_PASSWORD:
        if (c->password[0]) emw_to_wide(c->password, out, (int)n);
        else wcscpy(out, L"None  (Public)");
        break;
    case MS_IT_AUTO_HOST:      wcscpy(out, c->auto_host == 1 ? L"Always" : (c->auto_host == 2 ? L"Off" : L"Auto")); break;
    case MS_IT_REMEMBER:       wcscpy(out, c->remember_session ? L"On" : L"Off"); break;
    case MS_IT_TP_VOTE:        wcscpy(out, c->teleport_vote ? L"On" : L"Off"); break;
    case MS_IT_MEM_VOTE:       wcscpy(out, c->memory_vote ? L"On" : L"Off"); break;
    case MS_IT_PARTNER_VOTE:   wcscpy(out, c->partner_vote ? L"On" : L"Off"); break;
    case MS_IT_REST_RESET:     wcscpy(out, c->rest_resets_enemies ? L"On" : L"Off"); break;
    case MS_IT_GUEST_PROG:     wcscpy(out, c->guest_story_progress ? L"On" : L"Off"); break;
    case MS_IT_SHARED_REWARDS: wcscpy(out, c->shared_boss_rewards ? L"On" : L"Off"); break;
    case MS_IT_STORY_MODE:     wcscpy(out, c->story_mode == 1 ? L"Off" : L"Host"); break;
    case MS_IT_SCENE_GATE:     wcscpy(out, c->story_scene_gate == 1 ? L"Warn" : (c->story_scene_gate == 2 ? L"Off" : L"Block")); break;
    case MS_IT_DIFF_PRESET: {
        static const WCHAR *const pn[5] = { L"Vanilla (1.0x)", L"Balanced 3P", L"Hard 3P", L"Nightmare 3P", L"Custom" };
        wcscpy(out, pn[ms_diff_preset_of(c)]);
        break;
    }
    case MS_IT_BOSS_HP:        swprintf(out, n, L"+%d%%", c->boss_hp); break;
    case MS_IT_BOSS_DMG:       swprintf(out, n, L"+%d%%", c->boss_dmg); break;
    case MS_IT_ENEMY_HP:       swprintf(out, n, L"+%d%%", c->enemy_hp); break;
    case MS_IT_ENEMY_DMG:      swprintf(out, n, L"+%d%%", c->enemy_dmg); break;
    case MS_IT_DISCORD_RP:     wcscpy(out, c->discord_rp ? L"On" : L"Off"); break;
    case MS_IT_DISCORD_ID:
        if (c->discord_app_id[0]) emw_to_wide(c->discord_app_id, out, (int)n);
        else wcscpy(out, L"Disabled");
        break;
    case MS_IT_AUDIO_VOL:      swprintf(out, n, L"%d%%", c->audio_vol); break;
    case MS_IT_MENU_KEY:       emw_to_wide(c->menu_key_raw, out, (int)n); break;
    case MS_IT_UNSTUCK_KEY:
        if (!_stricmp(c->unstuck_key_raw, "off")) wcscpy(out, L"Off");
        else emw_to_wide(c->unstuck_key_raw, out, (int)n);
        break;
    case MS_IT_DEBUG_MODE:     wcscpy(out, c->debug_mode ? L"On" : L"Off"); break;
    default: out[0] = 0; break;
    }
}

static void ms_begin_edit(int item_id) {
    if (item_id != MS_IT_PASSWORD && item_id != MS_IT_DISCORD_ID) return;
    ms_lock();
    if (item_id == MS_IT_PASSWORD) snprintf(g_ms_edit_buf, sizeof g_ms_edit_buf, "%s", g_ms_cfg.password);
    else snprintf(g_ms_edit_buf, sizeof g_ms_edit_buf, "%s", g_ms_cfg.discord_app_id);
    g_ms_edit_item = item_id;
    InterlockedExchange(&g_ms_edit_active, 1);
    ms_unlock();
}

static void ms_finish_edit(int commit) {
    if (!g_ms_edit_active) return;
    ms_lock();
    int item = (int)g_ms_edit_item;
    if (commit) {
        if (item == MS_IT_PASSWORD) {
            if (strcmp(g_ms_cfg.password, g_ms_edit_buf) != 0) {
                snprintf(g_ms_cfg.password, sizeof g_ms_cfg.password, "%s", g_ms_edit_buf);
                InterlockedExchange(&g_ms_unsaved, 1);
            }
        } else if (item == MS_IT_DISCORD_ID) {
            if (strcmp(g_ms_cfg.discord_app_id, g_ms_edit_buf) != 0) {
                snprintf(g_ms_cfg.discord_app_id, sizeof g_ms_cfg.discord_app_id, "%s", g_ms_edit_buf);
                InterlockedExchange(&g_ms_unsaved, 1);
            }
        }
    }
    InterlockedExchange(&g_ms_edit_active, 0);
    g_ms_edit_item = -1;
    ms_unlock();
}

static void ms_clear_text_item(int item_id) {
    if (item_id == MS_IT_PASSWORD && g_ms_cfg.password[0]) {
        g_ms_cfg.password[0] = 0;
        InterlockedExchange(&g_ms_unsaved, 1);
    } else if (item_id == MS_IT_DISCORD_ID && g_ms_cfg.discord_app_id[0]) {
        g_ms_cfg.discord_app_id[0] = 0;
        InterlockedExchange(&g_ms_unsaved, 1);
    }
}

static int ms_step_item(coop_ms_t *c, int item_id, int delta) {
    if (delta == 0) delta = 1;
    switch (item_id) {
    case MS_IT_MAX_PLAYERS:    c->max_players = 2 + ((c->max_players - 2 + delta + 3) % 3); break;
    case MS_IT_AUTO_HOST:      c->auto_host = (c->auto_host + delta + 3) % 3; break;
    case MS_IT_REMEMBER:       c->remember_session = !c->remember_session; break;
    case MS_IT_TP_VOTE:        c->teleport_vote = !c->teleport_vote; break;
    case MS_IT_MEM_VOTE:       c->memory_vote = !c->memory_vote; break;
    case MS_IT_PARTNER_VOTE:   c->partner_vote = !c->partner_vote; break;
    case MS_IT_REST_RESET:     c->rest_resets_enemies = !c->rest_resets_enemies; break;
    case MS_IT_GUEST_PROG:     c->guest_story_progress = !c->guest_story_progress; break;
    case MS_IT_SHARED_REWARDS: c->shared_boss_rewards = !c->shared_boss_rewards; break;
    case MS_IT_STORY_MODE:     c->story_mode = !c->story_mode; break;
    case MS_IT_SCENE_GATE:     c->story_scene_gate = (c->story_scene_gate + delta + 3) % 3; break;
    case MS_IT_DIFF_PRESET: {
        int cur = ms_diff_preset_of(c);
        int nxt = (cur >= 4) ? ((delta > 0) ? 1 : 0) : ((cur + delta + 4) % 4);
        ms_apply_preset_to_cfg(c, nxt);
        break;
    }
    case MS_IT_BOSS_HP:        c->boss_hp   = ms_clamp_step(c->boss_hp   + delta * 5, 0, 300); break;
    case MS_IT_BOSS_DMG:       c->boss_dmg  = ms_clamp_step(c->boss_dmg  + delta * 5, 0, 200); break;
    case MS_IT_ENEMY_HP:       c->enemy_hp  = ms_clamp_step(c->enemy_hp  + delta * 5, 0, 300); break;
    case MS_IT_ENEMY_DMG:      c->enemy_dmg = ms_clamp_step(c->enemy_dmg + delta * 5, 0, 200); break;
    case MS_IT_DISCORD_RP:     c->discord_rp = !c->discord_rp; break;
    case MS_IT_AUDIO_VOL:
        c->audio_vol = ms_clamp_step(c->audio_vol + delta * 5, 0, 100);
        em_audio_set_volume(c->audio_vol, 0);
        break;
    case MS_IT_MENU_KEY:
        c->menu_key_idx = (c->menu_key_idx < 0) ? 0 : ((c->menu_key_idx + delta + 6) % 6);
        snprintf(c->menu_key_raw, sizeof c->menu_key_raw, "%s", g_ms_menu_keys[c->menu_key_idx]);
        break;
    case MS_IT_UNSTUCK_KEY:
        c->unstuck_key_idx = (c->unstuck_key_idx < 0) ? 0 : ((c->unstuck_key_idx + delta + 7) % 7);
        snprintf(c->unstuck_key_raw, sizeof c->unstuck_key_raw, "%s", g_ms_unstuck_keys[c->unstuck_key_idx]);
        break;
    case MS_IT_DEBUG_MODE:     c->debug_mode = !c->debug_mode; break;
    default: return 0;
    }
    InterlockedExchange(&g_ms_unsaved, 1);
    return 1;
}
