/* What the renderers that draw share: the game's states, its vertices processed on the CPU, and passes of one texture each,
as on the Dreamcast: what the Xbox did with several textures in one is drawn as several passes. A renderer (platform/gl,
platform/pvr) has DrawBatch and the functions of the frame, the target and the textures. */
#ifndef DRAW_H
#define DRAW_H
#include <algorithm>
#include <xtl.h>
#include "vertex.h"
#include "../../src/MUSASHI/Renderer.hpp"

enum { SOURCE_COLOUR, SOURCE_TEXTURE, SOURCE_PRODUCT, SOURCE_DECAL };
enum { BLEND_DRAW, BLEND_MULTIPLY, BLEND_ADD, BLEND_OVER };
struct Colour {      // of a vertex: a constant, times one of its colours or not
	int vertex;      // 0 none, 1 diffuse, 2 specular
	float factor[3];
};
struct Alpha {
	int vertex;      // as a colour's; 3, 4 and 5 are the diffuse colour's red, green and blue
	float factor;
};
struct Pass {
	int stage;       // whose texture and coordinates; -1 none
	int rgb, alpha;  // SOURCE_
	int blend;       // BLEND_
	int scale;
	Colour colour, added;
	Alpha opacity;
};
const Colour WHITE = { 0, { 1, 1, 1 } }, BLACK = { 0, { 0, 0, 0 } }, DIFFUSE = { 1, { 1, 1, 1 } };

struct Batch {
	float (*places)[4];      // the vertices' positions (vertex.h); DrawBatch may change them
	Shaded * shaded;         // and the rest of them, once ShadeBatch has made it
	const Vertices * unshaded;   // NULL: it is made
	UINT used;               // vertices
	D3DPRIMITIVETYPE type;
	UINT count;              // vertices drawn, or indices
	const WORD * indices;    // or NULL
	const Pass * passes;
	size_t passCount;
	bool transformed;        // on the CPU by the game: 2D, not kept within the viewport
	bool program;            // by a vertex program
};
void DrawBatch(const Batch & batch);
extern const bool g_packVertices;   // whether meshes are kept packed (pack.cpp)

enum { SETS = 4, FLOATS = 3 + SETS * 2 };
// A packed mesh's header (pack.cpp), before its vertices: a position's 3 numbers, a normal's 2, the colours, the coordinates that differ
struct Packed {
	uint32_t format, stride, whole, count;   // Direct3D's format; the bytes of a packed vertex, and of one of Direct3D's
	float origin[FLOATS], step[FLOATS];      // of the position, then of the coordinates; step 0: the same in all
	uint32_t unused[6];
};

// A block of a list's triangles in view, as strips: each its count of vertices, then a byte for each of them
struct BlockInView {
	const BYTE * strips;
	const WORD * vertices;   // which of the mesh's they are; NULL: those from the base on
	UINT used, base;         // how many vertices
	UINT skip, triangles;    // which of the block's: a draw may be of only some
	bool partial;            // it is
	bool inside;             // wholly in the picture: nothing to cut or leave out
};
// Calls draw(strip, vertices, odd) for each strip. odd: the first triangle is one that a strip has the other way round
template <class DRAW> inline void EachStrip(const BlockInView & block, DRAW draw) {
	const BYTE * strip = block.strips;
	UINT skip = block.skip;
	UINT left = block.triangles;
	while (left) {
		UINT vertices = *strip++;
		UINT triangles = vertices - 2;
		if (skip < triangles) {
			UINT wanted = std::min(triangles - skip, left);
			draw(strip + skip, wanted + 2, skip % 2 != 0);
			left -= wanted;
			skip = 0;
		} else {
			skip -= triangles;
		}
		strip += vertices;
	}
}
void EachInView(const void * packed, UINT first, UINT count, const void * vertices, const D3DMATRIX & clip, void (* draw)(const BlockInView & block));

// The first of a mesh's groups of triangles in its stage's list, by the hash of its places and indices (sight.cpp); and a bit
// for each group, whether it can be seen from where the camera is, or NULL: all may be
enum { NO_GROUP = 0xFFFFFFFF };
UINT SightGroup(uint32_t hash);
const BYTE * SeenGroups();

// Scenery: a packed list whose vertices have nothing that differs but a position and coordinates, which are taken as they are.
// Whether the renderer drew it; what it does not know is drawn as all else.
struct Scenery {
	const Packed * mesh;
	const void * indices;
	UINT first, count;
	const D3DMATRIX * clip;
	const Pass * passes;
	size_t passCount;
};
bool DrawScenery(const Scenery & s);
bool DrawsNothing();              // whether the states are of what the renderer leaves out, before anything is worked out for it

UINT UnpackInView(const void * packed, UINT first, UINT count, const void * vertices, const D3DMATRIX * clip, WORD * out);

extern D3DTexture * g_bound[4];
extern UINT g_draws, g_drawn;    // since the last frame, vertices the second
extern UINT g_triangles;         // and the triangles, ever
void DrawBudget();               // at the end of a frame (pack.cpp)
extern UINT g_shaded;            // those of them that more than the position was made of, ever

// The slots listed, or the first count (NULL). A vertex that no triangle needs costs only its position.
inline void ShadeBatch(const Batch & batch, const UINT * slots, UINT count) {
	g_shaded += count;
	if (batch.unshaded) ShadeVertices(*batch.unshaded, slots, count, batch.shaded);
}

// A vertex's colour and the colour added to it in a pass
inline void PassColours(const Pass & p, const Shaded & v, bool blended, bool shine, float colour[4], float added[3]) {
	static const float white[4] = { 1, 1, 1, 1 };
	const float * sources[3] = { white, v.diffuse, v.specular };
	for (int k = 0; k < 3; k++) {
		colour[k] = sources[p.colour.vertex][k] * p.colour.factor[k];
		added[k] = sources[p.added.vertex][k] * p.added.factor[k];
		if (shine && p.blend != BLEND_MULTIPLY && p.blend != BLEND_ADD) added[k] += v.specular[k];
	}
	colour[3] = (p.opacity.vertex < 3 ? sources[p.opacity.vertex][3] : v.diffuse[p.opacity.vertex - 3]) * p.opacity.factor;
	if (p.blend != BLEND_DRAW && blended) colour[3] *= v.diffuse[3];
}

// JSRF_TIMES=1: once a second, frames, the milliseconds of the thread's own processor time in a frame, draws and vertices
void DrawTimes();
// JSRF_SHOTS: whether this frame is to be saved, and as what
bool DrawShot(char name[64]);

void InputStart();   // the window's keyboard, and a pad
void InputRead();
#endif
