/* Part of cpl_hmi.cpp (included there once): Settings' rows for settings.txt (cpl_settings.h) and their pages of BMW's
 * radio buttons. HMI thread, except set_values_send (also the auto-open thread, through set_send).
 *
 * CPPlugin.so hands every action id CPL_ACTION_FIRST.. to hmi_on_action without knowing it, so a new row or page needs
 * CPPlugin.xml and this file only. The ids follow from the action's:
 *   700..706 a row of Settings, its text a + 40; the ticks of GPS and of the pop-ups 760, 761
 *   710..    a radio button, its text a + 60, its tick a + 90
 *   page k (kSetPage): event 830 + k opens it, its title 750 + k, the line under the buttons 754 + k */
enum { SV_DRIVE = 700, SV_GPS, SV_PICTURE, SV_CHARGE, SV_DELAY, SV_POPUPS, SV_AGAIN,
       SV_OPTION = 710, SV_ROW_TEXT = 40, SV_OPT_TEXT = 60, SV_OPT_TICK = 90,
       SV_T_GPS = 760, SV_T_POPUPS = 761, SV_TITLE = 750, SV_NOTE = 754, SV_EVENT = 830 };

static const short kSetDrive[] = {0, 1};
static const short kSetPicture[] = {CPL_PIC_SHARP, CPL_PIC_BALANCED, CPL_PIC_SMOOTH};
static const char* const kPicName[CPL_PICS] = {CPL_MSG_S_SHARP, CPL_MSG_S_BALANCED, CPL_MSG_S_SMOOTH};
static const char* const kPicIs[CPL_PICS] = {CPL_MSG_S_SHARP_IS, CPL_MSG_S_BALANCED_IS, CPL_MSG_S_SMOOTH_IS};
static const short kSetCharge[] = {0, 100, 500};
static const short kSetDelay[] = {0, 5, 10, 15, 20, 25, 30};
struct SetPage { int row, key, first, n; const short* v; const char *text, *title, *unit, *note; };   /* note 0: its value needs a new session */
static const SetPage kSetPage[] = {
    {SV_DRIVE, CPL_SET_DRIVE, 710, 2, kSetDrive, CPL_MSG_S_DRIVE_ROW, CPL_MSG_S_DRIVE, 0, 0},
    {SV_PICTURE, CPL_SET_PICTURE, 712, CPL_PICS, kSetPicture, CPL_MSG_S_PIC_ROW, CPL_MSG_S_PIC, 0, 0},
    {SV_CHARGE, CPL_SET_CHARGE, 717, 3, kSetCharge, CPL_MSG_S_CHARGE_ROW, CPL_MSG_S_CHARGE, " mA", 0},
    {SV_DELAY, CPL_SET_OFF_DELAY, 720, 7, kSetDelay, CPL_MSG_S_DELAY_ROW, CPL_MSG_S_DELAY, " s", CPL_MSG_S_DELAY_NOTE},
};
enum { SET_PAGES = sizeof kSetPage / sizeof kSetPage[0] };

static volatile int g_sv[CPL_SET_KEYS];      /* as saved, for the rows */

