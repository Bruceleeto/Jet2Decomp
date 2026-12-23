#!/usr/bin/env python3
"""What can be seen of a stage from where. Its triangles are put in groups that are seen from the
same places, and for each cell of a grid that the camera can be in, the groups that can be seen from it
are listed.

    tools/sight.py 12 [...]         the stages by their two digits; after tools/convert.py

It leaves build/sight/12.npz, by which convert.py puts the triangles in order, converts the stage's
files again, and writes pc/Media/Stage/Stg12_.see, which platform/draw/sight.cpp reads. Only what is
drawn where its vertices are is grouped: the objects of types 0 and 3 (StageBin::DrawStatic,
DrawTransparent).

The triangles that are seen from nowhere are left out of the game's files: it draws a stage only
when the camera is in one of its regions, and those are the places looked from.
"""
import struct, subprocess, sys
from collections import defaultdict
from multiprocessing import get_context
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE / 'viewer')]
import convert, stage

STEP = 200                  # of the grid, in the game's units
CHUNK = 4                   # cells a side, on the ground, of what is read at once
A_TURN, MOST_TURNS = 4, 6    # places by chance in a cell at once, and how often
ENOUGH = 0.01               # of what a cell sees being new in a turn: no more turns
TRUSTED = 4                 # places outside of walls a cell must have, or all is drawn from it
IN_A_WALL = 0.1             # of a place's view being the backs of things
MOST = 85                   # triangles of a group: at most 255 vertices
GROUP_COST = 24             # of going through a group, in vertices
VERTICES = 1.87             # a triangle takes
FEWEST = 4                  # triangles worth splitting
VISIBLE = convert.ROOT / 'build' / 'visible'


# ---- the triangles ----

