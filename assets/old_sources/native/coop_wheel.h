// coop_wheel.h — Minimalistic Code Vein Radial Emote Wheel Overlay (Hold -> Aim -> Release -> Dance!)
// Resolution-scaled (1080p / 1440p / 4K) matte-black, warm-beige & crisp-white GDI+ layered window.
// Zero focus steal, zero game pause, zero UE4 dialog collisions. Works on both Gamepad and Mouse/Keyboard!
#pragma once

#define EMW_BASE_SIZE 700
#define EMW_SLOTS 8
#define EMW_PI 3.14159265358979323846f

// Minimal GDI+ Flat C API definitions (loaded dynamically from gdiplus.dll — zero extra link libs!)
typedef uint32_t gp_argb_t;
typedef int gp_status_t;
typedef struct { uint32_t GdiplusVersion; void *DebugEventCallback; BOOL SuppressBackgroundThread; BOOL SuppressExternalCodecs; } gp_startup_in_t;
typedef struct { float X, Y, Width, Height; } gp_rectf_t;
typedef struct { float X, Y; } gp_pointf_t;

typedef gp_status_t (WINAPI *gp_startup_fn)(ULONG_PTR *, const gp_startup_in_t *, void *);
typedef gp_status_t (WINAPI *gp_from_hdc_fn)(HDC, void **);
typedef gp_status_t (WINAPI *gp_del_gfx_fn)(void *);
typedef gp_status_t (WINAPI *gp_set_smooth_fn)(void *, int);
typedef gp_status_t (WINAPI *gp_set_text_hint_fn)(void *, int);
typedef gp_status_t (WINAPI *gp_clear_fn)(void *, gp_argb_t);
typedef gp_status_t (WINAPI *gp_create_brush_fn)(gp_argb_t, void **);
typedef gp_status_t (WINAPI *gp_del_brush_fn)(void *);
typedef gp_status_t (WINAPI *gp_create_pen_fn)(gp_argb_t, float, int, void **);
typedef gp_status_t (WINAPI *gp_del_pen_fn)(void *);
typedef gp_status_t (WINAPI *gp_fill_pie_fn)(void *, void *, float, float, float, float, float, float);
typedef gp_status_t (WINAPI *gp_draw_pie_fn)(void *, void *, float, float, float, float, float, float);
typedef gp_status_t (WINAPI *gp_draw_arc_fn)(void *, void *, float, float, float, float, float, float);
typedef gp_status_t (WINAPI *gp_fill_ell_fn)(void *, void *, float, float, float, float);
typedef gp_status_t (WINAPI *gp_draw_ell_fn)(void *, void *, float, float, float, float);
typedef gp_status_t (WINAPI *gp_fill_poly_fn)(void *, void *, const gp_pointf_t *, int, int);
typedef gp_status_t (WINAPI *gp_create_ff_fn)(const WCHAR *, void *, void **);
typedef gp_status_t (WINAPI *gp_del_ff_fn)(void *);
typedef gp_status_t (WINAPI *gp_create_font_fn)(const void *, float, int, int, void **);
typedef gp_status_t (WINAPI *gp_del_font_fn)(void *);
typedef gp_status_t (WINAPI *gp_create_sf_fn)(int, LANGID, void **);
typedef gp_status_t (WINAPI *gp_del_sf_fn)(void *);
typedef gp_status_t (WINAPI *gp_set_sf_align_fn)(void *, int);
typedef gp_status_t (WINAPI *gp_draw_str_fn)(void *, const WCHAR *, int, const void *, const gp_rectf_t *, const void *, const void *);

static struct {
    int init;
    ULONG_PTR token;
    gp_startup_fn Startup;
    gp_from_hdc_fn FromHDC;
    gp_del_gfx_fn DelGfx;
    gp_set_smooth_fn SetSmooth;
    gp_set_text_hint_fn SetTextHint;
    gp_clear_fn Clear;
    gp_create_brush_fn CreateBrush;
    gp_del_brush_fn DelBrush;
    gp_create_pen_fn CreatePen;
    gp_del_pen_fn DelPen;
    gp_fill_pie_fn FillPie;
    gp_draw_pie_fn DrawPie;
    gp_draw_arc_fn DrawArc;
    gp_fill_ell_fn FillEll;
    gp_draw_ell_fn DrawEll;
    gp_fill_poly_fn FillPoly;
    gp_create_ff_fn CreateFF;
    gp_del_ff_fn DelFF;
    gp_create_font_fn CreateFont;
    gp_del_font_fn DelFont;
    gp_create_sf_fn CreateSF;
    gp_del_sf_fn DelSF;
    gp_set_sf_align_fn SetSFAlign;
    gp_set_sf_align_fn SetSFLineAlign;
    gp_draw_str_fn DrawStr;
} g_gp;

