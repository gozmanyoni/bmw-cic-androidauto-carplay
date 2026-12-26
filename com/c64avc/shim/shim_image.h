/*
 * What the shim depends on in the stock DSP image (dvd_dm642.bin). The addresses that differ between images are symbols
 * (shim_image_any.h), and dspload fills in the car's; the values of the known images: shim_image_<size>.h.
 */
#ifndef SHIM_IMAGE_H
#define SHIM_IMAGE_H

#include "shim_image_any.h"

/* MPEG-2's overlays {run, load, bytes compared} from its overlay table at 0x81f04960:
 * 0x23780 <- 0x819ba000 (0x3ae0), 0x1ce00 <- 0x819bdb00 (0x3a00). For the first overlay, only the range up to
 * 0x2711f is compared (the remainder may hold runtime data). */
#define IMG_MPEG2_OV0_RUN     0x1ce00u
#define IMG_MPEG2_OV0_LOAD    0x819bdb00u
#define IMG_MPEG2_OV0_BYTES   0x3a00u
#define IMG_MPEG2_OV1_RUN     0x23780u
#define IMG_MPEG2_OV1_LOAD    0x819ba000u
#define IMG_MPEG2_OV1_BYTES   0x39a0u

/* Create params (IVIDDEC_Params + Ittiam fields, size 0xf8): stream type at +0xf0
 * (cal_algAlloc reads word 0x3c). 2 = H.264. algInit gets the same params (B6 = sp+0x14 at 0x81f187b4
 * in CreateDecoder). */
#define PARAMS_OFS_STREAM_TYPE 0xf0u
#define PARAMS_MIN_SIZE        0xf4u
#define STREAM_TYPE_H264       2u

/* TIMER0 (htime's counter): PRD and CNT (SPRS200 memory map; htime reads CNT at 0x01940008). */
#define IMG_TIMER0_PRD        0x01940004u
#define IMG_TIMER0_CNT        0x01940008u
/* DM642 PCI port registers (SPRS200N table "PCI peripheral registers", SPRU581C section 15): the ones
 * BMW's pci_master_write 0x81f8bb48 programs (PCIIS 0x01C00008 W1C, PCIIEN, DSPMA, PCIMA, PCIMC) and the
 * status registers CDSPA/CPCIA/CCNT, PCI_TRCTL. */
#define PCI_REG_PCIIS         0x01c00008u
#define PCI_REG_PCIIEN        0x01c0000cu
#define PCI_REG_DSPMA         0x01c00010u
#define PCI_REG_PCIMA         0x01c00014u
#define PCI_REG_PCIMC         0x01c00018u
#define PCI_REG_CDSPA         0x01c0001cu
#define PCI_REG_CPCIA         0x01c00020u
#define PCI_REG_CCNT          0x01c00024u
#define PCI_REG_TRCTL         0x01c30000u
#define PCI_IS_PCITARGET      0x02u     /* target abort received */
#define PCI_IS_PCIMASTER      0x04u     /* master abort received */
#define PCI_IS_HOSTSW         0x08u
#define PCI_IS_MASTEROK       0x40u     /* master transfer complete */
#define PCI_MC_START_MASK     0x7u      /* 0 idle / flush, 1 write, 2 prefetchable read */
#define PCI_MC_START_WRITE    0x1u
#define PCI_MC_START_READPREF 0x2u

#endif
