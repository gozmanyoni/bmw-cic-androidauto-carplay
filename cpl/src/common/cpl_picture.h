/* The picture modes: what Settings > Picture offers, and all that each of them is. The only place with these numbers.
 * Only memory, no files: also in the install menu, through cpl_settings_text.h. cpl_plan.h says how one gets into force.
 *
 *            size       offered   in cars                                                          stretch  tvofree
 *  Sharp     1280x480   20        offered 25, the DSP decoded 21 to 23 a second in motion (4 logs)    no       no
 *  Balanced  800x320    30        27 shown a second (median), 3 pictures waiting (r1226a, 4.3 min)    yes      yes
 *  Smooth    720x240    30        offered 50: 38 to 46 a second came, 30 shown, 90 to 330 ms late     yes      yes
 *
 * fps: the highest rate offered to the iPhone, in steps of 5 (ap_info.c). Sharp's was 25 until 2026.12.19: more than the DSP
 *   decodes while the picture moves, so up to 11 pictures waited and came 0.15 to 0.3 s late. 20 has not been driven yet.
 *   Up to 30 each picture stays for two of the panel's 59.3 refreshes (l1_quad_paced): below 60, 30 is the only even rate
 *   above 20. So Smooth offers no more either: it is the lightest to decode, for the steadiest 30 when much moves.
 * stretch: to the full screen (l1_quad.h, which takes these two sizes).
 * tvofree: the DSP does not wait for BMW's own video output, which takes 25 pictures a second and no more. Needed above 25,
 *   without use below. Only on DSP image 2363004, the one it was driven on: on the others the DSP waits as it always did, and
 *   the two modes offer 25 (cpl_plan.c). */
/* TEST BUILD: the rates offered are what the DSP is estimated to reach with the GCC decoder on average (25, 40, 50 instead of
 * 20, 30, 30). They are not even steps of the panel, l1_quad_paced is off above 30, and pictures may wait in heavy motion. */
#ifndef CPL_PICTURE_H
#define CPL_PICTURE_H

enum { CPL_PIC_SHARP, CPL_PIC_BALANCED, CPL_PIC_SMOOTH, CPL_PICS, CPL_PIC_DEFAULT = CPL_PIC_BALANCED };

struct cpl_picture { const char *name; short w, h, fps; unsigned char stretch, tvofree; };
static const struct cpl_picture kCplPicture[CPL_PICS] = {
    {"sharp", 1280, 480, 25, 0, 0},
    {"balanced", 800, 320, 40, 1, 1},
    {"smooth", 720, 240, 50, 1, 1},
};

/* What BMW's video output takes, and so the most without tvofree. */
#define CPL_PIC_TVO_FPS 25

/* Screen mirroring has a size of its own (at most 1040x480, never stretched), the same in every mode. */
#define CPL_PIC_MIRROR_FPS 25

/* What a frame rate chosen in an earlier version (maxfps.txt, "fps" in settings.txt) becomes. 25 was on every stick and 30
 * is what the default offers: no choice against it. More was chosen for motion. Less was chosen for a full-size picture that keeps up. */
static inline int cpl_picture_of_fps(int fps)
{
    return fps < 25 ? CPL_PIC_SHARP : fps > 30 ? CPL_PIC_SMOOTH : CPL_PIC_DEFAULT;
}

#endif
