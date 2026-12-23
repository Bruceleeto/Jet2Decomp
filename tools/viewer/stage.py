"""A stage as the viewer wants it: every object of every region in its place, a triangle at a time, in the order and the
groups that tools/convert.py gives them. Read from game/, the disc's files."""
import io, json, re, struct, sys
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
import convert

U32 = convert.U32
FOLDER = convert.GAME / 'Media' / 'Stage'
SORTED, OWN_MATRIX, TRANSPARENT = 1, 2, 3          # StageObject::type; 0 is where its vertices are
# Of an edge between two triangles. REPEAT: the texture goes on but for whole repeats of it; SHADE: it goes on, and only the
# cel shade's coordinates or the normals differ
UV_SEAM, REPEAT_SEAM, SHADE_SEAM, TEXTURE_SEAM, OPEN = range(5)

def stage_files():
    """the files of each stage by its two digits"""
    stages = {}
    for path in sorted(FOLDER.rglob('*')):
        if found := re.fullmatch(r'stg(\d\d)_.*\.(dat|bin)', path.name.lower()): stages.setdefault(found[1], []).append(path)
    return {name: files for name, files in stages.items() if any(re.search(r'_\d\d\.dat$', p.name) for p in files)}

@lru_cache(8)
def contents(path):
    return path.read_bytes()

@lru_cache(1)
def every_texture():
    """where each texture id is, in all stages: a few are not in their own stage's files"""
    return {U32(contents(path), at): (path, at, end) for files in stage_files().values() for path in files
            for at, end in convert.parts(path, contents(path))[0]}

@lru_cache(4)
def stage_textures(name):
    return {U32(contents(path), at): (path, at, end) for path in stage_files()[name]
            for at, end in convert.parts(path, contents(path))[0]}

@lru_cache(1024)
def texture(name, texture_id):
    """(side, whether it has holes, the picture as a PNG), or None"""
    place = stage_textures(name).get(texture_id) or every_texture().get(texture_id)
    if not place: return None
    path, at, end = place
    d = contents(path)
    length, side, flags, _ = convert.record(d, at, end)
    texels = convert.decode(flags, side, d[at + 32:at + length])
    png = io.BytesIO()
    Image.fromarray(texels, 'RGBA').save(png, 'PNG', compress_level=1)
    return side, bool((texels[:, :, 3] < 128).any()), png.getvalue()


# ---- the regions: what can be seen from where, and what is in each (StageBin, CStageRegions) ----

def read_regions(d):
    base = U32(d, 0x10)
    groups, regions, count = struct.unpack_from('<3I', d, base)
    out = []
    for i in range(count):
        at = base + regions + i * 0x154
        subs, sub_count, visible, visible_count = struct.unpack_from('<4I', d, at + 0x90)
        objects, object_count = struct.unpack_from('<2I', d, base + groups + i * 8)
        volume = lambda place: struct.unpack_from('<36f', d, place)         # six points, then six normals
        out.append({
            'bounds': volume(at),
            'subs': [volume(base + subs + k * 0x90) for k in range(sub_count)],
            'visible': struct.unpack_from(f'<{visible_count}I', d, base + visible),
            'objects': [struct.unpack_from('<16f2i', d, base + objects + k * 0x50) for k in range(object_count)],
        })
    return out


# ---- models ----

def strip_starts(triangles):
    """whether each triangle begins a strip, as WriteStrips in platform/draw/pack.cpp finds them"""
    starts, length = np.ones(len(triangles), bool), 0
    before = None
    for i, (a, b, c) in enumerate(triangles.tolist()):
        if before:
            wanted = (before[2], before[1]) if length % 2 else (before[0], before[2])
            starts[i] = (a, b) != wanted
        length = 1 if starts[i] else length + 1
        before = (a, b, c)
    return starts

