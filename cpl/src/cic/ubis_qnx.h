/* What ubis/qnx6-sh4-toolchain's headers leave out and our sources use, with the layouts and values of QNX 6.3.0
 * (CPL_UBIS=1, tools/build.py). Only for that build: the QNX SDK has its own. */
#ifndef UBIS_QNX_H
#define UBIS_QNX_H

#include <devctl.h>
#include <stddef.h>
#include <stdint.h>

/* <sys/syspage.h> */
struct asinfo_entry {
    uint64_t start, end;
    uint16_t owner, name, attr, priority;
    uint32_t alloc_checker;              /* a function pointer, not used here */
    uint32_t spare;
};
struct strings_entry { char data[4]; };  /* variable size */

/* <sys/mman.h>: msync() also drops the instruction cache */
#ifndef MS_INVALIDATE_ICACHE
#define MS_INVALIDATE_ICACHE 0x1000000
#endif

/* <sys/cpt.h>, <sys/dcmd_cam.h>: a SCSI command through a cam driver */
typedef struct {
    uint32_t cam_flags;
    uint8_t cam_path_id, cam_target_id, cam_target_lun, cam_status;
    uint8_t cam_scsi_status, filler[2], cam_sense_resid;
    uint32_t cam_resid;
    uint32_t cam_timeout;
    uint8_t cam_sense_len, cam_cdb_len;
    uint16_t cam_sglist_cnt;
    uint32_t cam_sense_ptr, cam_data_ptr;    /* offsets from the struct's start */
    uint32_t cam_dxfer_len;
    uint8_t cam_cdb[16];
} CAM_PASS_THRU;
#define CAM_DIR_NONE 0xc0u
#define CAM_AUTOSNS_VALID 0x80u
#define DCMD_CAM_PASS_THRU __DIOTF(0x0c, 7, CAM_PASS_THRU)

_Static_assert(sizeof(struct asinfo_entry) == 32, "asinfo_entry's size");
_Static_assert(offsetof(CAM_PASS_THRU, cam_sense_ptr) == 24 && sizeof(CAM_PASS_THRU) == 52, "CAM_PASS_THRU's layout");
_Static_assert((unsigned)DCMD_CAM_PASS_THRU == 0xc0340c07u, "DCMD_CAM_PASS_THRU's value");

#endif
