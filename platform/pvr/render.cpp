// The renderer for the Dreamcast's PowerVR, through KallistiOS's PVR API alone: on Linux that is external/gpu_pvr, a
// software PVR.
//
// A scene is kept in memory, a list at a time, until its target changes or the frame ends, as the chip takes whole lists
// and one scene at a time. Opaque polygons go to the opaque or punch-through list, blended ones to the translucent list,
// drawn in the order they came. The chip's depth is 1/w, larger nearer, and cannot be cleared within a scene: what is
// drawn after a clear is brought nearer than all before it, by a factor.
//
// JSRF_SHOTS="38 42.5": saves the picture at those seconds of the game's clock as shot_<seconds>.bmp, for tests.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef __DREAMCAST__
#include <malloc.h>
#include <dc/matrix.h>
#endif
#include <algorithm>
#include <vector>
#include "../platform.h"
#include "../profile.h"
#include "../draw/draw.h"
#include "../texture.h"
#include "texture.h"
#include "window.h"

namespace {

enum { WIDTH = 640, HEIGHT = 480, VERTEX_BUFFER = 2048 * 1024 };   // one, and not two of 1.5 MB: a frame waits for the last to be drawn
enum { OPAQUE, PUNCH, BLENDED, LISTS };
enum { PT_ALPHA_REF = 0x011C };   // a register that KallistiOS has no name for
const pvr_list_t s_lists[LISTS] = { PVR_LIST_OP_POLY, PVR_LIST_PT_POLY, PVR_LIST_TR_POLY };

union Command { pvr_vertex_t vertex; pvr_poly_hdr_t header; };
// Commands in blocks, which are kept for the next frame: a vector would need three times its size while it grows
class CommandList {
	enum { BLOCK = 1024 };
	std::vector<Command *> blocks;
	size_t count = 0;
public:
	size_t size() const { return count; }
	bool empty() const { return !count; }
	Command & operator[](size_t i) { return blocks[i / BLOCK][i % BLOCK]; }
	Command & back() { return (*this)[count - 1]; }
	Command & Add() {
		if (count == blocks.size() * BLOCK) {
			void * memory;
			if (posix_memalign(&memory, 32, BLOCK * sizeof(Command))) abort();
			blocks.push_back((Command *)memory);
		}
		return (*this)[count++];
	}
	void push_back(const Command & c) { Copy(Add(), c); }
	// by words: a copy of the whole is a call on the SH4
	static void Copy(Command & out, const Command & c) {
		uint32_t * to = (uint32_t *)&out;
		const uint32_t * from = (const uint32_t *)&c;
		for (int i = 0; i < 8; i += 4) to[i] = from[i], to[i + 1] = from[i + 1], to[i + 2] = from[i + 2], to[i + 3] = from[i + 3];
	}
	void pop_back() { count--; }
	void resize(size_t less) { count = less; }
	void clear() { count = 0; }
	void swap(CommandList & other) { blocks.swap(other.blocks), std::swap(count, other.count); }
	void Submit(size_t commands) {
		for (size_t i = 0; i < commands; i += BLOCK) pvr_prim(blocks[i / BLOCK], std::min(commands - i, (size_t)BLOCK) * sizeof(Command));
	}
};
struct CommandArray {
	Command * data = NULL;
	size_t size = 0;
	void Room(size_t count) {
		if (count <= size) return;
		free(data);
		size = count + count / 4;
		if (posix_memalign((void **)&data, 32, size * sizeof(Command))) abort();
	}
};
struct Scene {
	CommandList list[LISTS];
	pvr_poly_hdr_t header[LISTS];    // the last of each list
	bool drawn;                      // anything since the last clear
	float layer;                     // what depths are multiplied by
	DWORD background;
};

bool s_started;
Scene s_scene;
D3DTexture * s_target;               // NULL: the screen
D3DVIEWPORT8 & s_viewport = g_vertexState.viewport;
UINT s_mostBytes, s_dropped;         // of vertices in a frame
UINT s_sent;                         // vertices, since the last frame
float s_zScale = 1, s_zOffset = -1;  // z/w = scale + offset/w of the last perspective drawn

const float LAYER = 1 << 20;

void NewScene() {
	for (int i = 0; i < LISTS; i++) {
		s_scene.list[i].clear();
		memset(&s_scene.header[i], 0, sizeof s_scene.header[i]);
	}
	s_scene.drawn = false;
	s_scene.layer = 1;
	s_scene.background = 0;
}

// The whole strips there is room for
size_t Fitting(CommandList & list, size_t room) {
	size_t count = room / sizeof(Command);
	while (count && list[count - 1].vertex.flags != PVR_CMD_VERTEX_EOL) count--;
	return count * sizeof(Command);
}

void FinishScene() {
	UINT bytes = 0;
	for (const auto & list : s_scene.list) bytes += list.size() * sizeof(Command);
	s_mostBytes = std::max(s_mostBytes, bytes);
	DWORD b = s_scene.background;
	pvr_set_bg_color((b >> 16 & 255) / 255.0f, (b >> 8 & 255) / 255.0f, (b & 255) / 255.0f);
	{
		PROFILE(PROFILE_WAIT);
		pvr_wait_ready();
	}
	PROFILE(PROFILE_SUBMIT);
	if (s_target) {
		PvrTexture * t = PvrTargetOf(s_target);
		if (!t || pvr_scene_begin_rtt(t->memory, t->width, t->height, t->width)) return NewScene();
	} else {
		pvr_scene_begin();
	}
	UINT room = VERTEX_BUFFER - 4096;
	bool profiler = false;
#ifdef __DREAMCAST__
	profiler = g_profiling && !s_target;
	if (profiler) room -= PROFILER_BYTES;
#endif
	for (int i = 0; i < LISTS; i++) {
		size_t bytes = s_scene.list[i].size() * sizeof(Command);
		if (bytes > room) s_dropped += bytes - room, bytes = Fitting(s_scene.list[i], room);
		s_sent += bytes / sizeof(Command);
		if (!bytes && !(profiler && i == BLENDED)) continue;
		pvr_list_begin(s_lists[i]);
		s_scene.list[i].Submit(bytes / sizeof(Command));
#ifdef __DREAMCAST__
		if (profiler && i == BLENDED) ProfilerDraw();
#endif
		pvr_list_finish();
		room -= bytes;
	}
	pvr_scene_finish();
	NewScene();
	if (!s_target) PvrCollect();
}

// ---- triangles ----

struct Point {
	float x, y, z, w;    // clip space
	float u, v;
	float colour[4], added[3];
};

Point Between(const Point & a, const Point & b, float t) {
	Point r;
	const float * from = &a.x, * to = &b.x;
	for (size_t i = 0; i < sizeof(Point) / 4; i++) (&r.x)[i] = from[i] + (to[i] - from[i]) * t;
	return r;
}

struct Output {
	CommandList * list;
	float middleX, middleY, scaleX, scaleY;    // of the target's texels
	float layer;
	bool flat;                                 // the depth is not the vertex's
	float flatDepth;
	float limits[4];                           // of the viewport in clip space, when it is not the whole target
	bool solid, addsNone;                      // alpha is 1, and nothing is added, at every vertex
};

inline DWORD Byte(float x) { return x <= 0 ? 0 : x >= 1 ? 255 : (int)(x * 255 + 0.5f); }

// How far inside each edge of the picture: the near one first
float Inside(const Output & o, const Point & p, int edge) {
	switch (edge) {
	case 0: return p.z + p.w;
	case 1: return p.w - 1e-4f;
	case 2: return p.x - o.limits[0] * p.w;
	case 3: return o.limits[1] * p.w - p.x;
	case 4: return p.y - o.limits[2] * p.w;
	default: return o.limits[3] * p.w - p.y;
	}
}
inline int Outside(const float * limits, const float * p) {
	const float x = p[0], y = p[1], z = p[2], w = p[3];
	return (z + w < 0) | (w - 1e-4f < 0) << 1 | (x - limits[0] * w < 0) << 2 | (limits[1] * w - x < 0) << 3
		| (y - limits[2] * w < 0) << 4 | (limits[3] * w - y < 0) << 5;
}

// What a vertex is painted with, as the chip takes it
inline void Paint(const Output & o, const float * colour, const float * added, pvr_vertex_t & v) {
	v.argb = (o.solid ? 255u : Byte(colour[3])) << 24 | Byte(colour[0]) << 16 | Byte(colour[1]) << 8 | Byte(colour[2]);
	v.oargb = o.addsNone ? 0 : Byte(added[0]) << 16 | Byte(added[1]) << 8 | Byte(added[2]);
}
void Emit(const Output & o, const Point & p, bool last) {
	pvr_vertex_t & v = o.list->Add().vertex;
	float over = 1 / p.w;
	v.flags = last ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
	v.x = o.middleX + p.x * over * o.scaleX;
	v.y = o.middleY - p.y * over * o.scaleY;
	v.z = o.flat ? o.flatDepth : over * o.layer;
	v.u = p.u;
	v.v = p.v;
	Paint(o, p.colour, p.added, v);
}

void Clipped(const Output & o, const Point * corners, int edges) {
	Point a[12], b[12];
	int count = 3;
	memcpy(a, corners, 3 * sizeof(Point));
	for (int edge = 0; edge < 6; edge++) {
		if (!(edges & 1 << edge)) continue;
		int kept = 0;
		for (int i = 0; i < count; i++) {
			const Point & p = a[i], & q = a[(i + 1) % count];
			float in = Inside(o, p, edge), next = Inside(o, q, edge);
			if (in >= 0) b[kept++] = p;
			if ((in >= 0) != (next >= 0)) b[kept++] = Between(p, q, in / (in - next));
		}
		count = kept;
		if (count < 3) return;
		memcpy(a, b, count * sizeof(Point));
	}
	// the polygon as a strip, from both ends: 0 1 n-1 2 n-2 ...
	Emit(o, a[0], false);
	int low = 1, high = count - 1;
	for (bool first = true; low <= high; first = !first) {
		int i = first ? low++ : high--;
		Emit(o, a[i], low > high);
	}
}

// Every shape as strips, of slots, before anything but the positions is known: only what is left in them is shaded, once for
// all passes. A strip ends where a triangle leaves the picture, or shares no edge with the one before.
enum { LAST = 1u << 31, CUT = 1u << 30, EDGES = 24, SLOT = (1u << EDGES) - 1 };   // CUT: a triangle to be cut at EDGES, its other two corners follow
struct Strips {
	const float (*places)[4];
	const BYTE * outside;
	const Command * ready;   // x, y and z as the chip takes them, but of those a triangle is cut for
	int edges;           // those a triangle must be cut at; behind the others it only is not drawn
	int away;            // the sign of the area of those that face away; 0: both sides are drawn
	std::vector<UINT> & out;
	int open;            // vertices of the strip so far
	int tail[3];         // the last three of them
	int idle;            // of the last ones, those that only add triangles facing away

