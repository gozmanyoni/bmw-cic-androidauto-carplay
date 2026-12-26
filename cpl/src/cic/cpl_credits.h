/* Everyone who worked on this, for the About page (plugin/cpl_about_hmi.h). The Credits of cpl/README.md have the same names, and
 * every author in the git history must be here: cpl/tools/test_about.py checks both.
 *
 * The people's names are spelled as the install menu shows them (kBg in com/instmenu/src/instmenu.c, encoded there), as are
 * those of bmw-cic-mmi's pull request 280, which has a file and an array of these names, too. "git:" are the names in the
 * history that are this person, separated by '|'; two are one only where the repository or GitHub shows it: the account in the
 * author's noreply address, or in the pull request that brought the commit. No e-mail addresses. */
#ifndef CPL_CREDITS_H
#define CPL_CREDITS_H

/* In alphabetical order. Not here, as the projects below name them: jmalm and wdijahah. */
static const char *const kCplCreditNames[] = {
    "0lfu",                       /* git: 0lfu */
    "as4",                        /* git: Denis Serdtsev */
    "cars-done",                  /* git: Cars Done */
    "ChadS24",                    /* git: Chad|Chad Sauerbry */
    "dertechnikfrea",             /* git: dertechnikfrea */
    "DutchE91",                   /* git: DutchE91 */
    "frvnzz",                     /* git: Franz */
    "FullBashes",                 /* git: FullBashes */
    "gozmanyoni",                 /* git: Yoni Gozman|gozmanyoni */
    "Hashmi92",                   /* git: Hammad */
    "Jamesgames323",              /* git: Jamesgames323 */
    "K2xan",                      /* git: K2xan */
    "Kamil Pyszkowski",           /* git: Kamil Pyszkowski */
    "m-zeb",                      /* git: Marcin Z */
    "n1k0lay",                    /* git: n1k0lay|Николай Дмитриев */
    "patrus28",                   /* git: patrus28 */
    "scrypt_tokens",
    "Smart-Zeppelin",             /* git: Smart-Zeppelin */
    "SwissTemp",                  /* git: SwissTemp */
    "Szymon Orzeł (szymon020)",   /* git: Szymon Orzeł */
    "ubis",                       /* git: Jokūbas M. */
    "z4e89-cic",                  /* git: Z4 E89 CIC tester */
};

enum { CR_BASE, CR_PEOPLE, CR_TESTERS, CR_PARTS, CR_SECTIONS };
struct cpl_credit { int section; const char *name, *what; };
#define CPL_CREDIT(section, name, what) {section, name, what},

static const struct cpl_credit kCplCreditRows[] = {
/* The projects this is built on. jmalm, in the install menu, is josemalm32 on GitHub; José Manuel Carretero González merges
 * the pull requests of that account's repository, from its own branches. */
CPL_CREDIT(CR_BASE, "jmalm (josemalm32)", "AAPlugin")   /* git: josemalm32|José Manuel Carretero González */
CPL_CREDIT(CR_BASE, "wdijahah", "bmw-cic-mmi")   /* git: wdijahah */
CPL_CREDIT(CR_BASE, "Lasse Heitgres", "LIVI")
CPL_CREDIT(CR_BASE, "shihabal3amri", "DiPlay")
CPL_CREDIT(CR_BASE, "shilapi", "xcertplay")
CPL_CREDIT(CR_PEOPLE, "", "")   /* kCplCreditNames */
/* aa/docs/FINDINGS.md, aa/CHANGELOG.md: those named there with their car */
CPL_CREDIT(CR_TESTERS, "cars-done", "")
CPL_CREDIT(CR_TESTERS, "dertechnikfrea", "")
CPL_CREDIT(CR_TESTERS, "z4e89-cic", "")
/* ../../../NOTICE */
CPL_CREDIT(CR_PARTS, "mbed TLS", "GPL-2.0 or later")
CPL_CREDIT(CR_PARTS, "lwIP", "BSD")
CPL_CREDIT(CR_PARTS, "Monocypher", "CC0")
CPL_CREDIT(CR_PARTS, "FAAD2", "Nero AG, GPL-2.0 or later")
CPL_CREDIT(CR_PARTS, "FFmpeg", "LGPL-2.1 or later")
CPL_CREDIT(CR_PARTS, "Opus", "Xiph.Org and others, BSD")
CPL_CREDIT(CR_PARTS, "playfair, UxPlay", "GPL-3.0, LGPL")
CPL_CREDIT(CR_PARTS, "rtw88", "Realtek, BSD")
CPL_CREDIT(CR_PARTS, "RTL8821C firmware", "Realtek")
};
#undef CPL_CREDIT
#endif
