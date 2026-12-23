// Vertices of 12 bytes, where Direct3D's have 28: for the meshes that are only drawn, in the renderers whose files are
// converted. A position is 16 bits an axis on a grid of the whole mesh, whose steps are powers of two and whose origin is
// a multiple of them, so that meshes that meet still do. The scenery's second coordinates only say where in a row of
// shades it is: a coordinate that is the same in all of the mesh is kept once.
//   position 6 bytes, normal 4 (octahedral), colours 4 each, texture coordinates 2 for each that differs
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include "draw.h"

namespace {
static_assert(sizeof(Packed) % 32 == 0, "the vertices are to start on a cache line");

struct Format {
	bool normal;
	UINT colours, sets;
	UINT Whole() const { return 12 + normal * 12 + colours * 4 + sets * 8; }
	// of the i-th of FLOATS, in floats
	UINT Offset(UINT i) const { return i < 3 ? i : normal * 3 + colours + i; }
	UINT Floats() const { return 3 + sets * 2; }
};
// Those with a plain position and pairs of coordinates
bool Read(DWORD format, Format * f) {
	f->normal = format & 0x10;
	f->colours = !!(format & 0x40) + !!(format & 0x80);
	f->sets = format >> 8 & 15;
	return (format & 0xE) == 2 && !(format & ~0xFDEu) && f->sets <= SETS;
}

const float COARSEST[2] = { 1 / 8.0f, 1 / 512.0f };   // of a position, and of a coordinate: half a texel of 256

// The header; false if the mesh is too large for it, or is not smaller packed
bool Describe(const float * vertices, UINT count, DWORD format, Packed * p) {
	Format f;
	if (!count || !Read(format, &f)) return false;
	memset(p, 0, sizeof *p);
	p->format = format, p->whole = f.Whole(), p->count = count;
	p->stride = f.normal * 4 + f.colours * 4;
	for (UINT i = 0; i < f.Floats(); i++) {
		const float * v = vertices + f.Offset(i);
		float low = *v, high = *v;
		for (UINT n = 0; n < count; n++, v += p->whole / 4) {
			if (!(fabsf(*v) < 1e6f)) return false;
			low = std::min(low, *v), high = std::max(high, *v);
		}
		if (low == high && i >= 3) {
			p->origin[i] = low;
			continue;
		}
		float step = 1 / 65536.0f;
		while (ceilf(high / step) - floorf(low / step) > 65535) step *= 2;
		if (step > COARSEST[i >= 3]) return false;
		p->step[i] = step, p->origin[i] = floorf(low / step) * step;
		p->stride += 2;
	}
	return sizeof *p + p->stride * count < p->whole * count;
}

uint32_t s_hash;                     // of the places of the mesh last packed: its indices follow
uint32_t Hash(uint32_t hash, uint32_t word) { return (hash ^ word) * 0x01000193; }   // FNV-1a, as in tools/convert.py

int16_t Signed(float x) { return (int16_t)lrintf(std::min(std::max(x, -1.0f), 1.0f) * 32767); }
}  // namespace

UINT RenderPackedSize(const void * vertices, UINT count, DWORD format) {
	Packed p;
	return g_packVertices && Describe((const float *)vertices, count, format, &p) ? sizeof p + p.stride * count : 0;
}

