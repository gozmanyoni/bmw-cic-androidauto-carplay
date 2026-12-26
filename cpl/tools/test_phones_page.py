"""The Phones page (src/plugin/cpl_phones_hmi.h) on a fake HmiMain: rows, icon, hiding, both fallbacks, which phone a row
is after the list has changed; the marks from the real bond list (src/bt/bt_stack.c); the ids against CPPlugin.xml."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import phone_icon  # noqa: E402

src = Path(__file__).resolve().parents[1] / "src"
app = ET.parse(src / "plugin/CPPlugin.xml").getroot().find("pluginApp")
page = next(e for e in app.iter("hmiState") if e.get("id") == "40").find("components")
actions = {e.get("id") for e in app.iter("raAction")}
texts = {e.get("id") for e in app.iter("raDataModel")}
hidden = {"2": "false", "3": "false"}


def props(e):
    return {p.get("id"): p.get("value") for p in e.iter("property")}


buttons = [e for e in page.findall("button") if e.get("id") != "41"]
assert len(buttons) == 16 and [e.get("id") for e in app.iter("raImageModel")] == ["1040"]
for i, b in enumerate(buttons):
    assert (b.get("id"), b.get("action"), b.get("model"), b.get("imageModel")) == (
        str(1050 + i), str(1000 + i), str(1020 + i), "1040")
    assert b.get("action") in actions and b.get("model") in texts and b.get("text") is None and props(b) == hidden
none = page.find("label")
assert none.get("id") == "1070" and none.get("model") == "1041" and "1041" in texts and props(none) == hidden
assert page.find("list").get("id") == "42" and not props(page.find("list")) and list(page)[-1].tag == "list"

png = phone_icon.png()
w, h, depth, colour = struct.unpack(">IIBB", png[16:26])
assert (w, h, depth, colour) == (40, 40, 8, 6) and len(png) < 8192
size = struct.unpack(">I", png[33:37])[0]
raw = zlib.decompress(png[41:41 + size])
pixels = [raw[1 + y * 161 + x * 4:][:4] for y in range(40) for x in range(40)]
assert all(p[:3] == b"\xff\xff\xff" for p in pixels) and pixels[25 * 40 + 11][3] == 255 and pixels[25 * 40 + 20][3] == 0
assert not any(p[3] for p in pixels[:10 * 40]) and any(p[3] for p in pixels[10 * 40:11 * 40]) and any(p[3] for p in pixels[-40:])



def own(w=48, h=48, depth=8, colour=6, interlace=0, body=None, chunks=()):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    body = zlib.compress(b"".join(b"\0" + b"\xff" * w * 4 for _ in range(h))) if body is None else body
    return (png[:8] + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, depth, colour, 0, 0, interlace)) +
            b"".join(chunk(*c) for c in chunks) + chunk(b"IDAT", body) + chunk(b"IEND", b""))


good = own()
icons = {   # the first one is bad: the test takes it for the default too
    "text": b"no picture at all", "empty": b"", "signature": good[:8], "cut": good[:-20], "no-end": good[:-12],
    "flipped": good[:60] + bytes([good[60] ^ 1]) + good[61:], "length": good[:33] + b"\xff\xff\xff\xf0" + good[37:],
    "no-data": own(body=b""), "wide": own(49, 40), "high": own(40, 4000), "tiny": own(8, 8), "zero": own(0, 0),
    "rgb": own(colour=2), "deep": own(depth=16), "interlaced": own(interlace=1),
    "large": own(chunks=[(b"tEXt", b"x" * 40000)]), "good48": good, "good-text": own(chunks=[(b"tEXt", b"a\0b")])}

code = r"""
#undef NDEBUG
#include <assert.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "cic/cpl_i18n.h"
static int g_lang = CPL_LANG_EN;
#include "cic/cpl_hmi_api.h"
#include "bt/bt_phones.h"
static char g_icon[300];
#define CPL_PHONE_ICON g_icon
static char g_own[300], g_log[300];
#define CPL_PHONE_ICON_OWN g_own
#define PHONE_TEXT_MAX (BT_PHONE_NAME + 96)
enum { MODEL_PHONE_LIST = 621 };
typedef struct bt_phone bt_phone;
static unsigned put_str(char* b, unsigned n, const char* s) { while (*s) b[n++] = *s++; return n; }
static unsigned tr_append(char* b, unsigned n, unsigned cap, const char* s) {
    const cpl_tr* r = cpl_tr_row(kCplTr, sizeof kCplTr / sizeof kCplTr[0], s);
    return r ? cpl_tr_put(b, n, cap, r, g_lang) : put_str(b, n, cpl_ui_label(s, g_lang));
}
static void copy_str(char* b, const char* s, unsigned cap) { snprintf(b, cap, "%s", s); }
static void clog(const char* s) { snprintf(g_log, sizeof g_log, "%s", s); }
static int phone_same(const char* a, const char* b) { return !strcmp(a, b); }
static unsigned put_phone(char* t, unsigned n, const bt_phone& p) { return put_str(t, n, p.name); }
static bt_phone g_ph[CPL_PHONE_ROWS]; static int g_ph_n; static char g_ph_mac[18], g_to[18];
static int sw_target(char* t) { strcpy(t, g_to); return g_to[0] != 0; }
static const char* g_dir;
static int phones_read() { return g_ph_n = bt_phones_list(g_dir, g_ph, CPL_PHONE_ROWS); }
/* ---- HmiMain ---- */
static char text[1100][200], list[16][200]; static int list_n, prop[1100][4], sets, images, deaf;
static void ui(void*, unsigned m, const char* t) { copy_str(text[m], t, 200); }
static void ui_rows(void*, unsigned m, const char* const* r, int n) { assert(m == MODEL_PHONE_LIST); list_n = n; for (int i = 0; i < n; ++i) copy_str(list[i], r[i], 200); }
static void parcel(void* p, bool v) { *(int*)p = v ? 11 : 10; }
static void parcel_dtor(void* p) { assert(*(int*)p >= 10); }
static void set_property(void*, unsigned c, unsigned id, const void* p) { ++sets; if (!deaf) prop[c][id] = *(const int*)p - 10; }
static unsigned image_px;
static void image_ctor(void* self, const unsigned char* d, unsigned n) { image_px = d[19]; assert(n > 100 && d[1] == 'P'); *(unsigned*)self = n; }
static void image_update(void*, unsigned m, const void* i) { assert(m == 1040 && *(const unsigned*)i > 100); ++images; }
static int no_set, no_image;
static void* sym(const char* name) {
    if (strstr(name, "ParcelC1Eb")) return (void*)parcel;
    if (strstr(name, "ParcelD1Ev")) return 0;                 /* the other name is taken then */
    if (strstr(name, "ParcelD2Ev")) return (void*)parcel_dtor;
    if (strstr(name, "setProperty")) return no_set ? 0 : (void*)set_property;
    if (strstr(name, "ImageC1EPKhj")) return no_image ? 0 : (void*)image_ctor;
    assert(strstr(name, "updateModelEjRKNS_5ImageE")); return (void*)image_update;
}
#define CPL_PHONES_SYM(lib, name) sym(name)
#include "plugin/cpl_phones_hmi.h"

