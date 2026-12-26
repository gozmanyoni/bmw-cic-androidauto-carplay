/* Part of cpl_hmi.cpp (included there once): the "Phones" page, one row for each paired phone. HMI thread only.
 *
 * A row is a button with a picture (the user's CPL_PHONE_ICON_OWN, else CPL_PHONE_ICON) and a text model: rows of HmiMain's own lists take no
 * picture of ours. CPPlugin.xml has CPL_PHONE_ROWS of them, hidden and not selectable until PluginApp::setProperty shows
 * those in use (HmiMain's CAbstractComponent: property 2 is "selectable", 3 "visible"). Without setProperty they stay
 * hidden and the page's list (42) has the phones, as text; without the picture the rows have only their text.
 * HmiMain drops a property for a component it has not made yet, so all of them go out again once the page is shown. */

enum {
    PR_TEXT = 1020,       /* + row */
    PR_ICON = 1040,       /* raImageModel of every row */
    PR_NONE_TEXT = 1041,
    PR_BUTTON = 1050,     /* + row; its action is CPL_PHONE_ACTION_FIRST + row */
    PR_NONE = 1070,       /* the label "No phones yet" */
    PR_LIST = 42,
    PR_SELECTABLE = 2, PR_VISIBLE = 3,
    PR_ICON_MAX = 32768 /* bytes */, PR_ICON_MIN_PX = 16, PR_ICON_MAX_PX = 48
};
typedef void (*PrParcelBool)(void* self, bool v);
typedef void (*PrParcelDtor)(void* self);
typedef void (*PrSetProperty)(void* app, unsigned component, unsigned property, const void* parcel);
typedef void (*PrImageCtor)(void* self, const unsigned char* png, unsigned len);
typedef void (*PrImageUpdate)(void* app, unsigned model, const void* image);
static struct {
    int looked, icon;                /* icon: image holds the picture */
    PrParcelBool parcel; PrParcelDtor parcel_dtor; PrSetProperty set;
    PrImageCtor image_ctor; PrImageUpdate image_update;
    unsigned long image[32];         /* a bmw::Image, made once and kept; larger than it needs */
    unsigned char png[PR_ICON_MAX];
    void* app;                       /* whom the below was sent to */
    int again;                       /* the page was only about to open: send all of it once more */
    unsigned shown;                  /* bit: row, CPL_PHONE_ROWS: the "none" label */
} g_pr;

/* The phones as the page shows them: a row pressed is the phone it showed, whatever the list has become since. */
static char g_ph_shown[CPL_PHONE_ROWS][18];
static int g_ph_shown_n;

#ifndef CPL_PHONES_SYM
static void* pr_sym(const char* lib, const char* name) {
    void* h = dlopen(0, 2);
    void* p = h ? dlsym(h, name) : 0;
    if (!p && (h = dlopen(lib, 2)) != 0) p = dlsym(h, name);   /* loaded already: HmiMain needs both */
    return p;
}
#define CPL_PHONES_SYM(lib, name) pr_sym(lib, name)
#endif
static void pr_lookup() {
    static const char kApp[] = "libAppFramework.A.so", kCore[] = "libCoreFramework.A.so";
    g_pr.looked = 1;
    g_pr.parcel = (PrParcelBool)CPL_PHONES_SYM(kCore, "_ZN3bmw6ParcelC1Eb");
    g_pr.parcel_dtor = (PrParcelDtor)CPL_PHONES_SYM(kApp, "_ZN3bmw6ParcelD1Ev");
    if (!g_pr.parcel_dtor) g_pr.parcel_dtor = (PrParcelDtor)CPL_PHONES_SYM(kCore, "_ZN3bmw6ParcelD2Ev");
    g_pr.set = (PrSetProperty)CPL_PHONES_SYM(kApp, "_ZN3bmw9PluginApp11setPropertyEjjRKNS_6ParcelE");
    g_pr.image_ctor = (PrImageCtor)CPL_PHONES_SYM(kCore, "_ZN3bmw5ImageC1EPKhj");
    g_pr.image_update = (PrImageUpdate)CPL_PHONES_SYM(kApp, "_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE");
    if (!g_pr.parcel || !g_pr.parcel_dtor || !g_pr.set) clog("phones: HmiMain lacks setProperty, the list is used");
    else if (!g_pr.image_ctor || !g_pr.image_update) clog("phones: HmiMain lacks bmw::Image, rows without the icon");
}
static int pr_rows_ok() { return g_pr.parcel && g_pr.parcel_dtor && g_pr.set; }
static unsigned pr_be32(const unsigned char* p) { return (unsigned)p[0] << 24 | (unsigned)p[1] << 16 | (unsigned)p[2] << 8 | p[3]; }
static unsigned pr_crc(const unsigned char* p, unsigned n) {
    unsigned c = 0xffffffffu;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; ++k) c = c & 1 ? c >> 1 ^ 0xedb88320u : c >> 1; }
    return ~c;
}
/* 0: a whole PNG of a kind HmiMain is known to show, else why not. The user's own file is as he made it, and HmiMain's
 * reader is not to be tried with a broken one. */