static int gp_init(void) {
    if (g_gp.init) return g_gp.init > 0;
    HMODULE h = LoadLibraryA("gdiplus.dll");
    if (!h) { g_gp.init = -1; return 0; }
    #define GP_LOAD(field, sym) g_gp.field = (void *)GetProcAddress(h, sym); if (!g_gp.field) { g_gp.init = -1; return 0; }
    GP_LOAD(Startup, "GdiplusStartup");
    GP_LOAD(FromHDC, "GdipCreateFromHDC");
    GP_LOAD(DelGfx, "GdipDeleteGraphics");
    GP_LOAD(SetSmooth, "GdipSetSmoothingMode");
    GP_LOAD(SetTextHint, "GdipSetTextRenderingHint");
    GP_LOAD(Clear, "GdipGraphicsClear");
    GP_LOAD(CreateBrush, "GdipCreateSolidFill");
    GP_LOAD(DelBrush, "GdipDeleteBrush");
    GP_LOAD(CreatePen, "GdipCreatePen1");
    GP_LOAD(DelPen, "GdipDeletePen");
    GP_LOAD(FillPie, "GdipFillPie");
    GP_LOAD(DrawPie, "GdipDrawPie");
    GP_LOAD(DrawArc, "GdipDrawArc");
    GP_LOAD(FillEll, "GdipFillEllipse");
    GP_LOAD(DrawEll, "GdipDrawEllipse");
    GP_LOAD(FillPoly, "GdipFillPolygon");
    GP_LOAD(CreateFF, "GdipCreateFontFamilyFromName");
    GP_LOAD(DelFF, "GdipDeleteFontFamily");
    GP_LOAD(CreateFont, "GdipCreateFont");
    GP_LOAD(DelFont, "GdipDeleteFont");
    GP_LOAD(CreateSF, "GdipCreateStringFormat");
    GP_LOAD(DelSF, "GdipDeleteStringFormat");
    GP_LOAD(SetSFAlign, "GdipSetStringFormatAlign");
    GP_LOAD(SetSFLineAlign, "GdipSetStringFormatLineAlign");
    GP_LOAD(DrawStr, "GdipDrawString");
    #undef GP_LOAD
    gp_startup_in_t in = { 1, NULL, FALSE, FALSE };
    if (g_gp.Startup(&g_gp.token, &in, NULL) != 0) { g_gp.init = -1; return 0; }
    g_gp.init = 1;
    return 1;
}

// Shared DPI/resolution scale helper across all overlays (1.0 at 1080p, 1.333 at 1440p, 2.0 at 4K)
static float cv_ui_scale(const RECT *gr) {
    int h = gr ? (gr->bottom - gr->top) : 1080;
    if (h < 600) h = 1080;
    float s = (float)h / 1080.0f;
    if (s < 0.85f) s = 0.85f;
    if (s > 2.25f) s = 2.25f;
    return s;
}

