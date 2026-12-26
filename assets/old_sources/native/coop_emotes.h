// coop_emotes.h — Native runtime skeletal animation + Fortnite .psa / .cvemote loader + synced MCI audio
// Included by coopnative.c. Hooks USkeletalMeshComponent::FillComponentSpaceTransforms (0x141CFF8D0)
// to blend custom humanoid animations onto BP_Player_C meshes without touching hair/cloth/face/weapons.
#pragma once

#define ADDR_FILL_CS_TRANSFORMS 0x141CFF8D0ULL

// Canonical 54 humanoid bones of Code Vein's Basic_Skeleton (indices 0..53)
#define EM_BONE_COUNT 54
#define EM_MAX_EMOTES 128
#define EM_MAX_ACTIVE 8
#define EM_POOL_SLOTS 8
#define EM_POOL_MAX_BONES 4096

static const char *const g_em_cv_bones[EM_BONE_COUNT] = {
    "Hips",             //  0
    "Spine",            //  1
    "Spine1",           //  2
    "Spine2",           //  3
    "Spine3",           //  4
    "Neck",             //  5
    "Neck1",            //  6
    "Head",             //  7
    "LeftShoulder",     //  8
    "LeftArm",          //  9
    "LeftForeArm",      // 10
    "LeftHand",         // 11
    "RightShoulder",    // 12
    "RightArm",         // 13
    "RightForeArm",     // 14
    "RightHand",        // 15
    "LeftUpLeg",        // 16
    "LeftLeg",          // 17
    "LeftFoot",         // 18
    "LeftToeBase",      // 19
    "RightUpLeg",       // 20
    "RightLeg",         // 21
    "RightFoot",        // 22
    "RightToeBase",     // 23
    // Left fingers (24..38)
    "LeftHandThumb1",   "LeftHandThumb2",   "LeftHandThumb3",
    "LeftHandIndex1",   "LeftHandIndex2",   "LeftHandIndex3",
    "LeftHandMiddle1",  "LeftHandMiddle2",  "LeftHandMiddle3",
    "LeftHandRing1",    "LeftHandRing2",    "LeftHandRing3",
    "LeftHandPinky1",   "LeftHandPinky2",   "LeftHandPinky3",
    // Right fingers (39..53)
    "RightHandThumb1",  "RightHandThumb2",  "RightHandThumb3",
    "RightHandIndex1",  "RightHandIndex2",  "RightHandIndex3",
    "RightHandMiddle1", "RightHandMiddle2", "RightHandMiddle3",
    "RightHandRing1",   "RightHandRing2",   "RightHandRing3",
    "RightHandPinky1",  "RightHandPinky2",  "RightHandPinky3"
};

// Parent index in g_em_cv_bones (-1 = CHARA_OFFSET, whose CS rot is Rx(-90 deg))
static const int8_t g_em_cv_parent[EM_BONE_COUNT] = {
    -1, //  0 Hips
     0, //  1 Spine
     1, //  2 Spine1
     2, //  3 Spine2
     3, //  4 Spine3
     4, //  5 Neck
     5, //  6 Neck1
     6, //  7 Head
     4, //  8 LeftShoulder
     8, //  9 LeftArm
     9, // 10 LeftForeArm
    10, // 11 LeftHand
     4, // 12 RightShoulder
    12, // 13 RightArm
    13, // 14 RightForeArm
    14, // 15 RightHand
     0, // 16 LeftUpLeg
    16, // 17 LeftLeg
    17, // 18 LeftFoot
    18, // 19 LeftToeBase
     0, // 20 RightUpLeg
    20, // 21 RightLeg
    21, // 22 RightFoot
    22, // 23 RightToeBase
    11, 24, 25, 11, 27, 28, 11, 30, 31, 11, 33, 34, 11, 36, 37,
    15, 39, 40, 15, 42, 43, 15, 45, 46, 15, 48, 49, 15, 51, 52
};

// Rest local quaternions (x, y, z, w) of Code Vein Basic_Skeleton (exact values from Basic_Skeleton.uasset)
// CHARA_OFFSET CS quat = (-0.70710678f, 0, 0, 0.70710678f)
// LeftArm locQ = (0, 0, +0.38268343f, 0.92387953f), RightArm locQ = (0, 0, -0.38268343f, 0.92387953f)
// All other core bones have identity local quat (0, 0, 0, 1)
static void em_cv_rest_local_q(int b, float q[4]) {
    if (b == 9) { q[0] = 0.0f; q[1] = 0.0f; q[2] =  0.38268343f; q[3] = 0.92387953f; return; }
    if (b == 13){ q[0] = 0.0f; q[1] = 0.0f; q[2] = -0.38268343f; q[3] = 0.92387953f; return; }
    q[0] = 0.0f; q[1] = 0.0f; q[2] = 0.0f; q[3] = 1.0f;
}

typedef struct {
    float rot[4];   // x, y, z, w
    float trans[4]; // x, y, z, 0
    float scale[4]; // x, y, z, 0
} em_ftransform_t;

typedef struct {
    em_ftransform_t *data;
    int32_t num;
    int32_t max;
} em_tarray_tf_t;

typedef void (*em_fcst_fn)(void *mesh_comp, const void *skel_mesh, const em_tarray_tf_t *local_atoms, void *out_space_bases);
static em_fcst_fn g_orig_fcst;