static const char* pr_png_bad(const unsigned char* d, unsigned n) {
    static const unsigned char kPng[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    if (n >= PR_ICON_MAX) return "larger than 32 KB";
    if (n < 8) return "not a PNG";
    for (int i = 0; i < 8; ++i) if (d[i] != kPng[i]) return "not a PNG";
    int data = 0;
    for (unsigned at = 8; n - at >= 12; ) {
        unsigned len = pr_be32(d + at), kind = pr_be32(d + at + 4);
        const unsigned char* b = d + at + 8;
        if (len > n - at - 12 || pr_crc(d + at + 4, len + 4) != pr_be32(b + len)) return "damaged";
        if (at == 8) {
            if (kind != 0x49484452u /* IHDR */ || len != 13) return "damaged";
            unsigned w = pr_be32(b), h = pr_be32(b + 4);
            if (w < PR_ICON_MIN_PX || w > PR_ICON_MAX_PX || h < PR_ICON_MIN_PX || h > PR_ICON_MAX_PX) return "not 16 to 48 pixels wide and high";
            if (b[8] != 8 || b[9] != 6 || b[10] || b[11] || b[12]) return "not 8-bit RGBA without interlace";
        } else if (kind == 0x49444154u /* IDAT */) data |= len != 0;
        else if (kind == 0x49454e44u /* IEND */) return data ? 0 : "damaged";
        at += len + 12;
    }
    return "damaged";
}
/* 1: the picture is made. own: the user's (no line if there is none). */
static int pr_icon_try(const char* path, int own) {
    int f = open(path, 0 /* O_RDONLY */), n = 0, r;
    if (f < 0) { if (!own) clog("phones: no icon file (phone.png), rows without it"); return 0; }
    while (n < PR_ICON_MAX && (r = read(f, g_pr.png + n, PR_ICON_MAX - n)) > 0) n += r;
    close(f);
    const char* why = pr_png_bad(g_pr.png, (unsigned)n);
    if (why) {
        char t[128];
        t[put_str(t, put_str(t, 0, own ? "phones: phone_own.png not used, the default icon instead: " : "phones: phone.png not used, rows without it: "), why)] = 0;
        clog(t);
        return 0;
    }
    g_pr.image_ctor(g_pr.image, g_pr.png, (unsigned)n);
    if (own) clog("phones: the user's own icon");
    return 1;
}
/* Once made it stays until HmiMain ends: another file is seen after a restart. */
static void pr_icon_load() {
    if (g_pr.icon || !g_pr.image_ctor || !g_pr.image_update) return;
    g_pr.icon = pr_icon_try(CPL_PHONE_ICON_OWN, 1) || pr_icon_try(CPL_PHONE_ICON, 0);
}
static void pr_set(void* app, unsigned component, unsigned property, int on) {
    unsigned long parcel[64];
    for (unsigned i = 0; i < 64; ++i) parcel[i] = 0;
    g_pr.parcel(parcel, on != 0);
    g_pr.set(app, component, property, parcel);
    g_pr.parcel_dtor(parcel);
}
/* About how wide a text is in a row, in the screen's pixels, rather too wide than too narrow (the font is proportional and
 * HmiMain's own: capitals 25 high). *next: behind the first character, never within a UTF-8 one. */
static unsigned pr_char_width(const char* s, const char** next) {
    const char* first = s;
    unsigned char c = (unsigned char)*s++;
    int many = (c & 0xc0) == 0xc0;
    while ((*s & 0xc0) == 0x80) ++s;
    *next = s;
    /* At 27 px per letter the two Russian marks can crowd out the entire phone name.
     * Cyrillic А..я, rounded up from the CIC font at 36 px. */
    if (c >= 0xd0 && c <= 0xd1 && s - first == 2) {
        unsigned cp = ((c & 31) << 6) | (first[1] & 63);
        static const unsigned char widths[] = {
            25, 25, 26, 21, 26, 23, 35, 21, 27, 27, 24, 26, 33, 27, 28, 27,
            23, 23, 23, 22, 30, 24, 26, 25, 34, 34, 26, 33, 25, 23, 36, 25,
            21, 22, 21, 17, 22, 21, 28, 18, 23, 23, 20, 22, 27, 23, 22, 23,
            23, 20, 18, 19, 30, 18, 22, 21, 29, 29, 22, 29, 21, 20, 30, 21
        };
        if (cp >= 0x410 && cp <= 0x44f) return widths[cp - 0x410];
    }
    if (many) return c >= 0xe0 ? 40 : 27;
    for (const char* p = " .,:;'!|()[]iIjlftr-"; *p; ++p) if (c == (unsigned char)*p) return 13;
    for (const char* p = "mwMW@%"; *p; ++p) if (c == (unsigned char)*p) return 34;
    return c >= 'A' && c <= 'Z' ? 27 : 21;
}
static unsigned pr_width(const char* s) { unsigned w = 0; while (*s) w += pr_char_width(s, &s); return w; }
/* A row's text ends at x 1150 and begins at 538; HmiMain cuts a longer one, and with it the marks behind the name. */
#define PR_ROW_WIDTH 590
/* The name at the start of t ends at n; the marks go behind it. Returns where: the name is cut, with "...", if both do not
 * fit. Without marks it stays whole (HmiMain cuts it). */
static unsigned phone_name_fit(char* t, unsigned n, const char* marks) {
    t[n] = 0;
    unsigned room = pr_width(marks);
    if (!room || pr_width(t) + room <= PR_ROW_WIDTH) return n;
    room += pr_width("...");
    const char *end = t, *next;
    for (unsigned w = 0; *end && (w += pr_char_width(end, &next)) + room <= PR_ROW_WIDTH; end = next) {}
    n = (unsigned)(end - t);
    while (n && t[n - 1] == ' ') --n;
    return put_str(t, n, "...");
}
static unsigned phone_row_text(char* t, const bt_phone& p, const char* switching_to) {
    char marks[96];
    unsigned m = tr_append(marks, 0, sizeof marks, p.main ? CPL_MSG_PHONE_IS_MAIN : p.last ? CPL_MSG_PHONE_IS_LAST : "");
    if (p.here) m = tr_append(marks, m, sizeof marks, CPL_MSG_PHONE_HERE);
    else if (switching_to && phone_same(p.mac, switching_to)) m = tr_append(marks, m, sizeof marks, CPL_MSG_PHONE_CONNECTING);
    marks[m] = 0;
    unsigned n = put_str(t, phone_name_fit(t, put_phone(t, 0, p), marks), marks);
    t[n] = 0;
    return n;
}
/* opening: the page is opened right after this; 0: it is on the screen. */
static void phones_show(void* app, int opening) {
    static char t[CPL_PHONE_ROWS][PHONE_TEXT_MAX];
    const char* rows[CPL_PHONE_ROWS];
    char to[18];
    int switching = sw_target(to);
    phones_read();
    g_ph_shown_n = g_ph_n;
    for (int i = 0; i < g_ph_n; ++i) {
        phone_row_text(t[i], g_ph[i], switching ? to : 0);
        rows[i] = t[i];
        copy_str(g_ph_shown[i], g_ph[i].mac, sizeof g_ph_shown[i]);
    }
    if (!g_pr.looked) pr_lookup();
    if (!pr_rows_ok()) {
        if (g_ph_n) ui_rows(app, MODEL_PHONE_LIST, rows, g_ph_n);
        else { rows[0] = cpl_ui_label(CPL_MSG_PHONES_NONE, g_lang); ui_rows(app, MODEL_PHONE_LIST, rows, 1); }   /* a row that does nothing */
        return;
    }
    int all = opening || g_pr.again || g_pr.app != app;
    unsigned want = g_ph_n ? (1u << g_ph_n) - 1 : 1u << CPL_PHONE_ROWS;
    if (all) {
        pr_icon_load();
        if (g_pr.icon) g_pr.image_update(app, PR_ICON, g_pr.image);
        ui(app, PR_NONE_TEXT, cpl_ui_label(CPL_MSG_PHONES_NONE, g_lang));
        pr_set(app, PR_LIST, PR_VISIBLE, 0);
    }
    for (int i = 0; i <= CPL_PHONE_ROWS; ++i) {
        int row = i < CPL_PHONE_ROWS, on = (want >> i) & 1;
        if (row && (on || all || ((g_pr.shown >> i) & 1))) ui(app, PR_TEXT + i, on ? t[i] : "");
        if (!all && on == (int)((g_pr.shown >> i) & 1)) continue;
        if (row) pr_set(app, PR_BUTTON + i, PR_SELECTABLE, on);
        pr_set(app, row ? PR_BUTTON + i : PR_NONE, PR_VISIBLE, on);
    }
    g_pr.shown = want; g_pr.app = app; g_pr.again = opening;
}
/* A row pressed: 1 with g_ph_mac the phone it showed. */
static int phone_row_pressed(int row) {
    if (row < 0 || row >= g_ph_shown_n) return 0;   /* "No phones yet" */
    copy_str(g_ph_mac, g_ph_shown[row], sizeof g_ph_mac);
    return 1;
}
