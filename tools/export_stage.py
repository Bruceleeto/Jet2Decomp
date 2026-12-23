#!/usr/bin/env python3
"""A stage as glTF, for Blender: as it is, and with each flat wall made of as few triangles as its outline needs.

    tools/export_stage.py 12        export/stage12.glb and export/stage12_original.glb

Where a wall's pieces show one texture that runs on, it keeps it. Where they were cut from different places, the wall gets a
picture of its own, at no more than BAKED_SIDE texels a side. The files are of the game's data: never commit them."""
import io, json, struct, subprocess, sys, tempfile
from collections import Counter, defaultdict
from multiprocessing import get_context
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / 'viewer'))
import stage

OUT = HERE.parent / 'export'
SCALE = 0.01             # Blender shows nothing farther than 1000
SAME_PLACE = 0.05        # in the game's units
SAME_PLANE = 0.99995     # of two normals, multiplied
BAKED_DETAIL = 0.5       # of the original's texels a unit
BAKED_SIDE = 128
TOO_BLURRED = 1.5        # a wall that would need so many times BAKED_SIDE stays as it is
PAGE = 1024
BORDER = 2


# ---- reading ----

class Stage:
    def __init__(self, name):
        data = stage.build(name)
        length = struct.unpack_from('<I', data)[0]
        self.about = json.loads(data[4:4 + length])
        def array(key):
            kind, at, size = self.about['arrays'][key]
            return np.frombuffer(data, '<f4' if kind == 'f' else '<u4', size, 4 + length + at)
        self.positions = array('positions').reshape(-1, 3, 3).astype(float)
        self.uvs = array('uvs').reshape(-1, 3, 2).astype(float)
        parts, part = self.about['parts'], array('part')
        self.object = np.array([p['object'] for p in parts])[part]
        self.texture = np.array([p['texture'] for p in parts])[part]
        self.pictures = []
        for t in self.about['textures']:
            found = stage.texture(name, int(t['id'], 16)) if t['side'] else None
            self.pictures.append(Image.open(io.BytesIO(found[2])).convert('RGBA') if found else Image.new('RGBA', (4, 4), (128, 128, 128, 255)))
        self.sides = np.array([p.width for p in self.pictures])
        self.holes = np.array([t['holes'] for t in self.about['textures']])
        cross = np.cross(self.positions[:, 1] - self.positions[:, 0], self.positions[:, 2] - self.positions[:, 0])
        double = np.linalg.norm(cross, axis=1)
        self.area = double / 2
        self.normal = cross / np.maximum(double, 1e-9)[:, None]
        types = np.array([o['type'] for o in self.about['objects']])
        self.mergeable = (types[self.object] == 0) & ~self.holes[self.texture] & (self.area > 1e-3)


# ---- which triangles are one wall ----

def number_places(s):
    """each corner's number, the same for corners in one place, and the places"""
    corners = s.positions.reshape(-1, 3)
    _, first, numbers = np.unique(np.round(corners / SAME_PLACE).astype(np.int64), axis=0, return_index=True, return_inverse=True)
    return numbers.reshape(-1, 3), corners[first]

def split_edges(triangles, corners, places):
    """each triangle's outline as (from, to) edges, cut wherever another's corner lies on one"""
    tree_of = np.unique(corners[triangles])
    tree = cKDTree(places[tree_of])
    cache = {}
    def cut(a, b):
        key = (min(a, b), max(a, b))
        if key not in cache:
            start, along = places[key[0]], places[key[1]] - places[key[0]]
            length = np.linalg.norm(along)
            near = tree_of[tree.query_ball_point(start + along / 2, length / 2)]
            share = (places[near] - start) @ along / max(length * length, 1e-9)
            away = np.linalg.norm(places[near] - start - share[:, None] * along, axis=1)
            on = (away < SAME_PLACE) & (share * length > SAME_PLACE) & ((1 - share) * length > SAME_PLACE)
            cache[key] = near[on][np.argsort(share[on])].tolist()
        between = cache[key] if a == key[0] else cache[key][::-1]
        return list(zip([a, *between], [*between, b]))
    return {t: [e for k in range(3) for e in cut(corners[t, k], corners[t, (k + 1) % 3])] for t in triangles.tolist()}