	void Close() {
		if (open) {
			out.resize(out.size() - idle);
			out.back() |= LAST;
		}
		open = idle = 0;
	}
	// Whether it covers the middle of no pixel, as far things often do
	static bool Tiny(const pvr_vertex_t & p, const pvr_vertex_t & q, const pvr_vertex_t & r) {
		auto none = [](float a, float b, float c) {
			float low = std::min(std::min(a, b), c), high = std::max(std::max(a, b), c);
			return high - low < 1 && fabsf(low) < 1e6f && -Floor(0.51f - low) > Floor(high - 0.49f);   // from 0.98 on there always is one
		};
		return none(p.x, q.x, r.x) || none(p.y, q.y, r.y);
	}
	bool Away(const float * p, const float * q, const float * r) const {
		return (p[0] * (q[1] * r[3] - r[1] * q[3]) - p[1] * (q[0] * r[3] - r[0] * q[3]) + p[3] * (q[0] * r[1] - r[0] * q[1])) * away > 0;
	}
	void Add(int i) {
		out.push_back(i);
		tail[0] = tail[1], tail[1] = tail[2], tail[2] = i;
		open++;
	}
	// The corner that is left when the triangle goes on from the strip's edge a to b, else -1
	static int Rest(const int * t, int a, int b) {
		for (int i = 0; i < 3; i++) if (t[i] == a && t[(i + 1) % 3] == b) return t[(i + 2) % 3];
		return -1;
	}
	// odd: the corners a and b are swapped, to face the same way
	void Triangle(int a, int b, int c, bool odd) {
		if (a == b || b == c || a == c) return;
		if (outside[a] & outside[b] & outside[c]) return;
		if (odd) std::swap(a, b);
		int cut = (outside[a] | outside[b] | outside[c]) & edges;
		bool hidden = away && Away(places[a], places[b], places[c]);
		if (!hidden && !cut) hidden = Tiny(ready[a].vertex, ready[b].vertex, ready[c].vertex);
		if (hidden && (!open || idle == 2)) return Close();
		if (cut) {
			Close();
			if (hidden) return;
			out.push_back(CUT | cut << EDGES | a), out.push_back(b), out.push_back(c);
			return;
		}
		int t[3] = { a, b, c };
		if (open) {
			int rest = open & 1 ? Rest(t, tail[2], tail[1]) : Rest(t, tail[1], tail[2]);
			// a lone triangle can still be turned, to end with the edge that is shared
			for (int turn = 0; turn < 2 && rest < 0 && open == 3 && !idle; turn++) {
				UINT * last = &out[out.size() - 3], first = last[0];
				last[0] = last[1], last[1] = last[2], last[2] = first;
				int one = tail[0];
				tail[0] = tail[1], tail[1] = tail[2], tail[2] = one;
				rest = Rest(t, tail[2], tail[1]);
			}
			if (rest >= 0) {
				idle = hidden ? idle + 1 : 0;
				return Add(rest);
			}
			Close();
			if (hidden) return;
		}
		Add(a), Add(b), Add(c);
	}
};

// ---- states ----

pvr_blend_mode_t Blend(DWORD blend) {
	switch (blend) {
	case D3DBLEND_ZERO: return PVR_BLEND_ZERO;
	case D3DBLEND_ONE: return PVR_BLEND_ONE;
	// the chip's name is of the other side of the sum: as a source the target's colour, as a target the source's
	case D3DBLEND_SRCCOLOR: case D3DBLEND_DESTCOLOR: return PVR_BLEND_DESTCOLOR;
	case D3DBLEND_INVSRCCOLOR: case D3DBLEND_INVDESTCOLOR: return PVR_BLEND_INVDESTCOLOR;
	case D3DBLEND_SRCALPHA: return PVR_BLEND_SRCALPHA;
	case D3DBLEND_INVSRCALPHA: return PVR_BLEND_INVSRCALPHA;
	case D3DBLEND_DESTALPHA: return PVR_BLEND_DESTALPHA;
	case D3DBLEND_INVDESTALPHA: return PVR_BLEND_INVDESTALPHA;
	default: return PVR_BLEND_ONE;
	}
}
pvr_depthcmp_mode_t Compare(DWORD function) {
	switch (function) {   // the other way round, as nearer is larger
	case D3DCMP_NEVER: return PVR_DEPTHCMP_NEVER;
	case D3DCMP_LESS: return PVR_DEPTHCMP_GREATER;
	case D3DCMP_EQUAL: return PVR_DEPTHCMP_EQUAL;
	case D3DCMP_GREATER: return PVR_DEPTHCMP_LESS;
	case D3DCMP_NOTEQUAL: return PVR_DEPTHCMP_NOTEQUAL;
	case D3DCMP_GREATEREQUAL: return PVR_DEPTHCMP_LEQUAL;
	case D3DCMP_ALWAYS: return PVR_DEPTHCMP_ALWAYS;
	default: return PVR_DEPTHCMP_GEQUAL;
	}
}

UINT TargetWidth() { PvrTexture * t = s_target ? PvrTargetOf(s_target) : NULL; return t ? t->width : WIDTH; }
UINT TargetHeight() { PvrTexture * t = s_target ? PvrTargetOf(s_target) : NULL; return t ? t->height : HEIGHT; }

// What the passes of a batch share
struct Shape {
	std::vector<UINT> strips;        // as Strips makes them
	std::vector<UINT> needed;        // the slots in them, in order
	CommandArray ready;              // of every slot: its place, then what a pass paints it with
	int edges;
	float limits[4];
} s_shape;

float DepthBias() { return 1 + (int)g_renderStates[D3DRS_ZBIAS] * 2e-4f; }

// Whether nothing but its texture makes any of it transparent
bool Solid(const Batch & batch, const Pass & p) {
	int from = p.opacity.vertex;         // and it draws: PassColours takes nothing else into it
	for (UINT i : s_shape.needed) {
		const Shaded & v = batch.shaded[i];
		float alpha = from == 0 ? 1 : from == 1 ? v.diffuse[3] : from == 2 ? v.specular[3] : v.diffuse[from - 3];
		if (alpha * p.opacity.factor < 0.99f) return false;
	}
	return true;
}

// How the chip draws a pass, and in which list
struct Look {
	pvr_poly_hdr_t header;
	int list;
	const PvrTexture * texture;
	bool holes;                      // in the texture
	bool opaqueBlend;                // the states blend, but as it is it need not
};
// solid: whether nothing but its texture makes any of it transparent, asked only when it matters
template <class SOLID> void MakeLook(Look & look, const Pass & p, bool later, bool program, SOLID solid) {
	const DWORD * rs = g_renderStates;
	bool blended = rs[D3DRS_ALPHABLENDENABLE] != 0;
	bool depth = rs[D3DRS_ZENABLE] != 0, tested = rs[D3DRS_ALPHATESTENABLE] && (rs[D3DRS_ALPHAREF] & 255) > 0;
	const PvrTexture * texture = p.stage >= 0 ? PvrUse(g_bound[p.stage]) : NULL;
	bool holes = texture && texture->alpha && p.alpha != SOURCE_COLOUR;
	// what a blend that keeps nothing behind draws is opaque
	if (blended && rs[D3DRS_SRCBLEND] == D3DBLEND_ONE && rs[D3DRS_DESTBLEND] == D3DBLEND_ZERO) blended = false;
	// holes that are there or not, in something else solid: the chip's own list for those, which has the depth right
	bool usual = rs[D3DRS_SRCBLEND] == D3DBLEND_SRCALPHA && rs[D3DRS_DESTBLEND] == D3DBLEND_INVSRCALPHA && rs[D3DRS_BLENDOP] != 0x800B;
	if (blended && holes && usual && p.blend == BLEND_DRAW && depth && rs[D3DRS_ZWRITEENABLE] && rs[D3DRS_ALPHATESTENABLE]
			&& (texture->format & 7 << 27) == PVR_TXRFMT_ARGB1555 && solid()) blended = false, tested = true;
	int list = p.blend != BLEND_DRAW || blended ? BLENDED : holes && tested ? PUNCH : OPAQUE;
	// what is drawn over everything after something blended must be blended too, to come after it
	if (list != BLENDED && !depth && !s_scene.list[BLENDED].empty()) list = BLENDED;

	pvr_poly_cxt_t c;
	if (texture) pvr_poly_cxt_txr(&c, s_lists[list], texture->format, texture->width, texture->height, texture->memory, PVR_FILTER_BILINEAR);
	else pvr_poly_cxt_col(&c, s_lists[list]);
	c.gen.alpha = true;
	c.gen.specular = true;
	c.gen.shading = rs[D3DRS_SHADEMODE] != D3DSHADE_FLAT;
	c.gen.culling = rs[D3DRS_CULLMODE] == D3DCULL_NONE ? PVR_CULLING_SMALL : rs[D3DRS_CULLMODE] == D3DCULL_CW ? PVR_CULLING_CW : PVR_CULLING_CCW;
	c.depth.comparison = later ? PVR_DEPTHCMP_GEQUAL : depth ? Compare(rs[D3DRS_ZFUNC]) : list == BLENDED ? PVR_DEPTHCMP_GEQUAL : PVR_DEPTHCMP_ALWAYS;
	// where the test leaves holes in something blended the chip would write their depth too, so it writes none. But without
	// the test so did the Xbox, and a model needs its own depth more than its holes
	c.depth.write = depth && rs[D3DRS_ZWRITEENABLE] && !later && !(list == BLENDED && holes && rs[D3DRS_ALPHATESTENABLE] && !program) ? PVR_DEPTHWRITE_ENABLE : PVR_DEPTHWRITE_DISABLE;
	if (texture) {
		const DWORD * t = g_stageStates[p.stage];
		c.txr.env = p.rgb == SOURCE_DECAL ? PVR_TXRENV_DECAL : PVR_TXRENV_MODULATEALPHA;
		c.txr.alpha = p.alpha == SOURCE_COLOUR && p.rgb != SOURCE_DECAL;   // true: without the texture's
		c.txr.mipmap = texture->mipmapped;
		int u = t[D3DTSS_ADDRESSU], v = t[D3DTSS_ADDRESSV];
		c.txr.uv_clamp = (pvr_uv_clamp_t)((u >= D3DTADDRESS_CLAMP) * PVR_UVCLAMP_U | (v >= D3DTADDRESS_CLAMP) * PVR_UVCLAMP_V);
		c.txr.uv_flip = (pvr_uv_flip_t)((u == D3DTADDRESS_MIRROR) * PVR_UVFLIP_U | (v == D3DTADDRESS_MIRROR) * PVR_UVFLIP_V);
		if (t[D3DTSS_MAGFILTER] == D3DTEXF_POINT) c.txr.filter = PVR_FILTER_NEAREST;
	}
	c.blend.src = PVR_BLEND_ONE;
	c.blend.dst = PVR_BLEND_ZERO;
	switch (p.blend) {
	case BLEND_DRAW:
		if (blended) c.blend.src = Blend(rs[D3DRS_SRCBLEND]), c.blend.dst = Blend(rs[D3DRS_DESTBLEND]);
		// the target less the source: the target by what the source leaves
		if (blended && rs[D3DRS_BLENDOP] == 0x800B /* reverse subtract */) c.blend.src = PVR_BLEND_ZERO, c.blend.dst = PVR_BLEND_INVDESTCOLOR;
		else if (list == BLENDED && !blended && holes) c.blend.src = PVR_BLEND_SRCALPHA, c.blend.dst = PVR_BLEND_INVSRCALPHA;
		break;
	case BLEND_MULTIPLY: c.blend.src = PVR_BLEND_DESTCOLOR; break;
	case BLEND_ADD: c.blend.dst = PVR_BLEND_ONE; break;
	case BLEND_OVER: c.blend.src = PVR_BLEND_SRCALPHA; c.blend.dst = PVR_BLEND_INVSRCALPHA; break;
	}
	pvr_poly_hdr_t & header = look.header;
	memset(&header, 0, sizeof header);
	pvr_poly_compile(&header, &c);
	look.list = list, look.texture = texture, look.holes = holes, look.opaqueBlend = !blended;
}
// The list goes on with it
void BeginLook(const Look & look) {
	CommandList & list = s_scene.list[look.list];
	if (!memcmp(&look.header, &s_scene.header[look.list], sizeof look.header)) return;
	// one that nothing was drawn with is not needed
	if (!list.empty() && (list.back().header.cmd & 0xE0000000) == 0x80000000) list.pop_back();
	Command h;
	h.header = look.header;
	list.push_back(h);
	s_scene.header[look.list] = look.header;
}

// shades: a second texture of which one row is used, and is only a shade for each angle to the light, taken at the vertices
void DrawPass(const Batch & batch, const Pass & p, bool later, const DWORD * shades, int shadeStage) {
	const DWORD * rs = g_renderStates;
	const bool blendState = rs[D3DRS_ALPHABLENDENABLE] != 0, shine = rs[D3DRS_SPECULARENABLE] != 0;
	const bool depth = rs[D3DRS_ZENABLE] != 0, fogged = rs[D3DRS_FOGENABLE] != 0;
	Look look;
	MakeLook(look, p, later, batch.program, [&]() { return Solid(batch, p); });
	const int list = look.list;
	const PvrTexture * texture = look.texture;
	const bool holes = look.holes;
	const bool blended = blendState && !look.opaqueBlend;

	float width = TargetWidth(), height = TargetHeight();
	Output o = { &s_scene.list[list], width / 2, height / 2, width / 2, height / 2, s_scene.layer, !depth };
	// without a depth test it covers what came before, and is covered by what is drawn after the next clear
	o.flatDepth = list == BLENDED ? s_scene.layer * 64 : s_scene.layer * 1e-6f;
	o.layer *= DepthBias();
	std::copy(s_shape.limits, s_shape.limits + 4, o.limits);

	float fogColour[3];
	for (int k = 0; k < 3; k++)
		fogColour[k] = p.blend == BLEND_MULTIPLY ? 1 : p.blend == BLEND_ADD ? 0 : (rs[D3DRS_FOGCOLOR] >> (16 - 8 * k) & 255) / 255.0f;
	float us = 1, vs = 1;
	if (texture && texture->linear) us = 1.0f / texture->texelsWide, vs = 1.0f / texture->texelsHigh;
	// PassColours, with what is the same for all of them found first
	const bool plain = texture && p.rgb == SOURCE_TEXTURE, shines = shine && p.blend != BLEND_MULTIPLY && p.blend != BLEND_ADD;
	const bool solid = (texture && p.alpha == SOURCE_TEXTURE) || (!holes && list != BLENDED), faded = p.blend != BLEND_DRAW && blended;
	const int colourFrom = plain ? 0 : p.colour.vertex, addedFrom = p.added.vertex, alphaFrom = p.opacity.vertex;
	o.solid = solid;
	o.addsNone = !shines && !fogged && !(p.added.factor[0] || p.added.factor[1] || p.added.factor[2]);
	float factor[3];
	for (int k = 0; k < 3; k++) factor[k] = (plain ? 1 : p.colour.factor[k]) * p.scale;
	struct Painted { float colour[4], added[3], u, v; };
	auto painted = [&](const Shaded & v, Painted & to) __attribute__((always_inline)) {
		const float * c = colourFrom == 1 ? v.diffuse : v.specular;
		if (colourFrom) for (int k = 0; k < 3; k++) to.colour[k] = c[k] * factor[k];
		else for (int k = 0; k < 3; k++) to.colour[k] = factor[k];
		c = addedFrom == 1 ? v.diffuse : v.specular;
		if (addedFrom) for (int k = 0; k < 3; k++) to.added[k] = c[k] * p.added.factor[k];
		else for (int k = 0; k < 3; k++) to.added[k] = p.added.factor[k];
		if (shines) for (int k = 0; k < 3; k++) to.added[k] += v.specular[k];
		if (solid) {
			to.colour[3] = 1;
		} else {
			to.colour[3] = (alphaFrom == 0 ? 1 : alphaFrom == 1 ? v.diffuse[3] : alphaFrom == 2 ? v.specular[3] : v.diffuse[alphaFrom - 3]) * p.opacity.factor;
			if (faded) to.colour[3] *= v.diffuse[3];
		}
		if (shades) {
			// filtered as a texture is: a row's edge is half of the next one, or of the last
			float x = v.uv[shadeStage][0] * 256 - 0.5f, y = v.uv[shadeStage][1] * 256 - 0.5f;
			int left = (int)Floor(x), top = (int)Floor(y);
			x -= left, y -= top;
			const DWORD * t = g_stageStates[shadeStage];
			auto place = [](int at, DWORD address) { return address >= D3DTADDRESS_CLAMP ? std::min(std::max(at, 0), 255) : at & 255; };
			int columns[2] = { place(left, t[D3DTSS_ADDRESSU]), place(left + 1, t[D3DTSS_ADDRESSU]) };
			const DWORD * rows[2] = { shades + place(top, t[D3DTSS_ADDRESSV]) * 256, shades + place(top + 1, t[D3DTSS_ADDRESSV]) * 256 };
			for (int k = 0, shift = 16; k < 3; k++, shift -= 8) {
				auto texel = [&](int row, int column) { return (float)(rows[row][columns[column]] >> shift & 255); };
				float upper = texel(0, 0) + (texel(0, 1) - texel(0, 0)) * x, lower = texel(1, 0) + (texel(1, 1) - texel(1, 0)) * x;
				to.colour[k] *= (upper + (lower - upper) * y) / 255;
			}
		}
		// the fog by the colours alone: each draw may have its own
		if (fogged) {
			float fog = v.fog, rest = 1 - fog;
			for (int k = 0; k < 3; k++) to.colour[k] *= fog, to.added[k] = to.added[k] * fog + fogColour[k] * rest;
		}
		if (p.stage >= 0) {
			const float * uv = v.uv[p.stage];
			to.u = uv[0], to.v = uv[1];
			if (!batch.program && uv[3] != 1 && uv[3] != 0) to.u /= uv[3], to.v /= uv[3];
			to.u *= us, to.v *= vs;
		} else {
			to.u = to.v = 0;
		}
	};
	Command * ready = s_shape.ready.data;
	{
		PROFILE(PROFILE_POINTS);
		for (UINT i : s_shape.needed) {
			Painted a;
			painted(batch.shaded[i], a);
			pvr_vertex_t & v = ready[i].vertex;
			v.u = a.u, v.v = a.v;
			Paint(o, a.colour, a.added, v);
		}
	}
	PROFILE(PROFILE_STRIPS);

	BeginLook(look);

	const std::vector<UINT> & strips = s_shape.strips;
	for (size_t n = 0; n < strips.size(); n++) {
		UINT i = strips[n];
		if (!(i & CUT)) {
			pvr_vertex_t & v = ready[i & SLOT].vertex;
			v.flags = i & LAST ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
			if (o.flat) v.z = o.flatDepth;
			CommandList::Copy(o.list->Add(), ready[i & SLOT]);
			continue;
		}
		Point corners[3];
		for (int k = 0; k < 3; k++) {
			UINT slot = strips[n + k] & SLOT;
			Painted a;
			painted(batch.shaded[slot], a);
			Point & to = corners[k];
			memcpy(&to.x, batch.places[slot], 16);
			to.u = a.u, to.v = a.v;
			memcpy(to.colour, a.colour, sizeof to.colour);
			memcpy(to.added, a.added, sizeof to.added);
		}
		Clipped(o, corners, i >> EDGES & 0x3F);
		n += 2;
	}
}

// The batch's triangles, as they are in the picture; false if nothing of it is
bool MakeShape(const Batch & batch) {
	static std::vector<BYTE> outside;
	const DWORD * rs = g_renderStates;
	const bool depth = rs[D3DRS_ZENABLE] != 0;
	const UINT used = batch.used;
	float (*places)[4] = batch.places;
	Shape & shape = s_shape;
	{
	PROFILE(PROFILE_POINTS);
	float wide = g_vertexState.targetWidth, high = g_vertexState.targetHeight;
	float * limits = shape.limits;
	limits[0] = limits[2] = -1, limits[1] = limits[3] = 1;
	shape.edges = 3;
	if (!batch.transformed && (s_viewport.X || s_viewport.Y || s_viewport.Width < wide || s_viewport.Height < high)) {
		shape.edges = 0x3F;
		limits[0] = s_viewport.X * 2 / wide - 1;
		limits[1] = (s_viewport.X + s_viewport.Width) * 2 / wide - 1;
		limits[2] = 1 - (s_viewport.Y + s_viewport.Height) * 2 / high;
		limits[3] = 1 - s_viewport.Y * 2 / high;
	}
	// with no perspective, or 2D placed by the game, the depth that the last perspective has there
	UINT low = 0, far = 0;
	bool level = true;
	for (UINT i = 1; i < used; i++) {
		level &= places[i][3] == places[0][3];
		if (places[i][3] < places[low][3]) low = i;
		if (places[i][3] > places[far][3]) far = i;
	}
	if ((level || batch.transformed) && depth) {
		for (UINT i = 0; i < used; i++) {
			float * q = places[i], z = q[2] / q[3], over = (z - s_zScale) / s_zOffset;
			float w = 1 / std::min(std::max(over, 1e-6f), 100.0f);
			q[0] *= w / q[3], q[1] *= w / q[3], q[2] = -w + 2 * w * (z > -1.0001f), q[3] = w;
		}
	} else if (!level && !batch.transformed) {
		const float * p = places[low], * q = places[far];
		if (p[3] > 0.01f && q[3] > p[3] * 1.5f) {
			float a = 1 / p[3], b = 1 / q[3], za = p[2] * a, zb = q[2] * b;
			s_zOffset = (za - zb) / (a - b);
			s_zScale = za - s_zOffset * a;
			if (!(s_zOffset < 0)) s_zOffset = -1, s_zScale = 1;
		}
	}
	if (outside.size() < used) outside.resize(used);
	shape.ready.Room(used);
	const float middleX = TargetWidth() * 0.5f, middleY = TargetHeight() * 0.5f, layer = s_scene.layer * DepthBias();
	Command * ready = shape.ready.data;
	for (UINT i = 0; i < used; i++) {
		const float * p = places[i];
		outside[i] = Outside(limits, p);
		if (outside[i] & shape.edges) continue;
		float over = 1 / p[3];
		pvr_vertex_t & v = ready[i].vertex;
		v.x = middleX + p[0] * over * middleX;
		v.y = middleY - p[1] * over * middleY;
		v.z = over * layer;
	}
	}

	PROFILE(PROFILE_STRIPS);
	int away = rs[D3DRS_CULLMODE] == D3DCULL_NONE ? 0 : rs[D3DRS_CULLMODE] == D3DCULL_CW ? -1 : 1;
	shape.strips.clear();
	Strips strips = { places, outside.data(), shape.ready.data, shape.edges, away, shape.strips, 0, { -1, -1, -1 }, 0 };
	const WORD * in = batch.indices;
	auto at = [&](UINT i) { return (int)(in ? in[i] : i); };
	UINT n = batch.count;
	switch (batch.type) {
	case D3DPT_TRIANGLELIST: for (UINT i = 0; i + 2 < n; i += 3) strips.Triangle(at(i), at(i + 1), at(i + 2), false); break;
	case D3DPT_TRIANGLESTRIP: for (UINT i = 0; i + 2 < n; i++) strips.Triangle(at(i), at(i + 1), at(i + 2), i & 1); break;
	case D3DPT_TRIANGLEFAN: case D3DPT_POLYGON: for (UINT i = 1; i + 1 < n; i++) strips.Triangle(at(0), at(i), at(i + 1), false); break;
	case D3DPT_QUADLIST: for (UINT i = 0; i + 3 < n; i += 4) {
		strips.Triangle(at(i), at(i + 1), at(i + 3), false);
		strips.Triangle(at(i + 1), at(i + 3), at(i + 2), true);
	} break;
	case D3DPT_QUADSTRIP: for (UINT i = 0; i + 3 < n; i += 2) {
		strips.Triangle(at(i), at(i + 1), at(i + 2), false);
		strips.Triangle(at(i + 1), at(i + 2), at(i + 3), true);
	} break;
	default: break;   // lines
	}
	strips.Close();
	if (depth) s_scene.drawn = true;
	std::fill(outside.begin(), outside.begin() + used, 0);
	for (UINT i : shape.strips) outside[i & SLOT] = 1;
	shape.needed.clear();
	for (UINT i = 0; i < used; i++) if (outside[i]) shape.needed.push_back(i);
	return !shape.needed.empty();
}

void Shot() {
	char name[64];
	if (!DrawShot(name)) return;
	WindowShot(name);
}

// JSRF_TIMES=1: with the common ones, the most a frame gave the chip, and the video memory left
void PvrTimes() {
	static const bool times = getenv("JSRF_TIMES") != NULL;
	static double since;
	if (!times || PlatformSeconds() - since < PlatformSpeed()) return;
	since = PlatformSeconds();
	PlatformLog("pvr: %u KB of vertices at most, %u KB did not fit, textures %s\n", s_mostBytes / 1024, s_dropped / 1024, PvrMemory());
	s_mostBytes = s_dropped = 0;
#ifdef __DREAMCAST__
	struct mallinfo memory = mallinfo();
	PlatformLog("memory: %u KB in use, %u KB free in %u KB taken\n", memory.uordblks / 1024, memory.fordblks / 1024, memory.arena / 1024);
#endif
}

// Whether all of a batch lies on one row of a texture of 256
bool OneRow(const Batch & batch, int stage) {
	float v = batch.shaded[s_shape.needed[0]].uv[stage][1];
	for (UINT i : s_shape.needed) if (fabsf(batch.shaded[i].uv[stage][1] - v) > 1 / 512.0f) return false;
	return true;
}

}  // namespace