void RenderPack(const void * vertices, UINT count, DWORD format, void * out) {
	Packed & p = *(Packed *)out;
	Format f;
	Describe((const float *)vertices, count, format, &p);
	Read(format, &f);
	uint16_t * to = (uint16_t *)(&p + 1);
	const float * v = (const float *)vertices;
	s_hash = 0x811C9DC5;
	for (UINT n = 0; n < count; n++, v += p.whole / 4) {
		for (int axis = 0; axis < 3; axis++) s_hash = Hash(s_hash, ((const uint32_t *)v)[axis]);
		for (UINT i = 0; i < f.Floats(); i++) {
			if (p.step[i]) *to++ = (uint16_t)lrintf((v[f.Offset(i)] - p.origin[i]) / p.step[i]);
			if (i != 2) continue;
			if (f.normal) {
				const float * d = v + 3;
				float all = fabsf(d[0]) + fabsf(d[1]) + fabsf(d[2]), x = 0, y = 0;
				if (all > 0) x = d[0] / all, y = d[1] / all;
				if (d[2] < 0) {
					float was = x;
					x = (1 - fabsf(y)) * (x < 0 ? -1 : 1), y = (1 - fabsf(was)) * (y < 0 ? -1 : 1);
				}
				*to++ = Signed(x), *to++ = Signed(y);
			}
			memcpy(to, v + 3 + f.normal * 3, f.colours * 4);
			to += f.colours * 2;
		}
	}
}

namespace {
// The list NULL: in order from the first
UINT Unpack(const void * packed, UINT first, const UINT * list, UINT count, void * vertices) {
	const Packed & p = *(const Packed *)packed;
	Format f;
	Read(p.format, &f);
	const BYTE * mesh = (const BYTE *)(&p + 1);
	const UINT whole = p.whole / 4, colours = f.colours, sets = 3 + f.normal * 3 + colours;
	// the coordinates that differ, and where they go; the others are the same in all
	UINT count2 = f.sets * 2, differing = 0, to[SETS * 2];
	float origin[SETS * 2], step[SETS * 2];
	float * v = (float *)vertices;
	for (UINT i = 0; i < count2; i++) {
		if (p.step[3 + i]) origin[differing] = p.origin[3 + i], step[differing] = p.step[3 + i], to[differing++] = sets + i;
		else for (UINT n = 0; n < count; n++) v[n * whole + sets + i] = p.origin[3 + i];
	}
	const float x0 = p.origin[0], y0 = p.origin[1], z0 = p.origin[2], xs = p.step[0], ys = p.step[1], zs = p.step[2];
	for (UINT n = 0; n < count; n++, v += whole) {
		const uint16_t * from = (const uint16_t *)(mesh + (list ? list[n] : first + n) * p.stride);
		v[0] = x0 + (int)from[0] * xs, v[1] = y0 + (int)from[1] * ys, v[2] = z0 + (int)from[2] * zs;
		from += 3;
		uint16_t * colour = (uint16_t *)(v + 3);
		if (f.normal) {
			float x = (int16_t)from[0] * (1 / 32767.0f), y = (int16_t)from[1] * (1 / 32767.0f), z = 1 - fabsf(x) - fabsf(y);
			if (z < 0) {
				float was = x;
				x = (1 - fabsf(y)) * (x < 0 ? -1 : 1), y = (1 - fabsf(was)) * (y < 0 ? -1 : 1);
			}
			float scale = 1 / sqrtf(x * x + y * y + z * z);
			v[3] = x * scale, v[4] = y * scale, v[5] = z * scale;
			from += 2, colour += 6;
		}
		for (UINT i = 0; i < colours; i++, from += 2, colour += 2) colour[0] = from[0], colour[1] = from[1];
		for (UINT i = 0; i < differing; i++) v[to[i]] = origin[i] + (int)*from++ * step[i];
	}
	return p.whole;
}
}  // namespace
UINT RenderUnpack(const void * packed, UINT first, UINT count, void * vertices) {
	return vertices ? Unpack(packed, first, NULL, count, vertices) : ((const Packed *)packed)->whole;
}
UINT UnpackSome(const void * packed, const UINT * list, UINT count, void * vertices) { return Unpack(packed, 0, list, count, vertices); }
void UnpackPlaces(const void * packed, const UINT * list, UINT count, float (*out)[4]) {
	const Packed & p = *(const Packed *)packed;
	const BYTE * mesh = (const BYTE *)(&p + 1);
	const UINT stride = p.stride;
	const float x0 = p.origin[0], y0 = p.origin[1], z0 = p.origin[2], xs = p.step[0], ys = p.step[1], zs = p.step[2];
	for (UINT n = 0; n < count; n++) {
		const uint16_t * from = (const uint16_t *)(mesh + list[n] * stride);
		out[n][0] = x0 + (int)from[0] * xs, out[n][1] = y0 + (int)from[1] * ys, out[n][2] = z0 + (int)from[2] * zs;
	}
}

