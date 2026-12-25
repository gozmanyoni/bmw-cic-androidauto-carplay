/* The picture modes: what Settings > Picture offers, and all that each of them is. The only place with these numbers.
 * Only memory, no files: also in the install menu, through cpl_settings_text.h. cpl_plan.h says how one gets into force.
 *
 *            size       offered   in cars                                                          stretch  tvofree
 *  Sharp     1280x480   20        offered 25, the DSP decoded 21 to 23 a second in motion (4 logs)    no       no
 *  Balanced  800x320    30        27 shown a second (median), 3 pictures waiting (r1226a, 4.3 min)    yes      yes
 *  Smooth    720x240    50        43 to 46 decoded, 30 shown by r1225b, which held each for 2 vsyncs  yes      yes
 *
 * fps: the highest rate offered to the iPhone, in steps of 5 (ap_info.c). Sharp's was 25 until 2026.12.19: more than the DSP
 *   decodes while the picture moves, so up to 11 pictures waited and came 0.15 to 0.3 s late. 20 has not been driven yet.
 * stretch: to the full screen (l1_quad.h, which takes these two sizes).
 * tvofree: the DSP does not wait for BMW's own video output, which takes 25 pictures a second and no more. Needed above 25,
 *   without use below. */
#ifndef CPL_PICTURE_H
#define CPL_PICTURE_H

enum { CPL_PIC_SHARP, CPL_PIC_BALANCED, CPL_PIC_SMOOTH, CPL_PICS, CPL_PIC_DEFAULT = CPL_PIC_BALANCED };

struct cpl_picture { const char *name; short w, h, fps; unsigned char stretch, tvofree; };
static const struct cpl_picture kCplPicture[CPL_PICS] = {
    {"sharp", 1280, 480, 20, 0, 0},
    {"balanced", 800, 320, 30, 1, 1},
    {"smooth", 720, 240, 50, 1, 1},
};

/* Screen mirroring has a size of its own (at most 1040x480, never stretched), the same in every mode. */
#define CPL_PIC_MIRROR_FPS 25

/* What a frame rate chosen in an earlier version (maxfps.txt, "fps" in settings.txt) becomes. 25 was on every stick and 30
 * is what the default offers: no choice against it. Less was chosen for a full-size picture that keeps up. */
static inline int cpl_picture_of_fps(int fps)
{
    return fps < 25 ? CPL_PIC_SHARP : fps > 30 ? CPL_PIC_SMOOTH : CPL_PIC_DEFAULT;
}

#endif
