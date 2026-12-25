/* C ABI boundary between the small NOR-flash shim (CPPlugin.so) and the HMI
 * runtime inside libcicplay.so (src/plugin/cpl_hmi.cpp).
 *
 * CPPlugin.so keeps only HmiMain's C++ PluginApp/Parcel/KeyMap glue, early
 * boot hooks (nosvs.on, HMI ProcUnit capture), and a single dlopen/dlsym of
 * cicplay_hmi_bind(). Everything that runs once libcicplay.so is loaded (IBA
 * profiles, display/audio/voice/L1 state machine, key/PTT/Tel/TUI/GPS hooks,
 * HSCT resolver, camera guard, auto-open loop) lives in libcicplay.so on HDD,
 * keeping CPPlugin.so small on tight /mnt/EFS_RO NOR flash. */
#ifndef CPL_HMI_API_H
#define CPL_HMI_API_H

#ifdef __cplusplus
extern "C" {
#endif

#define CPL_HMI_API_VERSION 11

/* What on_dark is told besides a choice (dark_mode.h's DARK_*): the page is shown, fill it. */
#define CPL_DARK_SHOW (-1)

/* What on_phones is told: a page shown, or a button of the "Phones" pages pressed. */
enum {
    CPL_PHONES_SHOW,      /* the list is shown: fill it */
    CPL_PHONES_OPEN,      /* the button on the CarPlay page */
    CPL_PHONE_SHOW,       /* the page of one phone is shown */
    CPL_PHONES_ADD,
    CPL_PHONE_CONNECT,
    CPL_PHONE_MAIN,
    CPL_PHONE_REMOVE,     /* asks first, on a page of its own */
    CPL_PHONE_DEL_SHOW,   /* that page is shown */
    CPL_PHONE_DEL_YES,
    CPL_PHONE_DEL_NO,
    CPL_PAIR_SHOW,        /* the Bluetooth pairing page (the code to compare) is shown */
    CPL_PAIR_YES,         /* the same code on the iPhone */
    CPL_PAIR_NO,
    CPL_ADD_SHOW,         /* the "Add a phone" page (the steps before the code) is shown */
    CPL_ADD_NEXT,         /* its Next: Bluetooth on, the known phones kept out, waiting for the new one */
    CPL_PHONE_ROW = 16    /* + the row of the list pressed */
};
/* Action ids of CPPlugin.xml that CPPlugin.so hands on without knowing them (on_action), so that new rows and pages need
 * no change on the flash. */
#define CPL_ACTION_FIRST 700
#define CPL_ACTION_COUNT 40

/* What cicplay_hmi_switch_phone() (libcicplay.so; HMI thread) returns: under 0 nothing was changed. */
enum {
    CPL_SWITCH_STARTED = 0,
    CPL_SWITCH_HERE = 1,       /* that phone is connected already */
    CPL_SWITCH_CABLE = -1,     /* an iPhone on USB always comes first */
    CPL_SWITCH_NO_HMI = -2,    /* no HMI executor for this HmiMain, or the plugin is ending */
    CPL_SWITCH_UNKNOWN = -3    /* not a paired phone */
};
int cicplay_hmi_switch_phone(const char *mac);

#define CPL_PHONE_ROWS 16 /* every phone the Bluetooth stack keeps */
#define CPL_PHONE_ACTION_FIRST 1000 /* + the row: the Phones page's buttons (CPPlugin.xml), handed on as CPL_PHONE_ROW + row */

/* Callbacks provided by CPPlugin.so (NOR flash) to libcicplay.so's HMI module. */
typedef struct cpl_hmi_host {
    int version;
    void *app;                   /* opaque bmw::PluginApp* */
    int hmi_tid;                 /* pthread_self() of HmiMain's HMI thread (cpl_create) */
    void *hmi_pu;                /* HMI ProcUnit captured on HMI thread at cpl_create, or 0 */
    unsigned long hmi_pu_fn;     /* IbaCurrentPU address used to capture hmi_pu, or 0 */
    int logs_on;                 /* initial logging state from cpl_create */
    void (*ui)(void *app, unsigned model, const char *text);
    int (*tick)(void *app, unsigned model, int on);   /* a raBoolModel; 0: this HmiMain has no updateModel for it */
    void (*trigger_event)(void *app, unsigned event_id);
    void (*location_activate)(void *app);
    /* A list (raListModel) of one column, n rows of UTF-8 text; nothing is sent for n < 1. */
    void (*ui_rows)(void *app, unsigned model, const char *const *rows, int n);
    void (*ui_bool)(void *app, unsigned model, int on);   /* a raBoolModel (a checkbox) */
} cpl_hmi_host;

/* Operations provided by libcicplay.so's HMI module to CPPlugin.so. */
typedef struct cpl_hmi_ops {
    int version;
    void (*on_connect)(void *app);
    void (*on_disconnect)(void *app);
    void (*on_logs)(void *app, int on);
    void (*on_page_open)(void *app);
    void (*on_phones)(void *app, int what); /* CPL_PHONE*_* */
    void (*on_dark)(void *app, int what); /* "Dark mode" page: CPL_DARK_SHOW, or a radio button pressed (DARK_*) */
    void (*on_action)(void *app, int id); /* CPL_ACTION_FIRST.. (HMI thread) */
    void (*on_keys)(const unsigned *values, unsigned valid);
    void (*on_focus)(int gained, int has_val);
    void (*on_visible)(int vis);
    void (*on_location)(const char *text);
    void (*ao_loop)(volatile int *quit_flag);
    void (*destroy)(void);
} cpl_hmi_ops;

/* Exported by libcicplay.so: binds the HMI module to CPPlugin.so's host callbacks.
 * Returns NULL if host is NULL or host->version != CPL_HMI_API_VERSION. */
const cpl_hmi_ops *cicplay_hmi_bind(const cpl_hmi_host *host);

#ifdef __cplusplus
}
#endif

#endif
