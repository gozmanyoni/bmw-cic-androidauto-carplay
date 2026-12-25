/* The picture mode of the CarPlay session: size, rate, stretch and the DSP's pace, as one row of common/cpl_picture.h.
 * Taken once, when a session is started, from the choice made in Settings; every part of libcicplay asks here, and none
 * reads the setting itself. So a mode chosen during a session changes nothing in it: it is the next one's. */
#ifndef CPL_PLAN_H
#define CPL_PLAN_H

#include "../common/cpl_picture.h"

/* cicplay_start(), before the session's thread runs: from here on this is the plan. */
void cpl_plan_take(void);
/* That one. Before the first session: Sharp, the full size and nothing else. */
const struct cpl_picture *cpl_plan(void);

#endif