static HBITMAP cv_ui_make_dib(HDC memdc, int w, int h, HGDIOBJ *oldbm, HBITMAP prev_bm) {
    if (prev_bm) {
        SelectObject(memdc, *oldbm);
        DeleteObject(prev_bm);
    }
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP hbm = CreateDIBSection(memdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    *oldbm = SelectObject(memdc, hbm);
    return hbm;
}

// Shared wheel state updated by uk_thread and rendered by em_wheel_thread
static volatile LONG g_emw_open = 0;         // 1 while wheel is visible
static volatile LONG g_emw_mode = 0;         // 0 = keyboard/mouse, 1 = gamepad
static volatile LONG g_emw_page = 0;         // 0-based page index
static volatile LONG g_emw_sel = -1;         // -1 = center/cancel, 0..7 = slice index
static volatile LONG g_emw_has_angle = 0;    // 1 if aim vector active
static volatile float g_emw_angle = 0.0f;    // aim angle in degrees (0 = top 12 o'clock, clockwise)
static volatile LONG g_emw_dirty = 1;        // triggers redraw
static volatile HWND g_emw_game_hwnd = NULL;
static volatile LONG g_emw_center_x = 960;
static volatile LONG g_emw_center_y = 540;
static volatile LONG g_emw_thread_started = 0;
static volatile LONG g_emw_raw_x = 0;
static volatile LONG g_emw_raw_y = 0;
static volatile ULONGLONG g_menu_unlock_until = 0;

static void coop_menu_set_grace(ULONGLONG ms) {
    ULONGLONG until = GetTickCount64() + ms;
    if (until > g_menu_unlock_until) g_menu_unlock_until = until;
}

static void emw_write_flush(void) {
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%sCoopNative.partyaction", g_dir);
    FILE *f = fopen(p, "w");
    if (f) { fprintf(f, "flush_keys\n"); fclose(f); }
}

static void emw_write_action(const char *action) {
    char p[MAX_PATH + 32];
    snprintf(p, sizeof p, "%sCoopNative.emotewheel", g_dir);
    FILE *f = fopen(p, "w");
    if (f) { fprintf(f, "%s\n", action); fclose(f); }
    logf_("emote wheel: action -> %s", action);
}

static void emw_to_wide(const char *s, WCHAR *out, int cap) {
    if (!s || !*s) { out[0] = 0; return; }
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, out, cap);
    if (n <= 0) {
        int i = 0;
        for (; s[i] && i + 1 < cap; i++) out[i] = (WCHAR)(unsigned char)s[i];
        out[i] = 0;
    }
}

