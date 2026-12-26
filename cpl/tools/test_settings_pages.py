"""Press every row of Settings' pages and switch phones with the plugin's own code (src/plugin/cpl_settings_hmi.h,
cpl_switch_hmi.h, cpl_state_hmi.h) on fakes of HmiMain and of the session, and check every id against CPPlugin.xml."""
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET

src = Path(__file__).resolve().parents[1] / "src"
app = ET.parse(src / "plugin/CPPlugin.xml").getroot().find("pluginApp")
texts = {int(e.get("id")) for e in app.iter("raDataModel")}
ticks = {int(e.get("id")) for e in app.iter("raBoolModel")}
actions = {int(e.get("id")) for e in app.iter("raAction")}
target = {int(e.get("id")): int(e.get("target")) for e in app.iter("hmiAction")}
events = {int(e.get("id")): target[int(e.get("action"))] for e in app.iter("actionEvent")}
pages = {int(e.get("id")): e for e in app.iter("hmiState")}
ids = [e.get("id") for e in app.iter() if e.get("id") and e.tag != "property"]
assert len(ids) == len(set(ids))
assert set(range(700, 740)) <= actions

code = r"""
#undef NDEBUG
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "cic/cpl_i18n.h"
#include "cic/cpl_hmi_api.h"
#include "common/cpl_settings.h"
#include "bt/bt_phones.h"
#include "plugin/cpl_switch.h"
#include "plugin/cpl_clamp.h"
#include "cic/cpl_paths.h"
#undef CPL_VERSION
#define CPL_VERSION "1.2.3"

#define CPL_AUTO_COOLDOWN_MS 5000
#define PHONE_TEXT_MAX (BT_PHONE_NAME + 96)
enum { MODEL_STATUS = 382, MODEL_BTN_CONNECT = 440, EVENT_MAIN = 406, JOB_SWITCH = 256, JOB_SETTINGS = 512 };
enum { SET_NONE, SET_SOON, SET_CALL, SET_RESTART, SET_BACK, SET_FAILED, SET_LATER, SET_CABLE };   /* cpl_hmi.cpp's */
enum { DARK_NEVER, DARK_LIGHTS };
typedef int (*fn_int)(); typedef const char* (*fn_str)();
/* ---- cpl_hmi.cpp's helpers ---- */
static unsigned put_cap(char* b, unsigned n, unsigned cap, const char* s) { while (*s && n + 1 < cap) b[n++] = *s++; return n; }
static unsigned put_str(char* b, unsigned n, const char* s) { return put_cap(b, n, 1000, s); }
static unsigned put_int(char* b, unsigned n, int v) { return n + sprintf(b + n, "%d", v); }
static const char* copy_str(char* b, const char* s, unsigned cap) { b[put_cap(b, 0, cap, s)] = 0; return b; }
static const char* snap(const char* s, char* b, unsigned cap) { return copy_str(b, s, cap); }
static int g_lang;
static unsigned tr_append(char* b, unsigned n, unsigned cap, const char* en) {
    const cpl_tr* r = g_lang ? cpl_tr_row(kCplTr, sizeof kCplTr / sizeof kCplTr[0], en) : 0;
    if (g_lang && *en && *en != ' ' && !r && !strstr(en, "iPhone 1")) { printf("no translation: %s\n", en); assert(0); }
    return r ? cpl_tr_put(b, n, cap, r, g_lang) : put_cap(b, n, cap, en);
}
static int file_exists(const char* p) { return access(p, F_OK) == 0; }
static void clog(const char*) {}
static void clog_val(const char*, int) {}
/* ---- HmiMain ---- */
static char g_text[1200][300]; static int g_tick[1000], g_event;
static void ui(void*, unsigned m, const char* t) { if (m != MODEL_STATUS) printf("text %u\n", m); snprintf(g_text[m], 300, "%s", t); }
static unsigned set_tick(void*, unsigned m, int on, char*, unsigned) { printf("tick %u\n", m); g_tick[m] = on; return 0; }
static void host_trigger(void*, unsigned e) { printf("event %u\n", e); g_event = e; }
/* ---- the session ---- */
static long now_ms = 100000; static long mono_ms() { return now_ms; }
static void* g_app = &now_ms;
static pthread_mutex_t g_auto_mtx[1] = {PTHREAD_MUTEX_INITIALIZER};
static int g_auto_ready = 1, g_iba_marshal_ok = 1, g_cp_polling, g_bye, g_usb_again, g_dongle_again, g_ao_running, g_popups;
static int g_set_failed, g_set_st, g_set_shown = 1, g_sw_hide, g_live_user, g_live_disp, g_dark_mode, g_dark_told, call, siri, active, starts, ends, busy_control, cable, transport, delay_loads, only_calls;
static long g_ao_last_end; static char only_mac[18];
static const char* running() { return "CarPlay running"; }
static const char* why_ended = "Disconnected"; static const char* ended() { return why_ended; }
static fn_str g_cp_status = running, g_cp_result = ended;
static int via() { return transport; } static int wired() { return cable; } static int session_busy() { return g_cp_polling; }
static int input(int k, int, int) { assert(k == CICPLAY_IN_BYEBYE); ends++; return 0; }
static int connected() { return active; } static int voice_lib() { return 1; } static int siri_talks() { return siri; } static int tel_call_state() { return call; }
static fn_int g_cp_via = via, g_cp_wired = wired, g_cp_busy = session_busy, g_cp_connected = connected, g_cp_voice_wanted = siri_talks; static int (*g_cp_input)(int, int, int) = input;
static CplSwitch g_sw; static char g_sw_mac[18], g_sw_name[128], g_sw_note[96]; static int g_sw_connecting;
static int auto_busy_control() { return busy_control; } static int close_left() { return 0; } static int close_retry(void*) { return 0; }
static CplClamp g_clamp; static int g_sw_auto, g_sw_drop, clamp_users;
static void clamp_user() { clamp_users++; cpl_clamp_user(&g_clamp); } static void clamp_delay_load() { delay_loads++; }
static void state_show(void* app, int again);
static int cp_live();
static int g_phone_page_old;
static void status_show(void* a, const char* cp) { char t[300]; snprintf(t, 300, "%s%s%s", g_sw_note, g_sw_note[0] ? " | " : "", cp); ui(a, MODEL_STATUS, t); state_show(a, 0); }
static unsigned status_text(char* b, unsigned cap) { return put_cap(b, 0, cap, g_text[MODEL_STATUS]); }
static void set_session_begin();
static int posted; static int hmi_post(int j) { posted |= j; return 1; }
static void sw_cancel(const char*);
static int do_connect(void*, int) { assert(!g_cp_polling); if (!g_sw_connecting) sw_cancel(""); set_session_begin(); starts++; g_cp_polling = 1; g_bye = 0; if (!(g_sw_connecting && g_sw_auto)) clamp_user(); g_dark_told = g_dark_mode != DARK_NEVER; g_live_user = !(g_sw_connecting && g_sw_hide); transport = cable ? 1 : 2; state_show(g_app, 0); return 1; }
static void hmi_on_connect(void* a) { do_connect(a, 0); }
struct bt_phone_list { const char* mac; const char* name; int here; } phones[2] = {{"AA:AA:AA:AA:AA:01", "iPhone 1A", 0}, {"AA:AA:AA:AA:AA:02", "iPhone 1B", 0}};
typedef struct bt_phone bt_phone;
extern "C" int bt_phones_list(const char*, struct bt_phone* o, int) {
    for (int i = 0; i < 2; ++i) { memset(&o[i], 0, sizeof o[i]); strcpy(o[i].mac, phones[i].mac); strcpy(o[i].name, phones[i].name); o[i].here = phones[i].here; }
    return 2;
}
extern "C" int bt_phones_only(const char* m, int) { assert(!phones[0].here && !phones[1].here); strcpy(only_mac, m); only_calls++; return 0; }
static int phone_same(const char* a, const char* b) { return !strcmp(a, b); }
static unsigned put_phone(char* t, unsigned n, const bt_phone& p) { return put_str(t, n, p.name); }
static void set_values_send(void*);
static unsigned set_note(char*, unsigned);
static void set_page_note(void*);
static void set_show(void* a) { set_values_send(a); set_page_note(a); }
#include "plugin/cpl_switch_hmi.h"
#include "plugin/cpl_about_hmi.h"
#include "plugin/cpl_settings_hmi.h"
#include "plugin/cpl_state_hmi.h"

static int no_set_job;
static void second() {   /* the auto-open thread's, then the HMI thread's jobs */
    now_ms += 1000; sw_tick(); set_apply_tick(); state_show(g_app, 0);
    int p = posted; posted = 0;
    if (p & JOB_SWITCH) { busy_control = 1; sw_job(g_app); busy_control = 0; }
    if (p & JOB_SETTINGS && !no_set_job) set_apply_job(g_app);
}
static void seconds(int n) { while (n--) second(); }
static void end_session() { g_cp_polling = 0; active = 0; g_live_disp = 0; g_dark_told = 0; phones[0].here = phones[1].here = 0; g_ao_last_end = now_ms; }
static int note(const char* s) { return !strncmp(g_text[MODEL_STATUS], s, strlen(s)); }

static int note_is(const char* s) { char b[99]; b[set_note(b, 99)] = 0; return !strcmp(b, s); }

static int button(const char* s) { return !strcmp(g_text[MODEL_BTN_CONNECT], s); }
static int page_is(const char* s) { return !strcmp(g_text[SV_NOTE + g_set_open], s); }   /* the page opened last */
/* A session with its phone, on screen or not. */
static void live(int shown) { do_connect(g_app, 0); active = 1; g_live_disp = g_live_user = shown; phones[0].here = !cable; second(); g_event = 0; }
static void pick(int id) { hmi_on_action(g_app, id); }

static void auto_restart() {
    set_values_read(); pick(SV_PICTURE); pick(713); seconds(9);   /* Balanced, no session: only saved */
    assert(!g_cp_polling && !starts && !ends && note_is("Version 1.2.3") && page_is(""));
    for (cable = 0; cable < 2; ++cable) {
        now_ms += 60000; live(0); starts = ends = 0;
        assert(note_is("Version 1.2.3") && button("Open"));
        pick(SV_PICTURE); assert(page_is(CPL_MSG_S_WILL));
        pick(713); seconds(20); assert(!starts && !ends && page_is(CPL_MSG_S_WILL));       /* the value it has already */
        pick(714); assert(note_is(CPL_MSG_S_SOON) && page_is(CPL_MSG_S_SOON)); second(); pick(713); seconds(20); assert(!starts && !ends && g_set_st == SET_NONE);   /* there and back */
        /* several in a row: one */
        pick(714); seconds(3); pick(710); seconds(3); pick(SV_GPS); seconds(3); pick(710); seconds(4); assert(!ends);
        g_event = 0; seconds(2); assert(ends == 1 && g_set_st == SET_RESTART && note_is(CPL_MSG_S_RESTARTS) && page_is(CPL_MSG_S_RESTARTS) && button("Connect"));
        seconds(3); assert(!starts && button("Connect")); end_session(); seconds(6);
        assert(starts == 1 && ends == 1 && g_cp_polling && !g_live_user && !g_event && note_is(CPL_MSG_S_RESTARTS) && button("Connect"));
        active = 1; phones[0].here = !cable; second(); assert(note_is(CPL_MSG_S_BACK) && page_is(CPL_MSG_S_BACK) && button("Open"));
        seconds(60); assert(starts == 1 && ends == 1 && !g_set_dirty);
        /* no effect on the session: the delay and the pop-ups */
        pick(721); pick(SV_POPUPS); pick(SV_POPUPS); seconds(20); assert(ends == 1);
        /* in a call, then while Siri talks: afterwards; a press moves it on */
        call = 1; pick(713); seconds(30); assert(ends == 1 && note_is(CPL_MSG_S_CALL)); call = 0; siri = 1; seconds(5); assert(ends == 1);
        siri = 0; second(); second(); assert(ends == 2 && g_set_st == SET_RESTART);
        /* the picture was asked for meanwhile: it comes with the new session */
        if (sw_waiting(g_app)) g_sw_hide = 0;
        end_session(); seconds(6); assert(g_live_user && starts == 2); active = 1; phones[0].here = !cable; second();
        /* the picture is on screen: it comes back by itself */
        g_live_disp = g_live_user = 1; pick(712); seconds(7); assert(ends == 3); end_session(); seconds(6); assert(starts == 3 && g_live_user);
        /* changed again before it is back: once more, after it */
        pick(713); seconds(8); assert(ends == 3); active = 1; phones[0].here = !cable; seconds(3); assert(ends == 4); end_session(); seconds(6); assert(starts == 4);
        /* it does not come back: the session's own reason, and Connect works */
        why_ended = "No DSP route"; end_session(); status_show(g_app, ended()); seconds(3);
        assert(g_set_st == SET_FAILED && note_is("No DSP route") && button("Connect") && !strcmp(g_text[746], "Connect") && !g_sw.st);
        why_ended = "Disconnected"; seconds(100); assert(starts == 4); pick(SV_AGAIN); assert(starts == 5 && g_cp_polling && g_live_user); end_session();
        seconds(3); sw_cancel(""); g_set_st = SET_NONE;
        /* the session ends by itself first: nothing more to do */
        live(0); starts = ends = 0; pick(714); end_session(); seconds(20); assert(!starts && !ends && g_set_st == SET_NONE); pick(713);
        /* Disconnect while it waits (hmi_on_disconnect) */
        live(0); starts = ends = 0; pick(714); g_bye = 1; seconds(9); assert(!ends && !starts); end_session(); pick(713);
        /* Dark mode from Never needs a new session, too; the other way round not */
        live(0); starts = ends = 0; g_dark_mode = DARK_LIGHTS; set_dark_changed(); set_touched(); seconds(7); assert(ends == 1); end_session(); seconds(6); assert(starts == 1);
        active = 1; seconds(2); g_dark_mode = DARK_NEVER; set_dark_changed(); set_touched(); seconds(9); assert(ends == 1); end_session();
        seconds(3); sw_cancel(""); g_set_st = SET_NONE;
        /* still connecting, by cable: waited for, but not for ever */
        do_connect(g_app, 0); ends = 0; pick(714); seconds(20); assert(ends == !cable); seconds(20); assert(ends == 1); end_session(); seconds(8); end_session(); seconds(3);
        sw_cancel(""); g_set_st = SET_NONE; pick(713);
        /* an HmiMain that cannot be asked: said so */
        live(0); ends = 0; g_iba_marshal_ok = 0; pick(714); seconds(9); assert(!ends && note_is(CPL_MSG_S_NEXT)); g_iba_marshal_ok = 1; end_session(); pick(713);
    }
    cable = 0; seconds(10); starts = ends = only_calls = 0;
}
/* A wireless session with an iPhone on USB, too. */
static void cable_too() {
    cable = 0; transport = 2; now_ms += 60000; live(0); cable = 1; set_values_read(); starts = ends = 0;
    pick(SV_PICTURE); pick(g_sv[CPL_SET_PICTURE] == 2 ? 713 : 714); seconds(60);
    assert(!ends && g_cp_polling && g_set_st == SET_CABLE && note_is(CPL_MSG_SWITCH_CABLE) && page_is(CPL_MSG_SWITCH_CABLE));
    pick(SV_AGAIN); assert(!ends && !strcmp(g_text[746], CPL_MSG_SWITCH_CABLE) && g_set_st == SET_CABLE && g_sw.st == CPL_SW_IDLE);
    cable = 0; seconds(7); assert(ends == 1 && g_set_st == SET_RESTART);
    /* put in again while the session closes: the new one is by cable */
    cable = 1; end_session(); seconds(8); assert(starts == 1 && g_cp_polling && g_sw.st == CPL_SW_IDLE);
    active = 1; second(); assert(g_set_st == SET_BACK && note_is(CPL_MSG_S_BACK)); end_session(); cable = 0; sw_cancel(""); g_set_st = SET_NONE;
}
/* Clamp R and a restart by itself: none while it is off, and the disconnect delay goes on. */
static int clamp(int v) { return cpl_clamp_seen(&g_clamp, v, g_cp_polling, 0, now_ms, 5000); }
static void clamp_off() {
    for (cable = 0; cable < 2; ++cable) {
        now_ms += 60000; g_clamp = CplClamp(); clamp(1); live(0); starts = ends = clamp_users = 0;
        /* changed, then off before the restart: the session is the delay's to end */
        int v = g_sv[CPL_SET_PICTURE] == 2 ? 713 : 714;
        pick(v); second(); assert(clamp(0) == CPL_CLAMP_WAIT); seconds(4); assert(cpl_clamp_tick(&g_clamp, 1, 0, now_ms, 5000) == CPL_CLAMP_NONE);
        seconds(30); assert(!ends && !starts && !clamp_users && g_clamp.waiting);
        assert(cpl_clamp_tick(&g_clamp, 1, 0, now_ms, 5000) == CPL_CLAMP_END); end_session(); seconds(60); assert(!starts && g_set_st == SET_NONE);
        assert(clamp(1) == CPL_CLAMP_AGAIN);
        /* on again within the delay: then it restarts */
        live(0); starts = ends = clamp_users = 0; pick(v == 713 ? 714 : 713); second(); clamp(0); seconds(3); assert(clamp(1) == CPL_CLAMP_RESUME);
        seconds(9); assert(ends == 1 && !clamp_users);
        /* off while the old session closes: no new one, until Clamp R is on */
        assert(clamp(0) == CPL_CLAMP_WAIT); second(); end_session(); seconds(60);
        assert(!starts && !g_cp_polling && g_sw.st == CPL_SW_IDLE && g_set_st == SET_NONE && !g_clamp.waiting && clamp(1) == CPL_CLAMP_AGAIN);
        /* off when the job is on its way already */
        live(0); starts = ends = 0; pick(v); seconds(6); assert(ends == 1); end_session();
        while (g_sw.st == CPL_SW_CLOSING) { now_ms += 1000; sw_tick(); }
        assert(g_sw.st == CPL_SW_POSTED); clamp(0); sw_job(g_app); posted = 0; seconds(30); assert(!starts && g_sw.st == CPL_SW_IDLE);
        /* Reconnect now, pressed with Clamp R off: the user's word */
        g_clamp = CplClamp(); clamp(1); live(0); clamp(0); starts = ends = 0; pick(SV_AGAIN); assert(ends == 1 && clamp_users); end_session(); seconds(7); assert(starts == 1);
        end_session(); seconds(3); sw_cancel(""); g_set_st = SET_NONE;
    }
    g_clamp = CplClamp(); cable = 0; transport = 2; pick(713); seconds(10); starts = ends = only_calls = 0;
}
/* Advanced: opened by its row, its rows open their pages, and its line is Settings' own (cpl_hmi.cpp sends both). */
static void advanced() {
    g_event = 0; g_set_failed = 1; pick(SV_ADVANCED); assert(g_event == SV_EVENT + SET_ADVANCED && !g_set_failed);
    assert(!strcmp(g_text[SV_TITLE + SET_ADVANCED], "Advanced") && !strcmp(g_text[SV_ADVANCED + SV_ROW_TEXT], "Advanced"));
    pick(SV_DRIVE); assert(g_event == SV_EVENT); pick(SV_DELAY); assert(g_event == SV_EVENT + 2);
    /* the pop-ups' note gives way to a restart of CarPlay on its way, not to its end */
    g_popups = !g_sv[CPL_SET_POPUPS]; assert(note_is(CPL_MSG_S_RESTART));
    g_set_st = SET_RESTART; assert(note_is(CPL_MSG_S_RESTARTS)); g_set_st = SET_CALL; assert(note_is(CPL_MSG_S_CALL));
    g_set_st = SET_BACK; assert(note_is(CPL_MSG_S_RESTART)); g_popups = !g_popups; assert(note_is(CPL_MSG_S_BACK));
    g_set_st = SET_NONE; g_popups = 0;
}
static void open_button() {
    state_show(g_app, 1); assert(button("Connect"));
    do_connect(g_app, 0); second(); assert(button("Connect"));                            /* connecting */
    active = 1; g_live_disp = g_live_user = 1; second(); assert(button("Open"));           /* on screen */
    g_live_user = 0; second(); assert(button("Open") && g_phone_page_old);                 /* left */
    g_lang = 1; state_show(g_app, 1); assert(button("\u00d6ffnen")); g_lang = 0; state_show(g_app, 1); assert(button("Open"));
    active = 0; second(); assert(button("Connect")); active = 1; second(); assert(button("Open"));   /* the phone lost, and back */
    end_session(); second(); assert(button("Connect"));                                    /* unplugged, or it ended, while away */
    live(1); g_bye = 1; state_show(g_app, 0); assert(button("Connect")); end_session(); second();   /* Disconnect */
    int sent = g_open_gen; seconds(5); assert(sent == (int)g_open_gen);                     /* nothing sent without a change */
    starts = ends = 0;
}

int main(int, char** v) {
    assert(cpl_lang_from_cic(cpl_lang_from_textdb(17, 0)) == CPL_LANG_RU);
    assert(cpl_lang_from_cic(cpl_lang_from_textdb(14, 0)) == CPL_LANG_PT);
    assert(cpl_lang_from_cic(cpl_lang_from_textdb(14, 1)) == CPL_LANG_RU);
    assert(cpl_lang_from_cic(cpl_lang_from_textdb(17, 1)) == CPL_LANG_PT);
    assert(cpl_lang_from_cic(13) == CPL_LANG_EN && cpl_lang_from_cic(14) == CPL_LANG_RU);
    assert(cpl_lang_from_cic(15) == CPL_LANG_FR && cpl_lang_from_cic(16) == CPL_LANG_ES);
    assert(cpl_lang_from_cic(17) == CPL_LANG_PT);
    for (int zip = 0; zip <= 1; ++zip) {
        assert(!cpl_lang_from_textdb(0, zip) && !cpl_lang_from_textdb(24, zip));
        assert(!cpl_lang_from_textdb(255, zip) && cpl_lang_from_textdb(23, zip) == 23);
        assert(cpl_lang_from_textdb(13, zip) == 13);
    }
    assert(!strcmp(cpl_ui_label(CPL_MSG_DARK_NEVER, CPL_LANG_RU), "Никогда"));
    assert(!strcmp(cpl_ui_label(CPL_MSG_DARK_NEVER, CPL_LANG_EN), CPL_MSG_DARK_NEVER));
    cpl_settings_dir(v[1]);
    for (g_lang = CPL_LANGS - 1; g_lang >= 0; --g_lang) { set_values_read(); set_values_send(g_app); for (int k = 0; k < SET_PAGES; ++k) set_page_show(g_app, k); }
    g_lang = 0;
    assert(!strcmp(g_text[740], "Driver's side: Left") && !strcmp(g_text[742], "Picture: Balanced") && !strcmp(g_text[746], "Connect"));
    assert(g_tick[760] == 1 && g_tick[761] == 0 && g_tick[803] == 1);   /* Balanced: 712 + 1 + 90 */
    { char b[99]; b[set_note(b, 99)] = 0; assert(!strcmp(b, "Version 1.2.3")); }
    assert(!strcmp(g_text[772], "Sharp: finest detail, least fluid") && !strcmp(g_text[SV_TITLE + 1], "Picture") && !g_text[SV_NOTE + 1][0]);
    /* every radio button: saved, the only one ticked, in the row */
    for (int k = 0; k < SET_PAGES; ++k) {
        const SetPage& p = kSetPage[k];
        hmi_on_action(g_app, p.row); assert(g_event == SV_EVENT + k);
        for (int i = 0; i < p.n; ++i) {
            printf("option %d %d\n", k, p.first + i);
            hmi_on_action(g_app, p.first + i);
            assert(cpl_settings_get(p.key) == p.v[i]);
            for (int j = 0; j < p.n; ++j) assert(g_tick[p.first + j + SV_OPT_TICK] == (i == j));
        }
    }
    assert(!strcmp(g_text[740], "Driver's side: Right") && !strcmp(g_text[744], "Disconnect delay: 30 s") && delay_loads == 7);
    hmi_on_action(g_app, SV_GPS); assert(!g_tick[760] && cpl_settings_get(CPL_SET_GPS) == 0);
    hmi_on_action(g_app, SV_POPUPS); assert(g_tick[761] && note_is(CPL_MSG_S_RESTART));
    hmi_on_action(g_app, 739);   /* a spare one: nothing */
    /* the charging current is in no menu: a car's own value stays, whatever is changed here, and restarts nothing */
    static const int ma[] = {0, 100, 200, 500};
    for (int i = 0; i < 4; ++i) {   /* an even number: the two ticks end as they were */
        cpl_settings_set(CPL_SET_CHARGE, ma[i]); set_values_read();
        for (int a = CPL_ACTION_FIRST; a < CPL_ACTION_FIRST + CPL_ACTION_COUNT; ++a) if (a != SV_AGAIN) { pick(a); assert(cpl_settings_get(CPL_SET_CHARGE) == ma[i]); }
        for (int m = 0; m < 1200; ++m) assert(!strstr(g_text[m], "mA") && !strstr(g_text[m], "harging"));
    }
    assert(g_sv[CPL_SET_POPUPS] == 1 && note_is(CPL_MSG_S_RESTART));
    advanced();
    pick(710); pick(SV_POPUPS); pick(SV_GPS); pick(722);
    open_button();
    auto_restart();
    cable_too();
    clamp_off();

    /* Reconnect now, wireless: the phone that is here, alone */
    do_connect(g_app, 0); phones[0].here = 1;
    hmi_on_action(g_app, 711); assert(note_is(CPL_MSG_S_SOON) && !strcmp(g_text[746], "Reconnect now"));
    hmi_on_action(g_app, SV_AGAIN); assert(g_bye && g_event == EVENT_MAIN && note("Reconnecting..."));
    second(); assert(!only_calls); end_session(); second();
    assert(only_calls == 1 && !strcmp(only_mac, phones[0].mac) && g_cp_polling && !set_pending() && g_sw.st == CPL_SW_CALLING);
    phones[0].here = 1; second(); assert(g_sw.st == CPL_SW_IDLE && !g_sw_note[0]);

    /* to the other phone */
    assert(hmi_switch_phone(phones[0].mac) == CPL_SWITCH_HERE && hmi_switch_phone("00:00:00:00:00:00") == CPL_SWITCH_UNKNOWN && !g_bye);
    assert(hmi_switch_phone(phones[1].mac) == CPL_SWITCH_STARTED && note("Switching to iPhone 1B") && sw_waiting(g_app));
    end_session(); second(); assert(!strcmp(only_mac, phones[1].mac)); char m[18]; assert(sw_target(m) && !strcmp(m, phones[1].mac));
    phones[1].here = 1; second(); assert(g_sw.st == CPL_SW_IDLE && !g_bye);

    /* not reached: the session that called it ends, and it says so */
    assert(hmi_switch_phone(phones[0].mac) == CPL_SWITCH_STARTED); end_session(); second();
    for (int i = 0; i < 62; ++i) second();
    assert(g_sw.st == CPL_SW_IDLE && g_bye && note("Not reached: iPhone 1A")); end_session(); second(); assert(!g_cp_polling && !posted);

    /* the new session ends by itself: its reason and nothing before it, no word of a phone not reached */
    const char* why[] = {"Invalid Certificate", "No DSP route", ""};
    for (int k = 0; k < 3; ++k) {
        assert(hmi_switch_phone(phones[0].mac) == CPL_SWITCH_STARTED); second(); assert(g_sw.st == CPL_SW_CALLING);
        end_session(); why_ended = why[k]; second();
        assert(g_sw.st == CPL_SW_IDLE && !g_cp_polling && !strstr(g_text[MODEL_STATUS], "reached") && !strstr(g_text[MODEL_STATUS], "Switching"));
        assert(k < 2 ? !strcmp(g_text[MODEL_STATUS], why[k]) : note("CarPlay failed to start"));
        second(); assert(!posted && !g_cp_polling);
    }
    why_ended = "Disconnected";

    /* a cabled iPhone: nothing is ended */
    do_connect(g_app, 0); transport = 2; cable = 1; only_calls = 0;
    assert(hmi_switch_phone(phones[0].mac) == CPL_SWITCH_CABLE && g_cp_polling && !g_bye);
    /* it comes while the old session closes */
    cable = 0; assert(hmi_switch_phone(phones[0].mac) == CPL_SWITCH_STARTED); cable = 1; end_session(); second();
    assert(!only_calls && !g_cp_polling && note(CPL_MSG_SWITCH_CABLE));
    /* the cabled phone once more: after the cooldown, nobody called */
    do_connect(g_app, 0); assert(hmi_switch_phone(0) == CPL_SWITCH_STARTED); end_session();
    for (int i = 0; i < 4; ++i) second(); assert(!g_cp_polling); second(); assert(g_cp_polling && !only_calls && g_sw.st == CPL_SW_IDLE);
    /* Disconnect drops it */
    cable = 0; transport = 2; hmi_switch_phone(phones[1].mac); sw_cancel(""); end_session(); second(); second(); assert(!g_cp_polling);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    main = Path(tmp) / "main.cpp"
    main.write_text(code)
    store = Path(tmp) / "store.o"
    subprocess.run(["cc", "-std=gnu99", "-c", src / "common/cpl_settings.c", "-o", store], check=True)
    exe = Path(tmp) / "test"
    subprocess.run(["c++", "-Wall", "-Wno-unused", "-pthread", f"-I{src}", f"-I{src / 'cic'}", f"-I{src / 'common'}", main,
                    store, "-o", exe], check=True)
    disk = Path(tmp) / "disk"
    disk.mkdir()
    run = subprocess.run([exe, disk], capture_output=True, text=True)
    assert run.returncode == 0, run.stdout[-900:] + run.stderr
used = set()
for line in run.stdout.splitlines():
    what, *n = re.split(" ", line)
    n = [int(x) for x in n]
    assert what != "text" or n[0] in texts, line
    assert what != "tick" or n[0] in ticks, line
    assert what != "event" or n[0] in events, line
    if what == "option":   # on the page its event opens, with the models the code fills
        page = pages[events[830 + n[0]]]
        button = [b for b in page.iter("radiobutton") if int(b.get("action")) == n[1]]
        assert len(button) == 1 and int(button[0].get("model")) == n[1] + 90 and int(button[0].get("textModel")) == n[1] + 60, line
        used.add(n[1])
assert used == {int(b.get("action")) for p in range(900, 903) for b in pages[p].iter("radiobutton")}
rows = {p: [int(c.get("action")) for c in pages[p].iter() if c.get("action")] for p in (600, 903)}
assert rows[600] == [702, 522, 525, 703, 707]            # Picture, Auto-open, Dark mode, Advanced, About
assert rows[903] == [700, 701, 704, 705, 521, 706]       # Driver's side, position, delay, warnings, Logging, Reconnect now
assert events[833] == 903 and pages[903].get("textModel") == "753"
for p, note in (600, "553"), (903, "757"):               # the line, last on both, and the code that fills them alike
    c = list(pages[p].find("components"))[-1]
    assert c.tag == "label" and c.get("model") == note and c.find("properties/property").get("value") == "false"
hmi = (src / "plugin/cpl_hmi.cpp").read_text()
assert "SET_M_NOTE = 553," in hmi and "SET_M_NOTE_ADV = 757," in hmi
assert "    ui(app, SET_M_NOTE, b);\n    ui(app, SET_M_NOTE_ADV, b);\n" in hmi
for row in range(700, 708):
    c = [e for p in (600, 903) for e in pages[p].iter() if e.get("action") == str(row)]
    assert len(c) == 1 and int(c[0].get("textModel") or c[0].get("model")) == row + 40
assert not {29, 90, 91, *range(530, 536)} & {int(i) for i in ids}   # taken by bmw-cic-mmi's pull request 280
print("ok")
