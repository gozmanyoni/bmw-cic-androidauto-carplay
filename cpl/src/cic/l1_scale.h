/* Carmine's up-scaler for a picture smaller than the panel (CPLSET/l1scale.on, cpl_paths.h CPL_L1SCALE_ON): the
 * registers and their values. No state here (l1_layer.c has it); plain arithmetic, so that it can be tested on a PC.
 *
 * MB86297A manual: the scaler enlarges "after reading from VRAM" (8.4.2, 8.4.3), in the display's L1 path, with
 * L1EM.VMAG = 10. Its factors and sizes are in the capture unit's registers:
 *   CSC  +0x04  V << 16 | H, each source / destination in 5.11 fixed point (2048 = 1:1, below it enlarges)
 *   CMSS +0x48  source size: width / 2 in bits 25-16, lines in bits 9-0
 *   CMDS +0x4C  size on the screen: width / 2 in bits 26-16, lines in bits 9-0
 * The manual describes it for the capture's own picture (L1M.L1CS = 1). l1scale.on's text says how it is tried on ours:
 *   1  L1CS = 0, address in L1DA. Tried in a car: every register accepted, the picture not enlarged. Kept to compare.
 *   2  L1CS = 1 with the capture off and its buffer address on our surface (l1_capmode.h). Tried in a car: centred, not
 *      enlarged. Retired: the same as 0, nothing of it is written any more.
 *   4  not this scaler at all: Carmine's 2D engine (l1_quad.h). */
#ifndef CIC_L1_SCALE_H
#define CIC_L1_SCALE_H

#include <stdint.h>

/* Capture unit 0 (display 0's): BAR3 + 0x200000 (manual 1.6). Word indexes in the page. */
#define L1_REG_CAP0 0x200000u
#define CAPR_VCM (0x00u / 4)        /* only ever read here, as all but the scaler's three */
#define VCM_VIE (1u << 31)          /* 1: the unit captures */
#define VCM_VICE (1u << 28)         /* 1: its clock is stopped */
#define VCM_NRGB (1u << 2)          /* 1: native RGB input */
#define CAPR_CSC (0x04u / 4)
#define CAPR_CBM (0x10u / 4)
#define CBM_SBUF (1u << 30)         /* 1: single buffer, its address managed by the host */
#define CBM_CBW_MASK 0x00ff0000u    /* the buffer's stride / 64 */
#define CBM_MASK 0xe0ff5001u        /* the bits the manual names (OO, SBUF, CRGB, CBW, C24, CSW, CBST) */
#define CBM_CRGB (1u << 29)         /* 1: YCbCr converted to RGB */
#define CBM_C24 (1u << 14)          /* 1: 24 bits per pixel (RGB only) */
#define CAPR_CBOA (0x14u / 4)
#define CAPR_CBLA (0x18u / 4)
#define CAPR_CISTR (0x1cu / 4)
#define CAPR_CIEND (0x20u / 4)
#define CAPR_CHP (0x28u / 4)
#define CAPR_CLPF (0x40u / 4)
#define CAPR_CMSS (0x48u / 4)
#define CAPR_CMDS (0x4cu / 4)
#define CAPR_CVCNT (0x300u / 4)     /* the line being captured, read only */
#define CAP_ADDR_MASK 0x0ffffff0u   /* CBOA, CBLA, CBDA0: VRAM offsets, the low 4 bits read 0, the high ones undefined */
#define L1_CAP_LINES 576u           /* the most lines a capture writes: a whole PAL frame */
/* Carmine Control: BAR3 + 0x400000, clock enable +0x0C, bit 3 CKEN3: capture unit 0 has its clock (manual 4). */
#define L1_REG_CTL 0x400000u
#define CTLR_CKEN (0x0cu / 4)
#define CTL_CKEN_CAP0 (1u << 3)
#define CTL_CKEN_WB (1u << 7)       /* the writeback unit, whose page has VCCC */
/* VCCC (video / capture common control): writeback's base (BAR3 + 0x180000) + 0x1ff8, bit 12 capture 0's input. */
#define L1_REG_COMMON 0x181000u
#define COMR_VCCC (0xff8u / 4)

#define L1EM_VMAG_MASK 0x03000000u  /* L1EM bits 25-24: 00 off, 10 enlarge, the others reserved */
#define L1EM_VMAG_ON 0x02000000u
#define CSC_ONE 0x08000800u         /* 1:1 both ways, the reset value */
#define CSC_MASK 0xffffffffu
#define CMSS_MASK 0x03ff03ffu       /* the bits that exist: the reserved ones read undefined */
#define CMDS_MASK 0x07ff03ffu
/* The capture unit's line buffer, in pixels (manual 8.6, CHP). The manual gives no limit of its own for the
 * up-scaler's source width; a wider source is tried and logged. */