// Quaternion & Vector math helpers
static inline void em_qnorm(float q[4]) {
    float l = sqrtf(q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3]);
    if (l > 1e-6f) { float inv = 1.0f / l; q[0]*=inv; q[1]*=inv; q[2]*=inv; q[3]*=inv; }
    else { q[0]=0; q[1]=0; q[2]=0; q[3]=1; }
}
static inline void em_qconj(const float a[4], float out[4]) {
    out[0] = -a[0]; out[1] = -a[1]; out[2] = -a[2]; out[3] = a[3];
}
static inline void em_qmul(const float a[4], const float b[4], float out[4]) {
    float x = a[3]*b[0] + a[0]*b[3] + a[1]*b[2] - a[2]*b[1];
    float y = a[3]*b[1] - a[0]*b[2] + a[1]*b[3] + a[2]*b[0];
    float z = a[3]*b[2] + a[0]*b[1] - a[1]*b[0] + a[2]*b[3];
    float w = a[3]*b[3] - a[0]*b[0] - a[1]*b[1] - a[2]*b[2];
    out[0] = x; out[1] = y; out[2] = z; out[3] = w;
}
static inline void em_qrot(const float q[4], const float v[3], float out[3]) {
    float tx = 2.0f * (q[1]*v[2] - q[2]*v[1]);
    float ty = 2.0f * (q[2]*v[0] - q[0]*v[2]);
    float tz = 2.0f * (q[0]*v[1] - q[1]*v[0]);
    out[0] = v[0] + q[3]*tx + q[1]*tz - q[2]*ty;
    out[1] = v[1] + q[3]*ty + q[2]*tx - q[0]*tz;
    out[2] = v[2] + q[3]*tz + q[0]*ty - q[1]*tx;
}
static inline void em_qslerp(const float a[4], const float b[4], float t, float out[4]) {
    float bx = b[0], by = b[1], bz = b[2], bw = b[3];
    float dot = a[0]*bx + a[1]*by + a[2]*bz + a[3]*bw;
    if (dot < 0.0f) { dot = -dot; bx = -bx; by = -by; bz = -bz; bw = -bw; }
    if (dot > 0.9995f) {
        out[0] = a[0] + t * (bx - a[0]);
        out[1] = a[1] + t * (by - a[1]);
        out[2] = a[2] + t * (bz - a[2]);
        out[3] = a[3] + t * (bw - a[3]);
        em_qnorm(out);
        return;
    }
    float th0 = acosf(dot < 1.0f ? dot : 1.0f);
    float s0 = sinf(th0);
    float w0 = sinf((1.0f - t) * th0) / s0;
    float w1 = sinf(t * th0) / s0;
    out[0] = w0 * a[0] + w1 * bx;
    out[1] = w0 * a[1] + w1 * by;
    out[2] = w0 * a[2] + w1 * bz;
    out[3] = w0 * a[3] + w1 * bw;
    em_qnorm(out);
}
static void em_qfrom_vecs(const float u0[3], const float v0[3], float out[4]) {
    float lu = sqrtf(u0[0]*u0[0] + u0[1]*u0[1] + u0[2]*u0[2]);
    float lv = sqrtf(v0[0]*v0[0] + v0[1]*v0[1] + v0[2]*v0[2]);
    if (lu < 1e-5f || lv < 1e-5f) { out[0]=0; out[1]=0; out[2]=0; out[3]=1; return; }
    float u[3] = { u0[0]/lu, u0[1]/lu, u0[2]/lu };
    float v[3] = { v0[0]/lv, v0[1]/lv, v0[2]/lv };
    float d = u[0]*v[0] + u[1]*v[1] + u[2]*v[2];
    if (d > 0.9999f) { out[0]=0; out[1]=0; out[2]=0; out[3]=1; return; }
    if (d < -0.9999f) { out[0]=0; out[1]=1; out[2]=0; out[3]=0; return; }
    out[0] = u[1]*v[2] - u[2]*v[1];
    out[1] = u[2]*v[0] - u[0]*v[2];
    out[2] = u[0]*v[1] - u[1]*v[0];
    out[3] = 1.0f + d;
    em_qnorm(out);
}

// Emote clip stored in canonical Code Vein Basic_Skeleton local space
typedef struct {
    char id[64];          // filename stem (e.g. "01_Default_Dance" or "Emote_Floss")
    char display[96];     // pretty display name
    char audio[MAX_PATH]; // optional .mp3 or .wav path
    char source[16];      // "cvemote" or "psa"
    uint32_t hash24;      // 24-bit FNV-1a hash of lowercase id (1..0xFFFFFF)
    int loop;
    float fps;
    int num_frames;
    uint64_t bone_mask;   // bit i set if bone i in g_em_cv_bones is animated
    // Packed frames: frame f, bone b -> quats[(f * EM_BONE_COUNT + b) * 4]
    float *quats;
    // Per-frame Hips delta translation in CHARA_OFFSET local space (cm): hips_delta[f * 3]
    float *hips_delta;
} em_clip_t;

// Active emote playback slot bound to a specific USkeletalMeshComponent*
typedef struct {
    uintptr_t mesh;
    int clip_idx;
    ULONGLONG start_ms;
    ULONGLONG stop_ms;    // 0 = playing, >0 = fading out
    float rate;
    int16_t bone_map[EM_BONE_COUNT]; // mesh bone index per canonical bone (-1 if absent)
    int is_local;
} em_active_t;

static SRWLOCK g_em_lock = SRWLOCK_INIT;
static em_clip_t g_em_clips[EM_MAX_EMOTES];
static int g_em_clip_n = 0;
static em_active_t g_em_active[EM_MAX_ACTIVE];
static volatile LONG g_em_active_n = 0;
static volatile LONG g_em_hooked = 0;
static volatile LONG g_em_audio_on = 1;
static volatile LONG g_em_volume = 25; // 0..100 (default 25% so music balances cleanly with game SFX)
static volatile LONG g_em_vol_dirty = 0; // set by any thread; applied on worker thread that owns MCI alias!

// Bone-map cache keyed by USkeletalMeshComponent* (populated by Lua "emotebones <meshHex> i0,i1,...")
#define EM_BMAP_CACHE 16
static struct {
    uintptr_t mesh;
    int16_t map[EM_BONE_COUNT];
} g_em_bmap[EM_BMAP_CACHE];

// Pre-allocated 16-byte aligned scratch buffers for FillComponentSpaceTransforms (worker-thread safe)
static em_ftransform_t *g_em_pool[EM_POOL_SLOTS];
static volatile LONG g_em_pool_busy = 0;

static em_ftransform_t *em_pool_acquire(int *out_slot) {
    for (int i = 0; i < EM_POOL_SLOTS; i++) {
        LONG bit = (1L << i);
        if (!(g_em_pool_busy & bit)) {
            if ((InterlockedOr(&g_em_pool_busy, bit) & bit) == 0) {
                if (!g_em_pool[i]) g_em_pool[i] = (em_ftransform_t *)_aligned_malloc(EM_POOL_MAX_BONES * sizeof(em_ftransform_t), 16);
                *out_slot = i;
                return g_em_pool[i];
            }
        }
    }
    *out_slot = -1;
    return (em_ftransform_t *)_aligned_malloc(EM_POOL_MAX_BONES * sizeof(em_ftransform_t), 16);
}
static void em_pool_release(em_ftransform_t *buf, int slot) {
    if (slot >= 0) InterlockedAnd(&g_em_pool_busy, ~(1L << slot));
    else if (buf) _aligned_free(buf);
}

static uint32_t em_hash24(const char *s) {
    uint32_t h = 2166136261u;
    for (; *s; s++) {
        uint8_t c = (uint8_t)tolower((unsigned char)*s);
        h = (h ^ c) * 16777619u;
    }
    h = (h ^ (h >> 24)) & 0x00FFFFFFu;
    return h ? h : 1u;
}

// ---- Synced Audio via system C:\Windows\System32\winmm.dll (never touches ASI Loader winmm.dll) ----
typedef DWORD (WINAPI *em_mci_fn)(const char *, char *, UINT, HWND);
static em_mci_fn g_em_mci = NULL;
static int g_em_audio_playing = 0;
static char g_em_audio_cur[MAX_PATH] = "";
static CRITICAL_SECTION g_em_audio_cs;
static int g_em_audio_cs_init = 0;

