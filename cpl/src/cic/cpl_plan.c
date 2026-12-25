/* The picture mode of the session: cpl_plan.h. */
#include "cpl_plan.h"

#include <fcntl.h>
#include <unistd.h>

#include "cpl_paths.h"
#include "cpl_settings.h"

static const struct cpl_picture *volatile g_plan = &kCplPicture[CPL_PIC_SHARP];

/* The rows for a DSP image on which tvofree was never driven: without it, and with no more pictures than BMW's output takes. */
static struct cpl_picture g_paced[CPL_PICS];

/* Is CarPlay's DSP image, as dspload made it from the car's own, one of 2363004? The images are told apart by their size, as
 * dspload does (blob_record): ours has the decoder as its last record, {length, address, "AVCB" ...}, which begins where the
 * stock image had its last word. Not by the stock path: that may be linked to an image of ours or Android Auto's. */
#define DSP_STOCK 2363004L
static int dsp_2363004(void)
{
    unsigned char w[12];
    long len, end;
    int fd = open(CPL_DSP_IMG, O_RDONLY), ok;
    if (fd < 0)
        return 0;
    end = (long)lseek(fd, 0, SEEK_END);
    ok = lseek(fd, DSP_STOCK - 4, SEEK_SET) == DSP_STOCK - 4 && read(fd, w, 12) == 12;
    close(fd);
    len = ok && !w[0] ? (long)w[1] << 16 | w[2] << 8 | w[3] : 0;
    return len && w[8] == 'B' && w[9] == 'C' && w[10] == 'V' && w[11] == 'A' && end == DSP_STOCK + 8 + ((len + 3) & ~3L);
}

void cpl_plan_take(void)
{
    int i = cpl_settings_get(CPL_SET_PICTURE);
    if (kCplPicture[i].tvofree && !dsp_2363004()) {
        struct cpl_picture p = kCplPicture[i];
        p.tvofree = 0;
        p.fps = CPL_PIC_TVO_FPS;
        g_paced[i] = p;
        g_plan = &g_paced[i];
    } else
        g_plan = &kCplPicture[i];
}

const struct cpl_picture *cpl_plan(void) { return g_plan; }