static int g_app;
static void page_is(int n) {   /* rows 0..n-1 there, no other thing on the page */
    for (int i = 0; i < 16; ++i) assert(prop[1050 + i][2] == (i < n) && prop[1050 + i][3] == (i < n) && !text[1020 + i][0] == (i >= n));
    assert(prop[1070][3] == !n && !prop[1070][2] && !prop[42][3] && !list_n);
}
static void bonds(const char* lines) {
    char p[300]; snprintf(p, 300, "%s/bt_bonds.txt", g_dir);
    FILE* f = fopen(p, "w"); fputs(lines, f); fclose(f);
}
#define KEY " 000102030405060708090a0b0c0d0e0f 4 "
#define A "AA:00:00:00:00:0A"
#define B "AA:00:00:00:00:0B"
#define C "AA:00:00:00:00:0C"
static void start(int set, int image) {
    memset(&g_pr, 0, sizeof g_pr); memset(prop, 0, sizeof prop); memset(text, 0, sizeof text);
    prop[42][3] = 1; list_n = images = sets = 0; no_set = !set; no_image = !image;
}
int main(int, char** v) {
    g_dir = v[1]; copy_str(g_icon, v[2], sizeof g_icon);
    /* the marks: main 0/1, used 0/1; the file is in order of use */
    start(1, 1); bonds(A KEY "0 1 - Alpha\n" B KEY "0 1 - Beta\n" C KEY "0 0 - Gamma\n");
    phones_show(&g_app, 1); page_is(3); assert(images == 1);
    g_lang = CPL_LANG_RU;
    phones_show(&g_app, 1);
    assert(!strcmp(text[1020], "Alpha (посл.)"));
    g_lang = CPL_LANG_EN;
    phones_show(&g_app, 1);
    assert(!strcmp(text[1020], "Alpha (last)") && !strcmp(text[1021], "Beta") && !strcmp(text[1022], "Gamma"));
    bonds(A KEY "1 1 - Alpha\n" B KEY "0 1 - Beta\n");   /* the main phone was the last: nobody else is */
    phones_show(&g_app, 1); page_is(2); assert(!strcmp(text[1020], "Alpha (main)") && !strcmp(text[1021], "Beta"));
    bonds(B KEY "0 1 - Beta\n" C KEY "0 1 - Gamma\n" A KEY "1 1 - Alpha\n");
    phones_show(&g_app, 1); assert(!strcmp(text[1020], "Alpha (main)") && !strcmp(text[1021], "Beta (last)") && !strcmp(text[1022], "Gamma"));
    bonds(C KEY "0 0 - Gamma\n" B KEY "0 1 - Beta\n");   /* never used, though first in the file */
    phones_show(&g_app, 1); assert(!strcmp(text[1020], "Beta (last)") && !strcmp(text[1021], "Gamma"));
    strcpy(g_to, C); phones_show(&g_app, 1); assert(!strcmp(text[1021], "Gamma (connecting...)")); g_to[0] = 0;

    /* what HmiMain drops while the page is not made is sent again when it is on the screen, and then only what changed */
    start(1, 1); deaf = 1; phones_show(&g_app, 1); deaf = 0; phones_show(&g_app, 0); page_is(2);
    sets = 0; phones_show(&g_app, 0); assert(!sets && images == 2);

    /* the list changes while it is shown: a row is still the phone it shows */
    assert(phone_row_pressed(0) && !strcmp(g_ph_mac, B));
    bonds(C KEY "0 1 - Gamma\n" B KEY "0 1 - Beta\n"); phones_read(); assert(!strcmp(g_ph[0].mac, C));
    assert(phone_row_pressed(0) && !strcmp(g_ph_mac, B) && phone_row_pressed(1) && !strcmp(g_ph_mac, C));
    bonds(C KEY "0 1 - Gamma\n"); phones_read(); assert(phone_row_pressed(0) && !strcmp(g_ph_mac, B));
    phones_show(&g_app, 0); page_is(1); assert(phone_row_pressed(0) && !strcmp(g_ph_mac, C));
    assert(!phone_row_pressed(1) && !phone_row_pressed(15) && !phone_row_pressed(-1) && !strcmp(g_ph_mac, C));

    bonds(""); phones_show(&g_app, 0); page_is(0); assert(!strcmp(text[1041], "No phones yet") && !phone_row_pressed(0));
    static char many[4000]; int n = 0;   /* all 16 */
    for (int i = 0; i < 16; ++i) n += snprintf(many + n, 100, "AA:00:00:00:00:%02X" KEY "0 1 - P%d\n", i, i);
    bonds(many); phones_show(&g_app, 0); page_is(16); assert(phone_row_pressed(15) && !strcmp(g_ph_mac, "AA:00:00:00:00:0F"));

    /* a long name gives way to the marks behind it, whole characters only; the phone keeps its name */
#define LONG "Long invented phone name with 47 characters....."
    bonds(A KEY "1 1 - " LONG "\n"); strcpy(g_to, A); phones_show(&g_app, 0);
    const char* mark = " (main) (connecting...)"; unsigned len = strlen(text[1020]);
    assert(!strcmp(text[1020] + len - strlen(mark), mark) && !strncmp(text[1020] + len - strlen(mark) - 3, "...", 3) && !strncmp(text[1020], "Long ", 5));
    assert(pr_width(text[1020]) <= PR_ROW_WIDTH && !strncmp(g_ph[0].name, LONG, 47)); g_to[0] = 0;
    bt_phone p; memset(&p, 0, sizeof p); strcpy(p.mac, A); strcpy(p.name, LONG + 1); char t[PHONE_TEXT_MAX];
    phone_row_text(t, p, 0); assert(!strcmp(t, p.name));   /* nothing behind it: left whole */
    /* Keep the full Russian connecting status and a recognisable name even with a second mark. */
    g_lang = CPL_LANG_RU;
    p.last = 1; strcpy(p.name, "iPhone"); phone_row_text(t, p, A);
    assert(!strcmp(t, "iPhone (посл.) (подключение…)") && pr_width(t) <= PR_ROW_WIDTH);
    p.last = 0; p.main = 1; strcpy(p.name, "Телефон Александра"); phone_row_text(t, p, A);
    assert(!strncmp(t, "Тел", strlen("Тел")) && strstr(t, "... (осн.) (подключение…)") && pr_width(t) <= PR_ROW_WIDTH);
    p.main = 0; g_lang = CPL_LANG_EN;
    p.here = p.last = 1; strcpy(p.name, "Short"); phone_row_text(t, p, 0); assert(!strcmp(t, "Short (last) (connected)"));
    for (int pad = 0; pad < 4; ++pad) {   /* wherever the cut falls */
        p.name[0] = 0; for (int k = 0; k < pad; ++k) strcat(p.name, "i"); while (strlen(p.name) < 44) strcat(p.name, "\xd0\x96");
        phone_row_text(t, p, 0); const char* dots = strstr(t, "..."); assert(dots && !strcmp(dots, "... (last) (connected)") && (dots - t - pad) % 2 == 0 && pr_width(t) <= PR_ROW_WIDTH);
    }
    /* measured on the CIC's screen (pixels): never taken for narrower */
    assert(pr_width("Phone 10") >= 153 && pr_width("Alpha Test (main)") >= 290 && pr_width("Bravo Test") >= 173 && pr_width("Long invented phone name with 47...") >= 608);
    bonds(many); phones_show(&g_app, 0);

    /* no bmw::Image, then no file, then not a PNG: rows without the icon */
    start(1, 0); phones_show(&g_app, 1); page_is(16); assert(!images);
    start(1, 1); strcat(g_icon, "x"); phones_show(&g_app, 1); page_is(16); assert(!images);
    snprintf(g_icon, 300, "%s/bt_bonds.txt", g_dir); phones_show(&g_app, 1); assert(!images);
    /* the user's own icon goes before the default; a bad one, whatever is wrong with it, does not */
    copy_str(g_icon, v[2], sizeof g_icon);
    for (int k = 3; v[k]; ++k) {
        start(1, 1); copy_str(g_own, v[k], sizeof g_own); g_log[0] = 0; phones_show(&g_app, 1); page_is(16);
        int good = strstr(v[k], "good") != 0;
        assert(images == 1 && image_px == (good ? 48u : 40u) && !strstr(g_log, "not used") == good);
        if (strstr(v[k], "good48")) { copy_str(g_own, "/nonexistent", 300); phones_show(&g_app, 1); assert(images == 2 && image_px == 48); }
    }
    start(1, 1); copy_str(g_icon, v[3], sizeof g_icon); copy_str(g_own, v[3], sizeof g_own); phones_show(&g_app, 1); page_is(16); assert(!images);   /* both bad */
    /* no setProperty: the text list, the rows left as they are (hidden by the XML) */
    start(0, 1); phones_show(&g_app, 1); assert(!sets && !images && list_n == 16 && !strcmp(list[0], "P0 (last)") && phone_row_pressed(3) && !strcmp(g_ph_mac, "AA:00:00:00:00:03"));
    bonds(""); phones_show(&g_app, 0); assert(list_n == 1 && !strcmp(list[0], "No phones yet") && !phone_row_pressed(0));
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    (tmp / "main.cpp").write_text(code)
    (tmp / "icon.png").write_bytes(png)
    disk = tmp / "disk"
    disk.mkdir()
    inc = [f"-I{src}", f"-I{src / 'cic'}", f"-I{src / 'common'}", f"-I{src / 'bt'}"]
    objs = []
    # macOS has no pthread_condattr_setclock (on Linux the macro would break its declaration); nothing here waits
    no_setclock = ["-Dpthread_condattr_setclock(a,b)=0"] if sys.platform == "darwin" else []
    for f in ("bt/bt_stack.c", "bt/bt_l2cap.c", "bt/bt_rfcomm.c", "bt/bt_sdp.c", "bt/bt_rtl_fw.c", "common/cp_log.c"):
        objs.append(tmp / (Path(f).stem + ".o"))
        subprocess.run(["cc", "-std=gnu99", "-w", "-D_GNU_SOURCE", *no_setclock, *inc, "-c", src / f, "-o", objs[-1]],
                       check=True)
    exe = tmp / "test"
    subprocess.run(["c++", "-Wall", "-Wno-unused", "-pthread", *inc, tmp / "main.cpp", *objs, "-o", exe], check=True)
    for name, data in icons.items():
        (tmp / name).write_bytes(data)
    subprocess.run([exe, disk, tmp / "icon.png", *(tmp / name for name in icons)], check=True, stdout=subprocess.DEVNULL)
print("ok")