def runs_on(s, a, b, uv_at):
    """whether two triangles show one texture without a jump: each's coordinates, carried on, meet the other's corners"""
    if s.texture[a] != s.texture[b]: return False
    error = abs(uv_at(a, s.positions[b]) - s.uvs[b]).max()
    return error * s.sides[s.texture[a]] < 1

def uv_mapping(s):
    """a function of a triangle and points: the triangle's texture coordinates there"""
    cache = {}
    def uv_at(t, points):
        if t not in cache:
            p = s.positions[t]
            across = np.stack([p[1] - p[0], p[2] - p[0]], 1)
            cache[t] = (p[0], np.linalg.pinv(across), np.stack([s.uvs[t, 1] - s.uvs[t, 0], s.uvs[t, 2] - s.uvs[t, 0]]))
        start, inverse, spans = cache[t]
        return s.uvs[t, 0] + (points - start) @ inverse.T @ spans
    return uv_at

def walls(triangles, edges, joins):
    """the triangles in lists that are joined across edges, where joins(a, b)"""
    parent = {t: t for t in edges}
    def root(t):
        while parent[t] != t:
            parent[t] = parent[parent[t]]
            t = parent[t]
        return t
    sides = defaultdict(list)
    for t in triangles.tolist():
        for a, b in edges[t]: sides[min(a, b), max(a, b)].append((t, a < b))
    for users in sides.values():
        forward, back = ([t for t, f in users if f == way] for way in (True, False))
        for a in forward:
            for b in back:
                if root(a) != root(b) and joins(a, b): parent[root(a)] = root(b)
    out = defaultdict(list)
    for t in triangles.tolist(): out[root(t)].append(t)
    return list(out.values())


# ---- a wall's outline ----

def outline(s, wall, edges, places):
    """the corners an outline needs, flat, and its edges; None if the wall is not flat or crosses itself"""
    normal = (s.normal[wall] * s.area[wall][:, None]).sum(0)
    normal /= np.linalg.norm(normal)
    right = np.cross([0, 1, 0], normal)
    right = right / np.linalg.norm(right) if np.linalg.norm(right) > 0.1 else np.array([1.0, 0, 0])
    right -= normal * (right @ normal)
    right /= np.linalg.norm(right)
    up = np.cross(normal, right)
    heights = s.positions[wall].reshape(-1, 3) @ normal
    if np.ptp(heights) > 0.5: return None
    directed = Counter(e for t in wall for e in edges[t])
    if max(directed.values()) > 1: return None
    border = [(a, b) for a, b in directed if (b, a) not in directed]
    after, before = defaultdict(list), defaultdict(list)
    for a, b in border:
        after[a].append(b)
        before[b].append(a)
    for v in list(after):
        if len(after[v]) != 1 or len(before[v]) != 1: continue
        a, b = before[v][0], after[v][0]
        if a == b: continue
        one, two = places[v] - places[a], places[b] - places[v]
        if np.linalg.norm(np.cross(one, two)) > SAME_PLACE * np.linalg.norm(places[b] - places[a]) or one @ two <= 0: continue
        after[a][after[a].index(v)] = b
        before[b][before[b].index(v)] = a
        del after[v], before[v]
    corners = sorted(after)
    number = {v: i for i, v in enumerate(corners)}
    middle = places[corners].mean(0)
    flat = np.stack([(places[corners] - middle) @ right, (places[corners] - middle) @ up], 1)
    return {'corners': corners, 'points': flat.tolist(), 'edges': [(number[a], number[b]) for a in after for b in after[a]],
            'right': right, 'up': up, 'middle': middle, 'normal': normal, 'area': s.area[wall].sum(), 'wall': wall}