// ---- indices ----
// In blocks of 128 triangles, a byte an index. A list's triangles are kept as strips, each after its count of vertices:
// tools/convert.py has put them in that order and in groups of as many that are near each other. The triangles keep their
// numbers, by which the materials' parts of a mesh are drawn. Where a block's vertices are more than 256 apart, it begins
// with which they are. What Direct3D has as one long strip stays that; its blocks end where the vertices are too far apart,
// a few have two bytes an index, and each needs the next one's first two. A block has a box around it, in 256ths of the
// positions' grid, and those outside the view are not drawn. Where tools/sight.py has been, a block is one of its groups of
// triangles, and those that cannot be seen from where the camera is are not drawn either.
namespace {
struct Block {
	uint32_t first;            // of its indices; the last block is only that, their count
	uint32_t at : 23;          // its bytes, from the first block's
	uint32_t last : 8;         // a list's: its last vertex, from the base
	uint32_t wide : 1;         // whether its vertices are far apart
	uint16_t base;
	uint8_t low[3], high[3];
};
// Before the blocks, after which are the bytes. group: the first block's number in the stage
struct Blocks { uint32_t count, strip, group; };
enum { BLOCK_TRIANGLES = 128, FEW = 8, WIDE_TRIANGLES = 32 };

const Block * First(const void * packed) { return (const Block *)((const Blocks *)packed + 1); }
const Block * Holding(const void * packed, UINT index) {
	const Block * b = First(packed), * end = b + ((const Blocks *)packed)->count;
	return std::upper_bound(b, end, index, [](UINT i, const Block & block) { return i < block.first; }) - 1;
}
// Which vertices a block of a list uses, in order; how many
UINT VerticesOf(const WORD * indices, UINT count, WORD * out) {
	std::copy(indices, indices + count, out);
	std::sort(out, out + count);
	return std::unique(out, out + count) - out;
}
// Where the group ends that begins at a triangle: its first index is the greatest of its vertices, whose numbers follow the
// last group's (vertices_of_groups in tools/convert.py). `next`: the least of its vertices, then of the next one's. 0 if it is none
UINT EndGroup(const WORD * indices, UINT triangles, UINT first, UINT * next) {
	UINT greatest = indices[first * 3], end = first;
	for (; end < triangles; end++) {
		const WORD * i = indices + end * 3;
		if (i[0] > greatest) break;
		if (i[1] > greatest || i[2] > greatest || std::min(i[0], std::min(i[1], i[2])) < *next) return 0;
	}
	if (end - first > BLOCK_TRIANGLES || greatest - *next > 255) return 0;
	*next = greatest + 1;
	return end;
}
bool InGroups(const WORD * indices, UINT triangles) {
	UINT next = 0;
	for (UINT t = 0; t < triangles;) {
		t = EndGroup(indices, triangles, t, &next);
		if (!t) return false;
	}
	return true;
}
// The same as EndBlock, for a list
bool EndListBlock(const WORD * indices, UINT triangles, UINT * t, UINT * base, UINT * last) {
	UINT first = *t;
	UINT end = std::min((first / BLOCK_TRIANGLES + 1) * BLOCK_TRIANGLES, triangles);
	WORD vertices[BLOCK_TRIANGLES * 3];
	UINT used = VerticesOf(indices + first * 3, (end - first) * 3, vertices);
	if (used > 256) {
		end = first + BLOCK_TRIANGLES / 2;
		used = VerticesOf(indices + first * 3, (end - first) * 3, vertices);
	}
	*t = end;
	*base = vertices[0];
	*last = vertices[used - 1] - vertices[0];
	bool wide = *last > 255;
	if (wide) *last = used - 1;
	return wide;
}
// From triangle t to the end of the block that begins there; whether its vertices are far apart
bool EndBlock(const WORD * indices, UINT triangles, UINT each, UINT * t, UINT * base, UINT * last) {
	if (each == 3) return EndListBlock(indices, triangles, t, base, last);
	UINT low = 0xFFFF, high = 0, first = *t, end = first;
	for (; end < triangles && end - first < BLOCK_TRIANGLES; end++) {
		const WORD * i = indices + end * each;
		UINT least = std::min(low, (UINT)std::min(i[0], std::min(i[1], i[2]))), most = std::max(high, (UINT)std::max(i[0], std::max(i[1], i[2])));
		if (most - least > 255) break;
		low = least, high = most;
	}
	bool wide = end < triangles && end - first < FEW;
	*t = wide ? std::min(first + WIDE_TRIANGLES, triangles) : end;
	*base = wide ? 0 : low;
	return wide;
}
// A list's triangles as strips, of places in `vertices`; the bytes they take. out may be NULL
UINT WriteStrips(const WORD * triangles, UINT count, const WORD * vertices, UINT used, BYTE * out) {
	auto place = [&](WORD vertex) { return std::lower_bound(vertices, vertices + used, vertex) - vertices; };
	UINT bytes = 0;
	for (UINT t = 0; t < count;) {
		const WORD * first = triangles + t * 3;
		UINT length = 3;
		for (; t + length - 2 < count; length++) {
			// as Direct3D has a strip's triangles, every other one with its first two corners swapped
			const WORD * before = first + (length - 3) * 3;
			const WORD * next = before + 3;
			bool swapped = length % 2 != 0;
			WORD one = swapped ? before[2] : before[0];
			WORD two = swapped ? before[1] : before[2];
			if (next[0] != one || next[1] != two) break;
		}
		if (out) {
			out[bytes] = length;
			out[bytes + 1] = place(first[0]);
			out[bytes + 2] = place(first[1]);
			for (UINT i = 2; i < length; i++) out[bytes + 1 + i] = place(first[(i - 2) * 3 + 2]);
		}
		bytes += 1 + length;
		t += length - 2;
	}
	return bytes;
}
// A block of a list: which vertices, if they are far apart, and the strips. The bytes it takes; out may be NULL
UINT WriteListBlock(const WORD * triangles, UINT count, bool wide, UINT base, BYTE * out) {
	WORD vertices[BLOCK_TRIANGLES * 3];
	if (!wide) {
		for (UINT i = 0; i < 256; i++) vertices[i] = base + i;
		return WriteStrips(triangles, count, vertices, std::min(256u, 0x10000 - base), out);
	}
	UINT used = VerticesOf(triangles, count * 3, vertices);
	UINT head = used * 2;
	if (out) memcpy(out, vertices, head);
	return head + WriteStrips(triangles, count, vertices, used, out ? out + head : NULL);
}
BlockInView ListBlock(const Block & b, const BYTE * data, UINT skip, UINT triangles, bool inside) {
	UINT count = b.last + 1;
	bool partial = triangles * 3 != (&b)[1].first - b.first;
	BlockInView block = { data + b.at, NULL, count, b.base, skip, triangles, partial, inside };
	if (b.wide) {
		block.vertices = (const WORD *)block.strips;
		block.strips += count * 2;
	}
	return block;
}
WORD * ReadStrips(const BlockInView & block, WORD * out) {
	auto vertex = [&](BYTE i) -> WORD { return block.vertices ? block.vertices[i] : block.base + i; };
	EachStrip(block, [&](const BYTE * strip, UINT length, bool odd) {
		for (UINT i = 0; i + 2 < length; i++) {
			bool swapped = (i % 2 != 0) != odd;
			*out++ = vertex(strip[swapped ? i + 1 : i]);
			*out++ = vertex(strip[swapped ? i : i + 1]);
			*out++ = vertex(strip[i + 2]);
		}
	});
	return out;
}
// The same as EndBlock, for one that may be of groups; next: 0 at the first
bool EndGroupOrBlock(const WORD * indices, UINT triangles, UINT each, bool groups, UINT * next,
                     UINT * t, UINT * base, UINT * last) {
	if (!groups) return EndBlock(indices, triangles, each, t, base, last);
	*base = *next;
	*t = EndGroup(indices, triangles, *t, next);
	*last = *next - 1 - *base;
	return false;
}
UINT CountBlocks(const WORD * indices, UINT triangles, UINT each, bool groups) {
	UINT blocks = 0, base, last, next = 0;
	for (UINT t = 0; t < triangles; blocks++) EndGroupOrBlock(indices, triangles, each, groups, &next, &t, &base, &last);
	return blocks;
}
// Whether one of a list's blocks cannot be seen from where the camera is
struct Unseen {
	const BYTE * seen;
	UINT group;
	const Block * first;
	explicit Unseen(const void * packed) {
		group = ((const Blocks *)packed)->group;
		first = First(packed);
		seen = group == NO_GROUP ? NULL : SeenGroups();
	}
	bool operator()(const Block * b) const {
		if (!seen) return false;
		UINT number = group + (b - first);
		return !(seen[number >> 3] >> (number & 7) & 1);
	}
};
UINT GroupOf(const WORD * indices, UINT count) {
	uint32_t hash = s_hash;
	for (UINT i = 0; i < count; i++) hash = Hash(hash, indices[i]);
	return SightGroup(hash);
}
}  // namespace