static void set_values_read() { for (int k = 0; k < CPL_SET_KEYS; ++k) g_sv[k] = cpl_settings_get(k); }
/* button: on its page, where a picture mode says what it gives. */
static unsigned set_value_text(char* b, unsigned n, unsigned cap, const SetPage& p, int v, int button) {
    if (p.key == CPL_SET_PICTURE) return tr_append(b, n, cap, (button ? kPicIs : kPicName)[v]);
    if (p.key == CPL_SET_DRIVE) return tr_append(b, n, cap, v ? CPL_MSG_S_RIGHT : CPL_MSG_S_LEFT);
    if (p.key == CPL_SET_CHARGE && !v) return tr_append(b, n, cap, CPL_MSG_S_OFF);
    char t[16]; t[put_int(t, 0, v)] = 0;
    return put_cap(b, put_cap(b, n, cap, t), cap, p.unit);
}
static void set_values_send(void* app) {
    char b[200]; unsigned n;
    for (int k = 0; k < SET_PAGES; ++k) {
        const SetPage& p = kSetPage[k];
        n = set_value_text(b, tr_append(b, 0, sizeof b, p.text), sizeof b, p, g_sv[p.key], 0);
        b[n] = 0; ui(app, p.row + SV_ROW_TEXT, b);
    }
    n = set_tick(app, SV_T_GPS, g_sv[CPL_SET_GPS], b, sizeof b);
    b[tr_append(b, n, sizeof b, CPL_MSG_S_GPS)] = 0; ui(app, SV_GPS + SV_ROW_TEXT, b);
    n = set_tick(app, SV_T_POPUPS, g_sv[CPL_SET_POPUPS], b, sizeof b);
    b[tr_append(b, n, sizeof b, CPL_MSG_S_POPUPS)] = 0; ui(app, SV_POPUPS + SV_ROW_TEXT, b);
    if (g_cp_polling) n = tr_append(b, 0, sizeof b, CPL_MSG_S_AGAIN);
    else n = cpl_word_put(b, 0, sizeof b, CPL_W_BTN_CONNECT, g_lang);
    b[n] = 0; ui(app, SV_AGAIN + SV_ROW_TEXT, b);
    b[tr_append(b, 0, sizeof b, CPL_MSG_AB)] = 0; ui(app, AB_ROW_TEXT, b);
}
/* ---- A session reads these settings when it starts, so a change of one ends it and starts it again, once, by itself:
 * SET_QUIET_MS after the last press on these pages, and not in a call or while Siri talks. It goes the way of "Reconnect
 * now" (hmi_switch_phone: an orderly end, then Connect) and leaves the user on the page. The auto-open thread decides
 * (set_apply_tick, once a second), the HMI thread does it (JOB_SETTINGS). ---- */
enum { SET_QUIET_MS = 5000, SET_CONNECTING_MS = 30000, SET_RESTART_MS = 90000 };
static const short kSetSession[] = {CPL_SET_DRIVE, CPL_SET_PICTURE, CPL_SET_CHARGE, CPL_SET_GPS};
enum { SET_SESSION_KEYS = sizeof kSetSession / sizeof kSetSession[0] };
static volatile int g_set_began[SET_SESSION_KEYS];   /* what the session began with */
static volatile int g_set_dirty = 0;                 /* one was changed here since then */
static volatile long g_set_touch_ms = 0;             /* the last press on these pages */
static volatile long g_set_restart_ms = 0;
static volatile int g_set_open = -1;                 /* the page of radio buttons opened last (kSetPage) */

static void set_touched() { g_set_touch_ms = mono_ms(); }
static int set_in_session(int key) { for (int i = 0; i < SET_SESSION_KEYS; ++i) if (kSetSession[i] == key) return 1; return 0; }
/* Right before cicplay_start. */
static void set_session_begin() {
    g_set_dirty = 0;
    for (int i = 0; i < SET_SESSION_KEYS; ++i) g_set_began[i] = cpl_settings_get(kSetSession[i]);
}
static int set_pending() {
    if (!g_set_dirty || !g_cp_polling || g_bye) return 0;
    for (int i = 0; i < SET_SESSION_KEYS; ++i) if (g_sv[kSetSession[i]] != g_set_began[i]) return 1;
    return g_dark_mode != DARK_NEVER && !g_dark_told;   /* begun with "Never": the phone was not told of a dark look */
}
static void set_dark_changed() { g_set_dirty = 1; }
static int set_in_call() { return tel_call_state() != CPL_CALL_IDLE || (voice_lib() && g_cp_voice_wanted()); }
/* What a pending change waits for: SET_SOON, SET_CALL, SET_LATER (this HmiMain cannot be asked to connect), SET_CABLE (an
 * iPhone on USB beside a wireless session, sw_cable_in_way), SET_NONE: nothing. With Clamp R off, too, it waits. */
