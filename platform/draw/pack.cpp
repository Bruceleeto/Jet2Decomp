// Vertices of 12 bytes, where Direct3D's have 28: for the meshes that are only drawn, in the renderers whose files are
// converted. A position is 16 bits an axis on a grid of the whole mesh, whose steps are powers of two and whose origin is
// a multiple of them, so that meshes that meet still do. The scenery's second coordinates only say where in a row of
// shades it is: a coordinate that is the same in all of the mesh is kept once.
//   position 6 bytes, normal 4 (octahedral), colours 4 each, texture coordinates 2 for each that differs
#include <math.h>
#include <string.h>
#include <algorithm>
#include "draw.h"

namespace {
enum { SETS = 4, FLOATS = 3 + SETS * 2 };
struct Packed {
	uint32_t format, stride, whole, count;   // Direct3D's format; the bytes of a packed vertex, and of one of Direct3D's
	float origin[FLOATS], step[FLOATS];      // of the position, then of the coordinates; step 0: the same in all
	uint32_t unused[6];
};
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
	for (UINT n = 0; n < count; n++, v += p.whole / 4) {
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

UINT RenderUnpack(const void * packed, UINT first, UINT count, void * vertices) {
	const Packed & p = *(const Packed *)packed;
	if (!vertices) return p.whole;
	Format f;
	Read(p.format, &f);
	const uint16_t * from = (const uint16_t *)((const BYTE *)(&p + 1) + first * p.stride);
	float * v = (float *)vertices;
	for (UINT n = 0; n < count; n++, v += p.whole / 4) {
		for (UINT i = 0; i < f.Floats(); i++) {
			v[f.Offset(i)] = p.step[i] ? p.origin[i] + *from++ * p.step[i] : p.origin[i];
			if (i != 2) continue;
			if (f.normal) {
				float x = (int16_t)from[0] / 32767.0f, y = (int16_t)from[1] / 32767.0f, z = 1 - fabsf(x) - fabsf(y);
				if (z < 0) {
					float was = x;
					x = (1 - fabsf(y)) * (x < 0 ? -1 : 1), y = (1 - fabsf(was)) * (y < 0 ? -1 : 1);
				}
				float scale = 1 / sqrtf(x * x + y * y + z * z);
				v[3] = x * scale, v[4] = y * scale, v[5] = z * scale;
				from += 2;
			}
			memcpy(v + 3 + f.normal * 3, from, f.colours * 4);
			from += f.colours * 2;
		}
	}
	return p.whole;
}
