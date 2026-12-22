#!/usr/bin/env python3
"""Makes pc/, the files of the Dreamcast's game, from game/, the disc's.

    tools/convert.py            everything that is not up to date
    tools/convert.py --check    writes nothing: rebuilds each file with its textures as they are, which must change nothing

pc/ has the folders of game/. In the .dat and .bin files the textures are replaced by the PowerVR's (platform/pvr/texture.h),
and the offsets and sizes about them follow; the rest is copied. Textures are encoded by KallistiOS's pvrtex ($PVRTEX) and
kept in build/textures by their contents, so that a second run is quick.
"""
import hashlib, os, shutil, struct, subprocess, sys, tempfile
from multiprocessing import Pool
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
GAME, PC, KEPT = ROOT / 'game', ROOT / 'pc', ROOT / 'build' / 'textures'
PVRTEX = os.environ.get('PVRTEX', '/opt/toolchains/dc/kos/utils/pvrtex/pvrtex')
VERSION = b'1'           # of what is kept: another one when Encode changes
CONVERTED = 0x200000     # TEXTURE_CONVERTED in src/MUSASHI/Renderer.hpp
COMPRESSED = 0x1C0300
LARGEST = 256            # side of one with smaller levels

U32 = lambda d, at: struct.unpack_from('<I', d, at)[0]


# ---- where the textures are ----

def record(d, at, limit):
    """(bytes, side, flags, levels) of the texture record at an offset, or None"""
    if at + 32 > limit: return None
    _, r0, r1, r2, data, size, flags, levels = struct.unpack_from('<8I', d, at)
    side = size & 0xFFFF
    if data or r0 or r1 or r2 or side < 4 or side > 2048 or side & side - 1 or size >> 16 not in (0, side): return None
    if flags & ~0x1F070F or not flags & 15 or levels > 12: return None
    count = levels if flags & 0x400 else 1
    if count < 1: return None
    length = 32 + sum(level_bytes(flags, side >> i) for i in range(count))
    return (length, side, flags, count) if at + length <= limit else None

def level_bytes(flags, side):
    if flags & COMPRESSED: return side * side // 16 * (16 if flags & 15 in (4, 6) else 8)
    return side * side * {5: 4, 6: 4, 15: 1}.get(flags & 15, 2)

def section(d, base, end):
    """the entries of a FileSection: where each is, and the offset, the next entry and the size it has"""
    if base + 16 > end: return None
    count, at, out = U32(d, base + 4), base + 16, []
    if not 0 < count < 5000: return None
    for i in range(count):
        if at + 16 > end: return None
        offset, following, size = struct.unpack_from('<3I', d, at)
        if size and (offset < at - base + 16 or base + offset + size > end): return None
        out.append((at, offset, following, size))
        if i < count - 1:
            if following <= at - base: return None
            at = base + following
    return out

def tree(d, base, end, textures, sections):
    if record(d, base, end):
        textures.append((base, end))
        return
    entries = section(d, base, end)
    if not entries: return
    sections.append((base, entries))
    for at, offset, following, size in entries:
        if size: tree(d, base + offset, base + offset + size, textures, sections)

def flat(d):
    """a stage's list: models up to a 0, a word, then textures each after its size up to a 0"""
    at, textures = 0, []
    try:
        while kind := U32(d, at):
            if kind > 4: return None
            at += U32(d, at + 8) + U32(d, at + 16) * 4 + 20
        at += 4
        while size := U32(d, at):
            if not record(d, at + 4, at + 4 + size): return None
            textures.append((at + 4, at + 4 + size))
            at += 4 + size
    except struct.error:
        return None
    return textures


# ---- one texture ----