void DrawBatch(const Batch & batch) {
	if (!s_started) return;
	PROFILE(PROFILE_DRAWS);
	const DWORD * rs = g_renderStates;
	// what only marks the stencil is drawn as if it did not
	if ((rs[D3DRS_STENCILENABLE] && rs[D3DRS_STENCILFUNC] != D3DCMP_ALWAYS) || !(rs[D3DRS_COLORWRITEENABLE] & 0x00010101)) return;   // shadows: not yet
	if (!MakeShape(batch)) return;
	ShadeBatch(batch, s_shape.needed.data(), s_shape.needed.size());
	bool blended = rs[D3DRS_ALPHABLENDENABLE] != 0;
	for (size_t n = 0; n < batch.passCount; n++) {
		const Pass & p = batch.passes[n];
		if (p.stage < 0 && p.blend == BLEND_MULTIPLY) continue;
		if (n && blended && p.blend == BLEND_MULTIPLY) continue;   // it would darken what is behind
		// scenery's cel shading; that of what moves needs its hard edge, which the vertices are too few for
		const DWORD * shades = NULL;
		int stage = 0;
		if (!n && batch.passCount == 2 && batch.passes[1].blend == BLEND_MULTIPLY && !batch.program && batch.passes[1].stage >= 0) {
			stage = batch.passes[1].stage;
			if (OneRow(batch, stage)) shades = PvrShades(g_bound[stage]);
		}
		DrawPass(batch, p, n && p.blend != BLEND_DRAW, shades, stage);
		if (shades) break;
	}
}

