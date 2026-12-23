/* charge.txt's text (cpl_paths.h CPL_CHARGE_TXT): the current in mA offered to a wired iPhone. */
#ifndef CPL_CHARGE_H
#define CPL_CHARGE_H

/* A decimal number 0..max_ma with only spaces and line ends around it; -1 for anything else.
 * n: the text's length as read into a buffer of size bytes; a full buffer is refused too, as the file may go on. */
static int cpl_charge_ma(const char *text, int n, int size, int max_ma)
{
    int i = 0, v = 0, digits = 0;
    if (n >= size)
        return -1;
    while (i < n && (text[i] == ' ' || text[i] == '\t'))
        i++;
    for (; i < n && text[i] >= '0' && text[i] <= '9'; i++, digits++)
        if ((v = v * 10 + (text[i] - '0')) > max_ma)
            return -1;
    while (i < n && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n'))
        i++;
    return digits && i == n ? v : -1;
}

#endif