def decode(flags, side, data):
    """the first level as RGBA"""
    fmt = flags & 15
    if flags & COMPRESSED:
        alpha = fmt in (4, 6)
        n = side // 4
        blocks = np.frombuffer(data, np.uint8, n * n * (16 if alpha else 8)).reshape(n * n, -1)
        c = blocks[:, -8:].copy().view('<u2').astype(np.int32)
        bits = blocks[:, -4:].copy().view('<u4')[:, 0]
        rgb = lambda v: np.stack([(v >> 11) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31, np.full(v.shape, 255.)], -1)
        a, b = rgb(c[:, 0]), rgb(c[:, 1])
        four = ((c[:, 0] > c[:, 1]) | alpha)[:, None]
        table = np.stack([a, b, np.where(four, (2 * a + b) / 3, (a + b) / 2), np.where(four, (a + 2 * b) / 3, 0)], 1)
        which = bits[:, None] >> np.arange(0, 32, 2, dtype=np.uint32) & 3
        texels = table[np.arange(n * n)[:, None], which]
        if alpha: texels[:, :, 3] = np.stack([blocks[:, :8] & 15, blocks[:, :8] >> 4], -1).reshape(n * n, 16) * 17.
        return texels.reshape(n, n, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(side, side, 4).round().astype(np.uint8)
    kind = {5: '<u4', 6: '<u4', 15: 'u1'}.get(fmt, '<u2')
    v = np.frombuffer(data, kind, side * side).astype(np.uint32)
    if flags & 0x10000:
        spread = np.array([sum((i >> b & 1) << 2 * b for b in range(12)) for i in range(side)])
        v = v[spread[None, :] + 2 * spread[:, None]]
    v = v.reshape(side, side)
    five = lambda x: (x & 31) * 255 // 31
    full = np.full(v.shape, 255)
    r, g, b, a = {1: lambda: (five(v >> 10), five(v >> 5), five(v), full), 2: lambda: (five(v >> 11), (v >> 5 & 63) * 255 // 63, five(v), full),
                  3: lambda: (five(v >> 10), five(v >> 5), five(v), (v >> 15) * 255),
                  4: lambda: ((v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17, (v >> 12) * 17),
                  5: lambda: (v >> 16 & 255, v >> 8 & 255, v & 255, full), 6: lambda: (v >> 16 & 255, v >> 8 & 255, v & 255, v >> 24),
                  15: lambda: (v, v, v, full)}[fmt]()
    return np.stack([r, g, b, a], -1).astype(np.uint8)

def encode(job):
    """the ConvertedTexture of a texture's flags, side, levels and texels, kept under its name"""
    name, flags, side, levels, data = job
    texels = decode(flags, side, data)
    alpha = texels[:, :, 3]
    form = 'ARGB4444' if ((alpha >= 16) & (alpha < 240)).any() else 'ARGB1555' if (alpha < 16).any() else 'RGB565'
    mipmapped = levels > 1
    image = Image.fromarray(texels, 'RGBA')
    wanted = min(max(side, 8), LARGEST if mipmapped else 1024)
    if wanted < side: image = image.resize((wanted, wanted), Image.BOX)
    if wanted > side: image = Image.fromarray(np.tile(texels, (wanted // side, wanted // side, 1)), 'RGBA')
    with tempfile.TemporaryDirectory() as folder:
        image.save(f'{folder}/a.png', compress_level=0)
        command = [PVRTEX, '-i', f'{folder}/a.png', '-o', f'{folder}/a.dt', '-f', form]
        if wanted > 32: command.append('-c')
        if mipmapped: command.append('-m')
        run = subprocess.run(command, capture_output=True, text=True)
        if run.returncode or not os.path.exists(f'{folder}/a.dt'): sys.exit(f'pvrtex: {run.stdout}{run.stderr}')
        out = Path(f'{folder}/a.dt').read_bytes()
    total, start, word = U32(out, 4), (out[9] + 1) * 32, U32(out, 16)
    texture = out[start:total]
    texture += bytes(-len(texture) % 32)
    head = struct.pack('<IHHII', word & 0x7E000000, wanted, wanted, len(texture), (word >> 31) | (form != 'RGB565') << 1)
    temporary = KEPT / f'{name}.{os.getpid()}'
    temporary.write_bytes(head + texture)
    temporary.rename(KEPT / name)


# ---- one file ----

def parts(path, d):
    sections = []
    textures = flat(d) if path.name[:3].lower() == 'stg' and '_' in path.name else None
    sized = textures is not None        # each after its size
    if not sized: tree(d, 0, len(d), textures := [], sections)
    return textures, sections, sized

def name_of(d, at, found):
    return hashlib.md5(VERSION + d[at + 20:at + found[0]]).hexdigest()

def shades(path, found):
    """a stage's shades for its cel shading, a row for each kind: the renderer reads them, so they stay as they are"""
    return path.name.lower().startswith('stg') and path.name.lower().endswith('_t.dat') and found[1] == 256 and not found[2] & COMPRESSED

def find(path):
    d = path.read_bytes()
    jobs = {}
    for at, end in parts(path, d)[0]:
        found = record(d, at, end)
        if shades(path, found): continue
        name = name_of(d, at, found)
        if not (KEPT / name).exists(): jobs[name] = (name, found[2], found[1], found[3], d[at + 32:at + found[0]])
    return jobs

def rebuild(path, same=False):
    """the file with its textures replaced"""
    d = path.read_bytes()
    textures, sections, sized = parts(path, d)
    pieces, moves, last, shift = [], [], 0, 0      # moves: from each old offset on, how far things are moved
    counts = [0, 0]
    for at, end in textures:
        found = record(d, at, end)
        stop = at + found[0]
        if not any(d[stop:end]): stop = end
        new = d[at:stop]
        kept = b'' if same or shades(path, found) else (KEPT / name_of(d, at, found)).read_bytes()
        if kept:
            size, flags, levels = struct.unpack_from('<3I', d, at + 20)
            new = d[at:at + 20] + struct.pack('<3I', size, flags & ~0x400 | CONVERTED, 1) + kept
            new += bytes((stop - at - len(new)) % 64)          # what follows stays as aligned as it was
            counts[0] += stop - at
            counts[1] += len(new)
        pieces += [d[last:at], new]
        if sized: pieces[-2] = d[last:at - 4] + struct.pack('<I', len(new) + end - stop)
        last = stop
        shift += len(new) - (stop - at)
        moves.append((stop, shift))
    pieces.append(d[last:])
    out = bytearray(b''.join(pieces))
    if moves and sections:
        import bisect
        stops = [m[0] for m in moves]
        # an offset where a texture ends is what follows it, moved with it
        moved = lambda x: x + (moves[i - 1][1] if (i := bisect.bisect_right(stops, x)) else 0)
        for base, entries in sections:
            for at, offset, following, size in entries:
                new = moved(base + offset) - moved(base)
                there = moved(base + following) - moved(base) if base + following <= len(d) else following
                struct.pack_into('<3I', out, moved(at), new if size else offset, there, moved(base + offset + size) - moved(base + offset))
    return bytes(out), counts

def write(path):
    to = PC / path.relative_to(GAME)
    out, counts = rebuild(path)
    to.parent.mkdir(parents=True, exist_ok=True)
    to.write_bytes(out)
    status = path.stat()
    os.utime(to, ns=(status.st_atime_ns, status.st_mtime_ns))
    return counts

def check(path):
    return None if rebuild(path, True)[0] == path.read_bytes() else str(path)

def copy(path):
    to = PC / path.relative_to(GAME)
    if to.exists() and to.stat().st_size == path.stat().st_size and to.stat().st_mtime == path.stat().st_mtime: return 0
    to.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, to)
    return 1

def main():
    files = [p for p in GAME.rglob('*') if p.is_file()]
    rebuilt = [p for p in files if p.suffix.lower() in ('.dat', '.bin')]
    with Pool() as pool:
        if '--check' in sys.argv:
            wrong = [p for p in pool.imap_unordered(check, rebuilt, 8) if p]
            print(f'{len(rebuilt) - len(wrong)} of {len(rebuilt)} files are rebuilt as they were', *wrong, sep='\n')
            return bool(wrong)
        KEPT.mkdir(parents=True, exist_ok=True)
        jobs = {}
        for found in pool.imap_unordered(find, rebuilt, 8): jobs.update(found)
        print(f'{len(jobs)} textures to encode')
        for i, _ in enumerate(pool.imap_unordered(encode, sorted(jobs.values(), key=lambda j: -j[2]))):
            if i % 200 == 199: print(f'  {i + 1}', flush=True)
        before, after = map(sum, zip(*pool.imap_unordered(write, rebuilt, 8)))
        copied = sum(pool.imap_unordered(copy, [p for p in files if p not in set(rebuilt)]))
    # the Xbox copied files to its hard disk, and marked that it had: here they are all in one place
    cache = PC / 'Media' / 'Cache'
    for name in ['', *(f'{i:02}' for i in range(9))]: (cache / f'JSRF_CACHE_COMPLETE{name}.CMP').touch()
    print(f'{len(rebuilt)} files rebuilt, {copied} copied; their textures were {before >> 20} MB and are {after >> 20} MB')

if __name__ == '__main__': sys.exit(main())
