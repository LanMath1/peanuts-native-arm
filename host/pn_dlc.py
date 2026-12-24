#!/usr/bin/env python3
# Peanuts Native ARM: the DLC (add-ons) of an installed game, without importing the game again (the builder's Install list: "DLC").
#   pn_dlc.py add <game folder> --keys <prod.keys> <DLC file>...   imports the files, then their shaders (below)
#   pn_dlc.py shaders <game folder>                                only the shaders: after the game itself was built again
#
# add: each file (NSP/XCI/NSZ/XCZ, one or several add-ons in it) goes on its own into <game>/dlc/addon-<title ID>-<id>.nup (nximport_cli nup: no base game needed, the
# installed game's .nup is not touched), and <game>/dlc/<index>.nup links to it for each add-on taken from it (index = add-on title ID - game title ID - 0x1000, hle_fs.c
# aoc_dir). run.sh puts those links into DM_AOC_DIR beside the add-ons the game's own .nup holds. The same add-on in two files: the newest version. <game>/addons.txt gets
# "<title ID> v<version>" at once for each one that went in (nxb.c dlc_have), so a file that fails costs only itself: the others stay, and only it is tried again.
#
# shaders: what add-ons draw with. The game's library was made without them (they came later), or from the profile's tables, which rarely name an add-on's files; the host
# leaves out the draws of a shader it does not have. The add-ons' files are scanned as the packer scans the game's, the shaders the game's library lacks are translated into
# <game>/dlc/pn-shaders/v-<chain>/dmsh_vk.lib ("none": there is none it lacks), one library for them all, and run.sh passes it as DM_VK_SHLIB_MODS (as a mod's own shaders,
# engine/peanuts/mods/mod_shaders.py). for.tsv beside it says of which add-ons it is; nothing is done again while they are the same.
#
# Errors print [RED]; exit 1 when a file did not go in (a failure of the shaders alone is told, and does not fail the import).
import hashlib, os, re, shutil, subprocess, sys
from pathlib import Path

import pn_mods as M   # the tools' folders, their programs on PATH, the game's pack

ROOT, REPO = M.ROOT, M.REPO
IMPORTER = REPO / '.build/nximport/nximport_cli'
TITLE = re.compile(r'\s+title ([0-9A-Fa-f]{16})\s+app ([0-9A-Fa-f]{16})\s+kind (\w+)(?:\s+version (\d+))?')
SIZE = re.compile(r'\s+size ([0-9A-Fa-f]{16})\s+(\d+)')


def say(m): print(m, flush=True)
def die(m): say(f'[RED] DLC: {m}'); sys.exit(1)   # the builder reads it (ui.c err_plain): what stopped, then " | " and the file
def gb(n): return f'{n / 1e9:.1f} GB' if n >= 1e8 else f'{n / 1e6:.0f} MB'


def game_id(game):
    """The game's title ID: its folder's name, else its .nup's (a folder the player renamed)"""
    for n in [game.name] + sorted(f.name for f in game.glob('*.nup')):
        if m := re.search(r'\[([0-9A-Fa-f]{16})\]', n): return m[1].upper()
    die(f'{game}: no title ID in the name of the folder or of its .nup')


def importer():
    """The importer; built here when these tools came without one (a game's first installation builds it too)"""
    if not IMPORTER.is_file():
        say('the importer is not there: building it (about a minute, once)')
        r = subprocess.run([str(M.PY), '-c', 'import sys, types; sys.path.insert(0, sys.argv[1]); import peanuts_build as b; b.find_importer(types.SimpleNamespace(importer=None))', str(REPO / 'scripts')])
        if r.returncode or not IMPORTER.is_file(): die('the importer build failed (see above)')
    return str(IMPORTER)


def probe(exe, keys, files, app):
    """{file: {title ID: version}} of the add-ons of app in each file, and {file: what they take}; a file that cannot be read is told and left out"""
    out, size, cur = {f: {} for f in files}, {}, None
    r = subprocess.run([exe, '--keys', keys, 'probe', *map(str, files)], capture_output=True, text=True)
    for ln in r.stdout.splitlines():
        if ln[:1] != ' ':
            cur = next((f for f in files if ln.startswith(f'{f}  (')), None)
        elif cur and (m := TITLE.match(ln)):
            if m[3].lower() == 'dlc' and m[2].upper() == app: out[cur][m[1].upper()] = int(m[4] or 0)
        elif cur and (m := SIZE.match(ln)) and m[1].upper() in out[cur]: size[cur] = size.get(cur, 0) + int(m[2])
    err = [l for l in r.stderr.splitlines() if l.strip()]
    if r.returncode and not any(out.values()): die(f'the importer could not read the files ({err[-1] if err else "no output"})')
    for f in files:
        if not out[f]: say(f'{f.name}: ' + next((l.split(': ', 1)[-1] for l in err if l.startswith(str(f))), f'no add-on of {app} in it') + ': left out')
    return {f: t for f, t in out.items() if t}, size


