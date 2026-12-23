// Scenery, most of what is seen: from the packed mesh to the chip's vertices in one go, a block of triangles at a time, so
// that what is worked on stays in the SH4's cache. One matrix takes a vertex from the mesh's grid to the picture, and only
// the vertices that are sent get their coordinates and shade.
#include <math.h>
#include <string.h>
#include <sh4zam/shz_scalar.h>
#include <sh4zam/shz_xmtrx.h>
#include "../profile.h"
#include "scene.h"

using namespace pvr;

namespace {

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
	shz_mat4x4_t m;                   // grid to: x and y of the picture times w, 2z, w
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
alignas(32) BYTE s_edges[256];        // the picture's that a vertex is outside
WORD s_strip[128 * 4];                // what is sent: a vertex, or a triangle to be cut. At most four for each triangle
UINT s_stripped;
enum { STRIP_LAST = 0x8000, STRIP_CUT = 0x4000, STRIP_EDGES = 8 };

// Where the block's vertices from `first` to `last` are in the picture
template <bool INSIDE_ALL>
void PlaceVertices(const SceneryDraw & s, const BYTE * vertices, UINT first, UINT last) {
	const BYTE * from = vertices + first * s.stride;
	for (UINT i = first; i <= last; i++, from += s.stride) {
		const uint16_t * at = (const uint16_t *)from;
		shz_vec4_t v = shz_vec4_init((int)at[0], (int)at[1], (int)at[2], 1);
		v = shz_xmtrx_transform_vec4(v);
		if (!INSIDE_ALL) {
			int edges = (v.z < 0) | (v.w < 1e-4f) << 1;
			edges |= (v.x < 0) << 2 | (v.x > s.width * v.w) << 3;
			edges |= (v.y > s.height * v.w) << 4 | (v.y < 0) << 5;
			s_edges[i] = edges;
			if (edges & 3) continue;
		}
		float inverse = shz_invf_fsrra(v.w);
		Placed & to = s_placed[i];
		to.x = v.x * inverse;
		to.y = v.y * inverse;
		to.z = inverse * s.layer;
	}
}

Point CornerOf(const SceneryDraw & s, const BYTE * vertices, UINT i) {
	const uint16_t * from = (const uint16_t *)(vertices + i * s.stride);
	shz_vec4_t at = shz_xmtrx_transform_vec4(shz_vec4_init((int)from[0], (int)from[1], (int)from[2], 1));
	float x = at.x, y = at.y, z = at.z, w = at.w;
	Point p = { x * 2 / s.width - w, w - y * 2 / s.height, z - w, w };
	return p;
}

// Whether it covers the middle of no pixel, as Strips::Tiny
bool BetweenPixels(float a, float b, float c) {
	float low = std::min(std::min(a, b), c), high = std::max(std::max(a, b), c);
	return high - low < 1 && fabsf(low) < 1e6f && -Floor(0.51f - low) > Floor(high - 0.49f);
}
// Whether a triangle in the picture faces away, or is too small to be seen
inline bool Hidden(const Placed & p, const Placed & q, const Placed & r, int away) {
	float qx = q.x - p.x, qy = q.y - p.y;
	float rx = r.x - p.x, ry = r.y - p.y;
	if ((qx * ry - rx * qy) * away < 0) return true;   // y is down
	bool narrow = fabsf(qx) < 1 && fabsf(rx) < 1;
	bool low = fabsf(qy) < 1 && fabsf(ry) < 1;
	if (!narrow && !low) return false;
	return BetweenPixels(p.x, q.x, r.x) || BetweenPixels(p.y, q.y, r.y);
}
bool FacesAway(const SceneryDraw & s, const BYTE * vertices, UINT a, UINT b, UINT c) {
	if (!s.away) return false;
	Point p = CornerOf(s, vertices, a), q = CornerOf(s, vertices, b), r = CornerOf(s, vertices, c);
	float area = p.x * (q.y * r.w - r.y * q.w) - p.y * (q.x * r.w - r.x * q.w) + p.w * (q.x * r.y - r.x * q.y);
	return area * s.away > 0;
}

// Adds a triangle that has a corner behind the camera, to be cut when it is sent
WORD * AddCut(const SceneryDraw & s, const BYTE * vertices, UINT a, UINT b, UINT c, UINT cut, WORD * out) {
	if (FacesAway(s, vertices, a, b, c)) return out;
	*out++ = STRIP_CUT | cut << STRIP_EDGES | a;
	*out++ = b;
	*out++ = c;
	return out;
}

// Adds to s_strip what is seen of one of the mesh's strips. Where some of its triangles are not, it goes on through one or
// two of them, as that takes no more vertices than to begin again, and ends before more.
template <bool INSIDE_ALL>
void AddStrip(const SceneryDraw & s, const BYTE * vertices, const BYTE * strip, UINT count, bool odd) {
	WORD * out = s_strip + s_stripped;
	bool open = false;
	UINT added = 0;                   // the strip's vertices before this one are in, while it is open
	bool swapped = odd;               // the chip has every other triangle the other way round, as Direct3D
	int away = odd ? -s.away : s.away;
	const Placed * p = &s_placed[strip[0]];
	const Placed * q = &s_placed[strip[1]];
	const Placed * r;
	for (UINT i = 0; i + 2 < count; i++, p = q, q = r, away = -away, swapped = !swapped) {
		r = &s_placed[strip[i + 2]];
		if (!INSIDE_ALL) {
			UINT a = strip[i], b = strip[i + 1], c = strip[i + 2];
			if (s_edges[a] & s_edges[b] & s_edges[c]) continue;
			UINT cut = (s_edges[a] | s_edges[b] | s_edges[c]) & 3;
			if (cut) {
				if (open) out[-1] |= STRIP_LAST;
				open = false;
				out = swapped ? AddCut(s, vertices, b, a, c, cut, out) : AddCut(s, vertices, a, b, c, cut, out);
				continue;
			}
		}
		if (Hidden(*p, *q, *r, away)) continue;
		if (open && i > added) {
			out[-1] |= STRIP_LAST;
			open = false;
		}
		if (!open) {
			if (swapped) *out++ = strip[i];   // one vertex twice, to begin with a triangle that is the other way round
			added = i;
			open = true;
		}
		for (; added < i + 3; added++) *out++ = strip[added];
	}
	if (open) out[-1] |= STRIP_LAST;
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

// The vertices of a block that are not next to each other in the mesh, one after another
const BYTE * Gather(const SceneryDraw & s, const BlockInView & block) {
	alignas(32) static BYTE gathered[256 * 32];
	BYTE * to = gathered;
	for (UINT i = 0; i < block.used; i++) {
		const uint32_t * from = (const uint32_t *)(s.vertices + block.vertices[i] * s.stride);
		for (UINT k = 0; k < s.stride; k += 4) *(uint32_t *)(to + k) = *from++;
		to += s.stride;
	}
	return gathered;
}

template <bool INSIDE_ALL>
void MakeStrips(SceneryDraw & s, const BlockInView & block, const BYTE * vertices) {
	UINT first = 0, last = block.used - 1;
	if (block.partial) {
		first = 255, last = 0;
		EachStrip(block, [&](const BYTE * strip, UINT count, bool odd) {
			for (UINT i = 0; i < count; i++) {
				first = std::min(first, (UINT)strip[i]);
				last = std::max(last, (UINT)strip[i]);
			}
		});
	}
	PlaceVertices<INSIDE_ALL>(s, vertices, first, last);
	s.placed += last - first + 1;
	EachStrip(block, [&](const BYTE * strip, UINT count, bool odd) {
		AddStrip<INSIDE_ALL>(s, vertices, strip, count, odd);
	});
}

void DrawSceneryBlock(const BlockInView & block) {
	SceneryDraw & s = s_scenery;
	g_triangles += block.triangles;
	const BYTE * vertices = s.vertices + block.base * s.stride;
	if (block.vertices) vertices = Gather(s, block);
	s_stripped = 0;
	if (block.inside) MakeStrips<true>(s, block, vertices);
	else MakeStrips<false>(s, block, vertices);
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
	if (!g_started || DrawsNothing()) return true;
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
		s.m.elem2D[i][0] = (c[3] + c[0]) * s.width * 0.5f, s.m.elem2D[i][1] = (c[3] - c[1]) * s.height * 0.5f, s.m.elem2D[i][2] = 2 * c[2], s.m.elem2D[i][3] = c[3];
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
	shz_xmtrx_load_4x4(&s.m);
	EachInView(in.indices, in.first, in.count, in.mesh, clip, DrawSceneryBlock);
	g_scene.drawn = true;
	g_drawn += s.placed, g_shaded += s.shaded;
	return true;
}
