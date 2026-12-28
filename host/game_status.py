#!/usr/bin/env python3
"""What of an installed game is older than the tools it would be built with now, and the quick fixes.

  game_status.py stamp-generic              the generic host's stamp: the same without a game's profile (build_host.sh compiles it again when it changes)
  game_status.py stamp <titleID>            the host stamp: what a game's nxhost is compiled from (the host sources, the profile, the scripts);
                                            build_host.sh writes it beside the binary as <out>.stamp
  game_status.py check <builds dir> [--fix] one line per game folder: <folder>\\t<titleID>\\t<parts>\\t<details>, parts a comma list of what is out of date
                                            ("ok" when nothing is):
    host     the folder's nxhost was built from other sources or another profile (no stamp: built before stamps), or its thread slot offset is not the pack's
             (it would refuse the pack: exit 78). The builder rebuilds the host (1-2 minutes)
    code     a module's rewrite key is not the current rewriter's (pack_android.rewrite_keys, the Android app's PackCheck rule): the game is built again
             (the shader library cache is kept)
    shaders  the pack's shader library is of another translator chain or of other profile inputs: the game is built again (the long step)
    tsv      the pack's copy of game.tsv is not the profile's (the in-game menu and the host read it for the game's options)
    pairs    the pack's kit/pairs.bin is not the profile's program list (the preparing step)
  --fix copies game.tsv and writes kit/pairs.bin where only those are out of date and the code is current (they are quick and change nothing else).

The tools are the builder's: <root>/peanuts-native (PEANUTS_ROOT or the folders above this script, as host/paths.sh finds them)."""
import hashlib
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def find_root():
    r = os.environ.get('PEANUTS_ROOT')
    if r and (Path(r) / 'peanuts-native').is_dir(): return Path(r)
    for d in [HERE] + list(HERE.parents)[:4]:
        if (d / 'peanuts-native/scripts/peanuts_build.py').is_file(): return d
        if (d / 'builder/peanuts-native/scripts/peanuts_build.py').is_file(): return d / 'builder'
    return Path(os.environ.get('XDG_DATA_HOME', Path.home() / '.local/share')) / 'peanuts'


ROOT = find_root()
REPO = ROOT / 'peanuts-native'
HOST_SRC = ('engine/host', 'engine/gfx', 'engine/peanuts')
HOST_EXT = {'.c', '.h', '.S', '.inc', '.py'}


def large_tables(prof):
    """The game's large tables that are not in its profile folder (games/game.py table_path: kits/tables names them, the store has them), as [(name in the
    folder, file)]: the tools package carries them in the folder, a checkout does not, and both must give the same stamp"""
    if str(REPO / 'games') not in sys.path: sys.path.insert(0, str(REPO / 'games'))
    import game
    out = []
    for name in getattr(game, 'LARGE_TABLES', ()):
        p = game.table_path(prof, name)
        if p.parent != prof and p.is_file(): out.append((f'games/{prof.name}/{name}', p))
    return out


def host_stamp(tid):
    """16 hex digits over every host source file (by path and bytes), the game's profile folder, game.py and the build scripts; tid None: the generic host's
    (build_host.sh, <port>/generic/nxhost.stamp), the same without any game's profile"""
    h = hashlib.sha256()
    files, large = [], []
    for top in HOST_SRC:
        for p in (REPO / top).rglob('*'):
            if p.is_file() and p.suffix in HOST_EXT and '/tests/' not in p.as_posix() and '__pycache__' not in p.parts: files.append(p)
    if tid:
        prof = REPO / 'games' / tid
        files += [p for p in prof.rglob('*') if p.is_file() and '__pycache__' not in p.parts] if prof.is_dir() else []
        large = large_tables(prof)
    files += [REPO / 'games/game.py', HERE / 'link7.sh', HERE / 'build_host.sh']
    # in the order of their names as hashed (not of their paths): the scripts sit beside the repo in the tools (<root>/link7.sh) and elsewhere in a
    # checkout (host/link7.sh), and the same files must give the same stamp in both (the generic host the tools package carries is current there)
    named = sorted([(p.relative_to(REPO).as_posix() if REPO in p.parents else p.name, p) for p in set(files)] + large)
    for rel, p in named:
        try: b = p.read_bytes()
        except OSError: continue
        h.update(rel.encode() + b'\0' + hashlib.sha256(b).digest())
    return h.hexdigest()[:16]


def load_tools():
    sys.path[:0] = [str(REPO / 'scripts'), str(REPO / 'games'), str(REPO / 'packer'), str(REPO / 'scripts')]
    import pack_android, game, peanuts_build   # noqa: E401
    return pack_android, game, peanuts_build


def find_pack(folder):
    for d in sorted(folder.glob('*-work/android-pack')):
        if d.is_dir(): return d
    return None


def slot_of_host(host):
    try: return subprocess.run([str(host), '--slot-tls-neg'], capture_output=True, text=True, timeout=20).stdout.strip()
    except (OSError, subprocess.SubprocessError): return ''


_GSLOT = []
def generic_slot():
    """The thread slot offset of the generic host (build_host.sh, <port>/generic/nxhost) when it is built from these sources; '' otherwise"""
    if not _GSLOT:
        g = ROOT / 'peanuts-port' / 'generic' / 'nxhost'; st = g.with_name('nxhost.stamp')
        ok = g.is_file() and st.is_file() and st.read_text().strip() == host_stamp(None)
        _GSLOT.append(slot_of_host(g) if ok else '')
    return _GSLOT[0]