UINT RenderPackIndices(const WORD * indices, UINT count, bool strip, const void * packed, void * out) {
	const Packed & p = *(const Packed *)packed;
	const BYTE * vertices = (const BYTE *)(&p + 1);
	if (count < 3 || (!strip && count % 3)) return 0;
	UINT each = strip ? 1 : 3, triangles = strip ? count - 2 : count / 3, blocks = 0, bytes = 0;
	bool groups = !strip && InGroups(indices, triangles);
	if (out) {
		UINT group = groups ? GroupOf(indices, count) : NO_GROUP;
		*(Blocks *)out = { CountBlocks(indices, triangles, each, groups), strip, group };
	}
	UINT next = 0;
	Block * b = out ? (Block *)First(out) : NULL;
	BYTE * data = b ? (BYTE *)(b + ((Blocks *)out)->count + 1) : NULL;
	for (UINT t = 0; t < triangles; blocks++) {
		UINT first = t, low, last = 0;
		bool wide = EndGroupOrBlock(indices, triangles, each, groups, &next, &t, &low, &last);
		// a strip's last two are the last block's
		UINT from = first * each, end = t == triangles ? count : t * each;
		bytes += bytes & wide;
		if (b) {
			Block & block = b[blocks];
			block.first = from, block.at = bytes, block.last = last, block.wide = wide, block.base = low;
			uint16_t box[2][3] = { { 0xFFFF, 0xFFFF, 0xFFFF }, { 0, 0, 0 } };
			for (UINT i = from; i < t * each + (strip ? 2 : 0); i++) {
				const uint16_t * at = (const uint16_t *)(vertices + indices[i] * p.stride);
				for (int axis = 0; axis < 3; axis++) box[0][axis] = std::min(box[0][axis], at[axis]), box[1][axis] = std::max(box[1][axis], at[axis]);
			}
			for (int axis = 0; axis < 3; axis++) block.low[axis] = box[0][axis] >> 8, block.high[axis] = box[1][axis] >> 8;
			for (UINT i = from; strip && i < end; i++) {
				if (wide) ((WORD *)(data + bytes))[i - from] = indices[i];
				else data[bytes + i - from] = indices[i] - low;
			}
		}
		if (strip) bytes += (end - from) << wide;
		else bytes += WriteListBlock(indices + from, t - first, wide, low, b ? data + bytes : NULL);
	}
	if (b) b[blocks].first = count;
	UINT size = sizeof(Blocks) + (blocks + 1) * sizeof(Block) + bytes;
	if (size >= count * 2) return 0;
	return size;
}

