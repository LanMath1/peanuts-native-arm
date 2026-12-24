#!/usr/bin/env python3
# Peanuts Native ARM: the two parts of a game's mods that need work before a start (the builder's Mods & cheats runs this; the RomFS files of the mods are read
# live by the host, DM_ROMFS_OVERLAY, and need nothing).
#
#   pn_mods.py shaders <game folder>   the shaders the mods' files bring that the game's library lacks: engine/peanuts/mods/mod_shaders.py once per mod and
#                                      library version, into <mod>/pn-shaders/v-<chain>/ (dmsh_vk.lib, or "none"); the builder passes them as DM_VK_SHLIB_MODS
#   pn_mods.py build <game folder>     the game built with the code of the mods that are on (exefs/ modules, exefs_patches/ IPS/IPS32/pchtxt sets, Skyline NROs):
#                                      a pack of its own, <titleID>-work/android-pack-mods, beside the normal one, which stays; run.sh takes it when game.env
#                                      has NXB_MOD_PACK=1. Its shaders are the normal pack's (a link): code mods change no shader
#   pn_mods.py status <game folder>    what each mod has and whether the build with mods is current
#   pn_mods.py port <game folder>      a mod that one of the game's mod ports knows (games/<titleID>/mod_ports/*.tsv: CTGP Deluxe on Mario Kart 8 Deluxe) converted
#                                      in place as the Android app installs it (dev.peanuts.mods.ModPort / PortInstall, run with a Java 17+: port/PnPort.java)
#   pn_mods.py precompile <dir>        the mod port's Java classes into <dir>/<hash> (make_appimage: the AppImage then needs only its Java runtime)
#   pn_mods.py gamefile <game> <path>  one file of the game's RomFS to standard output (the port reads the game's own files with it)
#
# The rules are the Android app's (dev.peanuts.build.ModBuild, dev.peanuts.mods.ModStore / ModShaders): mods in mods/enabled.txt order, the first one on wins a
# module (as it wins a file); a module a mod adds goes where the console loads it; at most 8 modules (the generic host's slots).
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(os.environ.get('PEANUTS_ROOT') or Path(__file__).resolve().parent)
REPO = ROOT / 'peanuts-native'
PY = ROOT / 'peanuts-port/env/bin/python'
if not PY.exists(): PY = Path(sys.executable)
# the toolchain's programs (dotnet for the shader translator, cmake) as the builder's build_env puts them on PATH, so a run from a shell finds them too
_port = ROOT / 'peanuts-port'
_dirs = [_port / d for d in ('bin', 'cmake/bin', 'dotnet', 'env/bin')] + [Path(os.environ.get('DOTNET_ROOT') or Path.home() / '.dotnet')]   # a dotnet outside the toolchain too (nxb g_dotnet)
os.environ['PATH'] = os.pathsep.join([str(d) for d in _dirs if d.is_dir()] + [os.environ.get('PATH', '')])
KNOWN = ['main', 'rtld', 'sdk'] + [f'subsdk{i}' for i in range(10)]
CONSOLE_ORDER = ['rtld', 'main'] + [f'subsdk{i}' for i in range(10)] + ['sdk']
CAP = 8
MOD_PACK = 'android-pack-mods'


def say(s): print(s, flush=True)


def tid_of(game):
    m = re.search(r'\[([0-9A-Fa-f]{16})\]', game.name)
    if not m: raise SystemExit(f'[RED] {game}: no [title ID] in the folder name')
    return m[1].upper()


def pack_of(game, tid):
    p = game / f'{tid}-work' / 'android-pack'
    if (p / 'pack.tsv').is_file(): return p
    for w in sorted(game.glob('*-work')):
        if (w / 'android-pack' / 'pack.tsv').is_file(): return w / 'android-pack'
    raise SystemExit(f'[RED] {game}: the game is not built (no <title ID>-work/android-pack/pack.tsv)')


def pack_rows(pack):
    rows = {}
    for ln in (pack / 'pack.tsv').read_text(encoding='utf-8', errors='replace').splitlines():
        k, _, v = ln.partition('\t')
        rows.setdefault(k, []).append(v)
    return rows


def first_dir(base, cands, tid):
    for c in cands:
        p = base / c.replace('%s', tid)
        if p.is_dir(): return p
    return None


