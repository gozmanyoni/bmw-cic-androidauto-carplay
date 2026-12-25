/* Part of cpl_hmi.cpp (included there once): Settings' rows for settings.txt (cpl_settings.h) and their pages of BMW's
 * radio buttons. HMI thread, except set_values_send (also the auto-open thread, through set_send).
 *
 * CPPlugin.so hands every action id CPL_ACTION_FIRST.. to hmi_on_action without knowing it, so a new row or page needs
 * CPPlugin.xml and this file only. The ids follow from the action's:
 *   700..706 a row of Settings, its text a + 40; the ticks of GPS and of the pop-ups 760, 761
 *   710..    a radio button, its text a + 60, its tick a + 90
 *   page k (kSetPage): event 830 + k opens it, its title 750 + k, the line under the buttons 754 + k */
enum { SV_DRIVE = 700, SV_GPS, SV_FPS, SV_CHARGE, SV_DELAY, SV_POPUPS, SV_AGAIN,
       SV_OPTION = 710, SV_ROW_TEXT = 40, SV_OPT_TEXT = 60, SV_OPT_TICK = 90,
       SV_T_GPS = 760, SV_T_POPUPS = 761, SV_TITLE = 750, SV_NOTE = 754, SV_EVENT = 830 };

static const short kSetDrive[] = {0, 1};
static const short kSetFps[] = {10, 15, 20, 25, 30};   /* to be replaced by a "picture" choice one day: a table and a page */
static const short kSetCharge[] = {0, 100, 500};
static const short kSetDelay[] = {0, 5, 10, 15, 20, 25, 30};
struct SetPage { int row, key, first, n; const short* v; const char *text, *title, *unit, *note; };
static const SetPage kSetPage[] = {
    {SV_DRIVE, CPL_SET_DRIVE, 710, 2, kSetDrive, CPL_MSG_S_DRIVE_ROW, CPL_MSG_S_DRIVE, 0, CPL_MSG_S_NEXT},
    {SV_FPS, CPL_SET_FPS, 712, 5, kSetFps, CPL_MSG_S_FPS_ROW, CPL_MSG_S_FPS, " fps", CPL_MSG_S_NEXT},
    {SV_CHARGE, CPL_SET_CHARGE, 717, 3, kSetCharge, CPL_MSG_S_CHARGE_ROW, CPL_MSG_S_CHARGE, " mA", CPL_MSG_S_NEXT},
    {SV_DELAY, CPL_SET_OFF_DELAY, 720, 7, kSetDelay, CPL_MSG_S_DELAY_ROW, CPL_MSG_S_DELAY, " s", CPL_MSG_S_DELAY_NOTE},
};
enum { SET_PAGES = sizeof kSetPage / sizeof kSetPage[0] };

static volatile int g_sv[CPL_SET_KEYS];      /* as saved, for the rows */