// Draw the Minimalistic Code Vein Beige/White/Black 8-slice radial wheel (scaled by s)
static void emw_render(HDC memdc, int sz_px, float s) {
    void *g = NULL;
    if (g_gp.FromHDC(memdc, &g) != 0 || !g) return;
    g_gp.SetSmooth(g, 4);     // SmoothingModeAntiAlias
    g_gp.SetTextHint(g, 4);   // TextRenderingHintAntiAliasGridFit
    g_gp.Clear(g, 0x00000000u);

    int page = (int)g_emw_page;
    int sel = (int)g_emw_sel;
    int mode = (int)g_emw_mode;
    int has_ang = (int)g_emw_has_angle;
    float aim_ang = g_emw_angle;

    char names[EMW_SLOTS][96];
    int total_emotes = 0, total_pages = 1;
    memset(names, 0, sizeof names);

    AcquireSRWLockShared(&g_em_lock);
    total_emotes = g_em_clip_n;
    total_pages = (total_emotes + EMW_SLOTS - 1) / EMW_SLOTS;
    if (total_pages < 1) total_pages = 1;
    if (page < 0) page = 0;
    if (page >= total_pages) page = total_pages - 1;
    int start = page * EMW_SLOTS;
    for (int i = 0; i < EMW_SLOTS; i++) {
        if (start + i < total_emotes) snprintf(names[i], sizeof names[i], "%s", g_em_clips[start + i].display);
    }
    ReleaseSRWLockShared(&g_em_lock);

    const float cx = (float)sz_px * 0.5f;
    const float cy = (float)sz_px * 0.5f;
    const float r_out = 304.0f * s;
    const float r_pop = 322.0f * s;
    const float r_in  = 118.0f * s;
    const float sweep = 360.0f / EMW_SLOTS;

    // UnitPixel = 2 -> explicit, resolution-scaled readable pixel fonts
    void *ff = NULL, *f_slot = NULL, *f_slot_sel = NULL, *f_num = NULL, *f_hub = NULL, *f_sub = NULL, *sf = NULL;
    if (g_gp.CreateFF(L"Segoe UI", NULL, &ff) != 0) g_gp.CreateFF(L"Arial", NULL, &ff);
    if (ff) {
        g_gp.CreateFont(ff, 19.0f * s, 1, 2, &f_slot);
        g_gp.CreateFont(ff, 21.0f * s, 1, 2, &f_slot_sel);
        g_gp.CreateFont(ff, 14.0f * s, 1, 2, &f_num);
        g_gp.CreateFont(ff, 23.0f * s, 1, 2, &f_hub);
        g_gp.CreateFont(ff, 13.5f * s, 0, 2, &f_sub);
    }
    g_gp.CreateSF(0, 0, &sf);
    if (sf) { g_gp.SetSFAlign(sf, 1); g_gp.SetSFLineAlign(sf, 1); }

    // Minimalistic Code Vein Palette: Matte Black, Warm Beige, Crisp White (zero red/blue, zero icons)
    void *br_slice = NULL, *br_empty = NULL, *br_sel = NULL;
    void *pen_div = NULL, *pen_rim = NULL, *pen_sel_rim = NULL;
    g_gp.CreateBrush(0xDE0A0A0Bu, &br_slice);
    g_gp.CreateBrush(0x96070708u, &br_empty);
    g_gp.CreateBrush(0xEED8CBB4u, &br_sel);      // Warm Code Vein Beige illuminated slice
    g_gp.CreatePen(0x70968A76u, 1.4f * s, 2, &pen_div);
    g_gp.CreatePen(0xA8C8B99Eu, 2.0f * s, 2, &pen_rim);
    g_gp.CreatePen(0xFFF6F2EAu, 3.0f * s, 2, &pen_sel_rim);

    // Non-selected slices
    for (int i = 0; i < EMW_SLOTS; i++) {
        if (i == sel && names[i][0]) continue;
        float a0 = -90.0f - sweep * 0.5f + i * sweep;
        void *br = names[i][0] ? br_slice : br_empty;
        if (br) g_gp.FillPie(g, br, cx - r_out, cy - r_out, r_out * 2, r_out * 2, a0, sweep);
        if (pen_div) g_gp.DrawPie(g, pen_div, cx - r_out, cy - r_out, r_out * 2, r_out * 2, a0, sweep);
    }
    if (pen_rim) g_gp.DrawEll(g, pen_rim, cx - r_out, cy - r_out, r_out * 2, r_out * 2);

    // Highlighted slice (pops cleanly in warm beige)
    if (sel >= 0 && sel < EMW_SLOTS && names[sel][0]) {
        float a0 = -90.0f - sweep * 0.5f + sel * sweep;
        if (br_sel) g_gp.FillPie(g, br_sel, cx - r_pop, cy - r_pop, r_pop * 2, r_pop * 2, a0, sweep);
        if (pen_sel_rim) {
            g_gp.DrawPie(g, pen_sel_rim, cx - r_pop, cy - r_pop, r_pop * 2, r_pop * 2, a0, sweep);
            g_gp.DrawArc(g, pen_sel_rim, cx - r_pop, cy - r_pop, r_pop * 2, r_pop * 2, a0, sweep);
        }
    }

    if (br_slice) g_gp.DelBrush(br_slice);
    if (br_empty) g_gp.DelBrush(br_empty);
    if (br_sel) g_gp.DelBrush(br_sel);
    if (pen_div) g_gp.DelPen(pen_div);
    if (pen_rim) g_gp.DelPen(pen_rim);
    if (pen_sel_rim) g_gp.DelPen(pen_sel_rim);

    // Slice labels (no icons — pure clean typography)
    void *br_white = NULL, *br_ink = NULL, *br_beige = NULL, *br_dim = NULL;
    g_gp.CreateBrush(0xFFF4EFE6u, &br_white);
    g_gp.CreateBrush(0xFF0A0A0Bu, &br_ink);
    g_gp.CreateBrush(0xFFD8CBB4u, &br_beige);
    g_gp.CreateBrush(0x889C9282u, &br_dim);

    for (int i = 0; i < EMW_SLOTS; i++) {
        float mid_deg = -90.0f + i * sweep;
        float mid_rad = mid_deg * EMW_PI / 180.0f;
        int is_sel = (i == sel && names[i][0]);
        float r_lbl = (is_sel ? 226.0f : 214.0f) * s;
        float lx = cx + cosf(mid_rad) * r_lbl;
        float ly = cy + sinf(mid_rad) * r_lbl;

        if (names[i][0]) {
            WCHAR wlbl[112];
            emw_to_wide(names[i], wlbl, 112);
            gp_rectf_t rc = { lx - 78.0f * s, ly - 32.0f * s, 156.0f * s, 64.0f * s };
            if (f_slot) g_gp.DrawStr(g, wlbl, -1, is_sel ? f_slot_sel : f_slot, &rc, sf, is_sel ? br_ink : br_white);

            float nx = cx + cosf(mid_rad) * 144.0f * s;
            float ny = cy + sinf(mid_rad) * 144.0f * s;
            WCHAR wnum[8]; swprintf(wnum, 8, L"%d", i + 1);
            gp_rectf_t rcn = { nx - 16.0f * s, ny - 12.0f * s, 32.0f * s, 24.0f * s };
            if (f_num) g_gp.DrawStr(g, wnum, -1, f_num, &rcn, sf, is_sel ? br_ink : br_dim);
        } else {
            gp_rectf_t rc = { lx - 28.0f * s, ly - 14.0f * s, 56.0f * s, 28.0f * s };
            if (f_num) g_gp.DrawStr(g, L"-", -1, f_num, &rc, sf, br_dim);
        }
    }

    // Center hub circle (matte black + thin beige ring)
    void *br_hub = NULL, *pen_hub = NULL;
    g_gp.CreateBrush(0xF40A0A0Bu, &br_hub);
    g_gp.CreatePen((sel >= 0 && names[sel][0]) ? 0xFFF4EFE6u : 0xB8C8B99Eu, 2.2f * s, 2, &pen_hub);
    if (br_hub) { g_gp.FillEll(g, br_hub, cx - r_in, cy - r_in, r_in * 2, r_in * 2); g_gp.DelBrush(br_hub); }
    if (pen_hub) { g_gp.DrawEll(g, pen_hub, cx - r_in, cy - r_in, r_in * 2, r_in * 2); g_gp.DelPen(pen_hub); }

    // Minimal directional aim pointer on hub rim
    if (has_ang) {
        float arad = (aim_ang - 90.0f) * EMW_PI / 180.0f;
        float px = cosf(arad), py = sinf(arad);
        float tx = -py, ty = px;
        gp_pointf_t tri[3] = {
            { cx + px * (r_in + 15.0f * s), cy + py * (r_in + 15.0f * s) },
            { cx + px * (r_in - 1.0f * s) + tx * 10.0f * s, cy + py * (r_in - 1.0f * s) + ty * 10.0f * s },
            { cx + px * (r_in - 1.0f * s) - tx * 10.0f * s, cy + py * (r_in - 1.0f * s) - ty * 10.0f * s },
        };
        g_gp.FillPoly(g, br_beige ? br_beige : br_white, tri, 3, 0);
    }

    WCHAR wtitle[112];
    if (sel >= 0 && sel < EMW_SLOTS && names[sel][0]) emw_to_wide(names[sel], wtitle, 112);
    else wcscpy(wtitle, L"EMOTES");
    gp_rectf_t r_title = { cx - 98.0f * s, cy - 66.0f * s, 196.0f * s, 58.0f * s };
    if (f_hub) g_gp.DrawStr(g, wtitle, -1, f_hub, &r_title, sf, (sel >= 0 && names[sel][0]) ? br_beige : br_white);

    WCHAR wpage[64];
    swprintf(wpage, 64, L"PAGE %d / %d", page + 1, total_pages);
    gp_rectf_t r_page = { cx - 88.0f * s, cy - 2.0f * s, 176.0f * s, 26.0f * s };
    if (f_num) g_gp.DrawStr(g, wpage, -1, f_num, &r_page, sf, br_beige);

    const WCHAR *whint = mode
        ? L"RB: Page  |  X: Stop\nRelease LB to Play"
        : L"Q/E: Page  |  0: Stop\nRelease F7 to Play";
    gp_rectf_t r_hint = { cx - 98.0f * s, cy + 28.0f * s, 196.0f * s, 54.0f * s };
    if (f_sub) g_gp.DrawStr(g, whint, -1, f_sub, &r_hint, sf, br_dim);

    if (br_white) g_gp.DelBrush(br_white);
    if (br_ink) g_gp.DelBrush(br_ink);
    if (br_beige) g_gp.DelBrush(br_beige);
    if (br_dim) g_gp.DelBrush(br_dim);
    if (sf) g_gp.DelSF(sf);
    if (f_slot) g_gp.DelFont(f_slot);
    if (f_slot_sel) g_gp.DelFont(f_slot_sel);
    if (f_num) g_gp.DelFont(f_num);
    if (f_hub) g_gp.DelFont(f_hub);
    if (f_sub) g_gp.DelFont(f_sub);
    if (ff) g_gp.DelFF(ff);
    g_gp.DelGfx(g);
}

