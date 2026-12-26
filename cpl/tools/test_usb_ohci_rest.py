"""ohci_to() of src/cic/usb_recover_qnx.c on made-up registers: to rest only from work, with nothing on a port, and back."""
from pathlib import Path
import re
import subprocess
import tempfile

src = (Path(__file__).resolve().parents[1] / "src/cic/usb_recover_qnx.c").read_text()
defs = "\n".join(re.findall(r"^#define OHCI_.*$", src, re.M))
func = re.search(r"^static const char \*ohci_to\(.*?^}\n", src, re.S | re.M).group(0)
code = """#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
""" + defs + "\n" + func + r"""
static uint32_t r[64];
static const char *go(uint32_t control, uint32_t hcca, uint32_t ports, uint32_t p0, uint32_t p1, uint32_t want)
{
    memset(r, 0, sizeof r); r[1] = control; r[6] = hcca; r[18] = ports; r[21] = p0; r[22] = p1;
    return ohci_to(r, want);
}
int main(void)
{
    assert(!strcmp(go(0xbf, 0x1000, 2, 0x100, 0x100, 0xc0), "done") && r[1] == 0xff);      /* as in the car */
    assert(!strcmp(ohci_to(r, 0xc0), "already so") && r[1] == 0xff);                       /* a killed session's */
    assert(!strcmp(ohci_to(r, 0x80), "done") && r[1] == 0xbf);
    assert(!strcmp(ohci_to(r, 0x80), "already so") && r[1] == 0xbf);
    assert(strstr(go(0xbf, 0x1000, 2, 0x100, 0x101, 0xc0), "port") && r[1] == 0xbf);        /* a device there */
    assert(strstr(go(0x00, 0x1000, 2, 0, 0, 0xc0), "expected") && r[1] == 0);               /* in reset */
    assert(strstr(go(0x40, 0x1000, 2, 0, 0, 0x80), "expected") && r[1] == 0x40);            /* resuming */
    assert(strstr(go(0x1bf, 0x1000, 2, 0, 0, 0xc0), "expected") && r[1] == 0x1bf);
    assert(strstr(go(0xbf, 0, 2, 0, 0, 0xc0), "expected") && r[1] == 0xbf);                 /* no driver */
    assert(strstr(go(0xffffffffu, ~0u, ~0u, ~0u, ~0u, 0x80), "expected"));                  /* not there */
    puts("ok");
    return 0;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    c, exe = Path(tmp) / "t.c", Path(tmp) / "t"
    c.write_text(code)
    subprocess.run(["cc", "-std=gnu99", "-Wall", "-Werror", "-fsanitize=address,undefined", c, "-o", exe], check=True)
    subprocess.run([exe], check=True, timeout=30)
