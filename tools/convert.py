#!/usr/bin/env python3
"""Makes pc/, the files of the Dreamcast's game, from game/, the disc's.

    tools/convert.py            everything that is not up to date
    tools/convert.py --check    writes nothing: rebuilds each file with its textures as they are, which must change nothing

pc/ has the folders of game/. In the .dat and .bin files the textures are replaced by the PowerVR's (platform/pvr/texture.h),
and the offsets and sizes about them follow; the rest is copied. Textures are encoded by KallistiOS's pvrtex ($PVRTEX) and
kept in build/textures by their contents, so that a second run is quick. The stages' triangles are put in the order of
strips by build/strips (tools/strips.cpp), which is built here, and each 128 of them have vertices of their own: or
each group, in the stages that tools/sight.py was run for.
"""
import hashlib, os, shutil, struct, subprocess, sys, tempfile
from multiprocessing import Pool
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
GAME, PC, KEPT = ROOT / 'game', ROOT / 'pc', ROOT / 'build' / 'textures'
SIGHT = ROOT / 'build' / 'sight'     # tools/sight.py's groups of triangles, for the stages that it was run for
NO_GROUP, NEVER_SEEN = -1, -2        # in place of a group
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


# ---- the stages' meshes ----

STRIPS = ROOT / 'build' / 'strips'

def build_strips():
    sources = [ROOT / 'tools' / 'strips.cpp', *sorted((ROOT / 'external' / 'tri_stripper' / 'src').glob('*.cpp'))]
    if STRIPS.exists() and all(STRIPS.stat().st_mtime > s.stat().st_mtime for s in sources): return
    STRIPS.parent.mkdir(exist_ok=True)
    subprocess.run(['g++', '-O2', '-w', '-I', ROOT / 'external' / 'tri_stripper' / 'include', *sources, '-o', STRIPS], check=True)

GROUP = 128                # triangles: BLOCK_TRIANGLES in platform/draw/pack.cpp

def stage_models(d):
    """(head, nodes, count) of each model of a stage's list. The model's offsets are from its nodes (ProgressNode)"""
    at = 0
    while U32(d, at):
        size, names = U32(d, at + 8), U32(d, at + 16)
        section = at + 20 + names * 4
        yield at, section + 16, U32(d, section + 4)
        at = section + size

def model_offsets(d, base, nodes):
    """where a model has its offsets, as RelocateModels goes through them (src/JSRF/Files/MotionFile.cpp)"""
    places = set()
    for node in range(base, base + nodes * 0x80, 0x80):
        places.update(node + field for field in (0, 4, 0x60, 0x64, 0x70))
        if mesh := U32(d, node): places.update((base + mesh, base + mesh + 0x10))
        if parts := U32(d, node + 0x70):
            places.update(base + parts + i * 0x20 + 0x1C for i in range(U32(d, node + 0x74)))
    return [p for p in places if U32(d, p) not in (0, 0xFFFFFFFF, 0xCDCDCDCD)]