static int set_waits(long now) {
    unsigned long quiet = (unsigned long)(now - g_set_touch_ms);
    if (!g_iba_marshal_ok) return SET_LATER;
    if (g_sw.st != CPL_SW_IDLE || quiet < (unsigned long)SET_QUIET_MS) return SET_SOON;
    if (sw_clamp_off()) return SET_SOON;
    if (set_in_call()) return SET_CALL;
    if (sw_cable_in_way()) return SET_CABLE;
    /* a cabled iPhone on its way: cut off now it would only take longer */
    if (!cp_live() && g_cp_wired && g_cp_wired() && quiet < (unsigned long)(SET_QUIET_MS + SET_CONNECTING_MS)) return SET_SOON;
    return SET_NONE;
}
static void set_apply_tick() {
    long now = mono_ms();
    int st = g_set_st;
    if (st == SET_RESTART) {
        if (g_sw.st == CPL_SW_CLOSING || g_sw.st == CPL_SW_POSTED) return;
        if (cp_live()) { st = SET_BACK; clog("settings: CarPlay is back with the new ones"); }
        else if ((!g_cp_polling && g_sw.st == CPL_SW_IDLE) || (unsigned long)(now - g_set_restart_ms) > (unsigned long)SET_RESTART_MS) {
            st = SET_FAILED; clog("settings: CarPlay did not come back, press Connect");
        } else return;
    } else if (set_pending()) {
        int w = set_waits(now);
        if (w != SET_NONE) st = w;
        else { st = SET_SOON; hmi_post(JOB_SETTINGS); }
    } else if (st == SET_SOON || st == SET_CALL || st == SET_LATER || st == SET_CABLE) st = SET_NONE;   /* the old value again, or the session ended */
    if (st == g_set_st) return;
    g_set_st = st;
    if (st == SET_CALL) clog("settings: the new session waits for the end of the call or of Siri");
    if (st == SET_CABLE) clog("settings: the new session waits until the iPhone on USB is unplugged");
}
static void set_apply_job(void* app) {
    if (!app || g_set_st == SET_RESTART || !set_pending() || set_waits(mono_ms()) != SET_NONE) return;
    int hide = !(g_live_disp && g_live_user);
    if (sw_start(0, 1) != CPL_SWITCH_STARTED) return;   /* asked again in a second */
    g_sw_hide = hide;
    g_set_restart_ms = mono_ms();
    g_set_st = SET_RESTART;
    clog("settings: changed, CarPlay starts again with them");
    state_show(app, 0);
}
/* How far that is; nothing if there is nothing to say. */
static unsigned set_state_text(char* b, unsigned cap) {
    int st = g_set_st;
    if ((st == SET_NONE || st == SET_BACK) && set_pending()) st = g_iba_marshal_ok ? SET_SOON : SET_LATER;   /* changed just now */
    if (st == SET_FAILED) return status_text(b, cap);
    return st == SET_NONE ? 0
         : tr_append(b, 0, cap, st == SET_SOON ? CPL_MSG_S_SOON : st == SET_CALL ? CPL_MSG_S_CALL : st == SET_RESTART ? CPL_MSG_S_RESTARTS
                              : st == SET_CABLE ? CPL_MSG_SWITCH_CABLE : st == SET_BACK ? CPL_MSG_S_BACK : CPL_MSG_S_NEXT);
}
/* The line under Settings' rows, when nothing went wrong: how far a change is, else the version. */
static unsigned set_note(char* b, unsigned cap) {
    unsigned n = set_state_text(b, cap);
    if (n) return n;
    if (g_sv[CPL_SET_POPUPS] != g_popups) return tr_append(b, 0, cap, CPL_MSG_S_RESTART);
    return put_cap(b, tr_append(b, 0, cap, CPL_MSG_S_VERSION), cap, CPL_VERSION);
}
/* The line under the radio buttons of the page opened last. */
static void set_page_note(void* app) {
    int k = g_set_open, listed = 0;
    if (k < 0) return;
    const SetPage& p = kSetPage[k];
    int v = g_sv[p.key];
    char b[200]; unsigned n = 0;
    for (int i = 0; i < p.n; ++i) if (p.v[i] == v) listed = 1;
    if (g_set_failed) n = cpl_set_put(b, 0, sizeof b, CPL_S_NOT_SAVED, g_lang);
    else if (p.note && listed) n = tr_append(b, 0, sizeof b, p.note);
    else {
        if (!p.note) n = set_state_text(b, sizeof b);
        if (!n && !listed) n = set_value_text(b, tr_append(b, 0, sizeof b, CPL_MSG_S_NOW), sizeof b, p, v, 0);   /* an older file's */
        if (!n && g_cp_polling) n = tr_append(b, 0, sizeof b, CPL_MSG_S_WILL);
    }
    b[n] = 0; ui(app, SV_NOTE + k, b);
}
static void set_page_show(void* app, int k) {
    const SetPage& p = kSetPage[k];
    char b[200]; unsigned n;
    b[tr_append(b, 0, sizeof b, p.title)] = 0; ui(app, SV_TITLE + k, b);
    for (int i = 0; i < p.n; ++i) {
        int a = p.first + i;
        n = set_tick(app, a + SV_OPT_TICK, p.v[i] == g_sv[p.key], b, sizeof b);
        b[set_value_text(b, n, sizeof b, p, p.v[i], 1)] = 0; ui(app, a + SV_OPT_TEXT, b);
    }
    g_set_open = k;
    set_page_note(app);
}
/* Saves; the rows then show what is on the disk, the new value or, if it could not be saved, the old one. */
static void set_value(void* app, int key, int v) {
    int old = g_sv[key], rc = cpl_settings_set(key, v);
    g_sv[key] = cpl_settings_get(key);
    clog_val(kCplSetDefs[key].key, g_sv[key]);
    if (rc != 0) clog("settings: NOT written");
    g_set_failed = rc != 0;
    if (g_sv[key] != old && set_in_session(key)) g_set_dirty = 1;
    if (key == CPL_SET_OFF_DELAY) clamp_delay_load();
    set_show(app);
}
static void hmi_on_action(void* app, int a) {
    if (!app || !g_set_shown) return;   /* a row of a page CPPlugin's 520 never filled in */
    set_touched();
    if (a == SV_GPS) { set_value(app, CPL_SET_GPS, !g_sv[CPL_SET_GPS]); return; }
    if (a == SV_POPUPS) { set_value(app, CPL_SET_POPUPS, !g_sv[CPL_SET_POPUPS]); return; }
    if (a == AB_ROW) { about_show(app); host_trigger(app, AB_EVENT); return; }
    if (a == SV_AGAIN) {
        if (!g_cp_polling) hmi_on_connect(app);
        else {
            int rc = hmi_switch_phone(0);
            if (rc != CPL_SWITCH_STARTED) {
                char b[200];
                b[tr_append(b, 0, sizeof b, rc == CPL_SWITCH_CABLE ? CPL_MSG_SWITCH_CABLE : CPL_MSG_PHONE_CONNECT_BUSY)] = 0;
                ui(app, SV_AGAIN + SV_ROW_TEXT, b);
                return;
            }
        }
        host_trigger(app, EVENT_MAIN);   /* its status line follows */
        return;
    }
    for (int k = 0; k < SET_PAGES; ++k) {
        const SetPage& p = kSetPage[k];
        if (a == p.row) {
            g_sv[p.key] = cpl_settings_get(p.key);
            g_set_failed = 0;
            set_page_show(app, k);
            host_trigger(app, SV_EVENT + k);
            return;
        }
        if (a >= p.first && a < p.first + p.n) { set_value(app, p.key, p.v[a - p.first]); set_page_show(app, k); return; }
    }
}
