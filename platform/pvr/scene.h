/* What the PVR renderer's files share: the scene so far, a list at a time, and what goes into it (render.cpp). Scenery has a
file of its own, scenery.cpp. */
#ifndef PVR_SCENE_H
#define PVR_SCENE_H
#include <stdlib.h>
#include <algorithm>
#include <vector>
#include "../draw/draw.h"
#include "texture.h"

namespace pvr {

enum { OPAQUE, PUNCH, BLENDED, LISTS };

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
struct Scene {
	CommandList list[LISTS];
	pvr_poly_hdr_t header[LISTS];    // the last of each list
	bool drawn;                      // anything since the last clear
	float layer;                     // what depths are multiplied by
	DWORD background;
};
extern Scene g_scene;
extern bool g_started;
extern UINT g_frame;                 // since the start
extern float g_zScale, g_zOffset;    // z/w = scale + offset/w of the last perspective drawn

UINT TargetWidth();
UINT TargetHeight();
float DepthBias();

// ---- triangles ----

struct Point {
	float x, y, z, w;    // clip space
	float u, v;
	float colour[4], added[3];
};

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

// What a vertex is painted with, as the chip takes it
inline void Paint(const Output & o, const float * colour, const float * added, pvr_vertex_t & v) {
	v.argb = (o.solid ? 255u : Byte(colour[3])) << 24 | Byte(colour[0]) << 16 | Byte(colour[1]) << 8 | Byte(colour[2]);
	v.oargb = o.addsNone ? 0 : Byte(added[0]) << 16 | Byte(added[1]) << 8 | Byte(added[2]);
}
// A triangle cut at the picture's edges given, a bit each
void Clipped(const Output & o, const Point * corners, int edges);

// ---- states ----

// How the chip draws a pass, and in which list
struct Look {
	pvr_poly_hdr_t header;
	int list;
	const PvrTexture * texture;
	bool holes;                      // in the texture
	bool opaqueBlend;                // the states blend, but as it is it need not
};
// batch NULL: scenery, whose vertices are white and opaque
void MakeLook(Look & look, const Pass & p, bool later, const Batch * batch);
void BeginLook(const Look & look);   // its list goes on with it

}  // namespace pvr
#endif
