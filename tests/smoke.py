"""CLI smoke tests; every run uses an isolated temporary working directory."""
from pathlib import Path
import subprocess
import sys
import tempfile

binary = Path(sys.argv[1]).resolve()
checks = 0

def run(directory, commands):
    result = subprocess.run([str(binary)], cwd=directory, input=commands,
                            text=True, capture_output=True, timeout=10)
    assert result.returncode == 0, (result.returncode, result.stdout, result.stderr)
    return result

with tempfile.TemporaryDirectory(prefix="mssh-") as td:
    d = Path(td)
    for commands in ("", "exit\n", "\nexit\n"):
        run(d, commands)
        checks += 1
    r = run(d, "echo mssh-marker\nexit\n")
    assert "mssh-marker" in r.stdout
    checks += 1
    r = run(d, "history\nexit\n")
    assert "echo mssh-marker" in r.stdout
    checks += 1
    r = run(d, "echo repeat-marker\n!!\nexit\n")
    assert r.stdout.count("repeat-marker") == 2 and "not found" not in r.stderr
    checks += 1
    r = run(d, "printf abc | wc -c\nexit\n")
    assert "3\n" in r.stdout and not (d / "out.txt").exists()
    checks += 1
    r = run(d, "seq 1 100000 | wc -l\nexit\n")
    assert "100000" in r.stdout
    checks += 1
    r = run(d, "| wc -c\nprintf abc |\necho healthy-marker\nexit\n")
    assert r.stderr.count("pipe requires two commands") == 2 and "healthy-marker" in r.stdout
    checks += 1
    r = run(d, "printf abc | cat | wc -c\nexit\n")
    assert "only one pipe is supported" in r.stderr
    checks += 1
    (d / "sub").mkdir()
    r = run(d, "cd sub\npwd\ncd ..\npwd\nexit\n")
    assert str(d / "sub") in r.stdout and str(d) in r.stdout
    checks += 1
    r = run(d, "alias hi='echo alias-first'\nhi\nalias hi='echo alias-second'\nhi\nunalias -a\nalias again='echo alias-third'\nagain\nunalias again\nexit\n")
    assert all(x in r.stdout for x in ("alias-first","alias-second","alias-third"))
    checks += 1
    r = run(d, "unalias missing\nexit\n")
    assert not r.stderr
    checks += 1
    r = run(d, "echo " + "x"*140 + "\necho after-long-line\nexit\n")
    assert "input exceeds" in r.stderr and "after-long-line" in r.stdout
    checks += 1
    (d / ".msshrc").write_text("\n# comment\nHISTCOUNT=bad\nHISTFILECOUNT=2\n")
    r = run(d, "echo one\necho two\necho three\nexit\n")
    assert "invalid HISTCOUNT" in r.stderr
    assert len((d / ".msshrc_history").read_text().splitlines()) == 2
    checks += 1
    (d / ".msshrc_history").write_text("echo saved\n  \n\n")
    r = run(d, "history\nexit\n")
    assert "echo saved" in r.stdout
    checks += 1
    (d / ".msshrc").unlink()
    r = run(d, "PATH=/usr/bin:/bin\necho \"$PATH\"\nexit\n")
    assert "/usr/bin:/bin" in r.stdout
    checks += 1
print(f"{checks} smoke checks passed")
