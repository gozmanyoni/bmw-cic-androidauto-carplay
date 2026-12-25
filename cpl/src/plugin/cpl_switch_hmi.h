/* Part of cpl_hmi.cpp (included there once): switching phones in the running plugin. cpl_switch.h has the order.
 * Started on the HMI thread, followed by the auto-open thread (sw_tick, once a second, also with Auto-open off),
 * connected on the HMI thread again (JOB_SWITCH). g_sw, g_sw_mac and g_sw_note are under g_auto_mtx. */

static void sw_say(const char* prefix, const char* rest) {   /* shown at once, and by status_show from now on */
    char t[sizeof g_sw_note], cp[160];
    unsigned n = put_cap(t, 0, sizeof t, prefix);
    t[put_cap(t, n, sizeof t, rest)] = 0;
    for (unsigned i = n; t[i]; ++i) if (t[i] == '|') t[i] = '/';   /* a phone's name; " | " parts the status line */
    pthread_mutex_lock(g_auto_mtx); copy_str(g_sw_note, t, sizeof g_sw_note); pthread_mutex_unlock(g_auto_mtx);
    fn_str now = g_cp_polling ? g_cp_status : g_cp_result;   /* the session's, or why the last one ended */
    if (g_app) status_show(g_app, now ? snap(now(), cp, sizeof cp) : "");
}
static void sw_cancel(const char* why) {
    if (!g_auto_ready) return;
    pthread_mutex_lock(g_auto_mtx);
    int was = g_sw.st; g_sw.st = CPL_SW_IDLE; g_sw_note[0] = 0;
    pthread_mutex_unlock(g_auto_mtx);
    if (was != CPL_SW_IDLE) clog(why);
}
/* The Connect button while the last session still closes for a switch: it is on its way already. 1: said so. */
static int sw_waiting(void* app) {
    if (!g_auto_ready) return 0;
    char t[sizeof g_sw_note];
    pthread_mutex_lock(g_auto_mtx);
    int st = g_sw.st; copy_str(t, g_sw_note, sizeof t);
    pthread_mutex_unlock(g_auto_mtx);
    if (st != CPL_SW_CLOSING && st != CPL_SW_POSTED) return 0;
    ui(app, MODEL_STATUS, t);
    return 1;
}
static int sw_target(char mac[18]) {   /* the phone being switched to; 0: none */
    if (!g_auto_ready) return 0;
    pthread_mutex_lock(g_auto_mtx);
    int st = g_sw.st; copy_str(mac, g_sw_mac, 18);
    pthread_mutex_unlock(g_auto_mtx);
    return st != CPL_SW_IDLE && mac[0];
}
/* How a phone is called in the texts: into t, at least PHONE_TEXT_MAX; 0 if it is not a paired one. *here: connected. */
static int sw_phone(const char* mac, char* t, int* here) {
    bt_phone p[CPL_PHONE_ROWS];
    int n = bt_phones_list(CPL_STATE_DIR, p, CPL_PHONE_ROWS);
    for (int i = 0; i < n && i < CPL_PHONE_ROWS; ++i)
        if (phone_same(p[i].mac, mac)) { t[put_phone(t, 0, p[i])] = 0; *here = p[i].here; return 1; }
    return 0;
}
static int sw_clamp_off() {
    pthread_mutex_lock(g_auto_mtx); int off = cpl_clamp_off(&g_clamp); pthread_mutex_unlock(g_auto_mtx);
    return off;
}
/* Clamp R went off between the old session and the new one: there is no new one before Clamp R is on. 1: dropped. */
static int sw_clamp_drop() {
    pthread_mutex_lock(g_auto_mtx);
    int drop = g_sw_drop && (g_sw.st == CPL_SW_CLOSING || g_sw.st == CPL_SW_POSTED) && cpl_clamp_off(&g_clamp);
    if (drop) { cpl_clamp_dropped(&g_clamp); g_sw.st = CPL_SW_IDLE; }
    pthread_mutex_unlock(g_auto_mtx);
    if (!drop) return 0;
    g_set_st = SET_NONE;
    clog("switch: Clamp R off, no new session");
    sw_say("", "");
    return 1;
}
/* The phone that is connected without a cable, "" if none. */
static void sw_here(char to[18]) {
    bt_phone p[CPL_PHONE_ROWS];
    to[0] = 0;
    if (g_cp_via && g_cp_via() == CPL_SW_VIA_CABLE) return;
    int n = bt_phones_list(CPL_STATE_DIR, p, CPL_PHONE_ROWS);
    for (int i = 0; i < n && i < CPL_PHONE_ROWS; ++i) if (p[i].here) copy_str(to, p[i].mac, 18);
}
/* A wireless session while an iPhone is on USB, too: a new session would be the cabled one's. */
static int sw_cable_in_way() {
    char to[18];
    if (!g_cp_wired || !g_cp_wired()) return 0;
    sw_here(to);
    return to[0] != 0;
}
/* Ends what runs as Disconnect does, but keeps the switch. By itself, not by a press (g_sw_auto), it leaves a running
 * disconnect delay alone. */
