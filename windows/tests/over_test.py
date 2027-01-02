# Opening a new Vigil while an older one is running, with the real older releases. Close your own Vigil first
# python windows/tests/over_test.py <Vigil.exe> <older Vigil.exe or Vigil-Windows.zip>...
import json, os, shutil, subprocess, sys, tempfile, time, zipfile
from pathlib import Path
NEW = Path(sys.argv[1]).resolve(); T = Path(tempfile.mkdtemp(prefix='vigil-over-')).resolve(); SET = T / 'settings.json'; LOG = Path(os.environ['LOCALAPPDATA']) / 'Vigil/vigil.log'
bad, new = [], NEW.read_bytes()
LOOK = dict(world=3, bg_style=5, iris_style=2, theme=4, presets=[dict(n='Mine', s=dict(world=4))], app=dict(clicks=0))


def ok(n, x, y=''):
    print('ok  ' if x else 'FAIL', n, '' if x else y, flush=True)
    if not x: bad.append(n)


def running():
    ask = "Get-CimInstance Win32_Process -Filter \"Name='Vigil.exe'\" | ForEach-Object { \"$($_.ProcessId)|$($_.ExecutablePath)\" }"
    return [x.split('|', 1) for x in subprocess.run(['powershell', '-NoProfile', '-Command', ask], capture_output=True, text=True).stdout.splitlines() if '|' in x]


def mine(): return [(p, Path(x)) for p, x in running() if T in Path(x).parents]


def stop():
    for p, _ in mine(): subprocess.run(['taskkill', '/F', '/PID', p], capture_output=True)
    for _ in range(50):
        if not mine(): return
        time.sleep(.1)


def settle(want, s=15):  # one copy left, and it is the one wanted
    e = time.time() + s
    while time.time() < e:
        m = mine()
        if len(m) == 1 and m[0][1] == want: return True
        time.sleep(.3)
    return False


def begin(d, exe):
    old, here = T / d / 'old/Vigil.exe', T / d / 'downloads/Vigil.exe'; old.parent.mkdir(parents=True); here.parent.mkdir(); old.write_bytes(exe); here.write_bytes(new); SET.write_text(json.dumps(LOOK)); LOG.unlink(missing_ok=True)
    subprocess.Popen([str(old), '--test-mode', '--background', '--windowed=420x260', f'--settings={SET}'], cwd=T); e = time.time() + 10
    while time.time() < e and not (LOG.exists() and ' fps' in LOG.read_text('utf-8', 'replace')): time.sleep(.1)
    return old, here


def open_new(here, *more): return subprocess.Popen([str(here), '--test-mode', '--windowed=420x260', f'--settings={SET}', *more], cwd=T)


if running(): sys.exit('Close Vigil first: this test could not tell it from its own')
olds = []
for idx, a in enumerate(map(Path, sys.argv[2:])):
    olds.append((f'{idx}-{a.parent.name}-{a.stem}', zipfile.ZipFile(a).read(next(n for n in zipfile.ZipFile(a).namelist() if n.endswith('Vigil.exe'))) if a.suffix == '.zip' else a.read_bytes()))
try:
    for name, exe in olds:
        old, here = begin(name, exe); open_new(here, '--replace'); g = settle(old); time.sleep(1.5); s = json.loads(SET.read_text())
        ok(f'{name}: the new one takes its place, where the old one was', g and old.read_bytes() == new and here.exists() and mine() and mine()[0][1] == old, mine())
        ok(f'{name}: the look, presets and switches are kept', all(s.get(k) == v for k, v in LOOK.items()), s); ok(f'{name}: nothing is left behind', [x.name for x in old.parent.iterdir()] == ['Vigil.exe'], list(old.parent.iterdir())); stop()
    name, exe = olds[-1]
    old, here = begin('no', exe); p = open_new(here); p.wait(10); ok('without a yes, the older one stays', settle(old) and old.read_bytes() == exe, mine()); stop()
    old, here = begin('same', new); p = open_new(here, '--replace'); p.wait(10); ok('the same version is not replaced', settle(old) and len(mine()) == 1, mine()); stop()
    old, here = begin('locked', exe); (old.parent / 'Vigil.exe.update').mkdir(); open_new(here, '--replace'); ok('if the old file cannot be changed, the new one runs from where it is', settle(here) and old.read_bytes() == exe, mine()); stop()
finally: stop(); time.sleep(.5); shutil.rmtree(T, ignore_errors=True)
print(len(bad), 'failed'); sys.exit(bool(bad))