class Mod:
    def __init__(self, game, tid, name):
        self.name, self.dir = name, game / 'mods' / name
        self.tid = tid
        self.romfs = first_dir(self.dir, ['romfs', 'atmosphere/contents/%s/romfs', 'contents/%s/romfs', '%s/romfs'], tid)
        self.exefs = first_dir(self.dir, ['exefs', 'atmosphere/contents/%s/exefs', 'contents/%s/exefs', '%s/exefs'], tid)
        self.patches = first_dir(self.dir, ['exefs_patches', 'atmosphere/exefs_patches'], tid)
        self.nros = []
        if self.romfs and (self.romfs / 'skyline/plugins').is_dir():
            self.nros = sorted(p for p in (self.romfs / 'skyline/plugins').iterdir() if p.suffix.lower() == '.nro')

    def port(self):
        """The game's mod port that knows this mod and has not converted it yet (its stem), else '': the builder's test (ui.c mods_load)"""
        if (self.dir / '.port' / 'port.tsv').is_file(): return ''
        for pf in sorted((REPO / 'games' / self.tid / 'mod_ports').glob('*.tsv')):
            ms = [ln.split('\t', 1)[1].strip() for ln in pf.read_text(encoding='utf-8').splitlines() if ln.startswith('match\t')]
            if ms and all((self.dir / x).exists() for x in ms): return pf.stem
        return ''

    def code(self):
        # the same test as the builder's (ui.c mods_load): one of these folders is there
        return bool(self.exefs or self.patches or (self.romfs and (self.romfs / 'skyline/plugins').is_dir()))


def enabled(game, tid):
    f = game / 'mods' / 'enabled.txt'
    if not f.is_file(): return []
    out = []
    for ln in f.read_text(encoding='utf-8', errors='replace').splitlines():
        ln = ln.strip()
        if ln and (game / 'mods' / ln).is_dir(): out.append(Mod(game, tid, ln))
    return out


def is_patch(n): return n.lower().endswith(('.ips', '.ips32', '.pchtxt'))


def compose(profile, mods):
    """ModBuild.compose: (modules, {module: its file}, [patch set folders], [nros]) or SystemExit with the reason"""
    modules, source, sets, nros = list(profile), {}, [], []
    for m in mods:
        if m.patches:
            sets += sorted(p for p in m.patches.iterdir() if p.is_dir())
            if any(is_patch(p.name) for p in m.patches.iterdir() if p.is_file()): sets.append(m.patches)   # loose files in exefs_patches/
        if m.exefs:
            names = sorted(p.name for p in m.exefs.iterdir())
            if any(is_patch(n) for n in names): sets.append(m.exefs)   # exefs/<build id>.ips: the emulators' layout
            for n in names:
                if n not in KNOWN or n in source: continue
                if n not in modules:
                    rank = CONSOLE_ORDER.index(n)
                    at = next((i for i, x in enumerate(modules) if (CONSOLE_ORDER.index(x) if x in CONSOLE_ORDER else 99) > rank), len(modules))
                    modules.insert(at, n)
                source[n] = m.exefs / n
        nros += m.nros
    if len(modules) > CAP:
        raise SystemExit(f'[RED] the mods that are on add too many parts of the game\'s code: {len(modules)} ({" ".join(modules)}), the host loads at most {CAP}. Turn a mod off.')
    return modules, source, sets, nros


def signature(mods, pack):
    """What the build with mods was made from: the code mods on, in order, and the normal pack's main key (it moves when the game or the tools change).
    The builder (ui.c mods_sig) writes the same text to compare"""
    key = (pack / 'main.android.key').read_text(errors='replace').strip() if (pack / 'main.android.key').is_file() else ''
    return ''.join(f'{m.name}\n' for m in mods if m.code() and not m.port()) + f'key={key}\n'


def chain():
    m = re.search(r'#define DMSH_VK_CHAIN "([0-9a-f]+)"', (REPO / 'engine/gfx/nvn/dmsh_chain_vk.h').read_text(encoding='utf-8'))
    return m[1] if m else ''


def keys_file():
    ini = ROOT / 'nxb.ini'
    if ini.is_file():
        for ln in ini.read_text(errors='replace').splitlines():
            if ln.startswith('keys='): return ln[5:].strip()
    return os.environ.get('NX_KEYS', str(Path.home() / '.switch/prod.keys'))


