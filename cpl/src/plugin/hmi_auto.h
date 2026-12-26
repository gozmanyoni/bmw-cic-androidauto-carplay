/* The addresses hmifind (src/hmifind) found in an HmiMain that iba_profiles.h does not list: the file it writes at the
 * install and CPPlugin reads at Connect (CPL_HMI_AUTO). Plain C for gcc 3.3.5, C++ and host tests. */
#ifndef HMI_AUTO_H
#define HMI_AUTO_H

/* The functions: number, address in the reference build (iba_firmware.h, iba_marshal.h). Then the data. */
#define HMI_AUTO_CODE(X) \
    X(CTOR, 0x08201c58) X(STREAM_DTOR, 0x0820cbe0) X(ADDL, 0x082c2148) X(ADDP, 0x082c2268) X(DRAW, 0x08ae34e4) \
    X(LMGET, 0x08aec82c) X(LAYER_GA, 0x08aecd98) X(LAYER_SA, 0x08aecdf4) X(SETALPHA, 0x08af0210) X(GETALPHA, 0x08af0278) \
    X(FACTORY, 0x08b9d1b0) X(BUILD, 0x08b9d308) X(REMOVE, 0x08b9d460) X(SVC_ERR, 0x08d1a2fc) X(VALID, 0x08d1ae64) \
    X(OPEN, 0x08d1b368) X(SEND, 0x08d1b450) X(PUT, 0x08d1ef70) X(STREAM, 0x08d1f8c4) X(PROCUNIT, 0x08d5c528) \
    X(EXEC_ADD, 0x08d5f9a4) X(EXEC_LOOP, 0x08d5fce4) X(ROLE, 0x08d6ebbc) X(TARGET_DTOR, 0x08d6ed6c)
#define HMI_AUTO_DATA(X) X(COUNTER, 0x091fda28) X(BUILD_VPTR, 0x0920cbbc) X(EXEC_VPTR, 0x0922d2b8)
/* the camera guard's (kCamBuilds), and HmiMain's list of its threads' units (ha_unit): no reference address */
#define HMI_AUTO_CAM(X) X(APPMGR, 0) X(APP_VPTR, 0) X(COMMIT, 0) X(DRAW_BEGIN, 0) X(DRAW_END, 0) X(UNITS, 0) X(UNIT_VPTR, 0)

#define HMI_AUTO_X(n, a) HA_##n,
enum { HMI_AUTO_CODE(HMI_AUTO_X) HA_NCODE, HA_CODE_END = HA_NCODE - 1,
       HMI_AUTO_DATA(HMI_AUTO_X) HA_NXLAT, HA_DATA_END = HA_NXLAT - 1, HMI_AUTO_CAM(HMI_AUTO_X) HA_N };
#undef HMI_AUTO_X
#define HMI_AUTO_X(n, a) a##UL,
static const unsigned long kHmiAutoRef[HA_N] = { HMI_AUTO_CODE(HMI_AUTO_X) HMI_AUTO_DATA(HMI_AUTO_X) HMI_AUTO_CAM(HMI_AUTO_X) };
#undef HMI_AUTO_X

#define HMI_AUTO_MAGIC 0x41494d48u   /* "HMIA" */
#define HMI_AUTO_VERSION 1u
struct HmiAuto {
    unsigned magic, version, size;
    unsigned sym_addr, sym_len, sym_fnv;   /* HmiMain's symbol table (20000 names with their addresses): which HmiMain this is */
    unsigned text_len, data_len;           /* the ELF segments' file sizes */
    unsigned addr[HA_N];
    unsigned char sig[HA_NCODE][32];       /* the first bytes of each function, as read on this car */
    char name[64];                         /* HmiMain's version text, for the log */
    unsigned fnv;                          /* of everything before it */
};

static unsigned hmi_auto_fnv(const void *p, unsigned long n)
{
    const unsigned char *b = (const unsigned char *)p; unsigned h = 2166136261u;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}

/* 1: a whole, undamaged file of this version */
static int hmi_auto_ok(const struct HmiAuto *a, long n)
{
    int i;
    if (n != (long)sizeof *a || a->magic != HMI_AUTO_MAGIC || a->version != HMI_AUTO_VERSION || a->size != sizeof *a ||
        a->fnv != hmi_auto_fnv(a, sizeof *a - sizeof a->fnv) || a->name[sizeof a->name - 1]) return 0;
    for (i = 0; i < HA_N; i++) if (a->addr[i] < 0x08040000u || a->addr[i] >= 0x0a000000u || a->addr[i] & 1) return 0;
    return 1;
}
#endif
