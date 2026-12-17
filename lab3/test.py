from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
from collections import Counter

binary = Path(__file__).resolve().with_name("lab3")


def check(lines):
    with TemporaryDirectory() as folder:
        paths = [Path(folder) / name for name in ("a", "b")]
        data = "a\r\nb\r\n" + "\r\n".join(lines)
        if lines and not lines[-1]:
            data += "\r\n"
        run([binary], cwd=folder, input=data.encode(), check=True, timeout=15)
        outputs = [p.read_bytes().decode().splitlines() for p in paths]
        assert Counter(outputs[0] + outputs[1]) == Counter(s[::-1] for s in lines)
        for group in outputs:
            source = iter(lines)
            assert all(s[::-1] in source for s in group)
        return tuple(map(len, outputs))


def reject(data):
    with TemporaryDirectory() as folder:
        proc = run([binary], cwd=folder, input=data, capture_output=True, timeout=8)
        assert proc.returncode == 1 and proc.stderr


check([])
check([""])
check(["Привет", "", "Я7A", "🙂", "a" * 4095 + "Ж", "b" * 4096,
       "c" * 4097, "аб" * 250000])
print("10000:", check([str(i) for i in range(10000)]))
with ThreadPoolExecutor(8) as pool:
    print("parallel:", list(pool.map(check, [[f"{i}-{j}" for j in range(500)]
                                             for i in range(8)])))
reject(b"a\n./a\n")
reject(b"one\n")
reject(b"missing/a\nb\n")
reject(b"/dev/full\nb\n" + b"x\n" * 1000)
print("OK")