def run(argv, env):
    say('+ ' + ' '.join(str(a) for a in argv))
    return subprocess.call([str(a) for a in argv], env=env, cwd=str(REPO))


def cmd_build(game):
    tid = tid_of(game); pack = pack_of(game, tid); rows = pack_rows(pack)
    mods = [m for m in enabled(game, tid) if m.code() and not m.port()]   # a mod its port converts loses its code (pn_mods.py port)
    out = pack.parent / MOD_PACK
    if not mods:
        if out.exists(): shutil.rmtree(out)
        say('mods: no mod that is on has code: the game starts with its own'); return 0
    profile = (rows.get('modules') or ['main'])[0].split()
    modules, source, sets, nros = compose(profile, mods)
    say(f'mods: code of {", ".join(m.name for m in mods)}: modules {" ".join(modules)}' + (f', {len(sets)} patch set(s)' if sets else '') + (f', {len(nros)} plugin(s)' if nros else ''))
    nup = sorted(game.glob('*.nup'))
    if not nup: raise SystemExit(f'[RED] {game}: no .nup in the folder (the build with mods starts from the game file)')
    host = game / 'nxhost'
    k = subprocess.run([str(host), '--slot-tls-neg'], capture_output=True, text=True).stdout.strip() if host.is_file() else ''
    if not k.startswith('0x'): raise SystemExit('[RED] the game\'s nxhost did not tell its thread slot offset: update the game first')
    env = dict(os.environ, DM_SLOT_TLS_NEG=k, DM_PATCH_TARGET='linux', NX_KEYS=keys_file(), PYTHONUNBUFFERED='1', PYTHONUTF8='1',
               PN_REUSE_DIR=str(Path(os.environ.get('XDG_CACHE_HOME') or Path.home() / '.cache') / 'peanuts/reuse' / f'{tid}-mods'))
    Path(env['PN_REUSE_DIR']).mkdir(parents=True, exist_ok=True)
    tmp = pack.parent / (MOD_PACK + '.new')
    if tmp.exists(): shutil.rmtree(tmp)
    extra = ['--out', tmp, '--no-shaders', '--modules', ','.join(modules)]
    for n in modules:
        if n in source: extra += ['--mod-exefs', f'{n}={source[n]}']
        for s in sets: extra += ['--mod-patches', f'{n}={s}']
    for n in nros: extra += ['--mod-nro', n]
    rc = run([PY, REPO / 'scripts/peanuts_build.py', nup[0], '--keys', env['NX_KEYS'], '--any-version', '--'] + extra, env)
    if rc or not (tmp / 'pack.tsv').is_file():
        say(f'[RED] the build with mods failed ({rc}): the game starts with its own code'); return rc or 1
    (tmp / 'slot_tls_neg').write_text(k + '\n')
    sh = tmp / 'shaders'
    if sh.is_symlink() or sh.is_file(): sh.unlink()
    elif sh.is_dir(): shutil.rmtree(sh)
    sh.symlink_to('../android-pack/shaders')   # the normal pack's library: code mods change no shader
    (tmp / 'mods.sig').write_text(signature(mods, pack))
    if out.exists(): shutil.rmtree(out)
    tmp.rename(out)
    say(f'mods: built with the code of the mods in {out}')
    return 0


def translator_env():
    sys.path.insert(0, str(REPO / 'scripts'))
    try:
        import prepare_pc_translator
        return {'XLATE': str(prepare_pc_translator.resolve())}
    except Exception as e:   # the step itself says what is missing
        say(f'[RED] the shader translator: {e}'); return {}