static LRESULT CALLBACK emw_wndproc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    if (msg == WM_INPUT && g_emw_open) {
        RAWINPUT ri;
        UINT sz = sizeof ri;
        if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
            ri.header.dwType == RIM_TYPEMOUSE) {
            LONG dx = ri.data.mouse.lLastX, dy = ri.data.mouse.lLastY;
            if (dx || dy) {
                LONG nx = g_emw_raw_x + dx;
                LONG ny = g_emw_raw_y + dy;
                float m = sqrtf((float)nx * (float)nx + (float)ny * (float)ny);
                if (m > 140.0f) {
                    nx = (LONG)((float)nx * (140.0f / m));
                    ny = (LONG)((float)ny * (140.0f / m));
                }
                InterlockedExchange(&g_emw_raw_x, nx);
                InterlockedExchange(&g_emw_raw_y, ny);
            }
        }
        return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

static DWORD WINAPI em_wheel_thread(LPVOID unused) {
    (void)unused;
    if (!gp_init()) { logf_("emote wheel: gdiplus.dll unavailable -> radial overlay disabled"); return 0; }

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = emw_wndproc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = L"CoopEmoteWheelClass";
    RegisterClassExW(&wc);

    HWND hw = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        L"CoopEmoteWheelClass", L"", WS_POPUP,
        0, 0, EMW_BASE_SIZE, EMW_BASE_SIZE, NULL, NULL, wc.hInstance, NULL);
    if (!hw) { logf_("emote wheel: CreateWindowExW failed (%lu)", GetLastError()); return 0; }

    {
        RAWINPUTDEVICE rid = { 0x01, 0x02, RIDEV_INPUTSINK, hw };
        RegisterRawInputDevices(&rid, 1, sizeof rid);
    }

    HDC scrdc = GetDC(NULL);
    HDC memdc = CreateCompatibleDC(scrdc);
    HGDIOBJ oldbm = NULL;
    HBITMAP hbm = NULL;
    int cur_sz = 0;
    float cur_s = 1.0f;

    logf_("emote wheel: minimalistic Code Vein radial overlay ready");

    int shown = 0;
    for (;;) {
        MSG m;
        while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        int want = (int)g_emw_open;
        if (want && !shown) {
            RECT gr = { 0, 0, 1920, 1080 };
            HWND ghw = g_emw_game_hwnd;
            if (ghw && GetWindowRect(ghw, &gr)) {
                InterlockedExchange(&g_emw_center_x, (gr.left + gr.right) / 2);
                InterlockedExchange(&g_emw_center_y, (gr.top + gr.bottom) / 2);
            }
            cur_s = cv_ui_scale(&gr);
            int want_sz = (int)(EMW_BASE_SIZE * cur_s + 0.5f);
            if (want_sz != cur_sz) {
                hbm = cv_ui_make_dib(memdc, want_sz, want_sz, &oldbm, hbm);
                cur_sz = want_sz;
            }
            InterlockedExchange(&g_emw_dirty, 1);
            ShowWindow(hw, SW_SHOWNOACTIVATE);
            SetWindowPos(hw, HWND_TOPMOST, (int)g_emw_center_x - cur_sz / 2, (int)g_emw_center_y - cur_sz / 2,
                         cur_sz, cur_sz, SWP_NOACTIVATE | SWP_SHOWWINDOW);
            shown = 1;
        } else if (!want && shown) {
            ShowWindow(hw, SW_HIDE);
            shown = 0;
        }

        if (shown && cur_sz > 0 && InterlockedExchange(&g_emw_dirty, 0)) {
            emw_render(memdc, cur_sz, cur_s);
            POINT ptDst = { (int)g_emw_center_x - cur_sz / 2, (int)g_emw_center_y - cur_sz / 2 };
            POINT ptSrc = { 0, 0 };
            SIZE sz = { cur_sz, cur_sz };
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

static void em_wheel_start(void) {
    if (InterlockedExchange(&g_emw_thread_started, 1) == 0) {
        HANDLE h = CreateThread(NULL, 0, em_wheel_thread, NULL, 0, NULL);
        if (h) CloseHandle(h);
    }
}

// Convert stick/mouse vector (dx, dy where +dx=right, +dy=down) to angle [0..360) with 0 = top (12 o'clock) clockwise
static int emw_vec_to_slot(float dx, float dy, float *out_deg) {
    float ang = atan2f(dx, -dy) * (180.0f / EMW_PI);
    if (ang < 0.0f) ang += 360.0f;
    *out_deg = ang;
    int slot = (int)floorf((ang + 22.5f) / 45.0f) % EMW_SLOTS;
    return slot;
}

static int emw_code_down(uint32_t c, WORD btn, BYTE lt, BYTE rt) {
    uint32_t v = c & 0xFFFF;
    switch (c >> 16) {
    case 1: return (GetAsyncKeyState((int)v) & 0x8000) != 0;
    case 2: return (btn & v) != 0;
    case 3: return lt > 60;
    case 4: return rt > 60;
    }
    return 0;
}

static void em_wheel_poll(HWND game_hwnd, const uk_bind_t *kb_bind, const uk_bind_t *gp_bind,
                          WORD btn, BYTE lt, BYTE rt, SHORT lx, SHORT ly, SHORT rx, SHORT ry, ULONGLONG now) {
    static int open = 0;
    static int open_mode = 0;
    static uint32_t hold_code = 0;
    static int kb_was = 1, gp_was = 1;
    static int cancelled = 0;
    static POINT mouse_anchor = { 0, 0 };
    static uint32_t aux_prev = 0xFFFFFFFFu;
    static ULONGLONG open_at = 0;

    g_emw_game_hwnd = game_hwnd;

    int kb_all = (kb_bind->n > 0);
    for (int i = 0; i < kb_bind->n && kb_all; i++) kb_all = emw_code_down(kb_bind->code[i], btn, lt, rt);
    int gp_all = (gp_bind->n > 0);
    for (int i = 0; i < gp_bind->n && gp_all; i++) gp_all = emw_code_down(gp_bind->code[i], btn, lt, rt);

    int kb_trig = kb_all && !kb_was;
    int gp_trig = gp_all && !gp_was;
    kb_was = kb_all;
    gp_was = gp_all;

    if (open && !g_emw_open) { open = 0; cancelled = 1; }
    if (!open) {
        if (kb_trig || gp_trig) {
            em_wheel_start();
            open = 1;
            open_mode = gp_trig ? 1 : 0;
            hold_code = open_mode ? gp_bind->code[0] : kb_bind->code[0];
            cancelled = 0;
            open_at = now;
            aux_prev = 0xFFFFFFFFu;
            GetCursorPos(&mouse_anchor);
            InterlockedExchange(&g_emw_raw_x, 0);
            InterlockedExchange(&g_emw_raw_y, 0);
            InterlockedExchange(&g_emw_mode, open_mode);
            InterlockedExchange(&g_emw_sel, -1);
            InterlockedExchange(&g_emw_has_angle, 0);
            InterlockedExchange(&g_emw_open, 1);
            InterlockedExchange(&g_emw_dirty, 1);
            emw_write_flush();
        }
        return;
    }

    int still_held = emw_code_down(hold_code, btn, lt, rt);

    int total_emotes = g_em_clip_n;
    int total_pages = (total_emotes + EMW_SLOTS - 1) / EMW_SLOTS;
    if (total_pages < 1) total_pages = 1;
    int cur_page = (int)g_emw_page;
    if (cur_page >= total_pages) { cur_page = 0; InterlockedExchange(&g_emw_page, 0); InterlockedExchange(&g_emw_dirty, 1); }

    uint32_t aux = 0;
    if (now - open_at > 150) {
        if ((btn & 0x0200) || (rt > 140) || (GetAsyncKeyState('E') & 0x8000) || (GetAsyncKeyState(VK_RIGHT) & 0x8000) || (GetAsyncKeyState(VK_RBUTTON) & 0x8000)) aux |= (1u << 0);
        if ((GetAsyncKeyState('Q') & 0x8000) || (GetAsyncKeyState(VK_LEFT) & 0x8000)) aux |= (1u << 1);
        if ((btn & 0x4000) || (GetAsyncKeyState('0') & 0x8000) || (GetAsyncKeyState(VK_NUMPAD0) & 0x8000)) aux |= (1u << 2);
        if ((btn & 0x2000) || (GetAsyncKeyState(VK_ESCAPE) & 0x8000)) aux |= (1u << 3);
        if ((btn & 0x8000) || (GetAsyncKeyState('R') & 0x8000)) aux |= (1u << 4);
        for (int k = 0; k < 8; k++) {
            if ((GetAsyncKeyState('1' + k) & 0x8000) || (GetAsyncKeyState(VK_NUMPAD1 + k) & 0x8000)) aux |= (1u << (5 + k));
        }
    }
    uint32_t aux_rise = aux & ~aux_prev;
    aux_prev = aux;

    if (aux_rise & (1u << 0)) {
        cur_page = (cur_page + 1) % total_pages;
        InterlockedExchange(&g_emw_page, cur_page);
        InterlockedExchange(&g_emw_dirty, 1);
    }
    if (aux_rise & (1u << 1)) {
        cur_page = (cur_page + total_pages - 1) % total_pages;
        InterlockedExchange(&g_emw_page, cur_page);
        InterlockedExchange(&g_emw_dirty, 1);
    }
    if (aux_rise & (1u << 2)) {
        cancelled = 1;
        open = 0;
        coop_menu_set_grace(200);
        InterlockedExchange(&g_emw_open, 0);
        emw_write_action("stop");
        return;
    }
    if (aux_rise & (1u << 3)) {
        cancelled = 1;
        open = 0;
        coop_menu_set_grace(200);
        InterlockedExchange(&g_emw_open, 0);
        return;
    }
    if (aux_rise & (1u << 4)) {
        if (total_emotes > 0) {
            int ridx = (int)(now % (ULONGLONG)total_emotes);
            char cmd[96];
            AcquireSRWLockShared(&g_em_lock);
            if (ridx < g_em_clip_n) snprintf(cmd, sizeof cmd, "play %s", g_em_clips[ridx].id);
            else cmd[0] = 0;
            ReleaseSRWLockShared(&g_em_lock);
            open = 0;
            coop_menu_set_grace(200);
            InterlockedExchange(&g_emw_open, 0);
            if (cmd[0]) emw_write_action(cmd);
            return;
        }
    }
    for (int k = 0; k < 8; k++) {
        if (aux_rise & (1u << (5 + k))) {
            int idx = cur_page * EMW_SLOTS + k;
            char cmd[96] = "";
            AcquireSRWLockShared(&g_em_lock);
            if (idx < g_em_clip_n) snprintf(cmd, sizeof cmd, "play %s", g_em_clips[idx].id);
            ReleaseSRWLockShared(&g_em_lock);
            if (cmd[0]) {
                open = 0;
                coop_menu_set_grace(200);
                InterlockedExchange(&g_emw_open, 0);
                emw_write_action(cmd);
                return;
            }
        }
    }

    int new_sel = (int)g_emw_sel;
    int new_has_ang = (int)g_emw_has_angle;
    float new_ang = g_emw_angle;

    float rmag = sqrtf((float)rx * (float)rx + (float)ry * (float)ry);
    float lmag = sqrtf((float)lx * (float)lx + (float)ly * (float)ly);

    if (rmag > 11000.0f) {
        new_sel = emw_vec_to_slot((float)rx, -(float)ry, &new_ang);
        new_has_ang = 1;
    } else if (lmag > 11000.0f) {
        new_sel = emw_vec_to_slot((float)lx, -(float)ly, &new_ang);
        new_has_ang = 1;
    } else if (open_mode == 0) {
        float dx = (float)g_emw_raw_x;
        float dy = (float)g_emw_raw_y;
        float mm = sqrtf(dx * dx + dy * dy);
        if (mm > 22.0f) {
            new_sel = emw_vec_to_slot(dx, dy, &new_ang);
            new_has_ang = 1;
        } else {
            POINT cur_m;
            GetCursorPos(&cur_m);
            float cdx = (float)(cur_m.x - mouse_anchor.x);
            float cdy = (float)(cur_m.y - mouse_anchor.y);
            if (sqrtf(cdx * cdx + cdy * cdy) > 26.0f) {
                new_sel = emw_vec_to_slot(cdx, cdy, &new_ang);
                new_has_ang = 1;
            } else {
                new_sel = -1;
                new_has_ang = 0;
            }
        }
    }

    if (new_sel != (int)g_emw_sel || new_has_ang != (int)g_emw_has_angle || fabsf(new_ang - g_emw_angle) > 2.5f) {
        InterlockedExchange(&g_emw_sel, new_sel);
        InterlockedExchange(&g_emw_has_angle, new_has_ang);
        g_emw_angle = new_ang;
        InterlockedExchange(&g_emw_dirty, 1);
    }

    if (!still_held) {
        open = 0;
        coop_menu_set_grace(200);
        InterlockedExchange(&g_emw_open, 0);
        if (!cancelled && new_sel >= 0 && new_sel < EMW_SLOTS) {
            int idx = cur_page * EMW_SLOTS + new_sel;
            char cmd[96] = "";
            AcquireSRWLockShared(&g_em_lock);
            if (idx < g_em_clip_n) snprintf(cmd, sizeof cmd, "play %s", g_em_clips[idx].id);
            ReleaseSRWLockShared(&g_em_lock);
            if (cmd[0]) emw_write_action(cmd);
        }
    }
}

static void em_wheel_force_hide(void) {
    if (InterlockedExchange(&g_emw_open, 0)) coop_menu_set_grace(150);
}