static void em_audio_init(void) {
    if (!g_em_audio_cs_init) { InitializeCriticalSection(&g_em_audio_cs); g_em_audio_cs_init = 1; }
    if (g_em_mci) return;
    char sysdir[MAX_PATH], path[MAX_PATH + 32];
    if (GetSystemDirectoryA(sysdir, sizeof sysdir)) {
        snprintf(path, sizeof path, "%s\\winmm.dll", sysdir);
        HMODULE h = LoadLibraryA(path);
        if (h) g_em_mci = (em_mci_fn)GetProcAddress(h, "mciSendStringA");
    }
}
static void em_audio_stop(void) {
    if (!g_em_mci || !g_em_audio_cs_init) return;
    EnterCriticalSection(&g_em_audio_cs);
    if (g_em_audio_playing) {
        g_em_mci("stop cv_emote_bgm", NULL, 0, NULL);
        g_em_mci("close cv_emote_bgm", NULL, 0, NULL);
        g_em_audio_playing = 0;
        g_em_audio_cur[0] = 0;
    }
    LeaveCriticalSection(&g_em_audio_cs);
}
// Helper: persist emote_volume to CoopNative.ini & seamless_coop_settings.ini
static void em_persist_volume_file(const char *path, const char *key, int vol, const char *sep) {
    FILE *rf = _fsopen(path, "rb", _SH_DENYNO);
    if (!rf) return;
    char *buf = (char *)malloc(32768);
    if (!buf) { fclose(rf); return; }
    size_t nr = fread(buf, 1, 32767, rf);
    buf[nr] = 0;
    fclose(rf);
    char *out = (char *)malloc(33000);
    if (!out) { free(buf); return; }
    size_t o = 0, kl = strlen(key);
    int replaced = 0;
    char *p = buf;
    while (*p) {
        char *e = strpbrk(p, "\r\n");
        size_t len = e ? (size_t)(e - p) : strlen(p);
        const char *q = p;
        while (q < p + len && (*q == ' ' || *q == '\t')) q++;
        if ((size_t)(p + len - q) > kl && _strnicmp(q, key, kl) == 0) {
            const char *v = q + kl;
            while (v < p + len && (*v == ' ' || *v == '\t')) v++;
            if (v < p + len && *v == '=') {
                o += (size_t)snprintf(out + o, 32900 - o, "%s%s%d\r\n", key, sep, vol);
                replaced = 1;
                p = e ? (*e == '\r' && e[1] == '\n' ? e + 2 : e + 1) : p + len;
                continue;
            }
        }
        if (o + len + 4 < 32900) {
            memcpy(out + o, p, len); o += len;
            out[o++] = '\r'; out[o++] = '\n';
        }
        p = e ? (*e == '\r' && e[1] == '\n' ? e + 2 : e + 1) : p + len;
    }
    if (!replaced && o + 40 < 32900) o += (size_t)snprintf(out + o, 32900 - o, "%s%s%d\r\n", key, sep, vol);
    FILE *wf = fopen(path, "wb");
    if (wf) { fwrite(out, 1, o, wf); fclose(wf); }
    free(buf); free(out);
}

static void em_audio_set_volume(int vol, int persist) {
    if (vol < 0) vol = 0; if (vol > 100) vol = 100;
    InterlockedExchange(&g_em_volume, (LONG)vol);
    // MCI aliases are thread-affine! Signal worker thread to apply setaudio on its own thread.
    InterlockedExchange(&g_em_vol_dirty, 1);
    if (persist) {
        char p1[MAX_PATH + 32], p2[MAX_PATH + 64];
        snprintf(p1, sizeof p1, "%sCoopNative.ini", g_dir);
        snprintf(p2, sizeof p2, "%s..\\seamless_coop_settings.ini", g_dir);
        em_persist_volume_file(p1, "emote_volume", vol, "=");
        em_persist_volume_file(p2, "emote_volume", vol, " = ");
    }
}

// MUST be called on the worker thread (the same thread that called em_audio_play / mciSendStringA open!)
static void em_audio_tick_worker(void) {
    if (!InterlockedExchange(&g_em_vol_dirty, 0)) return;
    if (!g_em_mci || !g_em_audio_cs_init) return;
    int vol = (int)g_em_volume;
    if (vol < 0) vol = 0; if (vol > 100) vol = 100;
    EnterCriticalSection(&g_em_audio_cs);
    if (g_em_audio_playing) {
        char cmd[96];
        snprintf(cmd, sizeof cmd, "setaudio cv_emote_bgm volume to %d", vol * 10);
        DWORD rc = g_em_mci(cmd, NULL, 0, NULL);
        logf_("emotes: live MCI volume -> %d%% (rc=%lu)", vol, (unsigned long)rc);
    }
    LeaveCriticalSection(&g_em_audio_cs);
}
static void em_audio_play(const char *filepath, int loop) {
    if (!g_em_audio_on || !filepath || !filepath[0]) return;
    em_audio_init();
    if (!g_em_mci) return;
    EnterCriticalSection(&g_em_audio_cs);
    if (g_em_audio_playing) {
        g_em_mci("stop cv_emote_bgm", NULL, 0, NULL);
        g_em_mci("close cv_emote_bgm", NULL, 0, NULL);
        g_em_audio_playing = 0;
    }
    char cmd[MAX_PATH + 128];
    snprintf(cmd, sizeof cmd, "open \"%s\" type mpegvideo alias cv_emote_bgm", filepath);
    if (g_em_mci(cmd, NULL, 0, NULL) == 0) {
        int vol = (int)g_em_volume;
        if (vol < 0) vol = 0; if (vol > 100) vol = 100;
        snprintf(cmd, sizeof cmd, "setaudio cv_emote_bgm volume to %d", vol * 10);
        g_em_mci(cmd, NULL, 0, NULL);
        g_em_mci(loop ? "play cv_emote_bgm repeat" : "play cv_emote_bgm", NULL, 0, NULL);
        g_em_audio_playing = 1;
        snprintf(g_em_audio_cur, sizeof g_em_audio_cur, "%s", filepath);
    }
    LeaveCriticalSection(&g_em_audio_cs);
}

