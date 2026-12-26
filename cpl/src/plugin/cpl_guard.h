/* The loop guard: CarPlay takes itself out when the CIC keeps failing to start with it. cpl_create writes CPL_GUARD_RUN
 * before anything else; it goes once HmiMain has run for CPL_GUARD_OK_S, when Connect is pressed and when HmiMain ends the
 * plugin in order. Still there at the next start: that start was cut short, by a crash (another HmiMain.core since, see
 * cpl_auto_mark.h), or by a freeze or the CIC being switched off, which look the same and so are allowed more often.
 * Too many in a row: CPL_GUARD_OFF is made and cpl_create does nothing from then on. The installer takes both files away.
 * Not covered: a crash before cpl_create (while HmiMain loads this .so), one after CPL_GUARD_OK_S, and a CIC whose HDD is
 * not there yet at cpl_create: nothing can be counted then, and CarPlay starts.
 * Included after cpl_auto_mark.h, with open, read, write, fsync, close, rename, unlink and access declared. */
#ifndef CPL_GUARD_H
#define CPL_GUARD_H

#define CPL_GUARD_MAGIC 0x31475043u /* "CPG1" */
struct CplGuard { unsigned magic, crashes, cut, core[3]; };

/* Judge the last start and mark this one. 1: start; 0: stay off. */
static int guard_begin(CplGuard* g) {
    CplGuard was;
    unsigned now[3];
    g->magic = CPL_GUARD_MAGIC; g->crashes = g->cut = 0;
    if (access(CPL_GUARD_OFF, 0) == 0) return 0;
    auto_core_id(now);
    int f = open(CPL_GUARD_RUN, 0 /* O_RDONLY */);
    if (f >= 0) {
        int n = read(f, &was, sizeof was);
        close(f);
        if (n == (int)sizeof was && was.magic == CPL_GUARD_MAGIC) {
            int crashed = now[2] != 0 && (now[0] != was.core[0] || now[1] != was.core[1] || now[2] != was.core[2]);
            g->crashes = was.crashes + (crashed ? 1 : 0);
            g->cut = was.cut + (crashed ? 0 : 1);
        } else g->cut = 1;   /* the power went while it was written */
    }
    for (int i = 0; i < 3; ++i) g->core[i] = now[i];
    int off = g->crashes >= CPL_GUARD_CRASHES || g->cut >= CPL_GUARD_CUTS;
    /* Off: the counts stay in CPL_GUARD_RUN, so also without CPL_GUARD_OFF (disk full) the next start is off. */
    f = open(off ? CPL_GUARD_OFF : CPL_GUARD_RUN_NEW, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (f < 0) return !off;
    int ok = write(f, g, sizeof *g) == (int)sizeof *g && fsync(f) == 0;
    close(f);
    if (off) return 0;
    if (!ok || rename(CPL_GUARD_RUN_NEW, CPL_GUARD_RUN) != 0) unlink(CPL_GUARD_RUN_NEW);
    return 1;
}
static void guard_done() { unlink(CPL_GUARD_RUN); }
#endif