void RenderUnpackIndices(const void * packed, UINT first, UINT count, WORD * out) {
	const Block * b = Holding(packed, first);
	const BYTE * data = (const BYTE *)(First(packed) + ((const Blocks *)packed)->count + 1);
	const bool strip = ((const Blocks *)packed)->strip;
	for (UINT i = first; i < first + count; b++) {
		UINT end = std::min((UINT)b[1].first, first + count);
		if (!strip) {
			out = ReadStrips(ListBlock(*b, data, (i - b->first) / 3, (end - i) / 3, true), out);
			i = end;
			continue;
		}
		if (b->wide) memcpy(out, (const WORD *)(data + b->at) + (i - b->first), (end - i) * 2), out += end - i, i = end;
		else for (const BYTE * from = data + b->at + (i - b->first); i < end; i++) *out++ = b->base + *from++;
	}
}

// JSRF_TRIS=20000, a test: about that many triangles a frame. The blocks of scenery whose triangles are the smallest in the
// picture are not drawn: which size is too small follows from how many the last frame had of each.
namespace {
UINT s_most;                       // 0: all
enum { SIZES = 96 };               // four to a doubling
UINT s_ofSize[SIZES], s_blocksKept;
int s_least;
int SizeOf(float area) { return area > 0 ? std::min(std::max((int)(log2f(area) * 4) + SIZES - 1, 0), SIZES - 1) : 0; }
}
void DrawBudget() {
	static UINT before;
	UINT drawn = g_triangles - before;
	before = g_triangles;
	static const char * setting = getenv("JSRF_TRIS");
	s_most = setting ? atoi(setting) : 0;
	if (!s_most) return;
	UINT others = drawn - std::min(drawn, s_blocksKept), sum = 0;
	int least = SIZES;
	while (least > 0 && others + sum + s_ofSize[least - 1] <= s_most) sum += s_ofSize[--least];
	s_least = std::min(least, SIZES - 1);         // those that fill the picture always are
	memset(s_ofSize, 0, sizeof s_ofSize);
	s_blocksKept = 0;
}