// ---- Map Fortnite / UE Mannequin / Mixamo / Code Vein bone names -> g_em_cv_bones index ----
static int em_map_bone_name(const char *raw) {
    if (!raw || !raw[0]) return -1;
    // Strip mixamorig: prefix if present
    const char *s = raw;
    if (_strnicmp(s, "mixamorig:", 10) == 0) s += 10;
    else if (_strnicmp(s, "mixamorig_", 10) == 0) s += 10;

    // 1. Direct match against Code Vein Basic_Skeleton names
    for (int i = 0; i < EM_BONE_COUNT; i++) {
        if (_stricmp(s, g_em_cv_bones[i]) == 0) return i;
    }
    // 2. Fortnite / UE4 / UE5 Mannequin bone names
    static const struct { const char *src; int dst; } tbl[] = {
        { "pelvis", 0 },
        { "spine_01", 1 }, { "spine_02", 2 }, { "spine_03", 3 }, { "spine_04", 4 }, { "spine_05", 4 },
        { "neck_01", 5 }, { "neck_02", 6 }, { "head", 7 },
        { "clavicle_l", 8 }, { "upperarm_l", 9 }, { "lowerarm_l", 10 }, { "hand_l", 11 },
        { "clavicle_r", 12 }, { "upperarm_r", 13 }, { "lowerarm_r", 14 }, { "hand_r", 15 },
        { "thigh_l", 16 }, { "calf_l", 17 }, { "foot_l", 18 }, { "ball_l", 19 },
        { "thigh_r", 20 }, { "calf_r", 21 }, { "foot_r", 22 }, { "ball_r", 23 },
        // Fortnite / UE4 fingers
        { "thumb_01_l", 24 }, { "thumb_02_l", 25 }, { "thumb_03_l", 26 },
        { "index_01_l", 27 }, { "index_02_l", 28 }, { "index_03_l", 29 },
        { "middle_01_l", 30 }, { "middle_02_l", 31 }, { "middle_03_l", 32 },
        { "ring_01_l", 33 }, { "ring_02_l", 34 }, { "ring_03_l", 35 },
        { "pinky_01_l", 36 }, { "pinky_02_l", 37 }, { "pinky_03_l", 38 },
        { "thumb_01_r", 39 }, { "thumb_02_r", 40 }, { "thumb_03_r", 41 },
        { "index_01_r", 42 }, { "index_02_r", 43 }, { "index_03_r", 44 },
        { "middle_01_r", 45 }, { "middle_02_r", 46 }, { "middle_03_r", 47 },
        { "ring_01_r", 48 }, { "ring_02_r", 49 }, { "ring_03_r", 50 },
        { "pinky_01_r", 51 }, { "pinky_02_r", 52 }, { "pinky_03_r", 53 },
        // Alternate naming (L_*, R_*, etc.)
        { "l_clavicle", 8 }, { "l_upperarm", 9 }, { "l_forearm", 10 }, { "l_hand", 11 },
        { "r_clavicle", 12 }, { "r_upperarm", 13 }, { "r_forearm", 14 }, { "r_hand", 15 },
        { "l_thigh", 16 }, { "l_calf", 17 }, { "l_foot", 18 }, { "l_toe", 19 },
        { "r_thigh", 20 }, { "r_calf", 21 }, { "r_foot", 22 }, { "r_toe", 23 },
    };
    for (size_t i = 0; i < sizeof(tbl)/sizeof(tbl[0]); i++) {
        if (_stricmp(s, tbl[i].src) == 0) return tbl[i].dst;
    }
    return -1;
}

static void em_pretty_name(const char *stem, char *out, size_t n) {
    // Strip leading "01_" numeric sort prefix if present, replace '_' with ' '
    const char *s = stem;
    if (isdigit((unsigned char)s[0]) && isdigit((unsigned char)s[1]) && (s[2] == '_' || s[2] == '-')) s += 3;
    if (_strnicmp(s, "Emote_", 6) == 0) s += 6;
    else if (_strnicmp(s, "EID_", 4) == 0) s += 4;
    size_t j = 0;
    for (; *s && j + 1 < n; s++) {
        char c = *s;
        if (c == '_' || c == '-') c = ' ';
        out[j++] = c;
    }
    out[j] = 0;
    if (!out[0]) snprintf(out, n, "%s", stem);
}

static void em_find_audio(const char *dir, const char *stem, char *out, size_t n) {
    static const char *const exts[] = { ".mp3", ".wav", ".wma" };
    out[0] = 0;
    for (int i = 0; i < 3; i++) {
        char p[MAX_PATH];
        snprintf(p, sizeof p, "%s\\%s%s", dir, stem, exts[i]);
        if (GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES) {
            snprintf(out, n, "%s", p);
            return;
        }
    }
}

// ---- Loader 1: Compact Binary .cvemote format ("CVEM", v1) ----
// Header (24 bytes):
//   char magic[4] = "CVEM"
//   uint16_t ver = 1, uint16_t flags (bit0 = loop)
//   uint32_t num_frames, float fps
//   uint64_t bone_mask
// Body:
//   num_frames * 3 floats: hips_delta (x, y, z in CHARA_OFFSET local space)
//   num_frames * EM_BONE_COUNT * 4 floats: local bone quats (x, y, z, w)
static int em_load_cvemote(const char *path, em_clip_t *c) {
    FILE *f = _fsopen(path, "rb", _SH_DENYNO);
    if (!f) return 0;
    struct {
        char magic[4];
        uint16_t ver;
        uint16_t flags;
        uint32_t num_frames;
        float fps;
        uint64_t bone_mask;
    } hdr;
    if (fread(&hdr, sizeof hdr, 1, f) != 1 || memcmp(hdr.magic, "CVEM", 4) != 0 || hdr.ver != 1 ||
        hdr.num_frames < 1 || hdr.num_frames > 30000 || hdr.fps < 1.0f || hdr.fps > 240.0f) {
        fclose(f); return 0;
    }
    size_t hsz = (size_t)hdr.num_frames * 3 * sizeof(float);
    size_t qsz = (size_t)hdr.num_frames * EM_BONE_COUNT * 4 * sizeof(float);
    float *hd = (float *)malloc(hsz);
    float *qd = (float *)malloc(qsz);
    if (!hd || !qd || fread(hd, 1, hsz, f) != hsz || fread(qd, 1, qsz, f) != qsz) {
        free(hd); free(qd); fclose(f); return 0;
    }
    fclose(f);
    c->loop = (hdr.flags & 1) ? 1 : 0;
    c->fps = hdr.fps;
    c->num_frames = (int)hdr.num_frames;
    c->bone_mask = hdr.bone_mask;
    c->hips_delta = hd;
    c->quats = qd;
    strcpy(c->source, "cvemote");
    return 1;
}

// ---- Loader 2: Direct ActorX .psa loader (Fortnite / FModel / FortnitePorting / UEViewer) ----
#pragma pack(push, 1)
typedef struct { char id[20]; int32_t typeflag; int32_t data_size; int32_t data_count; } psa_chunk_t;
typedef struct {
    char name[64]; uint32_t flags; int32_t num_children; int32_t parent_index;
    float qx, qy, qz, qw; float px, py, pz; float length; float xsize, ysize, zsize;
} psa_bone_t;
typedef struct {
    char name[64]; char group[64]; int32_t total_bones; int32_t root_include;
    int32_t key_comp; int32_t key_quotum; float key_red; float track_time; float anim_rate;
    int32_t start_bone; int32_t first_raw_frame; int32_t num_raw_frames;
} psa_anim_t;
typedef struct { float px, py, pz; float qx, qy, qz, qw; float time; } psa_key_t;
#pragma pack(pop)

