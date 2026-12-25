/* Part of cpl_hmi.cpp (included there once): what the pages show of the session's state. The CarPlay page's first button
 * is "Connect", or "Open" while an iPhone is connected: a press then brings the picture back (do_connect). Looked at once
 * a second by whoever runs (the session's thread, the auto-open thread), and at each press that changes it. */

/* An iPhone is connected and nobody has asked for its end. */
static int cp_live() { return g_cp_polling && !g_bye && g_cp_connected && g_cp_connected(); }

static volatile int g_state_sent = -1;      /* what the pages were told: -1 nothing yet */
static volatile unsigned g_open_gen = 0;
static void open_send(void* app) {   /* as set_show: the last one to send has seen the newest state */
    unsigned gen;
    ++g_open_gen;
    do {
        char b[64];
        gen = g_open_gen;
        b[cp_live() ? tr_append(b, 0, sizeof b, CPL_MSG_BTN_OPEN) : cpl_word_put(b, 0, sizeof b, CPL_W_BTN_CONNECT, g_lang)] = 0;
        ui(app, MODEL_BTN_CONNECT, b);
    } while (gen != g_open_gen);
}
/* again: also if nothing changed (the page opens, another language). */
static void state_show(void* app, int again) {
    if (!app) return;
    int s = cp_live() | (g_cp_polling ? 2 : 0) | g_set_st << 2, was = g_state_sent;
    if (s == was && !again) return;
    g_state_sent = s;
    open_send(app);
    if (s == was) return;
    g_phone_page_old = 1;
    if (g_set_shown) set_show(app);   /* its rows and notes follow the session, too */
}
