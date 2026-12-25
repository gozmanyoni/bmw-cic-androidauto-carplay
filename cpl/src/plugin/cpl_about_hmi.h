/* Part of cpl_hmi.cpp (included there once, before cpl_settings_hmi.h): the About page behind Settings' last row. HMI thread.
 * Its rows are labels that the knob can stand on, so that the page scrolls; each has a model, AB_FIRST on, in the order of
 * CPPlugin.xml's page 904. The Info ones wrap, but the knob passes over them, so none of them is the last; the others are cut
 * after about 36 characters. Names come from cpl_credits.h, as many in a row as fit. */
#include "cpl_credits.h"

enum { AB_ROW = 707, AB_ROW_TEXT = 747, AB_TITLE = 758, AB_EVENT = 834, AB_FIRST = 1100, AB_ROWS = 37, AB_WIDE = 34 };

static unsigned about_chars(const char* s) { unsigned n = 0; for (; *s; ++s) if ((*s & 0xc0) != 0x80) ++n; return n; }

/* One more name in the row that is being filled, or that row sent and a new one begun. */
static unsigned about_add(void* app, int* row, char* b, unsigned n, unsigned cap, const char* name, const char* what) {
    if (n && (*what || about_chars(b) + 2 + about_chars(name) > AB_WIDE)) { ui(app, (*row)++, b); n = 0; }
    if (n) n = put_cap(b, n, cap, ", ");
    n = put_cap(b, n, cap, name);
    if (*what) n = put_cap(b, put_cap(b, n, cap, ": "), cap, what);
    b[n] = 0;
    return n;
}

static void about_show(void* app) {
    static const char* const kHead[CR_SECTIONS] = {CPL_MSG_AB_BASE, CPL_MSG_AB_PEOPLE, CPL_MSG_AB_TESTERS, CPL_MSG_AB_PARTS};
    char b[400]; unsigned n; int row = AB_FIRST;
    b[tr_append(b, 0, sizeof b, CPL_MSG_AB)] = 0; ui(app, AB_TITLE, b);
    ui(app, row++, CPL_MSG_AB_NAME);
    b[put_cap(b, tr_append(b, 0, sizeof b, CPL_MSG_S_VERSION), sizeof b, CPL_VERSION)] = 0; ui(app, row++, b);
    n = put_cap(b, tr_append(b, 0, sizeof b, CPL_MSG_AB_FREE), sizeof b, " ");
    b[tr_append(b, n, sizeof b, CPL_MSG_AB_PAID)] = 0; ui(app, row++, b);
    b[tr_append(b, 0, sizeof b, CPL_MSG_AB_GET)] = 0; ui(app, row++, b);
    ui(app, row++, CPL_MSG_AB_URL);
    ui(app, row++, CPL_MSG_AB_URL2);
    const int all = sizeof kCplCreditRows / sizeof kCplCreditRows[0], people = sizeof kCplCreditNames / sizeof kCplCreditNames[0];
    for (int i = 0; i < all;) {
        int s = kCplCreditRows[i].section;
        b[tr_append(b, 0, sizeof b, kHead[s])] = 0; ui(app, row++, b);
        n = 0; b[0] = 0;
        if (s == CR_PEOPLE) { for (int k = 0; k < people; ++k) n = about_add(app, &row, b, n, sizeof b, kCplCreditNames[k], ""); ++i; }
        else for (; i < all && kCplCreditRows[i].section == s; ++i) n = about_add(app, &row, b, n, sizeof b, kCplCreditRows[i].name, kCplCreditRows[i].what);
        ui(app, row++, b);
        if (s == CR_TESTERS) {
            b[tr_append(b, 0, sizeof b, CPL_MSG_AB_LOGS)] = 0; ui(app, row++, b);
            b[tr_append(b, 0, sizeof b, CPL_MSG_AB_LICENCE)] = 0; ui(app, row++, b);
        }
    }
}