static int em_load_psa(const char *path, em_clip_t *c) {
    FILE *f = _fsopen(path, "rb", _SH_DENYNO);
    if (!f) return 0;
    psa_chunk_t ch;
    if (fread(&ch, sizeof ch, 1, f) != 1 || strncmp(ch.id, "ANIMHEAD", 8) != 0) { fclose(f); return 0; }

    psa_bone_t *bones = NULL; int nbones = 0;
    psa_anim_t anim; int has_anim = 0;
    psa_key_t *keys = NULL; int nkeys = 0;

    while (fread(&ch, sizeof ch, 1, f) == 1) {
        size_t bytes = (size_t)ch.data_size * (size_t)ch.data_count;
        if (strncmp(ch.id, "BONENAMES", 9) == 0 && ch.data_size == (int32_t)sizeof(psa_bone_t) && ch.data_count > 0 && ch.data_count <= 2048) {
            bones = (psa_bone_t *)malloc(bytes);
            if (!bones || fread(bones, 1, bytes, f) != bytes) { free(bones); bones = NULL; break; }
            nbones = ch.data_count;
        } else if (strncmp(ch.id, "ANIMINFO", 8) == 0 && ch.data_size == (int32_t)sizeof(psa_anim_t) && ch.data_count >= 1) {
            if (fread(&anim, sizeof anim, 1, f) != 1) break;
            has_anim = 1;
            if (ch.data_count > 1) fseek(f, (long)(bytes - sizeof anim), SEEK_CUR);
        } else if (strncmp(ch.id, "ANIMKEYS", 8) == 0 && ch.data_size == (int32_t)sizeof(psa_key_t) && ch.data_count > 0 && ch.data_count <= 4000000) {
            keys = (psa_key_t *)malloc(bytes);
            if (!keys || fread(keys, 1, bytes, f) != bytes) { free(keys); keys = NULL; break; }
            nkeys = ch.data_count;
        } else {
            if (bytes > 0) fseek(f, (long)bytes, SEEK_CUR);
        }
    }
    fclose(f);

    if (!bones || !has_anim || !keys || nbones < 5 || anim.num_raw_frames < 1 || anim.num_raw_frames > 30000) {
        free(bones); free(keys); return 0;
    }
    int nframes = anim.num_raw_frames;
    int first = anim.first_raw_frame;
    if ((size_t)(first + nframes) * (size_t)nbones > (size_t)nkeys) {
        free(bones); free(keys); return 0;
    }

    // Build source bone -> canonical CV bone map (and reverse map cv_to_src[cv] = best src index)
    int cv_to_src[EM_BONE_COUNT];
    for (int i = 0; i < EM_BONE_COUNT; i++) cv_to_src[i] = -1;
    uint64_t mask = 0;
    for (int i = 0; i < nbones; i++) {
        char bn[65]; memcpy(bn, bones[i].name, 64); bn[64] = 0;
        int cv = em_map_bone_name(bn);
        if (cv >= 0 && cv_to_src[cv] < 0) {
            cv_to_src[cv] = i;
            mask |= (1ULL << cv);
        }
    }
    if ((mask & 1ULL) == 0) { free(bones); free(keys); return 0; } // must have pelvis/Hips

    // Precompute Code Vein Basic_Skeleton component-space rest rotations
    const float q_chara[4] = { -0.70710678f, 0.0f, 0.0f, 0.70710678f };
    float q_chara_inv[4]; em_qconj(q_chara, q_chara_inv);
    float cv_rest_cs[EM_BONE_COUNT][4];
    for (int i = 0; i < EM_BONE_COUNT; i++) {
        float lq[4]; em_cv_rest_local_q(i, lq);
        int par = g_em_cv_parent[i];
        em_qmul(par < 0 ? q_chara : cv_rest_cs[par], lq, cv_rest_cs[i]);
        em_qnorm(cv_rest_cs[i]);
    }

    // Compute source rest-pose component-space rotations & positions
    // ActorX .psa convention: non-root bones store conjugated quaternion (x, y, z, -w)
    float *s_rest_cs_q = (float *)calloc((size_t)nbones * 4, sizeof(float));
    float *s_rest_cs_p = (float *)calloc((size_t)nbones * 3, sizeof(float));
    float *s_anim_cs_q = (float *)calloc((size_t)nbones * 4, sizeof(float));
    float *s_anim_cs_p = (float *)calloc((size_t)nbones * 3, sizeof(float));
    float *hd = (float *)calloc((size_t)nframes * 3, sizeof(float));
    float *qd = (float *)calloc((size_t)nframes * EM_BONE_COUNT * 4, sizeof(float));
    if (!s_rest_cs_q || !s_rest_cs_p || !s_anim_cs_q || !s_anim_cs_p || !hd || !qd) {
        free(bones); free(keys); free(s_rest_cs_q); free(s_rest_cs_p); free(s_anim_cs_q); free(s_anim_cs_p); free(hd); free(qd);
        return 0;
    }

    for (int i = 0; i < nbones; i++) {
        int par = bones[i].parent_index;
        int is_root = (i == 0 || par < 0 || par >= i);
        float lq[4] = { bones[i].qx, bones[i].qy, bones[i].qz, is_root ? bones[i].qw : -bones[i].qw };
        em_qnorm(lq);
        float lp[3] = { bones[i].px, bones[i].py, bones[i].pz };
        if (is_root) {
            memcpy(&s_rest_cs_q[i*4], lq, 16);
            memcpy(&s_rest_cs_p[i*3], lp, 12);
        } else {
            em_qmul(&s_rest_cs_q[par*4], lq, &s_rest_cs_q[i*4]);
            em_qnorm(&s_rest_cs_q[i*4]);
            float rp[3]; em_qrot(&s_rest_cs_q[par*4], lp, rp);
            s_rest_cs_p[i*3+0] = s_rest_cs_p[par*3+0] + rp[0];
            s_rest_cs_p[i*3+1] = s_rest_cs_p[par*3+1] + rp[1];
            s_rest_cs_p[i*3+2] = s_rest_cs_p[par*3+2] + rp[2];
        }
    }

    // Auto-align arm A-pose / T-pose difference between source skeleton and Code Vein 45-deg A-pose
    float arm_corr_l[4] = {0,0,0,1}, arm_corr_r[4] = {0,0,0,1};
    if (cv_to_src[9] >= 0 && cv_to_src[10] >= 0) {
        int u = cv_to_src[9], l = cv_to_src[10];
        float sv[3] = { s_rest_cs_p[l*3]-s_rest_cs_p[u*3], s_rest_cs_p[l*3+1]-s_rest_cs_p[u*3+1], s_rest_cs_p[l*3+2]-s_rest_cs_p[u*3+2] };
        float tv[3] = { 0.70710678f, 0.0f, -0.70710678f }; // CV LeftArm -> LeftForeArm (+X, -Z)
        em_qfrom_vecs(tv, sv, arm_corr_l);
    }
    if (cv_to_src[13] >= 0 && cv_to_src[14] >= 0) {
        int u = cv_to_src[13], l = cv_to_src[14];
        float sv[3] = { s_rest_cs_p[l*3]-s_rest_cs_p[u*3], s_rest_cs_p[l*3+1]-s_rest_cs_p[u*3+1], s_rest_cs_p[l*3+2]-s_rest_cs_p[u*3+2] };
        float tv[3] = { -0.70710678f, 0.0f, -0.70710678f }; // CV RightArm -> RightForeArm (-X, -Z)
        em_qfrom_vecs(tv, sv, arm_corr_r);
    }

    int src_hips = cv_to_src[0];
    float src_hips_z = fabsf(s_rest_cs_p[src_hips*3 + 2]);
    float hips_scale = (src_hips_z > 30.0f && src_hips_z < 200.0f) ? (100.0f / src_hips_z) : 1.0f;

    // Retarget every frame into Code Vein local space
    for (int fr = 0; fr < nframes; fr++) {
        const psa_key_t *fk = &keys[(size_t)(first + fr) * (size_t)nbones];
        for (int i = 0; i < nbones; i++) {
            int par = bones[i].parent_index;
            int is_root = (i == 0 || par < 0 || par >= i);
            float lq[4] = { fk[i].qx, fk[i].qy, fk[i].qz, is_root ? fk[i].qw : -fk[i].qw };
            em_qnorm(lq);
            float lp[3] = { fk[i].px, fk[i].py, fk[i].pz };
            if (is_root) {
                memcpy(&s_anim_cs_q[i*4], lq, 16);
                memcpy(&s_anim_cs_p[i*3], lp, 12);
            } else {
                em_qmul(&s_anim_cs_q[par*4], lq, &s_anim_cs_q[i*4]);
                em_qnorm(&s_anim_cs_q[i*4]);
                float rp[3]; em_qrot(&s_anim_cs_q[par*4], lp, rp);
                s_anim_cs_p[i*3+0] = s_anim_cs_p[par*3+0] + rp[0];
                s_anim_cs_p[i*3+1] = s_anim_cs_p[par*3+1] + rp[1];
                s_anim_cs_p[i*3+2] = s_anim_cs_p[par*3+2] + rp[2];
            }
        }

        // Hips translation delta (component space -> CHARA_OFFSET local space), clamp horizontal drift to +/-65 cm
        float dhx = (s_anim_cs_p[src_hips*3+0] - s_rest_cs_p[src_hips*3+0]) * hips_scale;
        float dhy = (s_anim_cs_p[src_hips*3+1] - s_rest_cs_p[src_hips*3+1]) * hips_scale;
        float dhz = (s_anim_cs_p[src_hips*3+2] - s_rest_cs_p[src_hips*3+2]) * hips_scale;
        if (dhx > 65.0f) dhx = 65.0f; else if (dhx < -65.0f) dhx = -65.0f;
        if (dhy > 65.0f) dhy = 65.0f; else if (dhy < -65.0f) dhy = -65.0f;
        if (dhz > 90.0f) dhz = 90.0f; else if (dhz < -65.0f) dhz = -65.0f;
        float dh_cs[3] = { dhx, dhy, dhz };
        em_qrot(q_chara_inv, dh_cs, &hd[fr*3]);

        // Compute target CS rotation for each canonical CV bone, then convert to CV local rotation
        float cv_anim_cs[EM_BONE_COUNT][4];
        for (int b = 0; b < EM_BONE_COUNT; b++) {
            int par = g_em_cv_parent[b];
            const float *par_cs = (par < 0) ? q_chara : cv_anim_cs[par];
            int si = cv_to_src[b];
            if (si >= 0) {
                float s_rest_inv[4], delta[4], t_cs[4];
                em_qconj(&s_rest_cs_q[si*4], s_rest_inv);
                em_qmul(&s_anim_cs_q[si*4], s_rest_inv, delta);
                em_qnorm(delta);
                // Apply optional A-pose/T-pose alignment on left/right arm chains
                const float *ac = NULL;
                if (b == 9 || b == 10 || b == 11) ac = arm_corr_l;
                else if (b == 13 || b == 14 || b == 15) ac = arm_corr_r;
                if (ac) {
                    float tmp[4];
                    em_qmul(ac, cv_rest_cs[b], tmp);
                    em_qmul(delta, tmp, t_cs);
                } else {
                    em_qmul(delta, cv_rest_cs[b], t_cs);
                }
                em_qnorm(t_cs);
                memcpy(cv_anim_cs[b], t_cs, 16);
                float par_inv[4]; em_qconj(par_cs, par_inv);
                float *dst = &qd[(fr * EM_BONE_COUNT + b) * 4];
                em_qmul(par_inv, t_cs, dst);
                em_qnorm(dst);
            } else {
                // Keep rest local rotation relative to animated parent
                float lq[4]; em_cv_rest_local_q(b, lq);
                em_qmul(par_cs, lq, cv_anim_cs[b]);
                em_qnorm(cv_anim_cs[b]);
                memcpy(&qd[(fr * EM_BONE_COUNT + b) * 4], lq, 16);
            }
        }
    }

    free(bones); free(keys); free(s_rest_cs_q); free(s_rest_cs_p); free(s_anim_cs_q); free(s_anim_cs_p);
    c->loop = 1;
    c->fps = (anim.anim_rate > 1.0f && anim.anim_rate <= 240.0f) ? anim.anim_rate : 30.0f;
    c->num_frames = nframes;
    c->bone_mask = mask;
    c->hips_delta = hd;
    c->quats = qd;
    strcpy(c->source, "psa");
    return 1;
}