def check(builds, fix):
    pa, game, pb = load_tools()
    chain = pa.vk_chain()
    stamps = {}
    for folder in sorted(p for p in Path(builds).iterdir() if p.is_dir() and not p.name.startswith('.')):
        pack = find_pack(folder)
        if pack is None: continue
        tid = (pa.pack_title(pack) if hasattr(pa, 'pack_title') else None) or pb.pack_title(pack) or ''
        parts, det = [], []
        try: g = game.load(tid)
        except (Exception, SystemExit) as e:   # no profile in these tools (game.load ends the script: one such game left every other unchecked)
            print(f'{folder.name}\t{tid}\tnoprofile\t{type(e).__name__}', flush=True); continue
        # host
        host = folder / 'nxhost'
        if not host.is_file(): parts.append('host'); det.append('no nxhost')
        else:
            if tid not in stamps: stamps[tid] = host_stamp(tid)
            st = (folder / 'nxhost.stamp')
            have = st.read_text().strip() if st.is_file() else ''
            want_slot = (pack / 'slot_tls_neg').read_text().strip() if (pack / 'slot_tls_neg').is_file() else ''
            if want_slot and slot_of_host(host) != want_slot:
                # a host built from the current tools that still differs: the pack was rewritten for another host (Peanuts Native 0.2.0 moved the thread
                # slots from 0xe48 to 0x18): only a new rewrite fixes it (code), a host rebuild would not
                if have == stamps[tid]: parts.append('code'); det.append('pack rewritten for another thread slot')
                else: parts.append('host'); det.append('slot differs from the pack')
            elif have != stamps[tid]:
                parts.append('host'); det.append('no stamp' if not have else 'sources or profile changed')
                # the generic host runs this pack (the same thread slot offset): the builder copies it in on its own, a second's work. A pack of other tools
                # (another offset) waits for the game's whole update instead: the new host would not run it
                if want_slot and generic_slot() == want_slot: det.append('updates on its own')
        # code: the rewriter's files and this game's patches.py as the pack recorded them (build_src.sha256) against the tools' (a file with an equivalent
        # earlier version in packer/rewriter_equiv counts as the same, as pack_android.rewrite_keys does), and the build rows the rewrite read
        code_ok, first_ok = 'code' not in parts, True
        if not code_ok: parts.remove('code')   # added again below, once
        rec = {}
        bs = pack / 'build_src.sha256'
        for row in (bs.read_text().splitlines() if bs.is_file() else []):
            h, _, name = row.partition('  ')
            if name: rec[name.strip()] = h.strip()
        if not rec: code_ok = False; det.append('no build_src.sha256')
        else:
            equiv = {}
            for e in sorted((REPO / 'packer/rewriter_equiv').glob('*.*')) if (REPO / 'packer/rewriter_equiv').is_dir() else []:
                equiv.setdefault(e.name.rsplit('.', 1)[0], set()).add(hashlib.sha256(e.read_bytes()).hexdigest())
            for f in pa.REWRITER:
                cur = REPO / 'packer' / f
                now = hashlib.sha256(cur.read_bytes()).hexdigest() if cur.is_file() else ''
                if f not in rec: continue   # a file the record does not list (build_src.sha256 holds its own list): nothing to compare
                was = rec[f]
                if was != now:
                    if was and was in equiv.get(f, ()): first_ok = False
                    else: code_ok = False; det.append(f'{f} changed')
            pp = g.dir / 'patches.py'; name = f'../games/{tid}/patches.py'
            now = hashlib.sha256(pp.read_bytes()).hexdigest() if pp.is_file() else ''
            if rec.get(name, '') != now: code_ok = False; det.append('patches.py changed')
            pg = pack / 'game.tsv'
            if pg.is_file() and pa.build_rows(pg.read_bytes()) != pa.build_rows((g.dir / 'game.tsv').read_bytes()): code_ok = False; det.append('build rows changed')
        if not code_ok: parts.append('code')
        # shaders
        libs = sorted((pack / 'shaders').glob('v-*')) if (pack / 'shaders').is_dir() else []
        if not libs: parts.append('shaders'); det.append('no library')
        elif libs[-1].name != f'v-{chain}': parts.append('shaders'); det.append(f'library {libs[-1].name}, tools v-{chain}')
        elif not pa.library_current(libs[-1], g): parts.append('shaders'); det.append('profile shader inputs changed')
        # the pack's copies of the profile
        gt = (g.dir / 'game.tsv').read_bytes()
        tsv_stale = not (pack / 'game.tsv').is_file() or (pack / 'game.tsv').read_bytes() != gt
        pairs = pb.pairs_bytes(g.dir)
        pf = pack / 'kit' / 'pairs.bin'
        pairs_stale = not pf.is_file() or pf.read_bytes() != pairs
        if fix and code_ok and first_ok:
            if tsv_stale: (pack / 'game.tsv').write_bytes(gt); tsv_stale = False; det.append('game.tsv updated')
            if pairs_stale: pf.parent.mkdir(exist_ok=True); pf.write_bytes(pairs); pairs_stale = False; det.append('pairs.bin updated')
        if tsv_stale: parts.append('tsv')
        if pairs_stale: parts.append('pairs')
        print(f'{folder.name}\t{tid}\t{",".join(parts) or "ok"}\t{"; ".join(det)}', flush=True)


def main():
    a = sys.argv[1:]
    if len(a) == 2 and a[0] == 'stamp': print(host_stamp(a[1].upper())); return 0
    if a == ['stamp-generic']: print(host_stamp(None)); return 0
    if len(a) >= 2 and a[0] == 'check': check(a[1], '--fix' in a[2:]); return 0
    print(__doc__, file=sys.stderr); return 2


if __name__ == '__main__':
    sys.exit(main())
