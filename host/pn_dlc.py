#!/usr/bin/env python3
# Peanuts Native ARM: a DLC added to an installed game without importing the game again (the builder's Install list: "New DLC").
#   pn_dlc.py add <game folder> --keys <prod.keys> <DLC file>...
# Each DLC file (NSP/XCI/NSZ/XCZ, one or several add-ons in it) is imported on its own into <game>/dlc/addon-<first title ID>.nup (nximport_cli nup: no base game
# needed, the installed game's .nup is not touched), and <game>/dlc/<index>.nup links to it for each add-on in it (index = add-on title ID - game title ID - 0x1000,
# hle_fs.c aoc_dir). run.sh puts those links into DM_AOC_DIR beside the add-ons the game's own .nup holds. <game>/addons.txt gets their title IDs (det_t.dlc_new).
# Errors print [RED] and exit 1.
import os, re, subprocess, sys
from pathlib import Path

ROOT = Path(os.environ.get('PEANUTS_ROOT') or Path(__file__).resolve().parent)
IMPORTER = ROOT / 'peanuts-native/peanuts/.build/nximport/nximport_cli'


def die(m): print(f'[RED] {m}', flush=True); sys.exit(1)
def say(m): print(m, flush=True)


def probe(keys, f):
    """[(title ID, application ID)] of the add-ons in file f"""
    r = subprocess.run([str(IMPORTER), '--keys', keys, 'probe', str(f)], capture_output=True, text=True)
    out = []
    for ln in r.stdout.splitlines():
        m = re.match(r'\s+title ([0-9A-Fa-f]{16})\s+app ([0-9A-Fa-f]{16})\s+kind (\w+)', ln)
        if m and m.group(3).lower() == 'dlc': out.append((m.group(1).upper(), m.group(2).upper()))
    if r.returncode and not out: die(f'{f.name}: the importer could not read it ({(r.stderr or r.stdout).strip().splitlines()[-1:] or "no output"})')
    return out


def main():
    a = sys.argv[1:]
    if len(a) < 4 or a[0] != 'add' or a[2] != '--keys': raise SystemExit('usage: pn_dlc.py add <game folder> --keys <prod.keys> <DLC file>...')
    game, keys, files = Path(a[1]), a[3], [Path(x) for x in a[4:]]
    m = re.search(r'\[([0-9A-Fa-f]{16})\]', game.name)
    if not m: die(f'no title ID in the game folder name {game.name}')
    app = m.group(1).upper()
    if not IMPORTER.is_file(): die(f'no importer at {IMPORTER}: install a game once first (the builder builds it)')
    dlc = game / 'dlc'; dlc.mkdir(exist_ok=True)
    added = []
    for f in files:
        titles = [t for t, o in probe(keys, f) if o == app]
        if not titles: say(f'{f.name}: no add-on of {app} in it: left out'); continue
        nup = dlc / f'addon-{titles[0]}.nup'; tmp = nup.with_name(nup.name + '.tmp')
        say(f'importing {f.name} ({len(titles)} add-on(s): {" ".join(titles)})')
        r = subprocess.run([str(IMPORTER), '--keys', keys, 'nup', str(tmp), app.lower(), str(f)])
        if r.returncode or not tmp.is_file(): tmp.unlink(missing_ok=True); die(f'nup failed (exit code {r.returncode}): {f.name}')
        os.replace(tmp, nup)
        for t in titles:
            idx = int(t, 16) - int(app, 16) - 0x1000
            if not 0 < idx < 0x10000: say(f'{t}: not an add-on index of {app} ({idx}): no link'); continue
            ln = dlc / f'{idx}.nup'
            if ln.is_symlink() or ln.exists(): ln.unlink()
            ln.symlink_to(nup.name)
            say(f'  add-on {t}: index {idx} -> dlc/{nup.name}')
            added.append(t)
    if not added: die('no add-on of this game in the files given')
    af = game / 'addons.txt'
    have = set(af.read_text().split()) if af.is_file() else set()
    af.write_text(''.join(f'{t}\n' for t in sorted(have | set(added))))
    say(f'done: {len(added)} add-on(s) in {dlc}')


if __name__ == '__main__': main()
