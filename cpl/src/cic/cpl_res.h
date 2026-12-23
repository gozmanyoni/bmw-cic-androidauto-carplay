/* res.txt's text (cpl_paths.h CPL_RES_TXT): the display size offered to the phone, "WxH" or "WxH@FPS". */
#ifndef CPL_RES_H
#define CPL_RES_H

#define CPL_RES_W_MIN 640
#define CPL_RES_W_MAX 1280
#define CPL_RES_H_MIN 240
#define CPL_RES_H_MAX 480
#define CPL_RES_FPS_MIN 10
#define CPL_RES_FPS_MAX 60

struct cpl_res { int w, h, fps; };       /* fps 0: none given */

/* Up to 4 digits at text[*i]; -1 without any or with more. */
static int cpl_res_num(const char *text, int n, int *i)
{
    int v = 0, digits = 0;
    for (; *i < n && text[*i] >= '0' && text[*i] <= '9'; (*i)++) {
        if (++digits > 4)
            return -1;
        v = v * 10 + (text[*i] - '0');
    }
    return digits ? v : -1;
}

/* 0 and *r, or -1 (nothing written) for anything else than one size within the limits, with only spaces and line ends
 * around it. n: the text's length as read into a buffer of size bytes; a full buffer is refused, the file may go on.
 *  - W a multiple of 16: whole macroblocks, so no cropping at the side, and a multiple of 8 as the DSP's conversion
 *    during the decode wants (rgbout.c rgbout_rows). H even: 4:2:0 crops by two lines, the DSP writes even heights. A
 *    height that is no multiple of 16 is cropped at the bottom by the stream, which only leaves rows out.
 *  - At least 640x240, half the panel each way: the older manuals (Coral-PA) describe enlarging up to a factor of 2.
 *  - At most 1280x480, so at most the 2400 macroblocks the DSP decoder's memory is sized for (video_dsp.c).
 *  - FPS is rounded down to a step of 5, as the phone is offered them (ap_info.c). */
static int cpl_res_parse(const char *text, int n, int size, struct cpl_res *r)
{
    int i = 0, w, h, fps = 0;
    if (n < 0 || n >= size)
        return -1;
    while (i < n && (text[i] == ' ' || text[i] == '\t'))
        i++;
    w = cpl_res_num(text, n, &i);
    if (w < 0 || i >= n || (text[i] != 'x' && text[i] != 'X'))
        return -1;
    i++;
    h = cpl_res_num(text, n, &i);
    if (h < 0)
        return -1;
    if (i < n && text[i] == '@') {
        i++;
        fps = cpl_res_num(text, n, &i);
        if (fps < CPL_RES_FPS_MIN || fps > CPL_RES_FPS_MAX)
            return -1;
        fps -= fps % 5;
    }
    while (i < n && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
        i++;
    if (i != n || w < CPL_RES_W_MIN || w > CPL_RES_W_MAX || w % 16 || h < CPL_RES_H_MIN || h > CPL_RES_H_MAX || h % 2)
        return -1;
    r->w = w;
    r->h = h;
    r->fps = fps;
    return 0;
}

#endif