def fill(outlines):
    """each outline's triangles, by Blender; None where they do not cover what the wall did"""
    with tempfile.TemporaryDirectory() as folder:
        source, target = Path(folder, 'in.json'), Path(folder, 'out.json')
        source.write_text(json.dumps([{'points': o['points'], 'edges': o['edges']} for o in outlines]))
        subprocess.run(['blender', '-b', '--factory-startup', '--python-exit-code', '1', '-P', HERE / 'triangulate.py', '--', source, target],
                       check=True, stdout=subprocess.DEVNULL)
        filled = json.loads(target.read_text())
    for o, faces in zip(outlines, filled):
        o['faces'] = None
        if not faces: continue
        faces, p = np.array(faces), np.array(o['points'])
        one, two = p[faces[:, 1]] - p[faces[:, 0]], p[faces[:, 2]] - p[faces[:, 0]]
        areas = (one[:, 0] * two[:, 1] - one[:, 1] * two[:, 0]) / 2
        if abs(abs(areas).sum() - o['area']) > 0.01 * o['area'] + 0.5: continue
        faces[areas < 0] = faces[areas < 0][:, [0, 2, 1]]
        o['faces'] = faces


# ---- pictures for walls cut from many places ----

def baked_size(s, o):
    """the texels across and down that a wall's picture should have"""
    texels = sum(abs(np.linalg.det(s.uvs[t, 1:] - s.uvs[t, 0])) / 2 * s.sides[s.texture[t]] ** 2 for t in o['wall'])
    return np.ptp(np.array(o['points']), axis=0) * np.sqrt(texels / o['area']) * BAKED_DETAIL

def bake(s, o, uv_at):
    """a picture of a wall, and where in it the outline's points are"""
    points = np.array(o['points'])
    low, size = points.min(0), np.ptp(points, axis=0)
    width, height = np.clip(np.ceil(baked_size(s, o)), 4, BAKED_SIDE).astype(int)
    unit = np.maximum(size, 1e-6) / (width, height)
    picture = np.zeros((height, width, 3), np.uint8)
    nearest = np.full((height, width), np.inf)
    x, y = np.meshgrid(np.arange(width) + 0.5, np.arange(height) + 0.5)
    flat = np.stack([x, y], -1) * unit + low
    spots = o['middle'] + flat[..., :1] * o['right'] + flat[..., 1:] * o['up']
    for t in o['wall']:
        corners = np.stack([(s.positions[t] - o['middle']) @ o['right'], (s.positions[t] - o['middle']) @ o['up']], 1)
        first = np.clip(np.floor((corners.min(0) - low) / unit).astype(int) - 2, 0, None)
        last = np.ceil((corners.max(0) - low) / unit).astype(int) + 2
        here = np.s_[first[1]:last[1], first[0]:last[0]]
        outside = np.full(nearest[here].shape, -np.inf)          # how far out of the triangle each texel is
        turn = np.sign(np.linalg.det(np.stack([corners[1] - corners[0], corners[2] - corners[0]]))) or 1
        for k in range(3):
            a, along = corners[k], corners[(k + 1) % 3] - corners[k]
            from_a = flat[here] - a
            cross = along[0] * from_a[..., 1] - along[1] * from_a[..., 0]
            outside = np.maximum(outside, -turn * cross / max(np.linalg.norm(along), 1e-9))
        outside = np.maximum(outside, 0)
        mine = outside < nearest[here]
        mine &= outside < 3 * unit.max()
        if not mine.any(): continue
        source = np.asarray(s.pictures[s.texture[t]])
        side = source.shape[0]
        colour = 0
        # four samples a texel, for it covers about that many of the original's
        for dx, dy in ((-0.25, -0.25), (0.25, -0.25), (-0.25, 0.25), (0.25, 0.25)):
            shifted = spots[here][mine] + dx * unit[0] * o['right'] + dy * unit[1] * o['up']
            uv = np.floor(uv_at(t, shifted) * side).astype(int) % side
            colour = colour + source[uv[:, 1], uv[:, 0], :3].astype(float)
        picture[here][mine] = colour / 4
        nearest[here][mine] = outside[mine]
    if np.isinf(nearest).any() and not np.isinf(nearest).all():
        picture[np.isinf(nearest)] = picture[~np.isinf(nearest)].mean(0)
    return picture, (points - low) / unit