def stage_meshes(d):
    """(description, vertices, count, stride, indices, count, parts) of each list of triangles; a part is its first index
    and how many triangles"""
    for head, base, nodes in stage_models(d):
        for node in range(base, base + nodes * 0x80, 0x80):
            mesh, part, parts = U32(d, node), U32(d, node + 0x70), U32(d, node + 0x74)
            if not mesh: continue
            vertices, count, _, stride, indices, index_count, kind = struct.unpack_from('<7I', d, base + mesh)
            if kind != 0 or not vertices or not indices: continue
            ranges = [(0, index_count // 3)]
            if parts: ranges = [struct.unpack_from('<2I', d, base + part + i * 0x20)[::-1] for i in range(parts)]
            yield base + mesh, base + vertices, count, stride, base + indices, index_count, ranges

def strip_order(meshes, grouped=()):
    """each mesh's (positions, indices, parts) as indices with the triangles of each part in the order of strips, and in groups
    that end at each GROUP of the mesh's. The parts of the meshes whose numbers are in `grouped` are groups already"""
    questions = []
    for number, (positions, indices, ranges) in enumerate(meshes):
        for first, triangles in ranges:
            questions.append(struct.pack('<3I', len(positions), triangles, 0 if number in grouped else first // 3))
            questions.append(positions.tobytes())
            questions.append(indices[first:first + triangles * 3].tobytes())
    run = subprocess.run([STRIPS], input=b''.join(questions), stdout=subprocess.PIPE, check=True)
    answer, read, out = np.frombuffer(run.stdout, '<u4'), 0, []
    for positions, indices, ranges in meshes:
        indices = indices.copy()
        for first, triangles in ranges:
            indices[first:first + triangles * 3] = answer[read:read + triangles * 3]
            read += triangles * 3
        out.append(indices)
    if read != len(answer): sys.exit('strips: not as many triangles as were asked for')
    return out

def group_vertices(indices):
    """for each group of triangles vertices of its own, in the order it uses them: which they were, and the new indices"""
    which, new, made = [], np.empty(len(indices), '<u2'), 0
    for at in range(0, len(indices), GROUP * 3):
        used, places, inverse = np.unique(indices[at:at + GROUP * 3], return_index=True, return_inverse=True)
        order = np.argsort(places)
        rank = np.empty(len(used), np.int64)
        rank[order] = np.arange(len(used))
        if made + len(used) > 0x10000: return None
        new[at:at + GROUP * 3] = made + rank[inverse]
        which.append(used[order])
        made += len(used)
    return np.concatenate(which), new

def groups_of(path):
    """(model, mesh's offset): the number of each triangle's group, for a file of a stage that tools/sight.py was run for"""
    kept = SIGHT / f'{path.name[3:5]}.npz'
    if path.name[:3].lower() != 'stg' or not kept.exists(): return {}
    data = np.load(kept)
    labels = np.split(data['labels'], np.cumsum(data['lengths'])[:-1])
    return dict(zip(map(tuple, data['keys'].tolist()), labels))

def gather(indices, ranges, labels):
    """a list with each part's triangles in the order of their groups and without those that are never seen; the groups, and
    where each part is now, both as (first index, triangles)"""
    out, groups, parts, at = [], [], {}, 0
    for first, triangles in ranges:
        own = labels[first // 3:first // 3 + triangles].copy()
        if triangles and (own == NEVER_SEEN).all(): own[0] = 0      # a part of nothing might not be drawn well
        kept = np.nonzero(own != NEVER_SEEN)[0]
        order = kept[np.argsort(own[kept], kind='stable')]
        out.append(indices[first:first + triangles * 3].reshape(-1, 3)[order].reshape(-1))
        parts[first, triangles] = at, len(kept)
        for size in np.unique(own[kept], return_counts=True)[1].tolist():
            groups.append((at, size))
            at += size * 3
    return np.concatenate(out), groups, parts

def vertices_of_groups(indices, groups):
    """as group_vertices, with each group's first index the last of its vertices: so RenderPackIndices finds where they begin"""
    which, new, made = [], np.empty(len(indices), '<u2'), 0
    for at, triangles in groups:
        here = indices[at:at + triangles * 3]
        used, places, inverse = np.unique(here, return_index=True, return_inverse=True)
        order = np.argsort(places)
        order = np.append(order[1:], order[0])
        rank = np.empty(len(used), np.int64)
        rank[order] = np.arange(len(used))
        if made + len(used) > 0x10000: return None
        new[at:at + triangles * 3] = made + rank[inverse]
        which.append(used[order])
        made += len(used)
    return np.concatenate(which), new

def hash_of(positions, indices):
    """as platform/draw/pack.cpp has it, FNV-1a by words"""
    value = 0x811C9DC5
    for word in positions.view('<u4').reshape(-1).tolist() + indices.tolist():
        value = (value ^ word) * 0x01000193 & 0xFFFFFFFF
    return value

def restrip(d, labels={}, found=None):
    """a stage's list with its triangles in the order of strips, and vertices of its own for each group of them. labels: what
    groups_of has; found: gets (model, hash, first group) of each mesh that is in those groups"""
    meshes, seen = [], []
    models = {}
    for head, base, nodes in stage_models(d):
        for node in range(base, base + nodes * 0x80, 0x80): models[base + U32(d, node)] = U32(d, head + 4), U32(d, node)
    for description, vertices, count, stride, at, index_count, ranges in stage_meshes(d):
        indices = np.frombuffer(d, '<u2', index_count, at).astype(np.uint32)
        ranges = sorted(set(ranges))
        overlap = any(a[0] + a[1] * 3 > b[0] for a, b in zip(ranges, ranges[1:]))
        outside = ranges[-1][0] + ranges[-1][1] * 3 > index_count or indices.max() >= count
        if overlap or outside or description in seen: continue
        seen.append(description)
        whole = np.frombuffer(d, np.uint8, count * stride, vertices).reshape(count, stride)
        meshes.append((description, vertices, whole, at, indices, ranges))
    spans = sorted((m[1], m[1] + m[2].size) for m in meshes)
    if any(a[1] > b[0] for a, b in zip(spans, spans[1:])): return d        # shared vertices: none do
    asked, groups, parts = [], {}, {}
    for number, (description, _, whole, _, indices, ranges) in enumerate(meshes):
        own = labels.get(models[description])
        if own is not None and len(own) * 3 == len(indices) and not (own == NO_GROUP).any():
            indices, ranges, now = gather(indices, ranges, own)
            if vertices_of_groups(indices, ranges): groups[number], parts[description] = ranges, now
            else: indices, ranges = meshes[number][4:]
        asked.append((whole[:, :12], indices, ranges))
    orders = strip_order(asked, groups)

    out, grown = bytearray(d), []
    for number, ((description, vertices, whole, at, _, _), indices) in enumerate(zip(meshes, orders)):
        made = vertices_of_groups(indices, groups[number]) if number in groups else group_vertices(indices)
        if not made: continue
        which, new = made
        out[at:at + len(new) * 2] = new.tobytes()
        struct.pack_into('<I', out, description + 4, len(which))
        struct.pack_into('<I', out, description + 20, len(new))
        data = whole[which].tobytes()
        if number in groups and found is not None:
            model = models[description]
            first = int(labels[model][labels[model] != NEVER_SEEN].min())
            found.append((model[0], hash_of(whole[which][:, :12].copy(), new), first))
        grown.append((vertices, vertices + whole.size, data + bytes((whole.size - len(data)) % 16)))
    for head, base, nodes in stage_models(d):
        for node in range(base, base + nodes * 0x80, 0x80):
            now, records = parts.get(base + U32(d, node)), base + U32(d, node + 0x70)
            for record in range(records, records + U32(d, node + 0x74) * 0x20, 0x20) if now else ():
                triangles, first = struct.unpack_from('<2I', d, record)
                struct.pack_into('<2I', out, record, *now[first, triangles][::-1])
    # the offsets past what has grown follow, then the models' sizes
    grown.sort()
    moved = lambda place: place + sum(len(data) - (end - start) for start, end, data in grown if end <= place)
    for head, base, nodes in stage_models(d):
        for place in model_offsets(d, base, nodes):
            struct.pack_into('<I', out, place, moved(base + U32(d, place)) - moved(base))
        end = base - 16 + U32(d, head + 8)
        struct.pack_into('<I', out, head + 8, moved(end) - moved(base - 16))
    for start, end, data in reversed(grown): out[start:end] = data
    return bytes(out)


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
    if sized and not same:
        d = restrip(d, groups_of(path))
        textures = flat(d)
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
        build_strips()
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
