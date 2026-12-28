#!/usr/bin/env python3
"""The game kits of https://github.com/davdxpx/peanuts-kits: games the app does not bring itself, one small signed file each.

  pn_kits.py refresh [--max-age <hours>]    the list of kits (its signature checked) into <root>/kits/index.tsv, which the builder reads; younger than
                                            <hours>: nothing is downloaded
  pn_kits.py sync [--offline] <titleID>...  what the builder runs: "place", the list when it is 12 hours old, then "get" for these games (the ones in the
                                            games folder the tools cannot build) and for each kit here that has a newer version. Its last line says how it
                                            went: "kits: done <changed>", "kits: offline <changed>" or "kits: refused <changed>"
  pn_kits.py get <titleID>...               the game's kit: downloaded, checked, unpacked into <root>/kits/in/<titleID>/ and placed (below). One that is
                                            there already and is the list's is not downloaded again
  pn_kits.py place [<titleID>...]           each kit here over peanuts-native/games/<titleID>/, where the packer, the host and the builder read a game's
                                            profile. The tools' own folder is kept beside, as <titleID>.pnk-base. Done again only when the tools or the
                                            kit changed (an update of the app brings games/ anew)
  pn_kits.py remove <titleID>...            the kit goes, and the tools' own folder comes back
  pn_kits.py installed                      <titleID> <version> of each kit here

What a kit is: peanuts-docs/development/pnk-kits.md of Peanuts Native. This follows its app: dev.peanuts.build.PnkFeedClient (the list), PnkTrust and the
pnk-format crate (the signatures), PnkStore.placeForPack (what goes where). Only kits signed with a key the project's root key vouches for are taken; a kit
is data (tables), never code: one that holds a program is refused. Python 3.11 or later, its own library only."""
import base64
import hashlib
import json
import os
import re
import shutil
import signal
import sys
import time
import tomllib
import urllib.error
import urllib.request
import zipfile
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE_URL = 'https://github.com/davdxpx/peanuts-kits/releases/latest/download/'
# app/src/main/assets/pnk-trust/root_keys.toml of Peanuts Native: the project's root key (its id: the first 8 bytes of its SHA-256)
ROOT_KEYS = {'4a264e92aec74b19': 'm1SfvQaoOdRbCh+xG7WIG0TtqNrXZ9RhaQgYAOpOvlk='}
# What these tools can do that a kit may ask for ([abi] needs, engine_baseline): FEATURES, EPOCH_FLOOR and EPOCH_CURRENT of crates/android-pack-jni/src/lib.rs.
# They move with the base (peanuts-native): "pn_kits.py check-abi" compares them
FEATURES = {'kit.options', 'kit.recommend'}
# ... and what this port's host does before the base has it (host/peanuts-native-linux.patch): goes when the base brings it. md_eos_pts of engine/host/hle_movie.c
OWN_FEATURES = {'movies.eos-last-time'}
EPOCH_FLOOR, EPOCH_CURRENT = 0, 3
# PnkStore.SHADER_TABLES and SEEDS: what a kit may place of its shader set and its seeds
SHADER_TABLES = {'shader_map.tsv', 'shader_map.tsv.conflicts.tsv', 'shader_facts.tsv', 'shader_facts_manual.tsv', 'shader_pairs.tsv',
                 'shader_pairs_optional.tsv', 'shader_files.tsv', 'shader_optional.tsv', 'pso_manifest.tsv', 'pso_pairs.tsv', 'pso_pairs_optional.tsv',
                 'bf_want.tsv', 'dual_want.tsv', 'gl_capture.tsv', 'vk_capture.tsv', 'vk_delta.tsv', 'geo_mesh.tsv'}
SEEDS = {'vk_prewarm.bin'}
MODULES = {'profile', 'shaders', 'seeds', 'display', 'presets', 'ux', 'content', 'compat', 'mods', 'readers'}
MAX_KIT, MAX_UNPACKED, MAX_FILES, MAX_FEED = 64 << 20, 256 << 20, 4096, 16 << 20
TID = re.compile(r'[0-9A-F]{16}')
HEX64 = re.compile(r'[0-9a-f]{64}')
SIG = '# mncf-signature: '


class KitError(Exception):
    """What went wrong, in words for the log; code: the builder's word for it (net, sign, old, bad, none)"""
    def __init__(self, code, text): super().__init__(text); self.code = code


