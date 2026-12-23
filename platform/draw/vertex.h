/* Vertices, processed on the CPU: the fixed pipeline's transform and lighting, and the Xbox's vertex programs. */
#ifndef DRAW_VERTEX_H
#define DRAW_VERTEX_H
#include <stdint.h>
#include <xtl.h>

/* Where each of the 16 input registers is in a vertex */
struct VertexLayout {
	struct { uint8_t stream, type; uint16_t offset; } slot[16];
	uint32_t present;
};
struct VertexStream { const uint8_t * data; UINT stride; };

/* floorf without the call, for what an int holds */
inline float Floor(float x) {
	float whole = (float)(int)x;
	return whole > x ? whole - 1 : whole;
}

struct Shaded {
	float diffuse[4], specular[4];
	float fog;                /* 1: none of the fog's colour */
	float uv[4][4];
};

struct VertexState {
	D3DMATRIX transforms[10];
	D3DMATERIAL8 material;
	D3DLIGHT8 lights[32];
	bool lightOn[32];
	D3DVIEWPORT8 viewport;
	float targetWidth, targetHeight;
	float constants[192][4];
};
extern VertexState g_vertexState;

struct VertexProgram;
VertexProgram * MakeVertexProgram(const DWORD * declaration, const DWORD * code);
void FreeVertexProgram(VertexProgram * program);
void LayoutOfFormat(DWORD format, VertexLayout * layout);

void ClipMatrix(D3DMATRIX * all);   /* the fixed pipeline's, from a mesh to the picture */

/* What a draw's vertices are made of. Its slots are numbered from 0: slot n is vertex first + n, or which[n]. */
struct Vertices {
	const VertexProgram * program;   /* NULL: the fixed pipeline, whose format has positions already transformed or not */
	const VertexLayout * layout;
	bool transformed;
	const VertexStream * streams;    /* the first with stride 0: a packed mesh */
	const WORD * which;
	UINT first;
	UINT stages;                     /* a mask of those whose texture coordinates are wanted */
};
/* The positions of slots 0 to count - 1: clip space of the whole target, as GL has it, y up. Whether it made the rest too, as
it does with a program that has little else to it. */
bool PlaceVertices(const Vertices & vertices, UINT count, float (*places)[4], Shaded * shaded);
/* The rest, of the slots listed, or of the first count (NULL) */
void ShadeVertices(const Vertices & vertices, const UINT * slots, UINT count, Shaded * shaded);

/* pack.cpp: those listed of a packed mesh, whole or only their positions; returns a vertex's bytes */
UINT UnpackSome(const void * packed, const UINT * list, UINT count, void * vertices);
void UnpackPlaces(const void * packed, const UINT * list, UINT count, float (*places)[4]);
#endif
