# The updater in the real exe, on Windows, against a pretend release on this PC. Nothing goes online, and the person's own Vigil and settings are left alone
# python windows/tests/update_test.py <Vigil.exe> <the same, built with VIGIL_VERSION 9.9.9>
import hashlib, http.server, json, os, shutil, subprocess, sys, tempfile, threading, time
from pathlib import Path
OLD, NEW = (Path(a).resolve() for a in sys.argv[1:3])
T = Path(tempfile.mkdtemp(prefix='vigil-update-')).resolve()
EXE, SET, LOG = T / 'Vigil.exe', T / 'settings.json', Path(os.environ['LOCALAPPDATA']) / 'Vigil/vigil.log'
bad, seen, serve = [], [], {}
old, new = OLD.read_bytes(), NEW.read_bytes()
LOOK = dict(world=3, bg_style=5)


def ok(n, x, y=''):
    print('ok  ' if x else 'FAIL', n, '' if x else y, flush=True)
    if not x: bad.append(n)


class Server(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def do_GET(self):
        seen.append((self.path, dict(self.headers))); b = serve.get(self.path)
        if b is None: self.send_error(404); return
        b, n = b if isinstance(b, tuple) else (b, len(b))  # a pair says one length and sends another
        self.send_response(200); self.send_header('Content-Length', str(n)); self.end_headers(); self.wfile.write(b)


web = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Server)
threading.Thread(target=web.serve_forever, daemon=True).start()
HOME = f'http://127.0.0.1:{web.server_port}/'


def release(v, body, sha=None):
    serve.clear(); serve['/Vigil.exe'] = body; sha = sha or hashlib.sha256(body if isinstance(body, bytes) else new).hexdigest()
    serve['/latest'] = json.dumps(dict(tag_name=v, html_url=HOME + 'tag/' + v, assets=[dict(name='Vigil.exe', browser_download_url=HOME + 'Vigil.exe', digest='sha256:' + sha)])).encode()


def mine():  # what runs from the test's own folder, and nothing else
    ask = "Get-CimInstance Win32_Process -Filter \"Name='Vigil.exe'\" | ForEach-Object { \"$($_.ProcessId)|$($_.ExecutablePath)|$($_.CommandLine)\" }"
    rows = [x.split('|', 2) for x in subprocess.run(['powershell', '-NoProfile', '-Command', ask], capture_output=True, text=True).stdout.splitlines() if x.count('|') > 1]
    return [(r[0], r[2]) for r in rows if Path(r[1]).parent == T]


def stop():
    for p, _ in mine(): subprocess.run(['taskkill', '/F', '/PID', p], capture_output=True)


def log(): return LOG.read_text('utf-8', 'replace') if LOG.exists() else ''
def line(): return [x for x in log().splitlines() if 'update' in x][-2:]


def until(t, s=12):
    e = time.time() + s
    while time.time() < e:
        if t in log(): return True
        time.sleep(.1)
    return False


def run(app={}, url=None):
    for k in range(50):  # Windows lets go of a stopped exe a moment later
        try:
            for x in T.glob('Vigil.exe*'): shutil.rmtree(x) if x.is_dir() else x.unlink()
            break
        except PermissionError: time.sleep(.1)
    shutil.copy(OLD, EXE); SET.write_text(json.dumps(dict(LOOK, app=app))); seen.clear(); LOG.unlink(missing_ok=True)
    subprocess.Popen([str(EXE), '--test-mode', '--background', '--windowed=420x260', f'--settings={SET}', f'--updates={url or HOME + "latest"}']); until(' fps')


def press(): time.sleep(.5); SET.write_text(json.dumps(dict(LOOK, app=dict(test_update=1))))


def fails(n, says, body, sha=None, before=None):
    release('v9.9.9', body, sha); run(); until('looked for an update: 9.9.9')
    if before: before()
    press(); g = until(says, 15); time.sleep(.3); m = mine()
    ok(n, g and EXE.read_bytes() == old and not (T / 'Vigil.exe.update').is_file() and len(m) == 1, [line(), m]); stop()


def block(): (T / 'Vigil.exe.before-update').mkdir(); (T / 'Vigil.exe.before-update/x').write_text('x')


try:
    release('v9.9.9', new); run(); ok('a newer release is noticed', until('looked for an update: 9.9.9'), line())
    h = seen[0][1] if seen else {}; ok('the request says nothing about the person', h.get('User-Agent') == 'Vigil' and set(h) <= {'User-Agent', 'Host', 'Connection', 'Accept'}, h)
    time.sleep(1); ok('nothing is downloaded until Update is pressed', len(seen) == 1 and EXE.read_bytes() == old, seen); stop()
    release('v0.0.1', new); run(); ok('an older release is left alone', until('this is the latest'), line()); stop()
    release('v9.9.9', new); run(dict(updates=0)); time.sleep(1.5); ok('with the switch off it never asks', not seen, seen); stop()
    serve.clear(); run(); ok('a page that is not there', until('no answer'), line()); stop()
    run(url='http://127.0.0.1:9/latest'); ok('no connection', until('no answer', 25), line()); stop()
    release('v9.9.9', new); run(url=f'http://localhost:{web.server_port}/latest'); ok('only https, apart from a test on this PC', until('no answer') and not seen, line()); stop()
    fails('a changed download is refused', 'was damaged', new[:-1] + bytes([new[-1] ^ 1]), hashlib.sha256(new).hexdigest())
    fails('half a download is refused', 'download stopped', (new[:400000], len(new)))
    fails('a page instead of an app is refused', 'was damaged', b'<html>not found</html>')
    fails('a folder it cannot write to', 'could not save', new, before=lambda: (T / 'Vigil.exe.update').mkdir())
    fails('a file it cannot replace', 'could not replace the exe', new, before=block)
    release('v9.9.9', new); run(); until('looked for an update: 9.9.9'); press(); g = until('Vigil 9.9.9 starting', 20); m = mine()
    ok('Update puts the new one in place and starts it', g and EXE.read_bytes() == new and len(m) == 1 and '--updated' in m[0][1] and '--background' not in m[0][1], [line(), m])
    ok('and it does not offer the same one again', until('this is the latest'), line()); time.sleep(.5)
    s = json.loads(SET.read_text()); ok('the settings are kept', s['world'] == 3 and s['bg_style'] == 5, s)
    ok('the old one is cleared away', [x.name for x in T.glob('Vigil*')] == ['Vigil.exe'], list(T.iterdir())); stop()
    release('v9.9.9', b'MZ' + bytes(5000)); run(); until('looked for an update: 9.9.9'); pid0 = mine()[0][0]; press(); time.sleep(4); e = time.time() + 10
    while time.time() < e and not (EXE.read_bytes() == old and len(mine()) == 1 and mine()[0][0] != pid0): time.sleep(.3)
    m = mine(); ok('if the new one will not start, the old one comes back', any(p == '/Vigil.exe' for p, _ in seen) and EXE.read_bytes() == old and len(m) == 1 and m[0][0] != pid0, [line(), m, pid0])
finally:
    stop(); web.shutdown(); time.sleep(.5); shutil.rmtree(T, ignore_errors=True)
print(len(bad), 'failed'); sys.exit(bool(bad))
