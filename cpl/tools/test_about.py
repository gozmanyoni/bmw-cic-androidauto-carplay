"""The About page: every row it fills (src/plugin/cpl_about_hmi.h, in every language) is in CPPlugin.xml and no more, the names of
src/cic/cpl_credits.h are those of README.md's Credits, and every git author is among them (skipped without a history)."""
from pathlib import Path
import re
import subprocess
import tempfile
import xml.etree.ElementTree as ET

cpl = Path(__file__).resolve().parents[1]
src = cpl / "src"
header = (src / "cic/cpl_credits.h").read_text()
names, rows = header.split("kCplCreditNames[] = {\n")[1].split("\n};")[0], header.split("kCplCreditRows[] = {\n")[1]
people = re.findall(r'^    "([^"]+)",', names, re.M)
assert len(people) == names.count("\n") + 1 and people == sorted(people, key=str.lower) and len(people) == len(set(people))
credits = re.findall(r'^CPL_CREDIT\((\w+), "([^"]+)", "([^"]*)"\)', rows, re.M)
assert len(credits) == len(re.findall(r"^CPL_CREDIT\(", rows, re.M)) - 1    # but for the people's own row
assert "josemalm32" in credits[0][1] and credits[1][1] == "wdijahah"
assert not {c[1] for c in credits if c[0] == "CR_BASE"} & set(people)         # nobody twice

readme = " ".join((cpl / "README.md").read_text().split("## Credits\n")[1].split("\n## ")[0].split())
for section, name, what in credits:
    for n in name.split(", ") if section == "CR_PARTS" else [name]:
        assert n in readme, n
listed = re.search(r"Credits, in alphabetical order: (.*?)\. Tested in", readme).group(1).split(", ")
assert listed == people
assert "Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI)" in readme

for file in (cpl / "README.md", cpl.parent / "README.md"):
    top = " ".join(file.read_text()[:900].replace(">", " ").split())
    assert "Free software, made by the community, for the community. You should never have to pay for it. If someone sold it to you, ask for your money back." in top, file
assert "never have to pay" not in (cpl.parent / "NOTICE").read_text() + (cpl / "LICENSE").read_text()

git = subprocess.run(["git", "-C", cpl, "log", "--format=%an%n%(trailers:key=Co-authored-by,valueonly)"], capture_output=True, text=True)
if git.returncode == 0 and git.stdout.strip():
    known = {a for g in re.findall(r"/\* git: (.*?) \*/", header) for a in g.split("|")}
    names = {re.sub(r"\s*<.*", "", line).strip() for line in git.stdout.splitlines()} - {""}
    missing = {n for n in names if n not in known and not n.startswith("Claude")}    # the writing tool is no author
    assert not missing, f"not in cpl_credits.h: {missing}"
else:
    print("no git history: authors not checked")

app = ET.parse(src / "plugin/CPPlugin.xml").getroot().find("pluginApp")
page = next(e for e in app.iter("hmiState") if e.get("id") == "904")
rows = [int(e.get("model")) for e in page.iter("label")]
assert rows == list(range(1100, 1100 + len(rows))) and not list(page.iter("property"))
code = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "cic/cpl_i18n.h"
#include "cic/cpl_paths.h"
static int g_lang;
static unsigned put_cap(char* b, unsigned n, unsigned cap, const char* s) { while (*s && n + 1 < cap) b[n++] = *s++; return n; }
static unsigned tr_append(char* b, unsigned n, unsigned cap, const char* en) {
    const cpl_tr* r = g_lang ? cpl_tr_row(kCplTr, sizeof kCplTr / sizeof kCplTr[0], en) : 0;
    assert(!g_lang || r);
    return r ? cpl_tr_put(b, n, cap, r, g_lang) : put_cap(b, n, cap, en);
}
static void ui(void*, unsigned m, const char* t) { printf("%d\t%u\t%s\n", g_lang, m, t); }
#include "plugin/cpl_about_hmi.h"
int main() { for (g_lang = 0; g_lang < CPL_LANGS; ++g_lang) about_show(0); return AB_ROWS; }
"""
with tempfile.TemporaryDirectory() as tmp:
    (Path(tmp) / "main.cpp").write_text(code)
    subprocess.run(["c++", "-w", f"-I{src}", f"-I{src / 'cic'}", f"-I{src / 'common'}", f"-I{src / 'plugin'}", Path(tmp) / "main.cpp",
                    "-o", Path(tmp) / "t"], check=True)
    run = subprocess.run([Path(tmp) / "t"], capture_output=True, text=True)
info = {int(e.get("id")) for e in app.iter("raDataModel") if e.get("modelType") == "Info"}    # these wrap
sent = [line.split("\t") for line in run.stdout.splitlines()]
for lang in range(9):
    page = {int(m): t for l, m, t in sent if int(l) == lang and m != "758"}
    assert list(page) == rows, (lang, len(page), len(rows))
    assert page[1104] + page[1105] == "github.com/gozmanyoni/bmw-cic-androidauto-carplay"
    for m, t in page.items():
        assert t and (m in info or len(t) <= 36), (lang, t)
assert run.returncode == len(rows) and rows[-1] not in info
print("ok")
