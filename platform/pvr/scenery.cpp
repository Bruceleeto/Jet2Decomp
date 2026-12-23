// Scenery, most of what is seen: from the packed mesh to the chip's vertices in one go, a block of triangles at a time, so
// that what is worked on stays in the SH4's cache. One matrix takes a vertex from the mesh's grid to the picture, and only
// the vertices that are sent get their coordinates and shade.
#include <math.h>
#include <string.h>
#ifdef __DREAMCAST__
#include <dc/matrix.h>
#endif
#include "../profile.h"
#include "scene.h"

using namespace pvr;

namespace {

#ifdef __DREAMCAST__
inline void LoadMatrix(const float (*m)[4]) { mat_load((const matrix_t *)m); }
inline void Transformed(const float (*)[4], float & x, float & y, float & z, float & w) {
	register float a __asm__("fr0") = x, b __asm__("fr1") = y, c __asm__("fr2") = z, d __asm__("fr3");
	__asm__("fldi1 fr3\n\tftrv xmtrx, fv0" : "+f"(a), "+f"(b), "+f"(c), "=f"(d));
	x = a, y = b, z = c, w = d;
}
inline float Over(float w) {          // 1 / w, of one above 0
	w *= w;
	__asm__("fsrra %0" : "+f"(w));
	return w;
}
// a vertex's cache line without reading what was there: all of it is written
inline void Fresh(void * line) {
	register int zero __asm__("r0") = 0;
	__asm__ volatile("movca.l %1, @%0" : : "r"(line), "z"(zero) : "memory");
}
#else
inline void LoadMatrix(const float (*)[4]) {}
inline void Transformed(const float (*m)[4], float & x, float & y, float & z, float & w) {
	float v[4];
	for (int k = 0; k < 4; k++) v[k] = x * m[0][k] + y * m[1][k] + z * m[2][k] + m[3][k];
	x = v[0], y = v[1], z = v[2], w = v[3];
}
inline float Over(float w) { return 1 / w; }
inline void Fresh(void *) {}
#endif

// A row of a texture of shades times a pass's colour, made as it is needed
struct ShadeRow {
	const DWORD * shades;
	float y, colour[3];
	DWORD address;
	UINT frame;
	DWORD made[256];                  // 0: not yet
	DWORD Make(int column) {
		int top = (int)Floor(y);
		float down = y - top;
		auto row = [&](int at) { return shades + (address >= D3DTADDRESS_CLAMP ? std::min(std::max(at, 0), 255) : at & 255) * 256; };
		DWORD upper = row(top)[column], lower = row(top + 1)[column], all = 255u << 24;
		for (int k = 0, shift = 16; k < 3; k++, shift -= 8) {
			float a = (int)(upper >> shift & 255), b = (int)(lower >> shift & 255);
			all |= Byte((a + (b - a) * down) * colour[k] * (1 / 255.0f)) << shift;
		}
		return made[column] = all;
	}
	DWORD At(int column) { DWORD c = made[column]; return c ? c : Make(column); }
};
ShadeRow * RowOf(const DWORD * shades, float y, const float * colour, DWORD address) {
	static ShadeRow rows[16];
	uint32_t bits;
	memcpy(&bits, &y, 4);
	bits ^= (uint32_t)(uintptr_t)shades >> 5;
	ShadeRow & r = rows[(bits ^ bits >> 8 ^ bits >> 15 ^ bits >> 20) & 15];
	if (r.shades == shades && r.y == y && r.address == address && r.frame == g_frame && !memcmp(r.colour, colour, 12)) return &r;
	r.shades = shades, r.y = y, r.address = address, r.frame = g_frame;
	memcpy(r.colour, colour, 12);
	memset(r.made, 0, sizeof r.made);
	return &r;
}

struct Coordinate {                   // where + number * step; one that is the same in all has step 0
	UINT at;                          // of a vertex's halves
	float where, step;
	float Of(const uint16_t * vertex) const { return where + (int)vertex[at] * step; }
};
struct SceneryPass {
	Look look;
	Output out;
	Coordinate u, v;
	float colour[4], added[3];
	DWORD argb, oargb;
};
struct SceneryDraw {
	alignas(32) float m[4][4];        // grid to: x and y of the picture times w, 2z, w
	const BYTE * vertices;
	UINT stride;
	float width, height, layer;
	int away;
	SceneryPass passes[4];
	UINT passCount;
	const DWORD * shades;             // the second pass's texture, when it only shades the first
	Coordinate shadeU, shadeV;
	DWORD addressU, addressV;
	UINT placed, shaded;
} s_scenery;

struct Placed { float x, y, z; };
alignas(32) Placed s_placed[256];
alignas(32) BYTE s_edges[256];        // the picture's that a vertex is outside; NOT_YET
WORD s_strip[128 * 3 + 8];            // as Shape's: a vertex, or a triangle to be cut
UINT s_stripped;
enum { NOT_YET = 0xFF, STRIP_LAST = 0x8000, STRIP_CUT = 0x4000, STRIP_EDGES = 8 };

template <bool INSIDE_ALL> inline void PlaceOne(const SceneryDraw & s, const BYTE * vertices, UINT i) {
	const uint16_t * from = (const uint16_t *)(vertices + i * s.stride);
	float x = (int)from[0], y = (int)from[1], z = (int)from[2], w;
	Transformed(s.m, x, y, z, w);
	int edges = 0;
	if (!INSIDE_ALL) {
		edges = (z < 0) | (w < 1e-4f) << 1 | (x < 0) << 2 | (x > s.width * w) << 3 | (y > s.height * w) << 4 | (y < 0) << 5;
		s_edges[i] = edges;
		if (edges & 3) return;
	} else {
		s_edges[i] = 0;
	}
	float over = Over(w);
	Placed & to = s_placed[i];
	to.x = x * over, to.y = y * over, to.z = over * s.layer;
}

Point CornerOf(const SceneryDraw & s, const BYTE * vertices, UINT i) {
	const uint16_t * from = (const uint16_t *)(vertices + i * s.stride);
	float x = (int)from[0], y = (int)from[1], z = (int)from[2], w;
	Transformed(s.m, x, y, z, w);
	Point p = { x * 2 / s.width - w, w - y * 2 / s.height, z - w, w };
	return p;
}

// The block's triangles into s_strip, with the rules of Strips
template <bool INSIDE_ALL, class INDEX> void StripBlock(SceneryDraw & s, const BYTE * vertices, const INDEX * in, UINT count) {
	WORD * out = s_strip;
	int open = 0, idle = 0, before = 0, last = 0;       // the strip so far, and its last two
	const int away = s.away;
	auto close = [&]() __attribute__((always_inline)) {
		if (open) out -= idle, out[-1] |= STRIP_LAST;
		open = idle = 0;
	};
	for (const INDEX * end = in + count; in < end; in += 3) {
		UINT a = in[0], b = in[1], c = in[2];
		if (a == b || b == c || a == c) continue;
		if (s_edges[a] == NOT_YET) PlaceOne<INSIDE_ALL>(s, vertices, a), s.placed++;
		if (s_edges[b] == NOT_YET) PlaceOne<INSIDE_ALL>(s, vertices, b), s.placed++;
		if (s_edges[c] == NOT_YET) PlaceOne<INSIDE_ALL>(s, vertices, c), s.placed++;
		if (!INSIDE_ALL) {
			UINT ea = s_edges[a], eb = s_edges[b], ec = s_edges[c];
			if (ea & eb & ec) continue;
			if (UINT cut = (ea | eb | ec) & 3) {
				close();
				if (away) {
					Point p = CornerOf(s, vertices, a), q = CornerOf(s, vertices, b), r = CornerOf(s, vertices, c);
					float area = p.x * (q.y * r.w - r.y * q.w) - p.y * (q.x * r.w - r.x * q.w) + p.w * (q.x * r.y - r.x * q.y);
					if (area * away > 0) continue;
				}
				out[0] = STRIP_CUT | cut << STRIP_EDGES | a, out[1] = b, out[2] = c;
				out += 3;
				continue;
			}
		}
		const Placed & p = s_placed[a], & q = s_placed[b], & r = s_placed[c];
		float qx = q.x - p.x, qy = q.y - p.y, rx = r.x - p.x, ry = r.y - p.y;
		bool hidden = (qx * ry - rx * qy) * away < 0;   // y is down
		if (!hidden) {
			// Strips::Tiny, for the few that may be
			if ((fabsf(qx) < 1 && fabsf(rx) < 1) || (fabsf(qy) < 1 && fabsf(ry) < 1)) {
				auto none = [](float a, float b, float c) {
					float low = std::min(std::min(a, b), c), high = std::max(std::max(a, b), c);
					return high - low < 1 && fabsf(low) < 1e6f && -Floor(0.51f - low) > Floor(high - 0.49f);
				};
				hidden = none(p.x, q.x, r.x) || none(p.y, q.y, r.y);
			}
		}
		if (open) {
			if (hidden && idle == 2) { close(); continue; }
			int rest = -1;
			for (int turn = 0; ; turn++) {
				int one = open & 1 ? last : before, two = open & 1 ? before : last;   // the edge as this triangle has it
				rest = (int)a == one && (int)b == two ? c : (int)b == one && (int)c == two ? a : (int)c == one && (int)a == two ? b : -1;
				if (rest >= 0 || turn == 2 || open != 3 || idle) break;
				WORD first = out[-3];
				out[-3] = out[-2], out[-2] = out[-1], out[-1] = first;
				before = out[-2], last = out[-1];
			}
			if (rest >= 0) {
				idle = hidden ? idle + 1 : 0;
				*out++ = rest, open++;
				before = last, last = rest;
				continue;
			}
			close();
		}
		if (hidden) continue;
		out[0] = a, out[1] = b, out[2] = c;
		out += 3, open = 3, before = b, last = c;
	}
	close();
	s_stripped = out - s_strip;
}

void SendCut(SceneryDraw & s, const SceneryPass & p, const BYTE * vertices, const WORD * three, ShadeRow * row) {
	Point corners[3];
	for (int k = 0; k < 3; k++) {
		UINT i = three[k] & 255;
		const uint16_t * from = (const uint16_t *)(vertices + i * s.stride);
		Point & to = corners[k] = CornerOf(s, vertices, i);
		to.u = p.u.Of(from), to.v = p.v.Of(from);
		memcpy(to.colour, p.colour, sizeof to.colour);
		memcpy(to.added, p.added, sizeof to.added);
		if (row) {
			int column = (int)Floor(s.shadeU.Of(from) + 0.5f);
			DWORD c = row->At(s.addressU >= D3DTADDRESS_CLAMP ? std::min(std::max(column, 0), 255) : column & 255);
			for (int j = 0; j < 3; j++) to.colour[j] = (int)(c >> (16 - 8 * j) & 255) / 255.0f;
		}
	}
	Clipped(p.out, corners, three[0] >> STRIP_EDGES & 3);
}

template <bool SHADED> void SendBlock(SceneryDraw & s, const SceneryPass & p, const BYTE * vertices, ShadeRow * row) {
	BeginLook(p.look);
	CommandList & list = *p.out.list;
	const UINT stride = s.stride;
	const Coordinate u = p.u, v = p.v, shade = s.shadeU;
	const DWORD argb = p.argb, oargb = p.oargb;
	const bool clamped = s.addressU >= D3DTADDRESS_CLAMP;
	for (const WORD * in = s_strip, * end = in + s_stripped; in < end; in++) {
		UINT i = *in;
		if (i & STRIP_CUT) {
			SendCut(s, p, vertices, in, row);
			in += 2;
			continue;
		}
		const Placed & at = s_placed[i & 255];
		const uint16_t * from = (const uint16_t *)(vertices + (i & 255) * stride);
		pvr_vertex_t & to = list.Add().vertex;
		Fresh(&to);
		to.flags = i & STRIP_LAST ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
		to.x = at.x, to.y = at.y, to.z = at.z;
		to.u = u.Of(from), to.v = v.Of(from);
		if (SHADED) {
			// between the middles of two columns, in 256ths
			int where = (int)(shade.Of(from) * 256 + 65536) - 65536, left = where >> 8, right = left + 1;
			if (clamped) left = std::min(std::max(left, 0), 255), right = std::min(std::max(right, 0), 255);
			else left &= 255, right &= 255;
			DWORD a = row->At(left), b = row->At(right);
			if (a != b) {
				DWORD part = where & 255, rb = a & 0xFF00FF, g = a & 0xFF00;
				rb += ((b & 0xFF00FF) - rb) * part >> 8, g += ((b & 0xFF00) - g) * part >> 8;
				a = (rb & 0xFF00FF) | (g & 0xFF00);
			}
			to.argb = (argb & 0xFF000000) | (a & 0xFFFFFF);
		} else {
			to.argb = argb;
		}
		to.oargb = oargb;
	}
}

void DrawSceneryBlock(const BlockInView & block) {
	SceneryDraw & s = s_scenery;
	g_triangles += block.count / 3;
	const BYTE * vertices = s.vertices + block.base * s.stride;
	memset(s_edges, NOT_YET, sizeof s_edges);
	if (block.wide) {
		// too far apart for a byte: gathered, as they are few
		alignas(32) static BYTE near[128 * 3 * sizeof(uint16_t) * 16];
		static BYTE indices[128 * 3];
		static WORD which[128 * 3];
		UINT used = 0;
		for (UINT i = 0; i < block.count; i++) {
			UINT k = 0;
			while (k < used && which[k] != block.wide[i]) k++;
			if (k == used) which[used++] = block.wide[i], memcpy(near + k * s.stride, vertices + block.wide[i] * s.stride, s.stride);
			indices[i] = k;
		}
		vertices = near;
		StripBlock<false>(s, vertices, indices, block.count);
	} else if (block.inside) {
		StripBlock<true>(s, vertices, block.narrow, block.count);
	} else {
		StripBlock<false>(s, vertices, block.narrow, block.count);
	}
	if (!s_stripped) return;
	s.shaded += s_stripped;
	ShadeRow * row = NULL;
	if (s.shades) {
		auto rowAt = [&](const WORD * in) { return s.shadeV.Of((const uint16_t *)(vertices + (*in & 255) * s.stride)); };
		float y = rowAt(s_strip);
		bool one = true;
		if (s.shadeV.step) for (UINT i = 1; i < s_stripped && one; i++) one = fabsf(rowAt(s_strip + i) - y) <= 0.5f;
		if (one) row = RowOf(s.shades, y, s.passes[0].colour, s.addressV);
	}
	if (row) return SendBlock<true>(s, s.passes[0], vertices, row);
	for (UINT n = 0; n < s.passCount; n++) SendBlock<false>(s, s.passes[n], vertices, NULL);
}

}  // namespace

