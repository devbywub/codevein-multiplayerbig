// coop_jukebox.h — Dedicated WinMM MCI audio channel for optional Home Base Custom Jukebox mod (CoopJukebox)
// Runs strictly on CoopNative's worker thread using its own MCI alias ("cv_jukebox_bgm") and its own IPC file
// ("CoopNative.jbcmd"), so it never races with CoopNative.cmd or any other audio alias.
#pragma once

static int g_jb_playing = 0;
static int g_jb_ducked = 0;
static int g_jb_vol = 400; // 0..1000 MCI scale
static ULONGLONG g_jb_last_poll = 0;

static void jb_write_state(int playing, int ended) {
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%sCoopNative.jbstate", g_dir);
    FILE *f = fopen(p, "w");
    if (f) {
        fprintf(f, "playing=%d\nended=%d\n", playing ? 1 : 0, ended ? 1 : 0);
        fclose(f);
    }
}

static void jb_stop_internal(int write_state) {
    if (!g_em_mci) return;
    if (g_jb_playing) {
        g_em_mci("stop cv_jukebox_bgm", NULL, 0, NULL);
        g_em_mci("close cv_jukebox_bgm", NULL, 0, NULL);
        g_jb_playing = 0;
        g_jb_ducked = 0;
    }
    if (write_state) jb_write_state(0, 0);
}

static void jb_apply_vol_internal(int vol) {
    if (!g_em_mci || !g_jb_playing) return;
    if (vol < 0) vol = 0;
    if (vol > 1000) vol = 1000;
    char cmd[96];
    snprintf(cmd, sizeof cmd, "setaudio cv_jukebox_bgm volume to %d", vol);
    g_em_mci(cmd, NULL, 0, NULL);
}

static void jb_play_internal(const char *filepath, int vol) {
    if (!filepath || !filepath[0]) return;
    em_audio_init();
    if (!g_em_mci) return;
    jb_stop_internal(0);
    if (vol < 0) vol = 0;
    if (vol > 1000) vol = 1000;
    g_jb_vol = vol;

    char cmd[MAX_PATH + 128];
    snprintf(cmd, sizeof cmd, "open \"%s\" type mpegvideo alias cv_jukebox_bgm", filepath);
    if (g_em_mci(cmd, NULL, 0, NULL) == 0) {
        int eff = g_em_audio_playing ? 0 : g_jb_vol;
        g_jb_ducked = g_em_audio_playing ? 1 : 0;
        snprintf(cmd, sizeof cmd, "setaudio cv_jukebox_bgm volume to %d", eff);
        g_em_mci(cmd, NULL, 0, NULL);
        g_em_mci("play cv_jukebox_bgm", NULL, 0, NULL);
        g_jb_playing = 1;
        g_jb_last_poll = GetTickCount64();
        jb_write_state(1, 0);
        logf_("jukebox: playing '%s' (vol=%d)", filepath, g_jb_vol);
    } else {
        logf_("jukebox: FAILED to open '%s'", filepath);
        jb_write_state(0, 1);
    }
}

// Called on the worker thread every ~200 ms
static void jb_tick_worker(void) {
    // 1. Check dedicated command file plugins\CoopNative.jbcmd
    char path[MAX_PATH + 32];
    snprintf(path, sizeof path, "%sCoopNative.jbcmd", g_dir);
    FILE *f = _fsopen(path, "rb", _SH_DENYNO);
    if (f) {
        char buf[MAX_PATH + 128];
        size_t n = fread(buf, 1, sizeof buf - 1, f);
        buf[n] = 0;
        fclose(f);
        DeleteFileA(path);
        while (n > 0 && (buf[n - 1] == '\r' || buf[n - 1] == '\n' || buf[n - 1] == ' ')) buf[--n] = 0;

        if (strncmp(buf, "play ", 5) == 0) {
            // Format: play <vol0_1000>|<full_path>
            char *bar = strchr(buf + 5, '|');
            if (bar && bar[1]) {
                *bar = 0;
                int v = atoi(buf + 5);
                jb_play_internal(bar + 1, v);
            }
        } else if (strncmp(buf, "vol ", 4) == 0) {
            int v = atoi(buf + 4);
            if (v < 0) v = 0;
            if (v > 1000) v = 1000;
            g_jb_vol = v;
            if (g_jb_playing && !g_jb_ducked) jb_apply_vol_internal(g_jb_vol);
        } else if (strncmp(buf, "stop", 4) == 0) {
            jb_stop_internal(1);
        }
    }

    if (!g_jb_playing || !g_em_mci) return;

    // 2. Smoothly duck to 0 whenever another custom audio channel is active, restore when it finishes
    int want_duck = g_em_audio_playing ? 1 : 0;
    if (want_duck != g_jb_ducked) {
        g_jb_ducked = want_duck;
        jb_apply_vol_internal(g_jb_ducked ? 0 : g_jb_vol);
    }

    // 3. Poll track end every ~600 ms so Lua can auto-advance to next song
    ULONGLONG now = GetTickCount64();
    if (now - g_jb_last_poll >= 600) {
        g_jb_last_poll = now;
        char mode[64] = "";
        if (g_em_mci("status cv_jukebox_bgm mode", mode, sizeof mode, NULL) == 0) {
            if (_stricmp(mode, "stopped") == 0) {
                g_em_mci("close cv_jukebox_bgm", NULL, 0, NULL);
                g_jb_playing = 0;
                g_jb_ducked = 0;
                jb_write_state(0, 1);
            }
        }
    }
}
