"""Press every row of Settings' pages and switch phones with the plugin's own code (src/plugin/cpl_settings_hmi.h,
cpl_switch_hmi.h) on fakes of HmiMain and of the session, and check every id against CPPlugin.xml."""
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
#define CPL_VERSION "1.2.3"
#define CPL_STATE_DIR ""
#define CPL_AUTO_COOLDOWN_MS 5000
#define PHONE_TEXT_MAX (BT_PHONE_NAME + 96)
enum { MODEL_STATUS = 382, EVENT_MAIN = 406, CICPLAY_IN_BYEBYE = 9, JOB_SWITCH = 256 };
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
static char g_text[1000][300]; static int g_tick[1000], g_event;
static void ui(void*, unsigned m, const char* t) { if (m != MODEL_STATUS) printf("text %u\n", m); snprintf(g_text[m], 300, "%s", t); }
static unsigned set_tick(void*, unsigned m, int on, char*, unsigned) { printf("tick %u\n", m); g_tick[m] = on; return 0; }
static void host_trigger(void*, unsigned e) { printf("event %u\n", e); g_event = e; }
/* ---- the session ---- */
static long now_ms = 100000; static long mono_ms() { return now_ms; }
static void* g_app = &now_ms;
static pthread_mutex_t g_auto_mtx[1] = {PTHREAD_MUTEX_INITIALIZER};
static int g_auto_ready = 1, g_iba_marshal_ok = 1, g_cp_polling, g_bye, g_usb_again, g_dongle_again, g_ao_running, g_popups;
static int g_set_failed, g_set_pending, g_set_shown = 1, busy_control, cable, transport, delay_loads, only_calls;
static long g_ao_last_end; static char only_mac[18];
static const char* running() { return "CarPlay running"; }
static const char* why_ended = "Disconnected"; static const char* ended() { return why_ended; }
static fn_str g_cp_status = running, g_cp_result = ended;
static int via() { return transport; } static int wired() { return cable; } static int session_busy() { return g_cp_polling; }
static int input(int k, int, int) { assert(k == CICPLAY_IN_BYEBYE); return 0; }
static fn_int g_cp_via = via, g_cp_wired = wired, g_cp_busy = session_busy; static int (*g_cp_input)(int, int, int) = input;
static CplSwitch g_sw; static char g_sw_mac[18], g_sw_name[128], g_sw_note[96]; static int g_sw_connecting;
static int auto_busy_control() { return busy_control; } static int close_left() { return 0; } static int close_retry(void*) { return 0; }
static void clamp_user() {} static void clamp_delay_load() { delay_loads++; }
static void status_show(void* a, const char* cp) { char t[300]; snprintf(t, 300, "%s%s%s", g_sw_note, g_sw_note[0] ? " | " : "", cp); ui(a, MODEL_STATUS, t); }
static int posted; static int hmi_post(int j) { posted |= j; return 1; }
static void sw_cancel(const char*);
static int do_connect(void*, int) { assert(!g_cp_polling); if (!g_sw_connecting) sw_cancel(""); g_cp_polling = 1; g_bye = 0; g_set_pending = 0; transport = cable ? 1 : 2; return 1; }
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
static void set_show(void* a) { set_values_send(a); }
#include "plugin/cpl_switch_hmi.h"
#include "plugin/cpl_settings_hmi.h"

static void second() { now_ms += 1000; sw_tick(); if (posted) { posted = 0; busy_control = 1; sw_job(g_app); busy_control = 0; } }
static void end_session() { g_cp_polling = 0; phones[0].here = phones[1].here = 0; g_ao_last_end = now_ms; }
static int note(const char* s) { return !strncmp(g_text[MODEL_STATUS], s, strlen(s)); }

static int note_is(const char* s) { char b[99]; b[set_note(b, 99)] = 0; return !strcmp(b, s); }

int main(int, char** v) {
    cpl_settings_dir(v[1]);
    for (g_lang = CPL_LANGS - 1; g_lang >= 0; --g_lang) { set_values_read(); set_values_send(g_app); for (int k = 0; k < SET_PAGES; ++k) set_page_show(g_app, k, 0); }
    g_lang = 0;
    assert(!strcmp(g_text[740], "Driver's side: Left") && !strcmp(g_text[742], "Picture: Balanced") && !strcmp(g_text[746], "Connect"));
    assert(g_tick[760] == 1 && g_tick[761] == 0 && g_tick[803] == 1);   /* Balanced: 712 + 1 + 90 */
    { char b[99]; b[set_note(b, 99)] = 0; assert(!strcmp(b, "Version 1.2.3")); }
    assert(!strcmp(g_text[772], "Sharp: finest detail, least fluid") && !strcmp(g_text[SV_TITLE + 1], "Picture") && !strcmp(g_text[SV_NOTE + 1], "From the next connection"));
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
    /* a value no button has is shown as it is */
    cpl_settings_set(CPL_SET_CHARGE, 200); hmi_on_action(g_app, SV_CHARGE);
    assert(!strcmp(g_text[SV_NOTE + 2], "Now: 200 mA")); for (int j = 717; j < 720; ++j) assert(!g_tick[j + 90]);
    /* the picture during a session: saved, and said to wait for the next connection */
    do_connect(g_app, 0); hmi_on_action(g_app, 712); assert(g_set_pending && note_is(CPL_MSG_S_PENDING) && !strcmp(g_text[742], "Picture: Sharp"));
    end_session();

    /* Reconnect now, wireless: the phone that is here, alone */
    do_connect(g_app, 0); phones[0].here = 1;
    hmi_on_action(g_app, 710); assert(g_set_pending && note_is(CPL_MSG_S_PENDING) && !strcmp(g_text[746], "Reconnect now"));
    hmi_on_action(g_app, SV_AGAIN); assert(g_bye && g_event == EVENT_MAIN && note("Reconnecting..."));
    second(); assert(!only_calls); end_session(); second();
    assert(only_calls == 1 && !strcmp(only_mac, phones[0].mac) && g_cp_polling && !g_set_pending && g_sw.st == CPL_SW_CALLING);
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
    assert run.returncode == 0, run.stdout[-300:] + run.stderr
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
assert used == {int(b.get("action")) for p in range(900, 904) for b in pages[p].iter("radiobutton")}
for row in range(700, 707):
    c = [e for e in pages[600].iter() if e.get("action") == str(row)]
    assert len(c) == 1 and int(c[0].get("textModel") or c[0].get("model")) == row + 40
print("ok")