bool DrawScenery(const Scenery & in) {
	const DWORD * rs = g_renderStates;
	const Packed & mesh = *in.mesh;
	const D3DMATRIX & clip = *in.clip;
	const D3DVIEWPORT8 & view = g_vertexState.viewport;
	if (!g_started) return true;
	if ((rs[D3DRS_STENCILENABLE] && rs[D3DRS_STENCILFUNC] != D3DCMP_ALWAYS) || !(rs[D3DRS_COLORWRITEENABLE] & 0x00010101)) return true;   // as DrawBatch
	if (view.X || view.Y || view.Width < g_vertexState.targetWidth || view.Height < g_vertexState.targetHeight
			|| view.MinZ != 0 || view.MaxZ != 1 || in.passCount > 4 || mesh.stride > 32) return false;
	float along = 0, steep = 0;
	for (int i = 0; i < 3; i++) along += clip.m[i][3] * clip.m[i][3], steep += clip.m[i][3] * clip.m[i][2];
	if (along < 1e-12f) return false;                 // no perspective
	PROFILE(PROFILE_SCENERY);
	g_draws++;

	SceneryDraw & s = s_scenery;
	g_zScale = 2 * steep / along - 1;
	g_zOffset = 2 * clip.m[3][2] - (1 + g_zScale) * clip.m[3][3];
	if (!(g_zOffset < 0)) g_zOffset = -1, g_zScale = 1;
	s.width = TargetWidth(), s.height = TargetHeight();
	s.layer = g_scene.layer * DepthBias();
	s.vertices = (const BYTE *)(&mesh + 1), s.stride = mesh.stride;
	s.away = rs[D3DRS_CULLMODE] == D3DCULL_NONE ? 0 : rs[D3DRS_CULLMODE] == D3DCULL_CW ? -1 : 1;
	s.placed = s.shaded = 0;
	for (int i = 0; i < 4; i++) {
		float c[4];
		for (int k = 0; k < 4; k++) {
			if (i < 3) c[k] = clip.m[i][k] * mesh.step[i];
			else c[k] = clip.m[3][k] + clip.m[0][k] * mesh.origin[0] + clip.m[1][k] * mesh.origin[1] + clip.m[2][k] * mesh.origin[2];
		}
		s.m[i][0] = (c[3] + c[0]) * s.width * 0.5f, s.m[i][1] = (c[3] - c[1]) * s.height * 0.5f, s.m[i][2] = 2 * c[2], s.m[i][3] = c[3];
	}

	// where each coordinate is in a packed vertex
	Coordinate sets[4][2] = {};
	UINT at = 3 + (mesh.format & 0x10 ? 2 : 0), count = mesh.format >> 8 & 15;
	for (UINT i = 0; i < count * 2; i++) {
		Coordinate c = { 0, mesh.origin[3 + i], mesh.step[3 + i] };
		if (c.step) c.at = at++;
		sets[i / 2][i & 1] = c;
	}

	const bool blended = rs[D3DRS_ALPHABLENDENABLE] != 0;
	s.passCount = 0, s.shades = NULL;
	for (size_t n = 0; n < in.passCount; n++) {
		const Pass & p = in.passes[n];
		if (p.stage < 0 && p.blend == BLEND_MULTIPLY) continue;
		if (n && blended && p.blend == BLEND_MULTIPLY) continue;
		SceneryPass & to = s.passes[s.passCount++];
		// every vertex is white, with nothing to add
		MakeLook(to.look, p, n && p.blend != BLEND_DRAW, NULL);
		const PvrTexture * texture = to.look.texture;
		bool plain = texture && p.rgb == SOURCE_TEXTURE;
		bool solid = (texture && p.alpha == SOURCE_TEXTURE) || (!to.look.holes && to.look.list != BLENDED);
		for (int k = 0; k < 3; k++) {
			to.colour[k] = (plain ? 1 : p.colour.vertex == 2 ? 0 : p.colour.factor[k]) * p.scale;
			to.added[k] = p.added.vertex == 2 ? 0 : p.added.factor[k];
		}
		to.colour[3] = solid ? 1 : p.opacity.factor;
		Output o = { &g_scene.list[to.look.list], s.width / 2, s.height / 2, s.width / 2, s.height / 2, s.layer, false };
		o.limits[0] = o.limits[2] = -1, o.limits[1] = o.limits[3] = 1;
		o.solid = solid, o.addsNone = !(to.added[0] || to.added[1] || to.added[2]);
		to.out = o;
		pvr_vertex_t painted;
		Paint(o, to.colour, to.added, painted);
		to.argb = painted.argb, to.oargb = painted.oargb;
		to.u = to.v = Coordinate();
		if (p.stage >= 0) {
			UINT set = g_stageStates[p.stage][D3DTSS_TEXCOORDINDEX] & 3;
			to.u = sets[set][0], to.v = sets[set][1];
			if (texture && texture->linear) {
				float us = 1.0f / texture->texelsWide, vs = 1.0f / texture->texelsHigh;
				to.u.where *= us, to.u.step *= us, to.v.where *= vs, to.v.step *= vs;
			}
		}
	}
	if (!s.passCount) return true;
	const Pass & second = in.passes[1];
	if (in.passCount == 2 && second.blend == BLEND_MULTIPLY && second.stage >= 0) {
		const DWORD * t = g_stageStates[second.stage];
		s.shades = PvrShades(g_bound[second.stage]);
		UINT set = t[D3DTSS_TEXCOORDINDEX] & 3;
		s.shadeU = sets[set][0], s.shadeV = sets[set][1];
		// in texels, from the middle of the first
		for (Coordinate * c : { &s.shadeU, &s.shadeV }) c->where = c->where * 256 - 0.5f, c->step *= 256;
		s.addressU = t[D3DTSS_ADDRESSU], s.addressV = t[D3DTSS_ADDRESSV];
	}
	LoadMatrix(s.m);
	EachInView(in.indices, in.first, in.count, in.mesh, clip, DrawSceneryBlock);
	g_scene.drawn = true;
	g_drawn += s.placed, g_shaded += s.shaded;
	return true;
}