#define L1_SCALE_KNOWN_W 840u

/* CSC, CMSS and CMDS, in this order. */
struct l1_scale { uint32_t v[3]; };

/* Source sw x sh to dw x dh (both sizes even across). 0, or -1 for sizes that are not an enlargement.
 *
 * H = (sw - 2) * 2048 / dw is devg-carmine's (carmine_vcap_set_props), V = (sh - 2) * 2048 / dh the same for the lines
 * (devg-carmine: sh * 2048 / dh), both rounded down. The filter is cubic for luma (manual 8.4): from the position p of
 * a screen column or line it reads p - 1 .. p + 2. With the 2 taken off, ((dw - 1) * H) >> 11 <= sw - 3 and
 * ((dh - 1) * V) >> 11 <= sh - 3, so p + 2 is the picture's last column or line at most. With devg-carmine's V it is up
 * to two lines below the picture, where our surfaces hold whatever an earlier, larger picture left (only the DSP
 * writes them, and it does not clear). The price: the last two lines only blend into the ones above them, less than
 * 1 % of the height. The sizes in CMSS stay the whole picture's, as devg-carmine has it for the width. To 1280x480:
 *    source      CSC         CMSS        CMDS
 *    720x272     0x0480047c  0x01680110  0x028001e0   (this CSC is Android Auto's full screen on an E9x too: 720x270
 *    768x288     0x04c404c9  0x01800120  0x028001e0    through the capture, devg-carmine's V)
 *    896x336     0x05910596  0x01c00150  0x028001e0
 *    960x360     0x05f705fc  0x01e00168  0x028001e0
 *    1024x384    0x065d0663  0x02000180  0x028001e0 */
static int l1_scale_calc(unsigned sw, unsigned sh, unsigned dw, unsigned dh, struct l1_scale *s)
{
    uint32_t h, v;
    if (sw < 4 || sh < 4 || (sw & 1u) || (dw & 1u) || dw > 2046 || dh > 1023 || sw > dw || sh > dh ||
        (sw == dw && sh == dh))
        return -1;
    h = (uint32_t)(sw - 2) * 2048u / dw;
    v = (uint32_t)(sh - 2) * 2048u / dh;
    s->v[0] = v << 16 | h;
    s->v[1] = (uint32_t)(sw / 2) << 16 | (uint32_t)sh;
    s->v[2] = (uint32_t)(dw / 2) << 16 | (uint32_t)dh;
    return 0;
}

/* The capture's format is YCbCr 16 bits per pixel, the only one with YCbCr that can be enlarged (manual 8.3.1). */
static int l1_scale_ycc16(uint32_t vcm, uint32_t cbm) { return !(vcm & VCM_NRGB) && !(cbm & (CBM_CRGB | CBM_C24)); }

/* The text of l1scale.on: 0 off, 1, 2, 4 (above), -1 anything else, an empty file too. With spaces and line ends around it. */
static int l1_scale_mode(const char *t, int n)
{
    int i = 0, m;
    while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n'))
        i++;
    if (i >= n || (t[i] != '0' && t[i] != '1' && t[i] != '2' && t[i] != '4'))
        return -1;
    m = t[i++] - '0';
    while (i < n && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n'))
        i++;
    return i == n ? m : -1;
}

/* Mode 2: the row length of our surfaces for a picture w wide, or 0 if the mode cannot take it. In steps of 128, so never
 * the capture's own 1472 (ours stay recognisable), and so short that a whole PAL frame, should the camera's capture start
 * while its address is still ours, ends inside a 1280x480 surface (1,228,800 bytes):
 *    720, 768 -> 1536 (576 lines: 884,736)   896 -> 1792 (1,032,192)   960 -> 1920   1024 -> 2048   above 1024: 0
 * 768 and 896 fill their rows, which the DSP sends in larger pieces. */
static uint32_t l1_cap_stride(unsigned w)
{
    uint32_t s = ((uint32_t)w * 2u + 127u) & ~127u;
    return w < 720u ? 1536u : s * L1_CAP_LINES <= 1228800u ? s : 0u;
}

/* CSC reduces in either direction (a factor above 1:1). Going from enlarging to it needs 1:1 for two display frames
 * in between (manual 8.4.2, note 1); the other way round needs nothing. */
static int l1_scale_reduces(uint32_t csc) { return (csc >> 16) > 0x800u || (csc & 0xffffu) > 0x800u; }

#endif