static int em_cmp_clip(const void *a, const void *b) {
    return _stricmp(((const em_clip_t *)a)->id, ((const em_clip_t *)b)->id);
}

static void em_scan_one_dir(const char *emdir) {
    static const char *const exts[2] = { "*.cvemote", "*.psa" };
    char pat[MAX_PATH];
    for (int pass = 0; pass < 2; pass++) {
        snprintf(pat, sizeof pat, "%s\\%s", emdir, exts[pass]);
        WIN32_FIND_DATAA fd;
        HANDLE hf = FindFirstFileA(pat, &fd);
        if (hf == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            if (g_em_clip_n >= EM_MAX_EMOTES) break;
            char stem[64];
            snprintf(stem, sizeof stem, "%s", fd.cFileName);
            char *dot = strrchr(stem, '.');
            if (dot) *dot = 0;
            if (!stem[0]) continue;
            int dup = 0;
            for (int k = 0; k < g_em_clip_n; k++) if (_stricmp(g_em_clips[k].id, stem) == 0) { dup = 1; break; }
            if (dup) continue;

            char full[MAX_PATH];
            snprintf(full, sizeof full, "%s\\%s", emdir, fd.cFileName);
            em_clip_t tmp;
            memset(&tmp, 0, sizeof tmp);
            snprintf(tmp.id, sizeof tmp.id, "%s", stem);
            em_pretty_name(stem, tmp.display, sizeof tmp.display);
            tmp.hash24 = em_hash24(stem);
            em_find_audio(emdir, stem, tmp.audio, sizeof tmp.audio);

            int ok = (pass == 0) ? em_load_cvemote(full, &tmp) : em_load_psa(full, &tmp);
            if (ok) {
                g_em_clips[g_em_clip_n++] = tmp;
                logf_("emotes: loaded %s '%s' (%d frames @ %.1f fps, audio=%s, hash=%u)",
                      tmp.source, tmp.display, tmp.num_frames, tmp.fps, tmp.audio[0] ? "yes" : "no", (unsigned)tmp.hash24);
            } else {
                logf_("emotes: FAILED to load %s", fd.cFileName);
            }
        } while (FindNextFileA(hf, &fd));
        FindClose(hf);
    }
}