#include "scenery.inc"

void RenderStart(UINT width, UINT height) {
	if (s_started) return;
	if (!WindowOpen()) _exit(1);
	pvr_init_params_t params = { { PVR_BINSIZE_16, PVR_BINSIZE_0, PVR_BINSIZE_16, PVR_BINSIZE_0, PVR_BINSIZE_16 }, VERTEX_BUFFER, 0, 0, 1, 3, 1 };
	if (pvr_init(&params)) _exit(1);
	pvr_set_zclip(0);
	PVR_SET(PT_ALPHA_REF, 0x80);
	InputStart();
#ifdef __DREAMCAST__
	ProfilerStart();
#endif
	PvrStart();
	s_started = true;
	g_vertexState.targetWidth = width;
	g_vertexState.targetHeight = height;
	s_viewport = { 0, 0, width, height, 0, 1 };
	NewScene();
}

void RenderSwap(DWORD flags) {
#ifdef __DREAMCAST__
	static UINT draws, triangles, vertices, shaded;       // what the sums were after the last frame, as DrawTimes may begin them again
	UINT frameDraws = g_draws - draws, frameVertices = g_drawn - vertices;
#endif
	if (flags != 2) DrawTimes(), PvrTimes(), s_frame++;
	if (flags != 4) {
		D3DTexture * target = s_target;
		if (target) RenderSetTarget(NULL);
		FinishScene();
		Shot();
		InputRead();
		if (target) RenderSetTarget(target);
	}
	if (flags != 2) {
		PROFILE(PROFILE_BLANK);
		PlatformEndFrame();
	}
#ifdef __DREAMCAST__
	if (flags != 2) ProfilerFrame(frameDraws, g_triangles - triangles, frameVertices, g_shaded - shaded, s_sent), shaded = g_shaded, triangles = g_triangles, draws = g_draws, vertices = g_drawn, s_sent = 0;
#endif
}

