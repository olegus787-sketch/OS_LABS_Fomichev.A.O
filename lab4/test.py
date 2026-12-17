from math import gcd, pi
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from shutil import copy


def check(name, data, cwd=None):
    p = run(['./' + name], input=data, text=True, capture_output=True,
            cwd=cwd, timeout=10, check=True)
    return p.stdout.splitlines(), p.stderr


pairs = [(a, b) for a in range(1, 41) for b in range(1, 41)]
pairs += [(2147483647, 1), (12, 48), (48, 18)]
commands = ''.join(f'1 {a} {b}\n' for a, b in pairs)
answers = [str(gcd(a, b)) for a, b in pairs]
assert check('linked', commands) == (answers, '')
out, err = check('dynamic', commands + '0\n' + commands)
assert not err and out == answers + ['Library 2'] + answers

out, err = check('dynamic', '2 1\n2 5\n0\n2 1\n2 5\n0\n2 5')
assert not err and out == ['4.000000', '3.339683', 'Library 2',
                           '2.666667', '3.002176', 'Library 1', '3.339683']
out, err = check('dynamic', '2 100000\n0\n2 100000\n')
assert not err and all(abs(float(x) - pi) < 0.00002 for x in out[::2])

bad = ['0', '1 0 2', '1 2', '2 -5', '2 0', '2 4 5', '1 2+3',
       '2 2147483648', 'x', '9' * 256]
out, err = check('linked', '\n'.join(bad) + '\n1 12 8\r\n')
assert out == ['4'] and err == 'Invalid command\n' * len(bad)

with TemporaryDirectory() as folder:
    copy('dynamic', folder)
    copy('libfirst.so', folder)
    out, err = check('dynamic', '0\n2 1\n', folder)
    assert 'libsecond.so' in err and out == ['4.000000']
    Path(folder, 'libsecond.so').write_bytes(b'bad')
    out, err = check('dynamic', '0\n1 8 6\n', folder)
    assert err and out == ['2']
print('All tests passed')