static void em_scan_dir(void) {
    AcquireSRWLockExclusive(&g_em_lock);
    memset(g_em_active, 0, sizeof g_em_active);
    InterlockedExchange(&g_em_active_n, 0);
    for (int i = 0; i < g_em_clip_n; i++) {
        free(g_em_clips[i].quats);
        free(g_em_clips[i].hips_delta);
    }
    g_em_clip_n = 0;

    // 1. User custom emotes folder: Win64\plugins\Emotes\ (highest priority)
    char emdir[MAX_PATH];
    snprintf(emdir, sizeof emdir, "%sEmotes", g_dir);
    CreateDirectoryA(emdir, NULL);
    em_scan_one_dir(emdir);

    // 2. Bundled emotes folder: Win64\ue4ss\Mods\CoopProbe\Emotes\ (auto-synced by ALL installer versions!)
    char moddir[MAX_PATH];
    snprintf(moddir, sizeof moddir, "%s..\\ue4ss\\Mods\\CoopProbe\\Emotes", g_dir);
    em_scan_one_dir(moddir);

    if (g_em_clip_n > 1) qsort(g_em_clips, (size_t)g_em_clip_n, sizeof(em_clip_t), em_cmp_clip);

    // Export manifest for Lua Emotes menu: id|display|hash24|loop|hasAudio|source
    char lp[MAX_PATH + 32];
    snprintf(lp, sizeof lp, "%sCoopNative.emotelist", g_dir);
    FILE *lf = fopen(lp, "w");
    if (lf) {
        for (int i = 0; i < g_em_clip_n; i++) {
            em_clip_t *c = &g_em_clips[i];
            fprintf(lf, "%s|%s|%u|%d|%d|%s\n", c->id, c->display, (unsigned)c->hash24, c->loop, c->audio[0] ? 1 : 0, c->source);
        }
        fclose(lf);
    }
    logf_("emotes: scan complete (%d emote(s) ready)", g_em_clip_n);
    ReleaseSRWLockExclusive(&g_em_lock);
}

// ---- USkeletalMeshComponent::FillComponentSpaceTransforms detour ----
static void detour_fill_cs_transforms(void *mesh_comp, const void *skel_mesh, const em_tarray_tf_t *local_atoms, void *out_space_bases) {
    if (!g_em_active_n || !mesh_comp || !local_atoms || !local_atoms->data || local_atoms->num <= 0 || local_atoms->num > EM_POOL_MAX_BONES) {
        g_orig_fcst(mesh_comp, skel_mesh, local_atoms, out_space_bases);
        return;
    }

    uintptr_t mc = (uintptr_t)mesh_comp;
    AcquireSRWLockShared(&g_em_lock);
    int hit = -1;
    for (int i = 0; i < EM_MAX_ACTIVE; i++) {
        if (g_em_active[i].mesh == mc) { hit = i; break; }
    }
    if (hit < 0) {
        ReleaseSRWLockShared(&g_em_lock);
        g_orig_fcst(mesh_comp, skel_mesh, local_atoms, out_space_bases);
        return;
    }

    em_active_t act = g_em_active[hit];
    if (act.clip_idx < 0 || act.clip_idx >= g_em_clip_n) {
        ReleaseSRWLockShared(&g_em_lock);
        g_orig_fcst(mesh_comp, skel_mesh, local_atoms, out_space_bases);
        return;
    }
    const em_clip_t *clip = &g_em_clips[act.clip_idx];
    ULONGLONG now = GetTickCount64();
    float elapsed = (now > act.start_ms) ? (float)(now - act.start_ms) * 0.001f : 0.0f;
    float w = (elapsed < 0.20f) ? (elapsed / 0.20f) : 1.0f;
    int finished = 0;
    if (act.stop_ms > 0) {
        float se = (now > act.stop_ms) ? (float)(now - act.stop_ms) * 0.001f : 0.0f;
        float fout = 1.0f - (se / 0.22f);
        if (fout <= 0.0f) { w = 0.0f; finished = 1; }
        else if (fout < w) w = fout;
    }
    if (w <= 0.001f) {
        ReleaseSRWLockShared(&g_em_lock);
        if (finished) {
            AcquireSRWLockExclusive(&g_em_lock);
            if (g_em_active[hit].mesh == mc && g_em_active[hit].stop_ms == act.stop_ms) {
                g_em_active[hit].mesh = 0;
                LONG cnt = 0;
                for (int k = 0; k < EM_MAX_ACTIVE; k++) if (g_em_active[k].mesh) cnt++;
                InterlockedExchange(&g_em_active_n, cnt);
            }
            ReleaseSRWLockExclusive(&g_em_lock);
        }
        g_orig_fcst(mesh_comp, skel_mesh, local_atoms, out_space_bases);
        return;
    }

    int pslot = -1;
    em_ftransform_t *buf = em_pool_acquire(&pslot);
    if (!buf) {
        ReleaseSRWLockShared(&g_em_lock);
        g_orig_fcst(mesh_comp, skel_mesh, local_atoms, out_space_bases);
        return;
    }
    int n = local_atoms->num;
    memcpy(buf, local_atoms->data, (size_t)n * sizeof(em_ftransform_t));

    // Sample frame f0..f1 with fractional alpha
    float fpos = elapsed * clip->fps * (act.rate > 0.05f ? act.rate : 1.0f);
    int nf = clip->num_frames;
    int f0 = 0, f1 = 0;
    float frac = 0.0f;
    if (nf > 1) {
        if (clip->loop) {
            float m = fmodf(fpos, (float)nf);
            if (m < 0.0f) m += (float)nf;
            f0 = (int)m; if (f0 >= nf) f0 = nf - 1;
            f1 = (f0 + 1) % nf;
            frac = m - (float)f0;
        } else {
            if (fpos >= (float)(nf - 1)) { f0 = f1 = nf - 1; frac = 0.0f; }
            else { f0 = (int)fpos; f1 = f0 + 1; frac = fpos - (float)f0; }
        }
    }

    // Blend mapped humanoid bones into buf
    for (int b = 0; b < EM_BONE_COUNT; b++) {
        if (!(clip->bone_mask & (1ULL << b))) continue;
        int16_t mi = act.bone_map[b];
        if (mi < 0 || mi >= n) continue;
        float qsamp[4];
        const float *q0 = &clip->quats[(f0 * EM_BONE_COUNT + b) * 4];
        const float *q1 = &clip->quats[(f1 * EM_BONE_COUNT + b) * 4];
        em_qslerp(q0, q1, frac, qsamp);
        em_qslerp(buf[mi].rot, qsamp, w, buf[mi].rot);
        if (b == 0) {
            // Add hips delta translation on top of rest height (0, -100, 0) / current idle hips
            const float *h0 = &clip->hips_delta[f0 * 3];
            const float *h1 = &clip->hips_delta[f1 * 3];
            float dx = h0[0] + frac * (h1[0] - h0[0]);
            float dy = h0[1] + frac * (h1[1] - h0[1]);
            float dz = h0[2] + frac * (h1[2] - h0[2]);
            buf[mi].trans[0] += w * dx;
            buf[mi].trans[1] += w * dy;
            buf[mi].trans[2] += w * dz;
        }
    }

    ReleaseSRWLockShared(&g_em_lock);

    em_tarray_tf_t tmp_arr;
    tmp_arr.data = buf;
    tmp_arr.num = n;
    tmp_arr.max = n;
    g_orig_fcst(mesh_comp, skel_mesh, &tmp_arr, out_space_bases);
    em_pool_release(buf, pslot);
}