void RenderClear(DWORD flags, D3DCOLOR colour, float, DWORD) {
	bool empty = true;
	for (const auto & list : s_scene.list) empty &= list.empty();
	if (flags & 0xF0) {
		if (empty) {
			s_scene.background = colour;
		} else {
			// a square over the picture so far
			DWORD states[D3DRS_MAX];
			memcpy(states, g_renderStates, sizeof states);
			g_renderStates[D3DRS_ZENABLE] = g_renderStates[D3DRS_ALPHABLENDENABLE] = g_renderStates[D3DRS_ALPHATESTENABLE] = 0;
			g_renderStates[D3DRS_FOGENABLE] = g_renderStates[D3DRS_SPECULARENABLE] = g_renderStates[D3DRS_STENCILENABLE] = 0;
			g_renderStates[D3DRS_CULLMODE] = D3DCULL_NONE;
			g_renderStates[D3DRS_COLORWRITEENABLE] = 0x01010101;
			Shaded corners[4] = {};
			float places[4][4] = {};
			for (int i = 0; i < 4; i++) {
				float x = i & 1 ? s_viewport.X + s_viewport.Width : s_viewport.X, y = i & 2 ? s_viewport.Y + s_viewport.Height : s_viewport.Y;
				places[i][0] = x * 2 / g_vertexState.targetWidth - 1;
				places[i][1] = 1 - y * 2 / g_vertexState.targetHeight;
				places[i][3] = 1;
				for (int k = 0; k < 3; k++) corners[i].diffuse[k] = (colour >> (16 - 8 * k) & 255) / 255.0f;
				corners[i].diffuse[3] = 1;
				corners[i].fog = 1;
			}
			Pass pass = { -1, SOURCE_COLOUR, SOURCE_COLOUR, BLEND_DRAW, 1, { 1, { 1, 1, 1 } }, {}, { 1, 1 } };
			Batch batch = { places, corners, NULL, 4, D3DPT_TRIANGLESTRIP, 4, NULL, &pass, 1, true, true };
			DrawBatch(batch);
			memcpy(g_renderStates, states, sizeof states);
		}
	}
	if (flags & 1 && s_scene.drawn) {
		if (s_scene.layer < 1e30f) s_scene.layer *= LAYER;
		s_scene.drawn = false;
	}
}

void RenderSetTarget(D3DTexture * texture) {
	if (texture != s_target) {
		// the chip draws one picture at a time: a texture's is drawn whole, and the screen's waits
		static Scene screen;
		if (s_target) FinishScene();
		else std::swap(screen, s_scene), NewScene();
		s_target = texture;
		if (!s_target) std::swap(screen, s_scene);
	}
	UINT width = WIDTH, height = HEIGHT;
	if (texture) {
		Layout layout(texture);
		width = layout.width, height = layout.height;
		PvrMakeTarget(texture);
	}
	g_vertexState.targetWidth = width;
	g_vertexState.targetHeight = height;
	s_viewport = { 0, 0, width, height, 0, 1 };
}
void RenderSetViewport(const D3DVIEWPORT8 * viewport) { s_viewport = *viewport; }

const bool g_packVertices = true, g_targetsInMemory = false;
const char * const g_discFolder = "pc", * const g_cacheFolder = "pc";