def pack(pictures):
    """the pictures on pages, tallest first: the pages, and each one's (page, x, y)"""
    pages, where = [], [None] * len(pictures)
    x = y = row = PAGE
    for i in sorted(range(len(pictures)), key=lambda i: (-pictures[i].shape[0], -pictures[i].shape[1])):
        padded = np.pad(pictures[i], ((BORDER, BORDER), (BORDER, BORDER), (0, 0)), 'edge')
        height, width = padded.shape[:2]
        if x + width > PAGE: x, y, row = 0, y + row, 0
        if y + height > PAGE:
            pages.append(np.zeros((PAGE, PAGE, 3), np.uint8))
            x, y, row = 0, 0, 0
        pages[-1][y:y + height, x:x + width] = padded
        where[i] = (len(pages) - 1, x + BORDER, y + BORDER)
        x += width
        row = max(row, height)
    return pages, where


# ---- all of it ----

def walls_of_object(number):
    """an object's walls of one texture; and those of any, each with which of the first are in it"""
    s, corners, places, uv_at = SHARED
    flat = lambda a, b: s.normal[a] @ s.normal[b] > SAME_PLANE
    triangles = np.nonzero((s.object == number) & s.mergeable)[0]
    if not len(triangles): return [], []
    edges = split_edges(triangles, corners, places)
    small, large, small_of = [], [], {}
    for wall in walls(triangles, edges, lambda a, b: flat(a, b) and runs_on(s, a, b, uv_at)):
        for t in wall: small_of[t] = len(small)
        small.append((outline(s, wall, edges, places) if len(wall) > 1 else None) or {'wall': wall, 'points': [], 'edges': []})
    for wall in walls(triangles, edges, flat):
        inside = {small_of[t] for t in wall}
        o = outline(s, wall, edges, places) if len(inside) > 1 else None
        if o: large.append((o, inside))
    return small, large

def reduce(s):
    """(object, material, positions, uvs) of each lot of triangles, and the pictures: the stage's, then the pages"""
    global SHARED
    corners, places = number_places(s)
    uv_at = uv_mapping(s)
    SHARED = s, corners, places, uv_at
    small, large = [], []
    with get_context('fork').Pool(6) as pool:
        for some, wide in pool.imap(walls_of_object, range(len(s.about['objects']))):
            small += some
            large += [(o, [some[i] for i in inside]) for o, inside in wide]
    fill([o for o in small if o['points']] + [o for o, _ in large])
    count = lambda o: min(len(o['faces']), len(o['wall'])) if o.get('faces') is not None else len(o['wall'])
    lots, baked, done = [], [], set()
    for o, inside in large:
        if o['faces'] is None or len(o['faces']) >= sum(count(i) for i in inside): continue
        if baked_size(s, o).max() > BAKED_SIDE * TOO_BLURRED: continue
        baked.append(o)
        done.update(id(i) for i in inside)
    keep = np.nonzero(~s.mergeable)[0].tolist()
    for o in small:
        if id(o) in done: continue
        if count(o) == len(o['wall']):
            keep += o['wall']
            continue
        t = o['wall'][0]
        spots = places[o['corners']][o['faces']]
        lots.append((s.object[t], s.texture[t], spots, uv_at(t, spots.reshape(-1, 3)).reshape(-1, 3, 2)))
    keep = np.array(keep)
    for number, texture in np.unique(np.stack([s.object[keep], s.texture[keep]], 1), axis=0):
        these = keep[(s.object[keep] == number) & (s.texture[keep] == texture)]
        lots.append((number, texture, s.positions[these], s.uvs[these]))
    pictures = [bake(s, o, uv_at) for o in baked]
    pages, where = pack([p for p, _ in pictures])
    for o, (_, uvs), (page, x, y) in zip(baked, pictures, where):
        lots.append((s.object[o['wall'][0]], len(s.pictures) + page, places[o['corners']][o['faces']], ((uvs + (x, y)) / PAGE)[o['faces']]))
    print(f'{len(baked)} walls have a new picture, on {len(pages)} pages of {PAGE}x{PAGE}')
    return lots, s.pictures + [Image.fromarray(p) for p in pages]

def original(s):
    return [(o, t, s.positions[these], s.uvs[these]) for o in range(len(s.about['objects'])) for t in np.unique(s.texture[s.object == o])
            for these in [np.nonzero((s.object == o) & (s.texture == t))[0]]], s.pictures

