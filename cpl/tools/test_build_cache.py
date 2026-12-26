"""A shared --out must keep objects built by different compilers or flags apart."""
from pathlib import Path
from tempfile import TemporaryDirectory

from build import Tool, compile_all


class Compiler(Tool):
    def run(self, tool, args):
        if '--version' in args:
            return self.version
        assert '-c' in args
        self.calls += 1
        Path(args[-1]).write_text(self.version)


with TemporaryDirectory() as tmp:
    root = Path(tmp)
    source = root / 'external.c'
    source.touch()
    def build(version='GCC 13', flag='-O2', path='bin'):
        t = Compiler.__new__(Compiler)
        t.bin = root / path
        t.version = version
        t.calls = 0
        obj, = compile_all(t, [source], root / 'obj', [flag])
        assert obj.read_text() == version
        return obj, t.calls

    first, calls = build()
    assert calls == 1 and build() == (first, 0)
    assert build('GCC 14')[0] != first
    assert build() == (first, 0)
    assert build(flag='-Os')[0] != first
    assert build(path='other')[0] != first
print('OK')
