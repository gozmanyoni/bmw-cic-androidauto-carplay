"""Run the installer's settings steps, and the install menu's changes, on folders of the host: a reinstall keeps what the
user chose in the car, and his own icon for the Phones page."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = (root / "cpl/installer/cpl_install.sh").read_text()
functions = source[source.index('CPL_MENU="'):source.index("# CarPlay's DSP pieces")]

script = r"""
inst() { cmp -s "$1" "$2" || { cp "$1" "$2" && CHANGED=1; }; }
CDIR="$CAR"
""" + functions + r"""
CHANGED=0
cpl_first_settings
: >"$CDIR/libcicplay.so"
cpl_own_icon
cpl_retired
cpl_switches
echo "CHANGED $CHANGED"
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
    retired = ("l1scale.on", "res.txt", "field50.on", "tvofree.on", "usbfast.off", "usbsmall.off", "usbfs.on")
    for name in retired:
        (car / name).write_text("4\n")
        (stick / name).write_text("4\n")
    (stick / "switches.list").write_text("maxfps.txt\nautostart.off\nl1scale.on\nres.txt\n")
    (car / "nosvs.on").write_text("")
    kept = ("l1scale.test", "dark.txt", "somebody.else", "mfi/identity.pk8", "state/x", "icons/a.png", "logs/cicplay.log")
    for name in kept:
        (car / name).parent.mkdir(exist_ok=True)
        (car / name).write_text("mine")
    assert "SETTINGS_KEPT" in install(car, usb)
    assert (car / "settings.txt").read_text() == "drive=0\nfps=30\n"
    for name in ("autostart.off", "logs.on", "drive.txt", "maxfps.txt", "nosvs.on") + retired:
        assert not (car / name).exists(), name
    for name in kept:
        assert (car / name).read_text() == "mine", name
    (stick / "nosvs.on").write_text("")
    install(car, usb)
    assert (car / "nosvs.on").exists() and not (car / "usbfs.on").exists()
    (stick / "nosvs.on").unlink()
    (stick / "quickrec.off").write_text("")
    install(car, usb)
    assert (car / "quickrec.off").exists()
    (stick / "quickrec.off").unlink()
    install(car, usb)
    assert not (car / "quickrec.off").exists()

    # the test car: what the takeover needs stays for CarPlay, and the buttons
    for name, text in (("maxfps.txt", "25\n"), ("drive.txt", "1\n"), ("name.txt", "BMW\n"), ("buttons.txt", "own\n"), ("res.txt", "800x320@30\n")):
        (car / name).write_text(text)
    assert "SWITCH_KEPT buttons.txt" in install(car, usb) and (car / "buttons.txt").read_text() == "own\n"
    (car / "res.txt").write_text("800x320@30\n")
    (stick / "buttons.txt").unlink()
    install(car, usb)
    assert [(car / n).read_text() for n in ("maxfps.txt", "drive.txt", "name.txt", "buttons.txt")] == ["25\n", "1\n", "BMW\n", "own\n"]
    assert not (car / "res.txt").exists()
    for name in ("maxfps.txt", "name.txt"):
        (car / name).unlink()

    # an update from a version with one file per setting: they stay for CarPlay to take over
    (car / "settings.txt").unlink()
    for name, text in (("drive.txt", "1\n"), ("charge.txt", "200"), ("popups.on", ""), ("offdelay.txt", "20\n")):
        (car / name).write_text(text)
    install(car, usb)
    assert (car / "drive.txt").read_text() == "1\n" and (car / "charge.txt").exists() and (car / "popups.on").exists()
    assert change() == "1 1 20 0 15\n"
    assert (car / "settings.txt").read_text() == "drive=0\noffdelay_s=15\n"

    # the user's own icon: his file on the car, the default beside it never touched
    icon, mine, back = stick / "phone.png", car / "phone_own.png", stick / "phone.default"
    (car / "phone.png").write_bytes(b"default")
    png = b"\x89PNG\r\n\x1a\nmine"
    assert not mine.exists() and "PHONE_ICON" not in install(car, usb)
    icon.write_bytes(png)
    out = install(car, usb)
    assert "PHONE_ICON_SET" in out and "CHANGED 1" in out and mine.read_bytes() == png
    assert "CHANGED 0" in install(car, usb)
    icon.unlink()
    (car / "phone.png").write_bytes(b"a newer default")
    out = install(car, usb)
    assert "PHONE_ICON_KEPT" in out and "CHANGED 0" in out and mine.read_bytes() == png
    for bad in (b"", b"GIF89a\n", b"text\nPNG", png + b"x" * 40000):
        icon.write_bytes(bad)
        out = install(car, usb)
        assert "PHONE_ICON_BAD" in out and "CHANGED 0" in out and mine.read_bytes() == png
    back.write_text("")
    out = install(car, usb)
    assert "PHONE_ICON_DEFAULT" in out and "CHANGED 1" in out and not mine.exists()
    icon.write_bytes(png)   # both on the stick: the default
    assert "PHONE_ICON_IGNORED" in install(car, usb) and not mine.exists()
    back.unlink()
    assert "PHONE_ICON_SET" in install(car, usb) and mine.read_bytes() == png
    assert (car / "phone.png").read_bytes() == b"a newer default"
print("ok")