namespace {
// The picture's edges, on the grid of the blocks' boxes
struct Planes {
	float at[6][4], size[6][3];   // left, right, bottom, top, near, far
	void Set(const Packed & p, const D3DMATRIX & clip) {
		float m[4][4];
		for (int k = 0; k < 4; k++) {
			m[3][k] = clip.m[3][k];
			for (int axis = 0; axis < 3; axis++) m[axis][k] = clip.m[axis][k] * p.step[axis] * 256, m[3][k] += clip.m[axis][k] * p.origin[axis];
		}
		for (int i = 0; i < 4; i++) {
			const float * c = m[i], all[6] = { c[3] + c[0], c[3] - c[0], c[3] + c[1], c[3] - c[1], c[2], c[3] - c[2] };
			for (int k = 0; k < 6; k++) {
				at[k][i] = all[k];
				if (i < 3) size[k][i] = fabsf(all[k]);
			}
		}
	}
};
enum { OUTSIDE, CROSSING, INSIDE };
// Of a block's triangles from index `from` to `end`
int Seen(const Packed & p, const Block & b, UINT from, UINT end, bool strip, const D3DMATRIX & clip, const Planes & planes) {
	float middle[3], half[3];
	for (int k = 0; k < 3; k++) half[k] = ((int)b.high[k] + 1 - (int)b.low[k]) * 0.5f, middle[k] = (int)b.low[k] + half[k];
	int seen = INSIDE;
	for (int k = 0; k < 6; k++) {
		const float * at = planes.at[k], * size = planes.size[k];
		float here = at[0] * middle[0] + at[1] * middle[1] + at[2] * middle[2] + at[3];
		float reach = size[0] * half[0] + size[1] * half[1] + size[2] * half[2];
		if (here + reach < 0) return OUTSIDE;
		if (k < 5 && here < reach * 1.0001f) seen = CROSSING;   // far ones are not cut
	}
	if (!s_most) return seen;
	float low[2] = { 1e30f, 1e30f }, high[2] = { -1e30f, -1e30f }, near = 1e30f, far = -1e30f;
	for (int corner = 0; corner < 8; corner++) {
		float v[3], c[4];
		for (int k = 0; k < 3; k++) v[k] = p.origin[k] + ((corner >> k & 1 ? b.high[k] + 1 : b.low[k]) << 8) * p.step[k];
		for (int k = 0; k < 4; k++) c[k] = v[0] * clip.m[0][k] + v[1] * clip.m[1][k] + v[2] * clip.m[2][k] + clip.m[3][k];
		for (int k = 0; k < 2; k++) low[k] = std::min(low[k], c[k]), high[k] = std::max(high[k], c[k]);
		near = std::min(near, c[3]), far = std::max(far, c[3]);
	}
	UINT triangles = ((&b)[1].first - b.first) / (strip ? 1 : 3);
	int size = SIZES - 1;
	if (near > 0 && far > near && triangles) {
		float x = (high[0] - low[0]) / near, y = (high[1] - low[1]) / near;
		size = SizeOf((x * x + y * y) / triangles);
	}
	UINT here = (std::min((UINT)(&b)[1].first, end) - from) / (strip ? 1 : 3);   // a draw may be of only some of them
	s_ofSize[size] += here;
	if (size < s_least) return OUTSIDE;
	s_blocksKept += here;
	return seen;
}
}  // namespace