def recorded(game):
    """{title ID: version} of <game>/addons.txt (-1: a line without a version, from before they were kept)"""
    f = game / 'addons.txt'; have = {}
    for ln in f.read_text().splitlines() if f.is_file() else []:
        c = ln.split()
        if c and re.fullmatch(r'[0-9A-Fa-f]{16}', c[0]): have[c[0].upper()] = int(c[1][1:]) if len(c) > 1 and re.fullmatch(r'v\d+', c[1]) else -1
    return have


def record(game, have):
    tmp = game / 'addons.txt.tmp'
    tmp.write_text(''.join(t + (f' v{v}' if v >= 0 else '') + '\n' for t, v in sorted(have.items()))); os.replace(tmp, game / 'addons.txt')


def run_nup(argv):
    """The importer, its output passed on as it comes (the builder's bar reads the progress); -> its exit code and its last line that is not progress (the reason of a failure)"""
    p = subprocess.Popen(argv, stdout=subprocess.PIPE, stderr=subprocess.STDOUT); tail = b''
    while b := p.stdout.read1(65536): sys.stdout.buffer.write(b); sys.stdout.buffer.flush(); tail = (tail + b)[-4000:]
    lines = [l.strip() for l in re.split(r'[\r\n]+', tail.decode('utf-8', 'replace')) if l.strip() and not re.match(r'\s*\[ *[\d.]+s\]', l)]
    return p.wait(), lines[-1] if lines else ''


def link(name, to):
    """<index>.nup -> the .nup in the same folder; on a card without links (exFAT) a copy"""
    if name.is_symlink() or name.exists(): name.unlink()
    try: name.symlink_to(to.name)
    except OSError: shutil.copyfile(to, name)


def cmd_add(game, keys, files):
    app = game_id(game); exe = importer()
    if missing := [f for f in files if not f.is_file()]: say(f'{missing[0]}: no such file')
    files = [f for f in files if f.is_file()]
    found, size = probe(exe, keys, files, app) if files else ({}, {})
    if not found: die('no add-on of this game in the files given')
    # each add-on from the file with its newest version; a file none is taken from is not imported
    best = {}
    for f, ts in found.items():
        for t, v in ts.items():
            if t not in best or v > best[t][0]: best[t] = (v, f)
    have = recorded(game)
    todo = [f for f in found if any(best[t][1] == f and v > have.get(t, -2) for t, v in found[f].items())]
    dlc = game / 'dlc'; dlc.mkdir(exist_ok=True)
    need, free = sum(size.get(f, 0) for f in todo), shutil.disk_usage(dlc).free
    if need and free < need + (100 << 20): die(f'not enough room for the DLC: it needs {gb(need)}, {gb(free)} are free on that disk')
    done, bad = 0, []
    for n, f in enumerate(todo, 1):
        ts = found[f]; first = sorted(ts)[0]
        nup = dlc / f'addon-{first}-{hashlib.sha1(repr(sorted(ts.items())).encode()).hexdigest()[:8]}.nup'; tmp = nup.with_name(nup.name + '.tmp')
        say(f'importing into {nup.name}: {f.name} ({n} of {len(todo)}, {len(ts)} add-on(s))')
        rc, why = run_nup([exe, '--keys', keys, 'nup', str(tmp), app.lower(), str(f)])
        if not rc and tmp.is_file():
            v = subprocess.run([exe, 'verify', str(tmp)], capture_output=True, text=True); last = (v.stdout.strip().splitlines() or [''])[-1]
            if v.returncode or 'ok,' not in last: rc, why = 1, f'the check of the copy failed: {last or "no output"}'
        if rc or not tmp.is_file():
            tmp.unlink(missing_ok=True); bad.append(f'{f.name}: {why}'); say(f'{f.name}: did not go in ({why}, exit code {rc})'); continue
        os.replace(tmp, nup)
        for t, v in sorted(ts.items()):
            idx = int(t, 16) - int(app, 16) - 0x1000
            if best[t][1] != f: continue   # a newer one is in another file
            if not 0 < idx < 0x10000: say(f'{t}: not an add-on index of {app} ({idx}): no link'); continue
            link(dlc / f'{idx}.nup', nup); have[t] = v; done += 1
            say(f'  add-on {t} v{v}: index {idx} -> dlc/{nup.name}')
        record(game, have)
    kept = {os.readlink(l) for l in dlc.iterdir() if l.is_symlink()}   # what an older version was in, once nothing links to it
    for f in dlc.glob('addon-*.nup'):
        if f.name not in kept: f.unlink()
    if done:
        try: shaders(game, app)
        except (Exception, SystemExit) as e: say(f'the DLC\'s shaders were not made: {e}')   # the DLC is in all the same
    say(f'done: {done} add-on(s) in {dlc}')
    if bad: die(('some files did not go in, the others did' if len(todo) > len(bad) else 'the files did not go in') + f' ({len(bad)} of {len(todo)}) | {bad[0]}')


