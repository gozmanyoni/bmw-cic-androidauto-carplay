"""Run the installer's settings steps, and the install menu's changes, on folders of the host: a reinstall keeps what the
user chose in the car."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / "cpl/installer/cpl_install.sh").read_text()
functions = source[source.index('CPL_MENU="'):source.index("# CarPlay's DSP pieces")]

script = r"""
inst() { cp "$1" "$2"; }
CDIR="$CAR"
""" + functions + r"""
cpl_first_settings
: >"$CDIR/libcicplay.so"
cpl_switches
"""


def install(car, usb):
    return subprocess.run(["sh", "-c", script], env={"PATH": "/bin:/usr/bin", "CAR": str(car), "USB": str(usb)},
                          check=True, capture_output=True, text=True).stdout


menu = r"""
#undef NDEBUG
#include <assert.h>
#include "instmenu_cic.h"
int main(int c, char **v) {
    im_cic_env e; im_cpl_info i; const char *code, *why; int rhd = 0; (void)c;
    memset(&e, 0, sizeof e); e.cpl_dir = v[1]; e.stick_cplset = v[2];
    im_cpl_read_info(&e, &i);
    printf("%d %d %d ", i.on_cic, i.rhd, i.off_delay);
    assert(im_drive_toggle(&e, &rhd, &code, &why) == 0 && rhd == !i.rhd);
    assert(im_off_delay_set(&e, 7, &code, &why) == -1 && im_off_delay_set(&e, 15, &code, &why) == 0);
    im_cpl_read_info(&e, &i);
    printf("%d %d\n", i.rhd, i.off_delay);
    return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    car, usb = tmp / "car", tmp / "usb"
    usb.mkdir()
    subprocess.run(["cp", "-R", root / "cpl/stick/CPLSET", usb / "CPLSET"], check=True)
    stick = usb / "CPLSET"
    (tmp / "m.c").write_text(menu)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Wno-unused-function", f"-I{root / 'com/instmenu/src'}", tmp / "m.c",
                    "-o", tmp / "m"], check=True)

    def change():
        return subprocess.run([tmp / "m", car, stick], check=True, capture_output=True, text=True).stdout

    # what the stick as built carries: nothing the Settings pages choose, but Auto-open off and logging
    for name in ("maxfps.txt", "drive.txt", "charge.txt", "offdelay.txt", "popups.on", "name.txt", "settings.txt"):
        assert not (stick / name).exists()

    # the install menu before the first install: on the stick, taken by the first install
    assert change() == "0 0 5 1 15\n"
    car.mkdir()
    install(car, usb)
    assert (car / "settings.txt").read_text() == "drive=1\noffdelay_s=15\n"
    assert (car / "autostart.off").exists() and (car / "logs.on").exists() and (car / "buttons.txt").exists()

    # the user's changes in the car, then a reinstall, from an old stick's leftovers too
    (car / "settings.txt").write_text("drive=0\nfps=30\n")
    (car / "autostart.off").unlink()
    (car / "logs.on").unlink()
    (stick / "switches.list").write_text("maxfps.txt\nautostart.off\n")
    (stick / "drive.txt").write_text("1\n")
    (stick / "maxfps.txt").write_text("10\n")
    (car / "field50.on").write_text("")
    assert "SETTINGS_KEPT" in install(car, usb)
    assert (car / "settings.txt").read_text() == "drive=0\nfps=30\n"
    for name in ("autostart.off", "logs.on", "drive.txt", "maxfps.txt", "field50.on"):
        assert not (car / name).exists(), name

    # an update from a version with one file per setting: they stay for CarPlay to take over
    (car / "settings.txt").unlink()
    for name, text in (("drive.txt", "1\n"), ("charge.txt", "200"), ("popups.on", ""), ("offdelay.txt", "20\n")):
        (car / name).write_text(text)
    install(car, usb)
    assert (car / "drive.txt").read_text() == "1\n" and (car / "charge.txt").exists() and (car / "popups.on").exists()
    assert change() == "1 1 20 0 15\n"
    assert (car / "settings.txt").read_text() == "drive=0\noffdelay_s=15\n"
print("ok")