def write(path, s, lots, pictures):
    """a .glb, and what it has: triangles, vertices, strips"""
    data, views, accessors, meshes, nodes = bytearray(), [], [], [], []
    def view(content):
        views.append({'buffer': 0, 'byteOffset': len(data), 'byteLength': len(content)})
        data.extend(content + bytes(-len(content) % 4))
        return len(views) - 1
    def accessor(array, component, kind, **more):
        accessors.append({'bufferView': view(array.tobytes()), 'componentType': component, 'count': len(array), 'type': kind, **more})
        return len(accessors) - 1
    of_object = defaultdict(lambda: defaultdict(list))
    for number, material, positions, uvs in lots: of_object[int(number)][int(material)].append((positions, uvs))
    used = sorted({m for materials in of_object.values() for m in materials})
    asked = []
    for number, materials in sorted(of_object.items()):
        primitives = []
        for material, pieces in sorted(materials.items()):
            positions, uvs = (np.concatenate(x).reshape(-1, n) for x, n in zip(zip(*pieces), (3, 2)))
            whole = np.concatenate([positions * (1, 1, -1) * SCALE, uvs], 1).astype('<f4') + 0
            vertices, indices = np.unique(whole, axis=0, return_inverse=True)
            indices = indices.reshape(-1, 3)[:, [0, 2, 1]].astype('<u4')       # the other way round, as z is
            asked.append((vertices[:, :3], indices.reshape(-1), [(0, len(indices))]))
            position = vertices[:, :3]
            primitives.append({'attributes': {
                'POSITION': accessor(position, 5126, 'VEC3', min=position.min(0).tolist(), max=position.max(0).tolist()),
                'TEXCOORD_0': accessor(vertices[:, 3:].copy(), 5126, 'VEC2')},
                'indices': accessor(indices.reshape(-1), 5125, 'SCALAR'), 'material': used.index(material)})
        about = s.about['objects'][number]
        nodes.append({'mesh': len(meshes), 'name': f"region{about['region']:02}_object{number:03}_model{about['model']}"})
        meshes.append({'primitives': primitives, 'name': nodes[-1]['name']})
    images, materials = [], []
    for m in used:
        png = io.BytesIO()
        pictures[m].save(png, 'PNG')
        name = s.about['textures'][m]['id'] if m < len(s.pictures) else f'baked{m - len(s.pictures):02}'
        images.append({'bufferView': view(png.getvalue()), 'mimeType': 'image/png', 'name': name})
        material = {'name': name, 'pbrMetallicRoughness': {'baseColorTexture': {'index': len(materials)}, 'metallicFactor': 0, 'roughnessFactor': 1}}
        if m < len(s.pictures) and s.holes[m]: material.update(alphaMode='MASK', alphaCutoff=0.5)
        materials.append(material)
    text = json.dumps({
        'asset': {'version': '2.0'}, 'scene': 0, 'scenes': [{'nodes': list(range(len(nodes)))}], 'nodes': nodes, 'meshes': meshes,
        'accessors': accessors, 'bufferViews': views, 'buffers': [{'byteLength': len(data)}], 'images': images, 'materials': materials,
        'textures': [{'source': i, 'sampler': 0} for i in range(len(images))], 'samplers': [{'wrapS': 10497, 'wrapT': 10497}],
    }).encode()
    text += b' ' * (-len(text) % 4)
    chunks = struct.pack('<2I', len(text), 0x4E4F534A) + text + struct.pack('<2I', len(data), 0x004E4942) + data
    path.write_bytes(struct.pack('<4sII', b'glTF', 2, 12 + len(chunks)) + chunks)
    strips = sum(int(stage.strip_starts(new.reshape(-1, 3)).sum()) for new in stage.convert.strip_order(asked))
    triangles, vertices = sum(len(a[1]) // 3 for a in asked), sum(len(a[0]) for a in asked)
    print(f'{path}: {triangles} triangles, {vertices} vertices, {strips} strips, {triangles / strips:.2f} triangles a strip')

if __name__ == '__main__':
    if len(sys.argv) != 2: sys.exit(__doc__)
    OUT.mkdir(exist_ok=True)
    s = Stage(sys.argv[1])
    write(OUT / f'stage{sys.argv[1]}_original.glb', s, *original(s))
    write(OUT / f'stage{sys.argv[1]}.glb', s, *reduce(s))