static void set_values_read() { for (int k = 0; k < CPL_SET_KEYS; ++k) g_sv[k] = cpl_settings_get(k); }
static unsigned set_value_text(char* b, unsigned n, unsigned cap, const SetPage& p, int v) {
    if (p.key == CPL_SET_DRIVE) return tr_append(b, n, cap, v ? CPL_MSG_S_RIGHT : CPL_MSG_S_LEFT);
    if (p.key == CPL_SET_CHARGE && !v) return tr_append(b, n, cap, CPL_MSG_S_OFF);
    char t[16]; t[put_int(t, 0, v)] = 0;
    return put_cap(b, put_cap(b, n, cap, t), cap, p.unit);
}
/* The experiments that offer the phone another size have a frame rate of their own (cicplay.c). */
static int set_fps_by_file() { return file_exists(CPL_RES_TXT) || file_exists(CPL_FIELD50_ON); }
static void set_values_send(void* app) {
    char b[200]; unsigned n;
    for (int k = 0; k < SET_PAGES; ++k) {
        const SetPage& p = kSetPage[k];
        n = tr_append(b, 0, sizeof b, p.text);
        if (p.key == CPL_SET_FPS && set_fps_by_file()) n = tr_append(b, n, sizeof b, CPL_MSG_S_BY_FILE);
        else n = set_value_text(b, n, sizeof b, p, g_sv[p.key]);
        b[n] = 0; ui(app, p.row + SV_ROW_TEXT, b);
    }
    n = set_tick(app, SV_T_GPS, g_sv[CPL_SET_GPS], b, sizeof b);
    b[tr_append(b, n, sizeof b, CPL_MSG_S_GPS)] = 0; ui(app, SV_GPS + SV_ROW_TEXT, b);
    n = set_tick(app, SV_T_POPUPS, g_sv[CPL_SET_POPUPS], b, sizeof b);
    b[tr_append(b, n, sizeof b, CPL_MSG_S_POPUPS)] = 0; ui(app, SV_POPUPS + SV_ROW_TEXT, b);
    if (g_cp_polling) n = tr_append(b, 0, sizeof b, CPL_MSG_S_AGAIN);
    else n = cpl_word_put(b, 0, sizeof b, CPL_W_BTN_CONNECT, g_lang);
    b[n] = 0; ui(app, SV_AGAIN + SV_ROW_TEXT, b);
}
/* The line under Settings' rows, when nothing went wrong. */
static const char* set_note() {
    if (g_set_pending && g_cp_polling) return CPL_MSG_S_PENDING;
    return g_sv[CPL_SET_POPUPS] != g_popups ? CPL_MSG_S_RESTART : " ";
}
static void set_page_show(void* app, int k, int failed) {
    const SetPage& p = kSetPage[k];
    char b[200]; unsigned n; int listed = 0, v = g_sv[p.key];
    b[tr_append(b, 0, sizeof b, p.title)] = 0; ui(app, SV_TITLE + k, b);
    for (int i = 0; i < p.n; ++i) {
        int a = p.first + i;
        if (p.v[i] == v) listed = 1;
        n = set_tick(app, a + SV_OPT_TICK, p.v[i] == v, b, sizeof b);
        b[set_value_text(b, n, sizeof b, p, p.v[i])] = 0; ui(app, a + SV_OPT_TEXT, b);
    }
    if (failed) n = cpl_set_put(b, 0, sizeof b, CPL_S_NOT_SAVED, g_lang);
    else if (p.key == CPL_SET_FPS && set_fps_by_file()) n = tr_append(b, 0, sizeof b, CPL_MSG_S_BY_FILE);
    else if (!listed) n = set_value_text(b, tr_append(b, 0, sizeof b, CPL_MSG_S_NOW), sizeof b, p, v);   /* an older file's */
    else n = tr_append(b, 0, sizeof b, p.note);
    b[n] = 0; ui(app, SV_NOTE + k, b);
}
/* Saves; the rows then show what is on the disk, the new value or, if it could not be saved, the old one. */
static int set_value(void* app, int key, int v) {
    int old = g_sv[key], rc = cpl_settings_set(key, v);
    g_sv[key] = cpl_settings_get(key);
    clog_val(kCplSetDefs[key].key, g_sv[key]);
    if (rc != 0) clog("settings: NOT written");
    g_set_failed = rc != 0;
    if (g_sv[key] != old && key != CPL_SET_OFF_DELAY && key != CPL_SET_POPUPS && g_cp_polling) g_set_pending = 1;
    if (key == CPL_SET_OFF_DELAY) clamp_delay_load();
    set_show(app);
    return rc == 0;
}
static void hmi_on_action(void* app, int a) {
    if (!app || !g_set_shown) return;   /* a row of a page CPPlugin's 520 never filled in */
    if (a == SV_GPS) { set_value(app, CPL_SET_GPS, !g_sv[CPL_SET_GPS]); return; }
    if (a == SV_POPUPS) { set_value(app, CPL_SET_POPUPS, !g_sv[CPL_SET_POPUPS]); return; }
    if (a == SV_AGAIN) {
        if (!g_cp_polling) hmi_on_connect(app);
        else if (hmi_switch_phone(0) != CPL_SWITCH_STARTED) { ui(app, SV_AGAIN + SV_ROW_TEXT, CPL_MSG_PHONE_CONNECT_BUSY); return; }
        host_trigger(app, EVENT_MAIN);   /* its status line follows */
        return;
    }
    for (int k = 0; k < SET_PAGES; ++k) {
        const SetPage& p = kSetPage[k];
        if (a == p.row) {
            g_sv[p.key] = cpl_settings_get(p.key);
            set_page_show(app, k, 0);
            host_trigger(app, SV_EVENT + k);
            return;
        }
        if (a >= p.first && a < p.first + p.n) { set_page_show(app, k, !set_value(app, p.key, p.v[a - p.first])); return; }
    }
}