static void sw_end_session() {
    g_bye = 1; g_usb_again = 0; g_dongle_again = 0;
    if (!g_sw_auto) clamp_user();
    if (g_cp_busy && g_cp_busy() && g_cp_input) g_cp_input(CICPLAY_IN_BYEBYE, 0, 0);
}
/* HMI thread. mac: a paired phone; 0 or "": what is connected now once more (new settings). automatic: nobody pressed for
 * it. Returns CPL_SWITCH_*; nothing was ended unless it is CPL_SWITCH_STARTED. */
static int sw_start(const char* mac, int automatic) {
    char to[18], name[PHONE_TEXT_MAX];
    int here = 0;
    void* app = g_app;
    if (!app || !g_auto_ready) return CPL_SWITCH_NO_HMI;
    to[0] = name[0] = 0;
    if (mac && mac[0]) {
        if (!sw_phone(mac, name, &here)) return CPL_SWITCH_UNKNOWN;
        if (here) return CPL_SWITCH_HERE;
        if (g_cp_wired && g_cp_wired()) { clog("switch: an iPhone is on the cable, nothing changed"); return CPL_SWITCH_CABLE; }
        copy_str(to, mac, sizeof to);
    } else {
        if (sw_cable_in_way()) { clog("switch: an iPhone is on the cable, too, nothing changed"); return CPL_SWITCH_CABLE; }
        sw_here(to);
        if (to[0]) sw_phone(to, name, &here);
    }
    if (!g_iba_marshal_ok) return CPL_SWITCH_NO_HMI;
    sw_cancel("switch: another one asked for");
    g_sw_hide = 0;
    g_sw_auto = automatic;
    pthread_mutex_lock(g_auto_mtx);
    g_sw_drop = automatic || !cpl_clamp_off(&g_clamp);   /* a press with Clamp R off means it */
    copy_str(g_sw_mac, to, sizeof g_sw_mac); copy_str(g_sw_name, name, sizeof g_sw_name);
    cpl_switch_begin(&g_sw, to[0] != 0, !(mac && mac[0]), mono_ms());
    pthread_mutex_unlock(g_auto_mtx);
    clog(mac && mac[0] ? "switch: to another phone, the session ends first" : "switch: reconnect, the session ends first");
    sw_end_session();
    if (!g_cp_polling) close_retry(app);
    if (mac && mac[0]) sw_say(CPL_MSG_SWITCH_TO, name); else sw_say(CPL_MSG_RECONNECTING, "");
    return CPL_SWITCH_STARTED;
}
static int hmi_switch_phone(const char* mac) { return sw_start(mac, 0); }
static void sw_failed(int act) {
    clog_val("switch: given up (3 still closing, 4 no HMI job, 5 cable, 6 no dongle, 7 not reached, 8 session ended)", act);
    if (act == CPL_SW_FAIL_CABLE) sw_say(CPL_MSG_SWITCH_CABLE, "");
    else if (act == CPL_SW_FAIL_DONGLE) sw_say(CPL_MSG_SWITCH_NO_DONGLE, "");
    else if (act == CPL_SW_FAIL_REACH) sw_say(CPL_MSG_SWITCH_NOT_REACHED, g_sw_name);
    else if (act == CPL_SW_FAIL_START) {   /* the session's own reason alone: the line has room for about 40 characters */
        fn_str why = g_cp_result;
        sw_say(why && why()[0] ? "" : CPL_MSG_RESULT_AIRPLAY, "");
    }
    else sw_say(CPL_MSG_PLAYER_STILL_CLOSING, "");
    /* the session called nobody else meanwhile (bt_phones_only): it ends, nothing is connected */
    if (act != CPL_SW_FAIL_CABLE && g_cp_polling) sw_end_session();
}
/* HMI thread, JOB_SWITCH. */
static void sw_job(void* app) {
    char mac[18];
    if (sw_clamp_drop()) return;
    pthread_mutex_lock(g_auto_mtx);
    int ok = g_sw.st == CPL_SW_POSTED;
    copy_str(mac, g_sw_mac, sizeof mac);
    pthread_mutex_unlock(g_auto_mtx);
    if (!ok || !app) return;   /* cancelled, or given up meanwhile */
    if (mac[0] && bt_phones_only(mac, CPL_SW_CALL_MS + 30000L) != 0) ok = 0;
    if (ok) {
        g_sw_connecting = 1; ok = do_connect(app, 0); g_sw_connecting = 0;
    }
    pthread_mutex_lock(g_auto_mtx);
    if (ok) cpl_switch_connected(&g_sw, mono_ms()); else g_sw.st = CPL_SW_IDLE;
    if (g_sw.st == CPL_SW_IDLE) g_sw_note[0] = 0;
    pthread_mutex_unlock(g_auto_mtx);
    if (!ok) clog("switch: Connect did not start");   /* do_connect has said why */
    else if (mac[0]) sw_say(CPL_MSG_SWITCH_TO, g_sw_name);
}
/* Auto-open thread, each pass. */
static void sw_tick() {
    if (!g_auto_ready) return;
    pthread_mutex_lock(g_auto_mtx);
    int st = g_sw.st; char mac[18]; copy_str(mac, g_sw_mac, sizeof mac);
    pthread_mutex_unlock(g_auto_mtx);
    if (st == CPL_SW_IDLE || sw_clamp_drop()) return;
    CplSwitchIn in; char name[PHONE_TEXT_MAX];
    in.here = 0;
    if (st == CPL_SW_CALLING && mac[0]) sw_phone(mac, name, &in.here);
    in.now = mono_ms();
    in.session = g_cp_polling;
    in.via = g_cp_via ? g_cp_via() : CPL_SW_VIA_NONE;
    in.cable = g_cp_wired && g_cp_wired();
    in.cooled = (unsigned long)(in.now - g_ao_last_end) >= (unsigned long)CPL_AUTO_COOLDOWN_MS;
    in.quiet = !g_cp_polling && !g_ao_running && !(g_cp_busy && g_cp_busy()) && !auto_busy_control() && !close_left();
    pthread_mutex_lock(g_auto_mtx);
    int act = g_sw.st == st ? cpl_switch_tick(&g_sw, &in) : CPL_SW_NONE;   /* not if the HMI thread was here meanwhile */
    if (act == CPL_SW_DONE) g_sw_note[0] = 0;
    if (!g_sw.wireless) g_sw_mac[0] = 0;
    pthread_mutex_unlock(g_auto_mtx);
    if (act == CPL_SW_DONE) clog("switch: the phone is connected");
    else if (act == CPL_SW_POST) {
        if (!hmi_post(JOB_SWITCH)) {
            pthread_mutex_lock(g_auto_mtx); g_sw.st = CPL_SW_IDLE; pthread_mutex_unlock(g_auto_mtx);
            sw_failed(CPL_SW_FAIL_HMI);
        }
    } else if (act >= CPL_SW_FAIL_CLOSING) sw_failed(act);
}
