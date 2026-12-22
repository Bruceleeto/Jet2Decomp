#!/usr/bin/env python3
"""What the HEAP build's memory is used for.

    python3 tools/heap.py heap_40.txt                  by the part of the game that asked for it
    python3 tools/heap.py heap_40.txt --kinds          by what it is
    python3 tools/heap.py heap_40.txt --largest 30     the largest blocks, with their callers
    python3 tools/heap.py heap_40.txt --depth 3        by three callers and not one
"""
import argparse
from collections import defaultdict
from pathlib import Path
import subprocess

# the first that is among a block's callers
KINDS = [
    ('screen, depth and render targets', ('CreateOrResetDevice', 'CreateDepthSurface', 'CreateDepthBufferKey')),
    ('textures', ('CTextureSlots::', 'CMGameGL::LoadTexture')),
    ('meshes', ('MCreateVertexBuffer', 'MCreateIndexBuffer', 'MakeMeshBuffer', 'CBufferBase::Pack')),
    ('sounds', ('CSoundBuffer::',)),
    ('music streams', ('ADXStream', 'mwSnd', 'ADX')),
    ('files kept as they were read', ('BeginReadFromPath',)),
]

ROOT = Path(__file__).resolve().parent.parent


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('dump', type=Path)
    parser.add_argument('--binary', type=Path, default=ROOT / 'build/heap/jsrf-null')
    parser.add_argument('--depth', type=int, default=1)
    parser.add_argument('--kinds', action='store_true')
    parser.add_argument('--rows', type=int, default=40)
    parser.add_argument('--largest', type=int, default=0)
    options = parser.parse_args()
    lines = options.dump.read_text().splitlines()
    print(lines[0])
    blocks = [(int(size), frames) for size, *frames in (line.split() for line in lines[1:])]
    addresses = sorted({frame for _, frames in blocks for frame in frames if int(frame, 16) < 0x10000000})
    # a return address is after its call
    asked = '\n'.join(hex(int(a, 16) - 1) for a in addresses)
    out = subprocess.run(['addr2line', '-Cfse', str(options.binary)], input=asked, text=True, capture_output=True, check=True).stdout.splitlines()
    names = {}
    paths = subprocess.run(['addr2line', '-e', str(options.binary)], input=asked, text=True, capture_output=True, check=True).stdout.splitlines()
    for i, address in enumerate(addresses):
        if 'src/' in paths[i]:
            names[address] = f"{out[2 * i].split('(')[0]} ({out[2 * i + 1].split(' ')[0]})"

    def callers(frames):
        found = []
        for frame in frames:
            if frame in names and (not found or found[-1] != names[frame]):
                found.append(names[frame])
        return found or ['(not the game)']

    if options.largest:
        for size, frames in sorted(blocks, reverse=True)[:options.largest]:
            print(f'{size / 1024:9.1f} K  ' + ' < '.join(callers(frames)[:6]))
        return
    sums = defaultdict(lambda: [0, 0])
    for size, frames in blocks:
        chain = ' < '.join(callers(frames))
        if options.kinds:
            key = next((kind for kind, words in KINDS if any(word in chain for word in words)), 'the rest')
        else:
            key = ' < '.join(callers(frames)[:options.depth])
        entry = sums[key]
        entry[0] += size
        entry[1] += 1
    for name, (size, count) in sorted(sums.items(), key=lambda item: -item[1][0])[:options.rows]:
        print(f'{size / 1048576:7.2f} MB {count:6}  {name}')


if __name__ == '__main__':
    main()