def find_root():
    r = os.environ.get('PEANUTS_ROOT')
    if r and (Path(r) / 'peanuts-native').is_dir(): return Path(r)
    for d in [HERE] + list(HERE.parents)[:4]:
        if (d / 'peanuts-native/scripts/peanuts_build.py').is_file(): return d
        if (d / 'builder/peanuts-native/scripts/peanuts_build.py').is_file(): return d / 'builder'
    return Path(os.environ.get('XDG_DATA_HOME', Path.home() / '.local/share')) / 'peanuts'


ROOT = find_root()
REPO = ROOT / 'peanuts-native'
GAMES = REPO / 'games'
KITS = ROOT / 'kits'

# ---------------------------------------------------------------- Ed25519 (RFC 8032), verifying only
P = 2**255 - 19
L = 2**252 + 27742317777372353535851937790883648493
D = -121665 * pow(121666, P - 2, P) % P
SQRT_M1 = pow(2, (P - 1) // 4, P)


def _add(p, q):
    a = (p[1] - p[0]) * (q[1] - q[0]) % P; b = (p[1] + p[0]) * (q[1] + q[0]) % P
    c = 2 * p[3] * q[3] * D % P; d = 2 * p[2] * q[2] % P
    e, f, g, h = b - a, d - c, d + c, b + a
    return e * f % P, g * h % P, f * g % P, e * h % P


def _mul(s, p):
    q = (0, 1, 1, 0)
    while s > 0:
        if s & 1: q = _add(q, p)
        p = _add(p, p); s >>= 1
    return q


def _same(p, q): return (p[0] * q[2] - q[0] * p[2]) % P == 0 and (p[1] * q[2] - q[1] * p[2]) % P == 0


def _point(b):
    y = int.from_bytes(b, 'little'); sign = y >> 255; y &= (1 << 255) - 1
    if y >= P: return None   # not the one way to write it
    x2 = (y * y - 1) * pow(D * y * y + 1, P - 2, P) % P
    if x2 == 0: return None if sign else (0, y, 1, 0)
    x = pow(x2, (P + 3) // 8, P)
    if (x * x - x2) % P: x = x * SQRT_M1 % P
    if (x * x - x2) % P: return None
    if x & 1 != sign: x = P - x
    return x, y, 1, x * y % P


_BY = 4 * pow(5, P - 2, P) % P
_B = _point(_BY.to_bytes(32, 'little'))


def ed25519_ok(key, message, sig):
    """The strict check (ed25519-dalek's verify_strict): no second way to write a point or the number, and no key or point of small order"""
    if len(key) != 32 or len(sig) != 64: return False
    a, r = _point(key), _point(sig[:32]); s = int.from_bytes(sig[32:], 'little')
    if a is None or r is None or s >= L: return False
    if _same(_mul(8, a), (0, 1, 1, 0)) or _same(_mul(8, r), (0, 1, 1, 0)): return False
    k = int.from_bytes(hashlib.sha512(sig[:32] + key + message).digest(), 'little') % L
    return _same(_mul(s, _B), _add(r, _mul(k, a)))


# ---------------------------------------------------------------- trust: the root key vouches for the release keys, for a time
def key_id(raw): return hashlib.sha256(raw).hexdigest()[:16]


def signed_by(digest, lines, keys, what):
    """The ids of `keys` ({id: 32 bytes}) that signed the digest; a line of a known key that does not verify stops it"""
    ok = []
    for line in lines:
        c = line[len(SIG):].split(' ') if line.startswith(SIG) else []
        if len(c) != 3 or not re.fullmatch('[0-9a-f]{16}', c[1]): raise KitError('sign', f'{what}: not a signature line')
        if c[0] != 'ed25519' or c[1] not in keys: continue
        try: sig = base64.b64decode(c[2], validate=True)
        except ValueError: raise KitError('sign', f'{what}: not a signature') from None
        if not ed25519_ok(keys[c[1]], digest, sig): raise KitError('sign', f'{what}: the signature of key {c[1]} is wrong')
        ok.append(c[1])
    return ok


def signed_toml(data, keys, what, fmt):
    """A TOML text with its signature lines at the end (pnk-format delegation.rs verify_signed_toml): its table, when one of `keys` signed it"""
    try: text = data.decode('utf-8')
    except UnicodeDecodeError: raise KitError('sign', f'{what}: not text') from None
    if '\r' in text or text.startswith('\ufeff'): raise KitError('sign', f'{what}: not the text that was signed')
    rows = (text[:-1] if text.endswith('\n') else text).split('\n'); n = len(rows)
    while n and rows[n - 1].startswith(SIG): n -= 1
    body = ''.join(r + '\n' for r in rows[:n])
    if not signed_by(hashlib.sha256(body.encode()).digest(), rows[n:], keys, what): raise KitError('sign', f'{what}: no signature of the project\'s root key')
    try: t = tomllib.loads(body)
    except tomllib.TOMLDecodeError as e: raise KitError('sign', f'{what}: {e}') from None
    if t.get('format') != fmt: raise KitError('sign', f'{what}: format {t.get("format")!r}')
    return t


def today(): return time.strftime('%Y-%m-%d', time.gmtime())


def in_time(t):
    a, b, now = str(t.get('valid_from') or ''), str(t.get('expires_at') or ''), today()
    return not (a and now < a) and not (b and now > b)


def raw_key(t, id_name, key_name, what):
    try: k = base64.b64decode(t[key_name], validate=True)
    except (KeyError, ValueError, TypeError): raise KitError('sign', f'{what}: no key') from None
    if len(k) != 32 or key_id(k) != t.get(id_name): raise KitError('sign', f'{what}: the key is not the one its id names')
    return k


def roots(): return {i: base64.b64decode(k) for i, k in ROOT_KEYS.items()}


def feed_keys(delegations, revoked):
    """{id: key} of the keys that may sign the list and the kits today: the root's, and those delegations.toml names"""
    keys = {i: k for i, k in roots().items() if i not in revoked}
    if delegations is not None:
        for e in signed_toml(delegations, keys, 'delegations.toml', 'pnk-delegations/1').get('delegations', []):
            k = raw_key(e, 'key_id', 'pubkey', 'delegations.toml')
            if e.get('role') in ('official', 'trusted_ci') and in_time(e) and e['key_id'] not in revoked and not e.get('scope_title_ids'): keys[e['key_id']] = k
    return keys


# ---------------------------------------------------------------- the network
class OnlyHttps(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if not newurl.lower().startswith('https://'): raise KitError('net', 'sent to an address that is not https')
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def fetch(url, limit, missing_ok=False):
    if not url.lower().startswith('https://'): raise KitError('net', f'not an https address: {url}')
    last = None
    for wait in (0, 2, 5):
        time.sleep(wait)
        try:
            req = urllib.request.Request(url, headers={'User-Agent': 'peanuts-native-arm'})
            with urllib.request.build_opener(OnlyHttps).open(req, timeout=30) as f:
                data = f.read(limit + 1)
            if len(data) > limit: raise KitError('bad', f'{url}: larger than {limit >> 20} MiB')
            return data
        except urllib.error.HTTPError as e:
            if e.code == 404:
                if missing_ok: return None
                raise KitError('net', f'{url}: not there') from None
            last = e
        except (urllib.error.URLError, OSError, TimeoutError) as e: last = e
    raise KitError('net', f'{url}: {last}')


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + '.tmp'); tmp.write_bytes(data); os.replace(tmp, path)


# ---------------------------------------------------------------- the list
def gpu_group():
    """The feed's name for this console's graphics chip, '' when it is not known: the Adreno's number, which the kernel's driver or the chip's name tells"""
    e = os.environ.get('PN_KITS_GPU')
    if e is not None: return e
    for p in ('/proc/device-tree/compatible', '/sys/firmware/devicetree/base/compatible'):
        try: c = Path(p).read_bytes().replace(b'\0', b' ').decode('ascii', 'replace')
        except OSError: continue
        for chip, g in (('sm8250', '6xx'), ('sm8350', '6xx'), ('sm8450', '7xx'), ('sm8475', '7xx'), ('sm8550', '7xx'), ('sm8650', '7xx'), ('sm8750', '8xx'), ('sm8850', '8xx')):
            if chip in c: return 'adreno-' + g
    return ''


RANK = {'broken': 0, 'untested': 1, 'experimental': 2, 'supported': 3, 'verified': 4}


def tested(kit, group):
    """(how far the kit's best game version was played on any Android phone, and on one with this console's chip: '' when nobody tried)"""
    best, here = 'untested', ''
    for b in kit.get('builds') or []:
        s = b.get('status', 'untested')
        if s in RANK and RANK[s] > RANK[best]: best = s
        for r in b.get('gpus') or []:
            if group and r.get('group') == group and r.get('driver') == 'turnip' and r.get('status') in RANK:   # Mesa's driver: the one on Linux
                if not here or RANK[r['status']] > RANK[here]: here = r['status']
    return best, here


def blocked(v):
    """Why these tools cannot use this version of a kit, '' when they can"""
    lacks = [n for n in v.get('needs') or [] if n not in FEATURES | OWN_FEATURES]
    if lacks: return 'needs ' + ','.join(lacks)
    b = v.get('engine_baseline', 0)
    if not isinstance(b, int) or b > EPOCH_CURRENT: return f'engine baseline {b}'
    return 'engine baseline too old' if b < EPOCH_FLOOR else ''


def pick(kit):
    """(the newest version of a kit these tools can use, why the newest one cannot be used): None when there is none"""
    def order(v): return [int(x) for x in re.findall(r'\d+', str(v.get('kit_version', '0')).split('-')[0])]
    all_ = sorted([kit] + list(kit.get('older') or []), key=order, reverse=True)
    why = blocked(all_[0])
    for v in all_:
        if not blocked(v): return v, why
    return None, why


def load_state():
    try: return json.loads((KITS / 'state.json').read_text())
    except (OSError, ValueError): return {}


def check_feed(feed, sig, delegations, revocations):
    root = roots()
    revoked = set()
    if revocations is not None: revoked = {e.get('key_id') for e in signed_toml(revocations, root, 'revocations.toml', 'pnk-revocations/1').get('revocations', [])}
    keys = feed_keys(delegations, revoked)
    try: raw = bytes.fromhex(sig.decode('ascii').strip())
    except (ValueError, UnicodeDecodeError): raise KitError('sign', 'feed.json.sig: not a signature') from None
    if not any(ed25519_ok(k, feed, raw) for k in keys.values()): raise KitError('sign', 'the list of kits is not signed by the project')
    try: d = json.loads(feed)
    except ValueError as e: raise KitError('bad', f'feed.json: {e}') from None
    if d.get('version') != 1 or not isinstance(d.get('kits'), list): raise KitError('bad', 'feed.json: another form than this app reads')
    return d, revoked


def good_entry(v):
    return bool(HEX64.fullmatch(str(v.get('sha256', '')))) and str(v.get('download_url', '')).startswith('https://') and bool(v.get('kit_version'))


def write_index(d):
    group = gpu_group(); rows = []
    clean = lambda s: re.sub(r'[\t\r\n]+', ' ', str(s)).strip()
    for k in d['kits']:
        t = str(k.get('title_id', '')).upper()
        if not TID.fullmatch(t) or not good_entry(k): continue   # "fixes": the kit of every game, which only the Android app reads
        v, why = pick(k); any_, here = tested(k, group)
        s = v or k
        rows.append('\t'.join([t, clean(s['kit_version']), str(int(s.get('size') or 0)), 'ok' if v else 'wait', any_, here,
                               ','.join(clean(b.get('version', '')).replace(',', '') for b in s.get('builds') or []), clean(k.get('name', '')), why]))
    head = f'# kits\t1\t{d.get("serial", 0)}\t{int(time.time())}\t{group}\n# title ID, version, bytes, ok|wait, tried on Android, tried on this chip with Mesa\'s driver, game versions, name, why it waits\n'
    write(KITS / 'index.tsv', (head + '\n'.join(sorted(rows)) + '\n').encode())
    return len(rows)


def refresh(max_age=0.0):
    idx = KITS / 'index.tsv'
    if max_age and idx.is_file() and (KITS / 'feed.json').is_file() and 0 <= time.time() - idx.stat().st_mtime < max_age * 3600:
        print('kits: the list is new enough'); return
    base = os.environ.get('PN_KITS_URL') or BASE_URL
    base += '' if base.endswith('/') else '/'
    dele = fetch(base + 'delegations.toml', 4 << 20, missing_ok=True)
    revo = fetch(base + 'revocations.toml', 4 << 20, missing_ok=True)
    feed = fetch(base + 'feed.json', MAX_FEED); sig = fetch(base + 'feed.json.sig', 4096)
    old = load_state()
    if revo is None and (KITS / 'revocations.toml').is_file(): revo = (KITS / 'revocations.toml').read_bytes()   # a key once taken back stays so
    d, _ = check_feed(feed, sig, dele, revo)
    serial = int(d.get('serial') or 0)
    if serial < int(old.get('serial') or 0): raise KitError('old', f'the list ({serial}) is older than the one here ({old.get("serial")})')
    for name, data in (('delegations.toml', dele), ('revocations.toml', revo), ('feed.json.sig', sig), ('feed.json', feed)):
        if data is not None: write(KITS / name, data)
    write(KITS / 'state.json', json.dumps({'serial': serial, 'generated_at': d.get('generated_at', '')}).encode())
    print(f'kits: {write_index(d)} games, the list of {d.get("generated_at", "?")}')


def the_feed():
    """The list here, its signature checked again (the files are the player's: anything may have written them)"""
    try: feed, sig = (KITS / 'feed.json').read_bytes(), (KITS / 'feed.json.sig').read_bytes()
    except OSError: raise KitError('none', 'no list of kits yet: refresh') from None
    opt = lambda n: (KITS / n).read_bytes() if (KITS / n).is_file() else None
    return check_feed(feed, sig, opt('delegations.toml'), opt('revocations.toml'))


# ---------------------------------------------------------------- one kit
def read_kit(data, tid, revoked, keys):
    """{path: bytes} of a .pnk whose signature, digests and names are right, and its kit.toml"""
    if len(data) > MAX_KIT: raise KitError('bad', 'the kit is too large')
    files, total, low = {}, 0, set()
    try:
        import io
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            infos = z.infolist()
            if len(infos) > MAX_FILES: raise KitError('bad', 'the kit holds too many files')
            for i in infos:
                n = i.filename
                if i.is_dir(): continue
                if len(n) > 512 or not all(re.fullmatch(r'[A-Za-z0-9._-]*[A-Za-z0-9_-]', s) and s not in ('.', '..') for s in n.split('/')): raise KitError('bad', f'a name in the kit: {n!r}')
                if n.lower() in low: raise KitError('bad', f'{n}: twice in the kit')
                low.add(n.lower()); total += i.file_size
                if total > MAX_UNPACKED: raise KitError('bad', 'the kit unpacks to too much')
                if n.lower().endswith(('.py', '.so', '.sh', '.dex', '.jar', '.elf')): raise KitError('bad', f'the kit holds a program: {n}')
                b = z.read(i)
                if len(b) != i.file_size: raise KitError('bad', f'{n}: another size than the kit says')
                files[n] = b
    except (zipfile.BadZipFile, OSError, EOFError, RuntimeError, NotImplementedError) as e: raise KitError('bad', f'not a kit: {e}') from None
    toml = files.get('kit.toml')
    if toml is None or 'kit.sig' not in files: raise KitError('sign', 'the kit is not signed')
    allowed = dict(keys)
    if 'kit.cert' in files:   # the root's word for the key this kit was signed with, for its games and its time
        c = signed_toml(files['kit.cert'], {i: k for i, k in roots().items() if i not in revoked}, 'kit.cert', 'pnk-cert/1')
        k = raw_key(c, 'delegated_key_id', 'delegated_pubkey', 'kit.cert'); scope = [str(x).upper() for x in c.get('scope_title_ids') or []]
        if c['delegated_key_id'] not in revoked and c.get('role') in ('official', 'trusted_ci') and (not scope or tid in scope) and in_time(c): allowed[c['delegated_key_id']] = k
    lines = [x for x in files['kit.sig'].decode('utf-8', 'replace').split('\n') if x]
    if any(x[len(SIG):].split(' ')[1:2] and x[len(SIG):].split(' ')[1] in revoked for x in lines): raise KitError('sign', 'the kit is signed with a key that was taken back')
    if not signed_by(hashlib.sha256(toml).digest(), lines, allowed, 'kit.sig'): raise KitError('sign', 'the kit is not signed by the project')
    try: m = tomllib.loads(toml.decode('utf-8'))
    except (tomllib.TOMLDecodeError, UnicodeDecodeError) as e: raise KitError('bad', f'kit.toml: {e}') from None
    if m.get('format') != 'pnk/1' or str(m.get('title_id', '')).upper() != tid: raise KitError('bad', 'the kit is of another game')
    parts = {}
    for n in files:
        if n in ('kit.toml', 'kit.sig', 'kit.cert'): continue
        mod = 'compat' if n == 'compat.toml' else n.split('/')[0] if '/' in n else ''
        if mod not in MODULES: raise KitError('bad', f'{n}: not a part of a kit')
        parts.setdefault(mod, []).append(n)
    want = m.get('modules') or {}
    if set(want) != set(parts): raise KitError('bad', 'the kit holds other parts than it names')
    for mod, names in parts.items():
        man = ''.join(f'{hashlib.sha256(files[n]).hexdigest()}  {n}\n' for n in sorted(names, key=str.encode))
        said = want[mod].get('sha256') if isinstance(want[mod], dict) else want[mod]
        if hashlib.sha256(man.encode()).hexdigest() != said: raise KitError('bad', f'{mod}/: not what the kit\'s signature covers')
    if 'profile/game.tsv' not in files: raise KitError('bad', 'the kit has no profile')
    for n in files:
        if n.split('/')[-1] in ('game.tsv', 'patches.tsv') and n not in ('profile/game.tsv', 'profile/patches.tsv'): raise KitError('bad', f'{n}: outside the profile')
    return files, m


def swap(new, dest, old):
    """The new folder in the old one's place. The builder stops this program with SIGTERM when a build starts: not between the two moves"""
    signal.pthread_sigmask(signal.SIG_BLOCK, {signal.SIGTERM, signal.SIGINT})
    try:
        if dest.exists(): dest.rename(old)
        new.rename(dest)
    finally: signal.pthread_sigmask(signal.SIG_UNBLOCK, {signal.SIGTERM, signal.SIGINT})
    shutil.rmtree(old, ignore_errors=True)


def meta_of(tid):
    try: return json.loads((KITS / 'in' / tid / '.installed.json').read_text())
    except (OSError, ValueError): return None


def installed(): return sorted(p.name for p in (KITS / 'in').iterdir() if TID.fullmatch(p.name) and meta_of(p.name)) if (KITS / 'in').is_dir() else []


def download(tid, k, v, revoked):
    """One kit from its address, checked, into <root>/kits/in/<titleID>/"""
    if not good_entry(v): raise KitError('bad', f'{tid}: the list says nothing of its file')
    print(f'kits: downloading {k.get("name", tid)} {v["kit_version"]} ({int(v.get("size") or 0) >> 10} KB)', flush=True)
    data = fetch(v['download_url'], MAX_KIT)
    if hashlib.sha256(data).hexdigest() != v['sha256']: raise KitError('bad', f'{tid}: the file is not the one the list names')
    dele = (KITS / 'delegations.toml').read_bytes() if (KITS / 'delegations.toml').is_file() else None
    files, toml = read_kit(data, tid, revoked, feed_keys(dele, revoked))
    dest, tmp, old = KITS / 'in' / tid, KITS / 'in' / f'.{tid}.new', KITS / 'in' / f'.{tid}.old'
    for p in (tmp, old): shutil.rmtree(p, ignore_errors=True)
    for n, b in files.items():
        f = tmp / n; f.parent.mkdir(parents=True, exist_ok=True); f.write_bytes(b)
    (tmp / '.installed.json').write_text(json.dumps({'title_id': tid, 'name': toml.get('name', ''), 'version': toml.get('version', ''), 'sha256': v['sha256']}))
    return tmp, dest, old


def get(tid):
    d, revoked = the_feed()
    k = next((x for x in d['kits'] if str(x.get('title_id', '')).upper() == tid), None)
    if k is None or not good_entry(k): raise KitError('none', f'{tid}: no kit of this game')
    v, why = pick(k)
    if v is None: raise KitError('wait', f'{tid}: its kit waits for a newer app ({why})')
    m = meta_of(tid)
    if m and m.get('sha256') == v['sha256']: print(f'kits: {k.get("name", tid)} {v["kit_version"]} is here')
    else: swap(*download(tid, k, v, revoked))
    place(tid)


def own_version(tid):
    """The version of the kit whose tables the tools carry themselves (the newest of kits/games/<titleID>.tsv; Kits.ownVersions), '' without one"""
    base = GAMES / f'{tid}.pnk-base'
    if not ((base if base.is_dir() else GAMES / tid) / 'game.tsv').is_file(): return ''
    try:
        for l in (REPO / 'kits' / 'games' / f'{tid}.tsv').read_text(encoding='utf-8').splitlines():
            c = l.split('\t')
            if c[0] == 'version' and len(c) > 1: return c[1]
    except OSError: pass
    return ''


def newer(a, b):
    n = lambda v: [int(x) for x in re.findall(r'\d+', v.split('-')[0])]
    return n(a) > n(b)


def own_builds(tid):
    """The game versions (their display names) the tools' own profile of a game builds"""
    for d in (GAMES / f'{tid}.pnk-base', GAMES / tid):
        try: rows = (d / 'game.tsv').read_text(encoding='utf-8').splitlines()
        except OSError: continue
        return {c[2].strip() for c in (l.split('\t') for l in rows) if c[0] == 'build' and len(c) > 2}
    return set()


def sync(tids, offline):
    changed, word = [], 'offline' if offline else 'done'
    for t in installed():
        try:
            if place(t): changed.append(t)
        except (KitError, OSError) as e: print(f'kits: [RED] {t}: {e}', file=sys.stderr)
    try:
        if not offline: refresh(12)
    except KitError as e:
        print(f'kits: [RED] {e.code}: {e}', file=sys.stderr); word = 'offline' if e.code == 'net' else 'refused'
    if word == 'done':
        d, revoked = the_feed(); byt = {str(k.get('title_id', '')).upper(): k for k in d['kits'] if good_entry(k)}; todo = []
        for t in dict.fromkeys(list(tids) + installed()):
            k = byt.get(t); v = pick(k)[0] if k else None; m = meta_of(t)
            if not v or m and (m.get('sha256') == v['sha256'] or not newer(str(v['kit_version']), str(m.get('version', '')))): continue
            own, mine = own_version(t), own_builds(t)
            if own and not newer(str(v['kit_version']), own): continue
            if mine and not m and not {str(b.get('version', '')) for b in v.get('builds') or []} - mine: continue   # nothing the tools lack
            todo.append((t, k, v))
        with ThreadPoolExecutor(4) as pool:   # four at a time; each is placed as it comes, and the builder shows the game right then ("placed" lines)
            signal.pthread_sigmask(signal.SIG_BLOCK, {signal.SIGTERM, signal.SIGINT})   # its threads never take the signal: swap() holds it off in this one
            jobs = {pool.submit(download, t, k, v, revoked): t for t, k, v in todo}
            signal.pthread_sigmask(signal.SIG_UNBLOCK, {signal.SIGTERM, signal.SIGINT})
            for j in as_completed(jobs):
                t = jobs[j]
                try: swap(*j.result()); place(t); changed.append(t)
                except (KitError, OSError) as e:
                    print(f'kits: [RED] {t}: {e}', file=sys.stderr)
                    if isinstance(e, KitError) and e.code == 'net': word = 'offline'
    print(f'kits: {word} {len(set(changed))}')


# ---------------------------------------------------------------- into the tools' games folder
def shader_dirs(kit):
    """The shader tables of a kit (PnkStore.resolveShaderDirs): its game versions share one set, "base" or "base+<folder>" or "standalone:<folder>" """
    if not (kit / 'shaders').is_dir(): return []
    modes = {b.get('shaders') or 'base' for b in (tomllib.loads((kit / 'kit.toml').read_text(encoding='utf-8')).get('builds') or {}).values()} or {'base'}
    mode = modes.pop() if len(modes) == 1 else 'base'
    if mode == 'base': names = ['base']
    elif mode.startswith('base+'): names = ['base', mode[5:]]
    elif mode.startswith('standalone:'): names = [mode[11:]]
    else: raise KitError('bad', f'shader set {mode!r}')
    if not all(re.fullmatch(r'[A-Za-z0-9._-]*[A-Za-z0-9_-]', n) for n in names): raise KitError('bad', f'shader set {mode!r}')
    return [kit / 'shaders' / n for n in names]


def place(tid):
    kit, m = KITS / 'in' / tid, meta_of(tid)
    if m is None: raise KitError('none', f'{tid}: no kit here')
    dest, base, mark = GAMES / tid, GAMES / f'{tid}.pnk-base', GAMES / f'{tid}.pnk'
    tmp, old = GAMES / f'{tid}.pnk.tmp', GAMES / f'{tid}.pnk.bak'
    if old.is_dir() and not dest.exists(): old.rename(dest)   # a run that stopped between its two moves
    own = own_version(tid)
    if own and not newer(str(m.get('version', '')), own):   # an update of the app brought this game, as new as the kit or newer
        print(f'kits: {m.get("name") or tid}: the app has {own} itself'); remove(tid); return True
    try:
        if mark.read_text() == m['sha256'] and dest.is_dir(): return False
    except OSError: pass
    for p in (tmp, old): shutil.rmtree(p, ignore_errors=True)
    if not base.is_dir():   # the tools' own folder, as it is now (empty for a game they do not have); new tools bring games/ without it
        new = GAMES / f'{tid}.pnk-base.tmp'; shutil.rmtree(new, ignore_errors=True)
        if dest.is_dir(): shutil.copytree(dest, new)
        else: new.mkdir(parents=True)
        new.rename(base)
    shutil.copytree(base, tmp)
    for d in shader_dirs(kit):
        if not d.is_dir(): continue
        parts = sorted(p.name for p in d.iterdir() if re.fullmatch(r'shader_map\.part\d+-of-\d+\.tsv', p.name))
        for f in sorted(d.iterdir()):
            if f.is_file() and f.name in SHADER_TABLES: shutil.copyfile(f, tmp / f.name)
        if parts:   # a map too large for one file of a kit, in numbered ones: all of them, or none
            if (d / 'shader_map.tsv').exists(): raise KitError('bad', 'a shader map whole and in parts')
            with open(tmp / 'shader_map.tsv', 'wb') as out:
                for i in range(1, len(parts) + 1): out.write((d / f'shader_map.part{i}-of-{len(parts)}.tsv').read_bytes())
    if (kit / 'seeds').is_dir():
        for f in (kit / 'seeds').iterdir():
            if f.is_file() and f.name in SEEDS: shutil.copyfile(f, tmp / f.name)
    for f in sorted((kit / 'profile').rglob('*.tsv')) + sorted((kit / 'profile' / 'cheats').glob('*.txt')):   # cheats: the text a "cheats" row of game.tsv names
        t = tmp / f.relative_to(kit / 'profile'); t.parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(f, t)
    mark.unlink(missing_ok=True); swap(tmp, dest, old); mark.write_text(m['sha256'])
    print(f'kits: placed {m.get("name") or tid} {m.get("version", "")}', flush=True)
    return True


def remove(tid):
    dest, base, mark = GAMES / tid, GAMES / f'{tid}.pnk-base', GAMES / f'{tid}.pnk'
    if base.is_dir():
        shutil.rmtree(dest, ignore_errors=True)
        if any(base.iterdir()): base.rename(dest)
        else: base.rmdir()
    mark.unlink(missing_ok=True)
    shutil.rmtree(KITS / 'in' / tid, ignore_errors=True)


def check_abi():
    """What this file says of the tools against their own source (run it when the base moves)"""
    t = (REPO / 'crates/android-pack-jni/src/lib.rs').read_text()
    f = set(re.findall(r'"([^"]+)"', re.search(r'const FEATURES[^=]*=\s*&\[(.*?)\]', t, re.S).group(1)))
    lo, hi = (int(re.search(rf'const {n}: u32 = (\d+)', t).group(1)) for n in ('EPOCH_FLOOR', 'EPOCH_CURRENT'))
    java = (REPO / 'app/src/main/java/dev/peanuts/build/PnkStore.java').read_text()
    tables = set(re.findall(r'"([^"]+)"', re.search(r'SHADER_TABLES = new HashSet<>\(Arrays\.asList\((.*?)\)\)', java, re.S).group(1)))
    keys = dict(re.findall(r'^([0-9a-f]{16}) = "([^"]+)"', (REPO / 'app/src/main/assets/pnk-trust/root_keys.toml').read_text(), re.M))
    bad = [n for n, a, b in (('FEATURES', f, FEATURES), ('EPOCH', (lo, hi), (EPOCH_FLOOR, EPOCH_CURRENT)), ('SHADER_TABLES', tables, SHADER_TABLES), ('ROOT_KEYS', keys, ROOT_KEYS)) if a != b]
    print('kits: ' + ('the same as the tools' if not bad else 'other than the tools: ' + ', '.join(bad)))
    return 1 if bad else 0


def main():
    a = sys.argv[1:]
    cmd, rest = (a[0], a[1:]) if a else ('', [])
    try:
        if cmd == 'refresh': refresh(float(rest[1]) if rest[:1] == ['--max-age'] and len(rest) == 2 else 0.0); return 0
        if cmd == 'sync' and all(TID.fullmatch(t.upper()) for t in rest if t != '--offline'):
            sync([t.upper() for t in rest if t != '--offline'], '--offline' in rest); return 0
        if cmd == 'installed': print(''.join(f'{t}\t{meta_of(t).get("version", "")}\n' for t in installed()), end=''); return 0
        if cmd == 'check-abi': return check_abi()
        tids = [t.upper() for t in rest]
        if cmd in ('get', 'remove', 'place') and all(TID.fullmatch(t) for t in tids) and (tids or cmd == 'place'):
            for t in tids or installed(): {'get': get, 'remove': remove, 'place': place}[cmd](t)
            return 0
    except KitError as e:
        print(f'kits: [RED] {e.code}: {e}', file=sys.stderr); return 3
    print(__doc__, file=sys.stderr); return 2


if __name__ == '__main__':
    sys.exit(main())