// ---- Command handlers called from CoopNative.cmd ----
static void em_cmd_bones(const char *args) {
    unsigned long long ma = 0;
    const char *p = args;
    while (*p == ' ') p++;
    char *end = NULL;
    ma = strtoull(p, &end, 16);
    if (!ma || end == p) return;
    int16_t map[EM_BONE_COUNT];
    for (int i = 0; i < EM_BONE_COUNT; i++) map[i] = -1;
    p = end;
    int idx = 0;
    while (*p && idx < EM_BONE_COUNT) {
        while (*p == ' ' || *p == ',') p++;
        if (!*p) break;
        long v = strtol(p, &end, 10);
        if (end == p) break;
        map[idx++] = (v >= 0 && v < EM_POOL_MAX_BONES) ? (int16_t)v : -1;
        p = end;
    }
    AcquireSRWLockExclusive(&g_em_lock);
    int slot = -1;
    for (int i = 0; i < EM_BMAP_CACHE; i++) if (g_em_bmap[i].mesh == (uintptr_t)ma) { slot = i; break; }
    if (slot < 0) {
        for (int i = 0; i < EM_BMAP_CACHE; i++) if (!g_em_bmap[i].mesh) { slot = i; break; }
        if (slot < 0) slot = 0;
    }
    g_em_bmap[slot].mesh = (uintptr_t)ma;
    memcpy(g_em_bmap[slot].map, map, sizeof map);
    // Also update any active playback on this mesh
    for (int i = 0; i < EM_MAX_ACTIVE; i++) {
        if (g_em_active[i].mesh == (uintptr_t)ma) memcpy(g_em_active[i].bone_map, map, sizeof map);
    }
    ReleaseSRWLockExclusive(&g_em_lock);
}

static void em_cmd_play(const char *args) {
    // Format: emoteplay <meshHex> <isLocal:0|1> <emoteId>
    unsigned long long ma = 0;
    int is_local = 0;
    char eid[64] = "";
    if (sscanf(args, "%llx %d %63s", &ma, &is_local, eid) != 3 || !ma || !eid[0]) return;
    if (!g_em_hooked) {
        logf_("emotes: cannot play '%s' — FillComponentSpaceTransforms hook not active", eid);
        return;
    }

    char audio_to_play[MAX_PATH] = "";
    int audio_loop = 1;
    AcquireSRWLockExclusive(&g_em_lock);
    int ci = -1;
    for (int i = 0; i < g_em_clip_n; i++) {
        if (_stricmp(g_em_clips[i].id, eid) == 0) { ci = i; break; }
    }
    if (ci < 0) {
        ReleaseSRWLockExclusive(&g_em_lock);
        logf_("emotes: unknown emote '%s'", eid);
        return;
    }
    int16_t bmap[EM_BONE_COUNT];
    for (int i = 0; i < EM_BONE_COUNT; i++) bmap[i] = -1;
    for (int i = 0; i < EM_BMAP_CACHE; i++) {
        if (g_em_bmap[i].mesh == (uintptr_t)ma) { memcpy(bmap, g_em_bmap[i].map, sizeof bmap); break; }
    }
    int slot = -1, free_s = -1;
    for (int i = 0; i < EM_MAX_ACTIVE; i++) {
        if (g_em_active[i].mesh == (uintptr_t)ma) { slot = i; break; }
        if (!g_em_active[i].mesh && free_s < 0) free_s = i;
    }
    if (slot < 0) slot = (free_s >= 0) ? free_s : 0;
    g_em_active[slot].mesh = (uintptr_t)ma;
    g_em_active[slot].clip_idx = ci;
    g_em_active[slot].start_ms = GetTickCount64();
    g_em_active[slot].stop_ms = 0;
    g_em_active[slot].rate = 1.0f;
    g_em_active[slot].is_local = is_local;
    memcpy(g_em_active[slot].bone_map, bmap, sizeof bmap);
    LONG cnt = 0;
    for (int i = 0; i < EM_MAX_ACTIVE; i++) if (g_em_active[i].mesh) cnt++;
    InterlockedExchange(&g_em_active_n, cnt);
    if (g_em_clips[ci].audio[0]) {
        snprintf(audio_to_play, sizeof audio_to_play, "%s", g_em_clips[ci].audio);
        audio_loop = g_em_clips[ci].loop;
    }
    ReleaseSRWLockExclusive(&g_em_lock);

    if (audio_to_play[0] && (is_local || !g_em_audio_playing)) em_audio_play(audio_to_play, audio_loop);
    logf_("emotes: playing '%s' on mesh 0x%llX (%s)", eid, ma, is_local ? "local" : "remote");
}

static void em_cmd_stop(const char *args) {
    // Format: emotestop <meshHex> (or "emotestop 0" to stop all)
    unsigned long long ma = 0;
    sscanf(args, "%llx", &ma);
    int stop_audio = 0;
    ULONGLONG now = GetTickCount64();
    AcquireSRWLockExclusive(&g_em_lock);
    for (int i = 0; i < EM_MAX_ACTIVE; i++) {
        if (g_em_active[i].mesh && (!ma || g_em_active[i].mesh == (uintptr_t)ma)) {
            if (!g_em_active[i].stop_ms) g_em_active[i].stop_ms = now;
            if (!ma || g_em_active[i].is_local) stop_audio = 1;
        }
    }
    // Also stop audio if no active un-stopped emotes remain
    int any_live = 0;
    for (int i = 0; i < EM_MAX_ACTIVE; i++) if (g_em_active[i].mesh && !g_em_active[i].stop_ms) any_live = 1;
    if (!any_live) stop_audio = 1;
    ReleaseSRWLockExclusive(&g_em_lock);
    if (stop_audio) em_audio_stop();
}

static void em_install(void) {
    // Verify exact prologue at 0x141CFF8D0 before hooking
    static const unsigned char expect[12] = { 0x48,0x85,0xD2,0x0F,0x84,0x4D,0x09,0x00,0x00,0x48,0x8B,0xC4 };
    if (!readable(ADDR_FILL_CS_TRANSFORMS, 12) || memcmp((const void *)ADDR_FILL_CS_TRANSFORMS, expect, 12) != 0) {
        logf_("emotes: FillComponentSpaceTransforms bytes mismatch at 0x%llX -> hook skipped", (unsigned long long)ADDR_FILL_CS_TRANSFORMS);
        return;
    }
    MH_STATUS c = MH_CreateHook((void *)ADDR_FILL_CS_TRANSFORMS, (void *)detour_fill_cs_transforms, (void **)&g_orig_fcst);
    MH_STATUS e = (c == MH_OK) ? MH_EnableHook((void *)ADDR_FILL_CS_TRANSFORMS) : c;
    if (e == MH_OK) {
        InterlockedExchange(&g_em_hooked, 1);
        logf_("emotes: FillComponentSpaceTransforms 0x%llX hooked OK", (unsigned long long)ADDR_FILL_CS_TRANSFORMS);
        em_scan_dir();
    } else {
        logf_("emotes: FillComponentSpaceTransforms hook failed (%s / %s)", MH_StatusToString(c), MH_StatusToString(e));
    }
}

// (Legacy dialog menu key poller replaced by coop_wheel.h 60 FPS Fortnite Radial Wheel)
