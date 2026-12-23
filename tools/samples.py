#!/usr/bin/env python3
"""Where the Dreamcast's CPU was, from the samples.bin that JSRF_SAMPLE writes (platform/dreamcast/sample.cpp): time by
function, who called the busiest, and the busiest lines. The ELF must be the one that took them.

  python3 tools/samples.py [pc/samples.bin] [jsrf.elf] [--lines N]"""
import argparse, bisect, collections, struct, subprocess

TOOLS = '/opt/toolchains/dc/sh-elf/bin/sh-elf-'
p = argparse.ArgumentParser()
p.add_argument('samples', nargs='?', default='pc/samples.bin')
p.add_argument('elf', nargs='?', default='jsrf.elf')
p.add_argument('--lines', type=int, default=40)
a = p.parse_args()

data = open(a.samples, 'rb').read()
hz, frames = struct.unpack_from('<II', data)
pairs = list(struct.iter_unpack('<II', data[8:]))
n = len(pairs)
frame = 1000 * n / hz / max(frames, 1)

symbols = []
for line in subprocess.run([TOOLS + 'nm', '-nC', a.elf], capture_output=True, text=True).stdout.splitlines():
    address, kind, name = line.split(' ', 2)
    if kind in 'tTwW':
        symbols.append((int(address, 16), name.split('(')[0] if not name.startswith('(') else name[:70]))
starts = [s[0] for s in symbols]

def where(address):
    i = bisect.bisect_right(starts, address & 0x1FFFFFFF | 0x80000000) - 1
    return symbols[i][1] if i >= 0 else '?'

functions = collections.Counter(where(pc) for pc, _ in pairs)
print(f'{n} samples, {frames} frames of about {frame:.0f} ms\n\n    %  ms/frame  function')
for name, k in functions.most_common(35):
    print(f'{100 * k / n:5.1f}  {frame * k / n:8.1f}  {name}')

print('\ncallers of the busiest (right only for what calls nothing itself)')
for name, k in functions.most_common(12):
    callers = collections.Counter(where(pr) for pc, pr in pairs if where(pc) == name)
    print(f'  {name}: ' + ', '.join(f'{c} {100 * j / k:.0f}%' for c, j in callers.most_common(4)))

places = collections.Counter(pc for pc, _ in pairs)
order = list(places)
out = subprocess.run([TOOLS + 'addr2line', '-e', a.elf], input='\n'.join(map(hex, order)), capture_output=True, text=True).stdout
lines = collections.Counter()
for pc, line in zip(order, out.splitlines()):
    lines[line.split('/')[-1].split(' ')[0], where(pc)] += places[pc]
print('\nbusiest lines')
for (line, name), k in lines.most_common(a.lines):
    print(f'{100 * k / n:5.1f}  {line:28} {name}')