def cmd_shaders(game):
    tid = tid_of(game); pack = pack_of(game, tid); ch = chain()
    lib = pack / 'shaders' / f'v-{ch}' / 'dmsh_vk.lib'
    todo = []
    for m in enabled(game, tid):
        if not m.romfs: continue
        d = m.dir / 'pn-shaders' / f'v-{ch}'
        if (d / 'dmsh_vk.lib').is_file() or (d / 'none').is_file(): continue
        (d / 'failed').unlink(missing_ok=True)   # asked for again by hand (a full disk, a stopped build): tried again
        todo.append(m)
    if not todo: say('mods: every mod\'s shaders are ready'); return 0
    env = dict(os.environ, DM_GAME=tid, J=str(os.cpu_count() or 4), PYTHONUNBUFFERED='1', PYTHONUTF8='1', DMSH_VK_ZSTD_LEVEL='3', **translator_env())
    bad = 0
    for m in todo:
        say(f'== mod: {m.name}')
        d = m.dir / 'pn-shaders'
        work = Path(os.environ.get('XDG_CACHE_HOME') or Path.home() / '.cache') / 'peanuts/mod-shaders' / tid
        rc = run([PY, REPO / 'engine/peanuts/mods/mod_shaders.py', m.romfs, lib if lib.is_file() else '-', d], dict(env, PN_MOD_SHADERS_WORK=str(work)))
        if rc:
            (d / f'v-{ch}').mkdir(parents=True, exist_ok=True); (d / f'v-{ch}' / 'failed').write_text(f'{rc}\n')   # the Mods page says so
            say(f'[RED] {m.name}: its shaders failed ({rc}): its own models are not drawn'); bad += 1
        else:
            say(f'{m.name}: ' + ('its own shaders are ready' if (d / f'v-{ch}' / 'dmsh_vk.lib').is_file() else 'no shader the game lacks'))
        shutil.rmtree(work, ignore_errors=True)
    return 1 if bad else 0


def romfs_roots(game, tid):
    """The game's RomFS as the host mounts it: the pack's romfs row (the update's), then the base's, each relative to the game folder"""
    pack = pack_of(game, tid); rows = pack_rows(pack)
    out = []
    for r in rows.get('romfs', []):
        r = r.split('\t')[0]
        out.append(str(game / r) if not os.path.isabs(r) else r)
        nup, _, rest = out[-1].partition('.nup:')
        if rest and not rest.startswith('base/'): out.append(nup + '.nup:base/romfs')
    return out


def cmd_gamefile(game, path):
    sys.path.insert(0, str(REPO / 'packer'))
    import romfs
    tid = tid_of(game)
    for root in romfs_roots(game, tid):
        try:
            data = romfs.Path(root + '/' + path.lstrip('/')).read_bytes()
        except (OSError, KeyError, ValueError):
            continue
        sys.stdout.buffer.write(data); sys.stdout.buffer.flush(); return 0
    return 1   # not in the game (a Booster Course Pass track without the pass): the port skips it


def java_bin(compiler=False):
    """A Java 17+ (its bin folder): the one the AppImage carries (peanuts-port/jre, java.base only), JAVA_HOME, a JDK unpacked in ~/.local/jdk, else the system's.
    compiler: one with javac too (only when the port's classes are not compiled yet: the AppImage carries them compiled)"""
    cands = [_port / 'jre/bin']
    if os.environ.get('JAVA_HOME'): cands.append(Path(os.environ['JAVA_HOME']) / 'bin')
    cands += sorted((Path.home() / '.local/jdk').glob('*/bin'), reverse=True)
    for c in cands:
        if (c / 'java').is_file() and (not compiler or (c / 'javac').is_file()): return c
    w = shutil.which('javac' if compiler else 'java')
    return Path(w).parent if w else None


def port_sources():
    src = REPO / 'app/src/main/java/dev/peanuts/mods'
    return [src / f'{n}.java' for n in ('ModPort', 'PortInstall', 'Sarc', 'Msbt', 'Bflyt', 'Bntx', 'Bflan', 'ModStore')] + [Path(__file__).resolve().parent / 'port/PnPort.java']


def port_hash():
    import hashlib
    return hashlib.sha256(b''.join(f.read_bytes() for f in port_sources())).hexdigest()[:16]


def compile_port(out):
    """javac the port's classes into out; None when there is no javac"""
    jc = java_bin(compiler=True)
    if not jc: return None
    out.mkdir(parents=True, exist_ok=True)
    say('port: compiling the mod port (Java)')
    if subprocess.call([str(jc / 'javac'), '--release', '17', '-nowarn', '-d', str(out)] + [str(f) for f in port_sources()]): raise SystemExit('[RED] the mod port did not compile')
    return out


