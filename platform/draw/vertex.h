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
	float position[4];        /* clip space of the whole target, as GL has it, y up */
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

/* The vertices from first on, with the texture coordinates of the stages in the mask; program NULL: the fixed pipeline, whose format has positions already transformed or not */
void ShadeVertices(const VertexProgram * program, const VertexLayout * layout, bool transformed,
                   const VertexStream * streams, UINT first, UINT count, UINT stages, Shaded * out);
#endif