void EachInView(const void * packed, UINT first, UINT count, const void * vertices, const D3DMATRIX & clip, void (* draw)(const BlockInView & block)) {
	const Packed & p = *(const Packed *)vertices;
	Planes planes;
	planes.Set(p, clip);
	const Block * b = Holding(packed, first);
	const BYTE * data = (const BYTE *)(First(packed) + ((const Blocks *)packed)->count + 1);
	const Unseen unseen(packed);
	for (UINT i = first, end = first + count; i < end; b++) {
		UINT from = i;
		i = std::min((UINT)b[1].first, end);
		if (unseen(b)) continue;
		int seen = Seen(p, *b, from, end, false, clip, planes);
		if (seen == OUTSIDE) continue;
		draw(ListBlock(*b, data, (from - b->first) / 3, (i - from) / 3, seen == INSIDE));
	}
}

// Those of the triangles in view, of `count` indices from `first` on; clip: from the mesh to the picture, NULL to keep all
UINT UnpackInView(const void * packed, UINT first, UINT count, const void * vertices, const D3DMATRIX * clip, WORD * out) {
	const Packed & p = *(const Packed *)vertices;
	bool strip = ((const Blocks *)packed)->strip;
	UINT end = first + count - (strip ? 2 : 0), made = 0;   // of the indices that begin a triangle
	Planes planes;
	if (clip) planes.Set(p, *clip);
	const Unseen unseen(packed);
	auto outside = [&](const Block & b, UINT from) {
		return unseen(&b) || Seen(p, b, from, end, strip, *clip, planes) == OUTSIDE;
	};
	const Block * b = Holding(packed, first);
	for (UINT i = first; i < end;) {
		UINT from = i;
		while (i < end && !(clip && outside(*b, i))) i = std::min((UINT)b[1].first, end), b++;
		if (i > from) {
			if (!strip) {
				RenderUnpackIndices(packed, from, i - from, out + made);
				made += i - from;
			} else {
				// joined by triangles without area, an even number of indices before one that begins as the first did
				WORD last = made ? out[made - 1] : 0;
				UINT joint = made ? 2 + ((made ^ from ^ first) & 1) : (from ^ first) & 1;
				RenderUnpackIndices(packed, from, i - from + 2, out + made + joint);
				for (UINT k = 0; k < joint; k++) out[made + k] = made && !k ? last : out[made + joint];
				made += joint + i - from + 2;
			}
		}
		if (i < end) i = std::min((UINT)b[1].first, end), b++;
	}
	return made;
}
