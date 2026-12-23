"""Run by Blender for tools/export_stage.py: fills flat outlines, holes and all, with triangles.
blender -b --python-exit-code 1 -P tools/triangulate.py -- IN.json OUT.json"""
import json, sys
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt

INSIDE_WITH_HOLES = 2

def fill(points, edges):
    """triangles by the numbers of the points, or None if it needed points of its own"""
    _, _, faces, origins, _, _ = delaunay_2d_cdt([Vector(p) for p in points], edges, [], INSIDE_WITH_HOLES, 1e-4)
    if any(not o for o in origins): return None
    return [[origins[i][0] for i in face] for face in faces]

source, target = sys.argv[sys.argv.index('--') + 1:]
outlines = json.load(open(source))
json.dump([fill(o['points'], o['edges']) for o in outlines], open(target, 'w'))