def triangles_of(indices, first, count, is_strip):
    """a part's triangles, which of them begin a strip, and which block of 128 each is in"""
    if not is_strip:
        block = (first // 3 + np.arange(count)) // convert.GROUP
        triangles = indices[first:first + count * 3].reshape(-1, 3)
        starts = strip_starts(triangles)
        starts[1:] |= block[1:] != block[:-1]
        return triangles, starts, block
    run = indices[first:first + count + 2]
    triangles = np.stack([run[:-2], run[1:-1], run[2:]], 1)
    odd = np.arange(len(triangles)) % 2 == 1
    triangles[odd] = triangles[odd][:, [1, 0, 2]]
    a, b, c = triangles.T
    real = (a != b) & (b != c) & (a != c)
    starts = np.ones(len(triangles), bool)
    starts[1:] = ~real[:-1]                              # one begins after the triangles without area that join two
    return triangles[real], starts[real], (np.arange(len(triangles)) // convert.GROUP)[real]

class Model:
    def __init__(self, d, head, base, nodes):
        self.kind, self.id, _, self.mode, names = struct.unpack_from('<5I', d, head)
        self.names = struct.unpack_from(f'<{names}I', d, head + 20)
        self.parts, self.shadows = [], 0                 # shadows: triangles of shadow volumes, which the PVR's renderer leaves out
        for node in range(base, base + nodes * 0x80, 0x80):
            if U32(d, node): self.read_mesh(d, base, node)

    def read_mesh(self, d, base, node):
        at, count, form, stride, indices, index_count, kind = struct.unpack_from('<7I', d, base + U32(d, node))
        if kind > 1 or not count or not index_count: return
        vertices = np.frombuffer(d, np.uint8, count * stride, base + at).reshape(count, stride)
        positions = vertices[:, :12].copy().view('<f4')
        uvs = np.zeros((count, 2), '<f4')
        if form >> 8 & 15:
            place = stride - 8 * (form >> 8 & 15)
            uvs = np.nan_to_num(vertices[:, place:place + 8].copy().view('<f4'))
        indices = np.frombuffer(d, '<u2', index_count, base + indices).astype(np.int64)
        ranges = [(index_count - 2 if kind else index_count // 3, 0, U32(d, node + 0x0C))]
        if part_count := U32(d, node + 0x74):
            parts = base + U32(d, node + 0x70)
            ranges = []
            for i in range(part_count):
                triangles, first, _, name = struct.unpack_from('<4I', d, parts + i * 0x20)
                ranges.append((triangles, first, name))
        for triangles, first, name in ranges:
            found, starts, block = triangles_of(indices, first, triangles, kind == 1)
            if not len(found): continue
            texture_id = self.names[name] if name < len(self.names) else 0
            if self.mode == 2 and not texture_id:
                self.shadows += len(found)
                continue
            self.parts.append({
                'texture': texture_id, 'is_strip': kind == 1, 'starts': starts, 'block': block,
                'positions': positions[found], 'uvs': uvs[found], 'vertices': found,
                'content': vertices[found],              # the whole vertices, to tell which are the same
            })

def edges_of(model):
    """the edges that no strip can cross: two ends of each, and why"""
    if not model.parts: return np.empty((0, 2, 3), '<f4'), np.empty(0, np.uint8)
    positions = np.concatenate([p['positions'] for p in model.parts]).reshape(-1, 3)
    width = max(p['content'].shape[2] for p in model.parts)
    content = np.concatenate([np.pad(p['content'].reshape(-1, p['content'].shape[2]), ((0, 0), (0, width - p['content'].shape[2])))
                              for p in model.parts])
    textures = np.concatenate([np.full(len(p['positions']), i) for i, p in enumerate(model.parts)])
    names = np.array([p['texture'] for p in model.parts])[textures]
    uvs = np.concatenate([p['uvs'] for p in model.parts]).reshape(-1, 2)
    _, place = np.unique(positions, axis=0, return_inverse=True)
    _, whole = np.unique(np.ascontiguousarray(content).view(f'V{width}')[:, 0], return_inverse=True)
    place, whole = place.reshape(-1, 3), whole.reshape(-1, 3)
    begin = np.arange(len(place) * 3)
    end = begin // 3 * 3 + (begin % 3 + 1) % 3
    a, b = place.reshape(-1)[begin], place.reshape(-1)[end]
    turned = a > b
    begin, end = np.where(turned, end, begin), np.where(turned, begin, end)
    a, b = np.minimum(a, b), np.maximum(a, b)
    order = np.lexsort((b, a))
    a, b, begin, end = a[order], b[order], begin[order], end[order]
    last = np.append((a[1:] != a[:-1]) | (b[1:] != b[:-1]), True)
    first = np.append(True, last[:-1])
    ends, kinds = [], []
    alone = first & last
    ends.append(np.stack([positions[begin[alone]], positions[end[alone]]], 1))
    kinds.append(np.full(alone.sum(), OPEN))
    # each with the one after it of the same edge
    one = np.nonzero(~last)[0]
    two = one + 1
    whole, triangle = whole.reshape(-1), lambda corner: corner // 3
    same = (whole[begin[one]] == whole[begin[two]]) & (whole[end[one]] == whole[end[two]])
    differs = names[triangle(begin[one])] != names[triangle(begin[two])]
    seam = ~same | differs
    ends.append(np.stack([positions[begin[one[seam]]], positions[end[one[seam]]]], 1))
    goes_on = (uvs[begin[one]] == uvs[begin[two]]).all(1) & (uvs[end[one]] == uvs[end[two]]).all(1)
    jump = np.stack([uvs[begin[one]] - uvs[begin[two]], uvs[end[one]] - uvs[end[two]]], 1)
    repeats = (abs(jump - jump.round()) < 0.004).all((1, 2)) & (abs(jump[:, 0] - jump[:, 1]) < 0.004).all(1)
    kinds.append(np.select([differs, goes_on, repeats], [TEXTURE_SEAM, SHADE_SEAM, REPEAT_SEAM], UV_SEAM)[seam])
    return np.concatenate(ends).astype('<f4'), np.concatenate(kinds).astype(np.uint8)

def joined(models):
    """strips and vertices the lists of these models have now, with the shade's coordinates joined,
    with the textures joined as well, and by place alone: as good as any coordinates could make it"""
    meshes = {'now': [], 'shade': [], 'textures': [], 'places': []}
    for model in models:
        parts = [p for p in model.parts if not p['is_strip']]
        pictures = []
        for p in parts:
            content = p['content'].reshape(-1, p['content'].shape[2])
            places = p['positions'].reshape(-1, 3)
            meshes['now'].append(welded(places, content))
            picture = np.concatenate([places, p['uvs'].reshape(-1, 2)], 1)
            meshes['shade'].append(welded(places, as_bytes(picture)))
            pictures.append(picture)
        if parts:
            picture = np.concatenate(pictures)
            places = np.ascontiguousarray(picture[:, :3])
            meshes['textures'].append(welded(places, as_bytes(picture)))
            meshes['places'].append(welded(places, as_bytes(places)))
    out = {}
    for name, asked in meshes.items():
        strips = vertices = triangles = 0
        for (_, indices, _), new in zip(asked, convert.strip_order(asked)):
            new = new.reshape(-1, 3)
            blocks = [new[i:i + convert.GROUP] for i in range(0, len(new), convert.GROUP)]
            strips += sum(int(strip_starts(b).sum()) for b in blocks)
            vertices += sum(len(np.unique(b)) for b in blocks)
            triangles += len(new)
        out[name] = {'strips': strips, 'vertices': vertices, 'triangles': triangles}
    return out

def as_bytes(numbers):
    return np.ascontiguousarray(numbers + 0.0).view(np.uint8)        # + 0.0: -0 is 0

def welded(places, content):
    """the mesh of these corners with those of the same content made one, as strip_order takes it"""
    keys = np.ascontiguousarray(content).view(f'V{content.shape[1]}')[:, 0]
    _, first, indices = np.unique(keys, return_index=True, return_inverse=True)
    return places[first].astype('<f4'), indices.astype(np.uint32), [(0, len(indices) // 3)]


# ---- all of it ----

def read_models(name):
    models = {}
    for path in stage_files()[name]:
        d = contents(path)
        if not re.search(r'_\d\d\.dat$', path.name) or convert.flat(d) is None: continue
        d = convert.restrip(d)
        for head, base, nodes in convert.stage_models(d):
            if U32(d, head + 4) not in models: models[U32(d, head + 4)] = Model(d, head, base, nodes)
    return models

def build(name):
    """a stage as bytes: the length of the JSON, the JSON, and the arrays it lists"""
    convert.build_strips()
    models = read_models(name)
    regions = read_regions(contents(next(p for p in stage_files()[name] if p.name.lower().endswith('_.bin'))))
    corners, uvs, tri_part, tri_block, tri_strip = [], [], [], [], []
    boxes, block_info, line_ends, line_kinds = [], [], [], []
    objects, parts, textures = [], [], []
    edges = {}
    triangle = strip = shadows = 0
    for number, region in enumerate(regions):
        for *matrix, model_id, kind in region.pop('objects'):
            if model_id not in models: continue
            model = models[model_id]
            shadows += model.shadows
            matrix = np.array(matrix).reshape(4, 4) if kind in (SORTED, OWN_MATRIX) else np.eye(4)
            place = lambda p: (p @ matrix[:3, :3] + matrix[3, :3]).astype('<f4')
            objects.append({'region': number, 'model': model_id, 'type': kind, 'mode': model.mode})
            for part in model.parts:
                if part['texture'] not in textures: textures.append(part['texture'])
                positions, count = place(part['positions']), len(part['positions'])
                blocks, block = np.unique(part['block'], return_inverse=True)
                for i in range(len(blocks)):
                    inside = np.nonzero(block == i)[0]
                    these = positions[inside].reshape(-1, 3)
                    boxes.append(np.concatenate([these.min(0), these.max(0)]))
                    block_info.append((triangle + inside[0], len(inside), len(np.unique(part['vertices'][inside])), len(parts)))
                tri_block.append(len(block_info) - len(blocks) + block)
                tri_part.append(np.full(count, len(parts)))
                tri_strip.append(strip - 1 + np.cumsum(part['starts']))
                strip += int(part['starts'].sum())
                spans = part['uvs'] - np.floor(part['uvs'].min(1, keepdims=True) + 1e-3)
                parts.append({'object': len(objects) - 1, 'texture': textures.index(part['texture']), 'first': triangle, 'count': count,
                              'tiled': int((spans.max((1, 2)) > 1.01).sum())})
                corners.append(positions.reshape(-1, 3))
                uvs.append(part['uvs'].reshape(-1, 2))
                triangle += count
            if model_id not in edges: edges[model_id] = edges_of(model)
            ends, kinds = edges[model_id]
            line_ends.append(place(ends).reshape(-1, 3))
            line_kinds.append(kinds)
    found = [texture(name, t) for t in textures]
    about = {
        'name': name, 'triangles': triangle, 'strips': strip, 'shadows': shadows, 'objects': objects, 'parts': parts, 'regions': regions,
        'textures': [{'id': f'{t:08x}', 'side': f[0] if f else 0, 'holes': bool(f and f[1])} for t, f in zip(textures, found)],
        'joined': joined({o['model']: models[o['model']] for o in objects}.values()),
    }
    arrays = {
        'positions': np.concatenate(corners).astype('<f4'), 'uvs': np.concatenate(uvs).astype('<f4'),
        'part': np.concatenate(tri_part).astype('<u4'), 'block': np.concatenate(tri_block).astype('<u4'),
        'strip': np.concatenate(tri_strip).astype('<u4'), 'blocks': np.array(block_info, '<u4'), 'boxes': np.array(boxes, '<f4'),
        'lines': np.concatenate(line_ends).astype('<f4'), 'lineKinds': np.concatenate(line_kinds).astype('<u4'),
    }
    about['arrays'], at = {}, 0
    for key, array in arrays.items():
        about['arrays'][key] = [array.dtype.kind, at, array.size]
        at += array.nbytes
    text = json.dumps(about).encode()
    text += b' ' * (-len(text) % 4)
    return struct.pack('<I', len(text)) + text + b''.join(a.tobytes() for a in arrays.values())