def addons(game, app):
    """[(index, .nup, title ID)] the game runs with: the add-ons in its own .nup (the pack's aoc rows), then those in dlc/, which win"""
    out = {}
    try: rows = M.pack_rows(M.pack_of(game, app))
    except SystemExit: rows = {}
    for r in rows.get('aoc', []):
        c = r.split('\t')
        if len(c) > 1 and c[0].isdigit() and ':addon/' in c[1]:
            p, sel = c[1].split(':addon/', 1)
            if (game / p).is_file(): out[int(c[0])] = (game / p, sel.split('/')[0])
    for f in (game / 'dlc').glob('*.nup') if (game / 'dlc').is_dir() else []:
        if f.stem.isdigit() and f.is_file(): out[int(f.stem)] = (f.resolve(), f'{int(app, 16) + 0x1000 + int(f.stem):016X}')
    return [(i, *out[i]) for i in sorted(out)], rows


SCAN = r'''
# the add-ons' files scanned as shader_split.py scans the game's; argv: repo, out folder, game library, work folder, main or -, base RomFS or -, <index>=<root>...
import os, shutil, sys
from pathlib import Path
repo, out, game_lib, work, main, base, roots = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4]), sys.argv[5], sys.argv[6], [a.split('=', 1) for a in sys.argv[7:]]
sys.path[:0] = [str(repo / 'packer'), str(repo / 'engine/peanuts/mods')]
import mod_shaders as T
import shader_split as S

def scan(split):
    os.environ['DM_SPLIT_SELECTED'] = '0'; os.environ['PN_REUSE'] = '0'
    files = []
    for i, r in roots:
        files += sorted(((S.os.path.join(dp, f), f'aoc/{i}/' + S.posix_rel(S.os.path.join(dp, f), r)) for dp, _, fs in S.os.walk(r) for f in fs), key=lambda t: t[1])
    print(f'stage: looking for shaders in the DLC ({len(files):,} files)', flush=True)
    common, mains = None, []
    if main != '-':
        try:
            import unityfs
            mains = [main]; os.environ['DM_SPLIT_MAINS'] = main; common = unityfs.common_strings(S.nso_image(main))   # Unity's type names, which the game's own code holds
        except ValueError: pass   # not a Unity game
        except Exception as e: print(f'the game\'s code could not be read for the scan ({e}): without it', flush=True)
    zd = {}
    for r in ([base] if base != '-' else []) + [r for _, r in roots]:
        try: zd.update(S.zs_dicts(r))
        except Exception as e: print(f'{r}: its zstd dictionaries could not be read ({e})', flush=True)
    big, todo = S.scan_jobs(files, mains=mains)
    t = S.split_tables([], big, todo, [], int(os.environ.get('J', '4')), common, zd, None)
    S.write_outputs(t, os.path.join(split, 'pkg'), *(os.path.join(split, n) for n in T.TABLES))
    return len(files)

def run():
    sys.path.insert(0, str(repo / 'games')); import game
    g = game.load(); lib = out / ('v-' + T.chain_version()); lib.mkdir(parents=True, exist_ok=True); split = work / 'split'
    n = scan(str(split)); found = T.map_keys(split / 'shader_map.tsv') if (split / 'shader_map.tsv').is_file() else {}
    have = T.library_keys(game_lib); new = sorted(k for k in found if k not in have)
    print(f'DLC shaders: {len(found):,} in {n:,} files, {len(found) - len(new):,} of them in the game\'s library, {len(new):,} to translate', flush=True)
    if not new: (lib / T.NONE).write_text('the DLC\'s files hold no shader the game\'s library lacks\n'); return 0
    prof = T.profile_copy(g.dir, str(split), work / 'profile' / g.id)
    return T.run_build(['--target', 'vulkan', str(split / 'pkg'), str(out)] + new,
                       {'DM_GAME': str(prof), 'DMSH_VK_RESULTS': str(work / 'results'), 'DMSH_VK_DELTA_FROM': '', 'DMSH_VK_ABSENT_FILE': ''})
if __name__ == '__main__': sys.exit(run())
'''


