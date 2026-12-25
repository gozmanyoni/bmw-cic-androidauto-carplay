/* What the user chose on the CIC's Settings pages: /mnt/hbdebug/cpl/settings.txt (cpl_settings_text.h has the keys).
 * Nothing is cached: the hard disk may come late, and the install menu writes the file too. From any thread.
 *
 * Before 2026.12 each setting was a file of its own (maxfps.txt, drive.txt, charge.txt, offdelay.txt, popups.on, name.txt).
 * One still there counts until settings.txt has its key; it is taken over at the first read and only deleted once
 * settings.txt has been read back from the disk with it. */
#ifndef CPL_SETTINGS_H
#define CPL_SETTINGS_H

#include "cpl_settings_text.h"

#ifdef __cplusplus
extern "C" {
#endif

int cpl_settings_get(int key);              /* CPL_SET_*: always a value the key can have */
int cpl_settings_set(int key, int value);   /* 0 on the disk; -1 not saved, the old value still counts */
void cpl_settings_name(char out[CPL_SET_NAME_MAX]);
int cpl_settings_set_name(const char *name);

void cpl_settings_dir(const char *dir);     /* host tests: another folder than CPL_DIR */

#ifdef __cplusplus
}
#endif

#endif