def port_classes():
    """dev.peanuts.mods' port classes and PnPort: the ones the AppImage carries (port/classes/<hash>, compiled by make_appimage), else compiled once per source version into the cache"""
    h = port_hash()
    for d in (Path(__file__).resolve().parent / 'port/classes' / h, Path(os.environ.get('XDG_CACHE_HOME') or Path.home() / '.cache') / 'peanuts/pnport' / h):
        if (d / 'dev/peanuts/mods/PnPort.class').is_file(): return d
    out = compile_port(d)
    if not out: raise SystemExit('[RED] the mod port is not compiled and there is no javac to compile it (a JDK 17+ in ~/.local/jdk or JAVA_HOME)')
    return out


def cmd_precompile(out):
    """make_appimage: the port's classes into <out>/<hash>, so the AppImage needs only its Java runtime"""
    d = compile_port(Path(out) / port_hash())
    if not d: raise SystemExit('[RED] precompile: no javac (a JDK 17+ in ~/.local/jdk or JAVA_HOME)')
    print(d); return 0


def unlink_hard(d):
    """A mod folder copied with hard links (cp -al) shares its files with the original: the port changes files in place, so each shared one becomes a file of its own first"""
    n = 0
    for root, _, fs in os.walk(d):
        for f in fs:
            p = Path(root) / f
            if p.is_file() and not p.is_symlink() and p.stat().st_nlink > 1:
                tmp = p.with_name(p.name + '.pn-unlink'); shutil.copy2(p, tmp); os.replace(tmp, p); n += 1
    if n: say(f'port: {n} files of the mod were shared with another folder (hard links): copied')


def cmd_port(game):
    tid = tid_of(game)
    ports = sorted((REPO / 'games' / tid / 'mod_ports').glob('*.tsv'))
    if not ports: say('port: this game has no mod port'); return 0
    did = bad = 0
    for m in enabled(game, tid):
        stem = m.port()
        for pf in ports:
            if pf.stem != stem: continue
            jb = java_bin()
            if not jb: raise SystemExit('[RED] the mod port needs Java 17 or newer (the AppImage carries one: peanuts-port/jre)')
            cls = port_classes()
            say(f'== mod: {m.name} ({pf.stem})')
            unlink_hard(m.dir)
            rc = subprocess.call([str(jb / 'java'), '-cp', str(cls), 'dev.peanuts.mods.PnPort', str(m.dir), tid, str(pf), str(PY), str(Path(__file__).resolve()), str(game)])
            if rc: say(f'[RED] {m.name}: the port failed ({rc})'); bad += 1
            else: say(f'{m.name}: converted with the port {pf.stem}'); did += 1
            break
    if not did and not bad: say('port: no mod that is on needs a port')
    return 1 if bad else 0


def cmd_status(game):
    tid = tid_of(game); pack = pack_of(game, tid); ch = chain()
    mods = enabled(game, tid)
    for m in mods:
        d = m.dir / 'pn-shaders' / f'v-{ch}'
        sh = 'library' if (d / 'dmsh_vk.lib').is_file() else 'none' if (d / 'none').is_file() else 'failed' if (d / 'failed').is_file() else 'to do'
        say(f'{m.name}\tromfs={"yes" if m.romfs else "no"}\tcode={"yes" if m.code() else "no"}\tshaders={sh if m.romfs else "-"}')
    mp = pack.parent / MOD_PACK / 'mods.sig'
    want = signature(mods, pack)
    for m in mods:
        if m.port(): say(f'{m.name}: to convert with the port {m.port()} (pn_mods.py port)')
    say('build with mods: ' + ('not needed' if not any(m.code() and not m.port() for m in mods) else 'current' if mp.is_file() and mp.read_text() == want else 'to do'))
    return 0


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'precompile': sys.exit(cmd_precompile(sys.argv[2]))
    if len(sys.argv) == 4 and sys.argv[1] == 'gamefile': sys.exit(cmd_gamefile(Path(sys.argv[2]).resolve(), sys.argv[3]))
    if len(sys.argv) != 3 or sys.argv[1] not in ('build', 'shaders', 'status', 'port'): raise SystemExit('usage: pn_mods.py build|shaders|status|port <game folder>')
    g = Path(sys.argv[2]).resolve()
    sys.exit({'build': cmd_build, 'shaders': cmd_shaders, 'status': cmd_status, 'port': cmd_port}[sys.argv[1]](g))
