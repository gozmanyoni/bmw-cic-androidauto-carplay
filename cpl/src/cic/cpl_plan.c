/* The picture mode of the session: cpl_plan.h. */
#include "cpl_plan.h"

#include "cpl_settings.h"

static const struct cpl_picture *volatile g_plan = &kCplPicture[CPL_PIC_SHARP];

void cpl_plan_take(void) { g_plan = &kCplPicture[cpl_settings_get(CPL_SET_PICTURE)]; }

const struct cpl_picture *cpl_plan(void) { return g_plan; }
