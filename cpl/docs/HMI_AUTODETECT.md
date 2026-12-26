# HmiMain builds that are not listed: finding the addresses

CPPlugin runs inside BMW's HmiMain and calls its functions at fixed addresses. `iba_profiles.h` has them for 22 builds. For
another build, `hmifind` looks for them. **Experimental, off by default, never tried in a car.**

## How it goes

1. The stick needs `CPLSET/findhmi.on`. Without it nothing here runs, and found addresses left on the CIC are removed.
2. Before anything is installed, the installer runs `hmifind write running`. It reads the memory of the running HmiMain
   (`/proc/PID/as`, read only; on a CIC the file itself is gone once HmiMain runs) and calls nothing in it.
   - listed build: the install goes on as always, without found addresses
   - any doubt, in HmiMain or in the DSP image (`dspload fit`): **nothing is installed**
   - everything found: installed, with `hmi_auto.bin` and `findhmi.on` in `/mnt/hbdebug/cpl`
3. CPPlugin uses them only when the user presses Connect: not at the CIC's start (`kPuAddrs` stays a list of known builds), and
   Auto-open stays off. First it checks that the file is whole and that the running HmiMain is the one it was made from (segment
   sizes, symbol table, the first 32 bytes of every function).
4. Before found functions are called for the first time, `hmi_auto.run` with "trying" is written to the HDD, synced and read back;
   if that fails, they are not called. This is done for each step: Connect, the display, the request and the release of audio,
   the first camera view. 10 s after the last such step it is set to "ran".
5. "trying" at a later start, a damaged mark, or an HmiMain crash dump newer than the mark: found addresses stay blocked. **Switching the
   CIC off within 10 s of such a step blocks them, too.** To allow another try, delete `/mnt/hbdebug/cpl/hmi_auto.run`.

Connect's button comes on another thread than HmiMain's HMI thread, whose unit CarPlay needs. Listed builds ask for it at the CIC's
start; here it is looked for at Connect in HmiMain's own list of units, read only and without a call: the one object whose
class is `CHmiProcUnit` or derives from it, with the HMI thread's number and the found executor (`ha_unit`).

The install menu (`com/instmenu`) shows only **CIC Unsupported** on such a build: use the CarPlay stick itself.

On such a build the display needs the camera guard (on a listed one CarPlay runs without it if its checks fail). Skip keys, dark
mode, Clamp R, raw GPS and song data for the CIC, which need addresses of their own, are off.

The rules are in `src/plugin/cpl_hmi_auto.h` and `cpl_find_hmi` (`installer/cpl_install.sh`).

## What is looked for, and by which signs

Signatures come from build 9283417A (one second form from B1009/B1103). HmiMain keeps its dynamic symbols and relocations, which name classes
and source files.

| Fact | First sign | Second sign |
|---|---|---|
| 24 functions | 32 bytes of code, without the words that move | a vtable slot, a named class or source file the function uses, or the member offsets its callers pass |
| functions of one source file | | 13 distances that are the same in all listed builds of the usual layout |
| vtables (connection, executor, application manager) | symbol `_ZTV…` | the type's name behind it |
| connection master's members | BMW's destructor pairs each offset with a named class | the offsets at HmiMain's own calls |
| connection table (array +132, count +116, entries of 8 bytes, valid +0x64) | its destructor | the parser that fills it |
| layer manager slots 14/15/18/20, layer number (slot 17) | vtable by name | the code in the slots |
| application manager, active application (+60) | `getInstance` in the main menu's code | its constructor's class; in the running HmiMain the object's own vtable |
| the threads' units (list, number at +4) | the look-up that the ProcUnit function calls | at Connect: class, thread number and executor of the object found |
| video layer counter | its function's source file name | one count up, one count down |

Not confirmed by the search: the camera applications' numbers (11 to 13), displayable 256, and the listener target's size (20 bytes, only
implied by the constructor). A function that starts, is used and is as long as before but **does something else** is not noticed.

## What was measured

- **B1107-501-1123S (Build 46)**, the only HmiMain at hand: all 34 found. Of the 32 that the tables have, 31 are the same; one is another copy of the same code.
  The signatures are not from this build, but the rules were written while looking at it: not a blind test.
- Altered copies of it (583): 148 refused, 435 right, 0 wrong. Moved copies: 3 of 3 right; with a changed distance: 3 of 3 refused.
- **The other 21 listed builds: not measured**, their HmiMain is not at hand. From the tables alone, 20 builds fit the 13 distances;
  B1003-500-0947B and B0909-500-0920E have another layout and are refused.
- **B0903-500-0846A (2008, DSP image 2021600)**, from [wdijahah/bmw-cic-mmi#316](https://github.com/wdijahah/bmw-cic-mmi/issues/316), never seen
  while the rules were written: both halves refused it. It cannot run CarPlay whatever is found: this HmiMain does not use
  `libAppFramework.A.so`, which loads plugins. Its CIC needs a software update.
- **In an emulator** that runs a CIC's own software, with this HmiMain taken off CarPlay's lists:
  - the search in the running HmiMain takes under a second and gives the same file as on a computer;
  - nothing found is used at the start. Connect finds the HMI thread's unit and its executor, a job runs through it, the session begins
    and the mark goes from "trying" to "ran". It ends there: no phone, no MFi identity, no sound hardware;
  - with one address changed to a wrong one on purpose (the file otherwise valid), Connect ends HmiMain and the CIC restarts once.
    After that Connect is refused, HmiMain goes on running and there is no second restart. The mark also stays through a new install.
- **Not proven anywhere:** picture, sound, camera and release with found addresses; a real unlisted build that is accepted; any car. Whether
  the recovery stick works while HmiMain crashes at every start is not tested either.

`python3 cpl/tools/test_hmifind.py HmiMain` repeats this for any HmiMain (`tools/extract_fs0.py`); a listed one is compared with its table.