def shaders(game, app):
    """dlc/pn-shaders/v-<chain>/ for the add-ons there are now. A failure is told and marked, and never stops the DLC: only what those shaders draw is missing"""
    ads, rows = addons(game, app)
    if not ads: return
    ch = M.chain(); out = game / 'dlc' / 'pn-shaders'; d = out / f'v-{ch}'
    want = ''.join(f'{i}\t{t}\t{n.name}\t{n.stat().st_size}\n' for i, n, t in ads)
    if (d / 'for.tsv').is_file() and (d / 'for.tsv').read_text() == want and any((d / n).is_file() for n in ('dmsh_vk.lib', 'none', 'failed')): say('the DLC\'s shaders are ready'); return
    if not rows: say('the game is not built: its DLC\'s shaders are made when it is'); return
    pack = M.pack_of(game, app); lib = pack / 'shaders' / f'v-{ch}' / 'dmsh_vk.lib'
    if not lib.is_file():
        say('the game\'s own shader library is of other tools: the DLC\'s shaders are made when the game is updated'); return
    rom = (rows.get('romfs') or ['-'])[0].split('\t')[0]; base = str(game / rom) if rom != '-' else '-'
    main = re.sub(r'/romfs$', '/exefs/main', base) if base.endswith('/romfs') else '-'
    shutil.rmtree(d, ignore_errors=True); d.mkdir(parents=True)
    work = Path(os.environ.get('XDG_CACHE_HOME') or Path.home() / '.cache') / 'peanuts/dlc-shaders' / app; shutil.rmtree(work, ignore_errors=True); work.mkdir(parents=True)
    env = dict(os.environ, DM_GAME=app, J=str(os.cpu_count() or 4), PYTHONUNBUFFERED='1', PYTHONUTF8='1', DMSH_VK_ZSTD_LEVEL='3', **M.translator_env())
    script = work / 'scan_dlc.py'; script.write_text(SCAN)   # a file: the scan's workers start from it again
    say('stage: looking for shaders in the DLC')
    rc = subprocess.run([str(M.PY), str(script), str(REPO), str(out), str(lib), str(work), main, base, *[f'{i}={n}:addon/{t}/romfs' for i, n, t in ads]], env=env).returncode
    shutil.rmtree(work, ignore_errors=True)
    ok = not rc and ((d / 'dmsh_vk.lib').is_file() or (d / 'none').is_file())
    if not ok: (d / 'failed').write_text(f'{rc}\n'); say(f'the DLC\'s shaders could not be made (exit code {rc}): the DLC is in, but some of what it adds may not be drawn')
    for f in d.iterdir():
        if f.name not in ('dmsh_vk.lib', 'none', 'failed'): f.unlink()   # the build's own records: this library is made whole each time
    (d / 'for.tsv').write_text(want)
    for o in out.glob('v-*'):
        if o.name != d.name: shutil.rmtree(o, ignore_errors=True)   # an older tools version's
    if ok: say('the DLC\'s own shaders are ready' if (d / 'dmsh_vk.lib').is_file() else 'the DLC needs no shader the game lacks')


def main():
    a = sys.argv[1:]
    if len(a) >= 5 and a[0] == 'add' and a[2] == '--keys': cmd_add(Path(a[1]).resolve(), a[3], [Path(x) for x in a[4:]])
    elif len(a) == 2 and a[0] == 'shaders': g = Path(a[1]).resolve(); shaders(g, game_id(g))
    else: raise SystemExit('usage: pn_dlc.py add <game folder> --keys <prod.keys> <DLC file>... | shaders <game folder>')


if __name__ == '__main__': main()