class Triangles:
    """a stage's, where they are: which mesh and place in its list each is from, its region, and
    whether it hides others"""
    def __init__(self, name):
        files = stage.stage_files()[name]
        self.bin = next(p for p in files if p.name.lower().endswith('_.bin'))
        self.regions = stage.read_regions(stage.contents(self.bin))
        types, regions = defaultdict(set), defaultdict(set)
        for number, region in enumerate(self.regions):
            for *_, model, kind in region['objects']:
                types[model].add(kind)
                regions[model].add(number)
        lots, self.meshes, done = [], [], set()
        for path in files:
            d = stage.contents(path)
            named = path.name.lower()
            if not named.endswith('.dat') or named.endswith('_t.dat') or convert.flat(d) is None:
                continue
            for head, base, nodes in convert.stage_models(d):
                model = convert.U32(d, head + 4)
                if model in done or not types[model]: continue
                if not types[model] <= {0, stage.TRANSPARENT}: continue
                done.add(model)
                solid = types[model] == {0}
                self.read_model(name, d, head, base, nodes, solid, sorted(regions[model]), lots)
        self.positions = np.concatenate([p for p, *_ in lots]).astype('<f4')
        self.hides = np.concatenate([np.full(len(p), h) for p, h, *_ in lots])
        self.lots = [(len(p), regions, mesh, first) for p, _, regions, mesh, first in lots]

    def read_model(self, name, d, head, base, nodes, solid, regions, lots):
        kind, model, _, mode, count = struct.unpack_from('<5I', d, head)
        names = struct.unpack_from(f'<{count}I', d, head + 20)
        for node in range(base, base + nodes * 0x80, 0x80):
            if not convert.U32(d, node): continue
            description = base + convert.U32(d, node)
            at, vertex_count, _, stride, indices, index_count, primitive = \
                struct.unpack_from('<7I', d, description)
            if primitive > 1 or not vertex_count or not index_count: continue
            vertices = np.frombuffer(d, np.uint8, vertex_count * stride, base + at)
            positions = vertices.reshape(vertex_count, stride)[:, :12].copy().view('<f4')
            indices = np.frombuffer(d, '<u2', index_count, base + indices).astype(np.int64)
            triangles = index_count - 2 if primitive else index_count // 3
            ranges = [(0, triangles, convert.U32(d, node + 0x0C))]
            if part_count := convert.U32(d, node + 0x74):
                parts = base + convert.U32(d, node + 0x70)
                places = range(parts, parts + part_count * 0x20, 0x20)
                records = [struct.unpack_from('<4I', d, place) for place in places]
                ranges = sorted({(first, size, which) for size, first, _, which in records})
            mesh = -1
            if primitive == 0:
                mesh = len(self.meshes)
                self.meshes.append((model, description - base, index_count // 3))
            for first, triangles, which in ranges:
                texture = names[which] if which < len(names) else 0
                if mode == 2 and not texture: continue          # a shadow volume
                found = stage.texture(name, texture)
                hides = solid and kind in (1, 3) and bool(found) and not found[1]
                if primitive == 0: corners = indices[first:first + triangles * 3].reshape(-1, 3)
                else: corners = stage.triangles_of(indices, first, triangles, True)[0]
                if len(corners): lots.append((positions[corners], hides, regions, mesh, first // 3))


# ---- what is seen ----

def build_sampler():
    source = HERE / 'visible.cpp'
    if VISIBLE.exists() and VISIBLE.stat().st_mtime > source.stat().st_mtime: return
    subprocess.run(['g++', '-O2', source, '-o', VISIBLE, '-lEGL', '-lOpenGL'], check=True)

def sample(positions, hides, places):
    """for each place whether it is outside of walls, and the triangles seen from it, as bits"""
    words = (len(positions) + 31) // 32
    question = b''.join((struct.pack('<2I', len(positions), len(places)), positions.tobytes(),
                         hides.astype(np.uint8).tobytes(), np.asarray(places, '<f4').tobytes()))
    run = subprocess.run([VISIBLE], input=question, stdout=subprocess.PIPE,
                         stderr=subprocess.DEVNULL, check=True)
    answer = np.frombuffer(run.stdout, '<u4').reshape(len(places), words + 1)
    return answer[:, 0].copy().view('<f4') < IN_A_WALL, answer[:, 1:]

def cells_of(region):
    """the cells of the grid that some of a region's volumes are in"""
    cells = set()
    for volume in region['subs']:
        points, normals = np.array(volume).reshape(2, 6, 3)
        low = np.floor(points.min(0) / STEP).astype(int)
        high = np.ceil(points.max(0) / STEP).astype(int)
        axes = [np.arange(a, b) for a, b in zip(low, high)]
        grid = np.stack(np.meshgrid(*axes, indexing='ij'), -1).reshape(-1, 3)
        middle = (grid + 0.5) * STEP
        reach = abs(normals).sum(1) * STEP / 2                   # a cell's, along each normal
        depth = ((points - middle[:, None]) * normals).sum(2)
        cells.update(map(tuple, grid[(depth >= -reach).all(1)].tolist()))
    return sorted(cells)

def sample_many(positions, hides, places):
    starts = range(0, len(places), 2000)
    parts = [sample(positions, hides, places[start:start + 2000]) for start in starts]
    return np.concatenate([o for o, _ in parts]), np.concatenate([bits for _, bits in parts])

def look(t):
    """the cells that the camera can be in, for each the triangles seen from it, as bits, and those
    seen from any. A cell is looked at from its corners and its middle, then from places in it by
    chance, for as long as those find more"""
    seen, doubtful, ever = {}, set(), np.zeros((len(t.positions) + 31) // 32, np.uint32)
    chance = np.random.default_rng(1)
    corners = np.array([(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)])
    for region in t.regions:
        cells = np.array(cells_of(region)) if region['visible'] else []
        if not len(cells): continue
        listed = set(region['visible'])     # the game draws nothing of the others
        drawn = np.concatenate([np.full(count, not listed.isdisjoint(regions))
                                for count, regions, *_ in t.lots])
        # those that are not drawn are left out by having no area
        positions = np.where(drawn[:, None, None], t.positions, np.float32(0))
        hides = t.hides & drawn

        points = (cells[:, None] + corners).reshape(-1, 3)
        points, which = np.unique(points, axis=0, return_inverse=True)
        middles = len(points) + np.arange(len(cells))[:, None]
        which = np.concatenate([which.reshape(-1, 8), middles], 1)
        outside, bits = sample_many(positions, hides, np.concatenate([points, cells + 0.5]) * STEP)
        bits[~outside] = 0
        found, good = np.bitwise_or.reduce(bits[which], 1), outside[which].sum(1)
        left = np.arange(len(cells))
        for turn in range(MOST_TURNS):
            places = np.repeat(cells[left], A_TURN, 0) + chance.random((len(left) * A_TURN, 3))
            outside, bits = sample_many(positions, hides, places * STEP)
            bits[~outside] = 0
            more = np.bitwise_or.reduce(bits.reshape(len(left), A_TURN, -1), 1)
            new = np.bitwise_count(more & ~found[left]).sum(1)
            found[left] |= more
            good[left] += outside.reshape(-1, A_TURN).sum(1)
            still = new > ENOUGH * np.bitwise_count(found[left]).sum(1)
            left = left[still | (good[left] < TRUSTED)]
            if not len(left): break
        for cell, bits, places in zip(map(tuple, cells.tolist()), found, good.tolist()):
            if not places: continue                             # all of it is wall
            ever |= bits
            if places < TRUSTED: doubtful.add(cell)
            seen[cell] = seen[cell] | bits if cell in seen else bits
    cells = sorted(set(seen) - doubtful)
    print(f'{len(cells)} cells, and {len(doubtful)} from which all is drawn')
    return np.array(cells), np.array([seen[c] for c in cells]), ever


# ---- groups ----

def bit_count(bits): return int(np.bitwise_count(bits).sum())

def splits(bits, middles, normals):
    """ways to have some triangles as two lists"""
    count = len(bits)
    for axis in range(3):
        order = np.argsort(middles[:, axis], kind='stable')
        yield order[:count // 2], order[count // 2:]
        side = normals[:, axis] > 0
        yield np.nonzero(side)[0], np.nonzero(~side)[0]
    seen = np.bitwise_count(bits).sum(1)
    order = np.argsort(seen, kind='stable')
    yield order[:count // 2], order[count // 2:]
    # by which of two unlike ones each is more like
    one = int(seen.argmax())
    other = int(np.bitwise_count(bits ^ bits[one]).sum(1).argmax())
    for _ in range(2):
        to_one = np.bitwise_count(bits ^ bits[one]).sum(1)
        side = to_one <= np.bitwise_count(bits ^ bits[other]).sum(1)
        yield np.nonzero(side)[0], np.nonzero(~side)[0]
        one, other = other, int(to_one.argmax())

def group(some):
    """a part's triangles in groups, for which the vertices gone through from all cells together are
    few"""
    bits, middles, normals = some
    cost = lambda t: bit_count(np.bitwise_or.reduce(bits[t])) * (len(t) * VERTICES + GROUP_COST)
    done, left = [], [np.arange(len(bits))] if len(bits) else []
    while left:
        triangles = left.pop()
        if len(triangles) <= FEWEST:
            done.append(triangles)
            continue
        ways = splits(bits[triangles], middles[triangles], normals[triangles])
        ways = [(triangles[a], triangles[b]) for a, b in ways if len(a) and len(b)]
        costs = [cost(a) + cost(b) for a, b in ways]
        if len(triangles) <= MOST and min(costs) >= cost(triangles): done.append(triangles)
        else: left += ways[costs.index(min(costs))]
    return done

def make_groups(t, seen, ever):
    """each mesh's triangles' groups by number, or NO_GROUP or NEVER_SEEN; and for each cell the
    groups seen"""
    count = len(t.positions)
    whole = np.unpackbits(seen.view(np.uint8), axis=1, bitorder='little')[:, :count]
    by_triangle = np.packbits(whole.T, axis=1, bitorder='little')
    by_triangle = np.pad(by_triangle, ((0, 0), (0, -by_triangle.shape[1] % 8))).copy().view('<u8')
    middles = t.positions.mean(1)
    normals = np.cross(t.positions[:, 1] - t.positions[:, 0], t.positions[:, 2] - t.positions[:, 0])
    some = np.unpackbits(ever.view(np.uint8), bitorder='little')[:count].astype(bool)
    lots, at = [], 0
    for size, _, mesh, first in t.lots:
        if mesh >= 0: lots.append((mesh, first, at + np.nonzero(some[at:at + size])[0], at))
        at += size
    lots.sort(key=lambda lot: lot[:2])
    with get_context('fork').Pool(6) as pool:
        questions = [(by_triangle[s], middles[s], normals[s]) for _, _, s, _ in lots]
        found = pool.map(group, questions, 4)
    labels = [np.full(size, convert.NO_GROUP, np.int32) for _, _, size in t.meshes]
    for size, _, mesh, first in t.lots:
        if mesh >= 0: labels[mesh][first:first + size] = convert.NEVER_SEEN
    columns = []
    for (mesh, first, where, begin), groups in zip(lots, found):
        for triangles in groups:
            labels[mesh][first + where[triangles] - begin] = len(columns)
            columns.append(np.bitwise_or.reduce(by_triangle[where][triangles]))
    table = np.unpackbits(np.array(columns).view(np.uint8), axis=1, bitorder='little')
    return labels, table[:, :len(seen)].T.astype(bool)


# ---- the file ----

def squeeze(row):
    """a list of bytes, most of them 0: a count of zeros, a count of others, those; and so on"""
    out, at, row = bytearray(), 0, bytes(row)
    while at < len(row):
        zeros = 0
        while zeros < 255 and at + zeros < len(row) and not row[at + zeros]: zeros += 1
        at += zeros
        others = 0
        # one zero alone among others costs less than ending them
        while others < 255 and any(row[at + others:at + others + 2]): others += 1
        out += bytes((zeros, others)) + row[at:at + others]
        at += others
    return bytes(out)

def write_file(path, cells, table, meshes):
    """'SEE1', the groups, the grid's step, a chunk's cells a side, the meshes, the chunks; the
    meshes: (model, hash, first group); the chunks: (x, z, where, bytes, cells). In a chunk: each
    cell's (y, x, z, 0) in it, then each one's bits, changed from the one before"""
    rows = np.packbits(table, axis=1, bitorder='little')
    chunks = defaultdict(list)
    for i, (x, y, z) in enumerate(cells.tolist()):
        chunks[x // CHUNK, z // CHUNK].append((y, x, z, i))
    head = struct.pack('<4s5I', b'SEE1', table.shape[1], STEP, CHUNK, len(meshes), len(chunks))
    head += b''.join(struct.pack('<3I', *m) for m in sorted(meshes))
    at, index, bodies = len(head) + len(chunks) * 20, b'', b''
    for (cx, cz), inside in sorted(chunks.items()):
        inside.sort()
        body = b''
        for y, x, z, _ in inside: body += struct.pack('<4b', y, x - cx * CHUNK, z - cz * CHUNK, 0)
        before = np.zeros_like(rows[0])
        for *_, i in inside:
            body += squeeze(rows[i] ^ before)
            before = rows[i]
        body += bytes(-len(body) % 4)
        index += struct.pack('<2i3I', cx, cz, at + len(bodies), len(body), len(inside))
        bodies += body
    path.write_bytes(head + index + bodies)
    sizes = [struct.unpack_from('<I', index, i * 20 + 12)[0] for i in range(len(chunks))]
    print(f'{path}: {path.stat().st_size >> 10} KB, {len(meshes)} meshes, '
          f'{len(chunks)} chunks of up to {max(sizes) >> 10} KB')

def convert_stage(name):
    t = Triangles(name)
    cells, seen, ever = look(t)
    labels, table = make_groups(t, seen, ever)
    never = sum(int((l == convert.NEVER_SEEN).sum()) for l in labels)
    print(f'stage {name}: {len(t.positions)} triangles, {never} never seen, '
          f'in {table.shape[1]} groups, {len(cells)} cells')
    convert.SIGHT.mkdir(parents=True, exist_ok=True)
    keys = np.array([mesh[:2] for mesh in t.meshes])
    np.savez(convert.SIGHT / f'{name}.npz', keys=keys, lengths=[len(l) for l in labels],
             labels=np.concatenate(labels))
    meshes, done = [], set()
    for path in stage.stage_files()[name]:
        if path.suffix.lower() != '.dat': continue
        convert.write(path)
        d = stage.contents(path)
        if convert.flat(d) is None: continue
        found = []
        convert.restrip(d, convert.groups_of(path), found)
        meshes += [m for m in found if m[0] not in done]
        done.update(m[0] for m in found)
    path = convert.PC / t.bin.relative_to(convert.GAME).with_suffix('.see')
    write_file(path, cells, table, meshes)

if __name__ == '__main__':
    if len(sys.argv) < 2: sys.exit(__doc__)
    build_sampler()
    convert.build_strips()
    for name in sys.argv[1:]: convert_stage(name)
