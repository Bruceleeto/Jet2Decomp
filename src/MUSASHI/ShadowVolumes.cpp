/* MUSASHI 0x0015AA70-: the set-up of the shadow volume code (InitShadowLight: the light vector) and the helpers of
the two shadow volume lists CShadowList and CShapeList. WriteSideFaces and WriteCap are hand written asm (naked
fastcall: ecx, edx and for the first one stack word). Part of the object that begins in CDrawBuffer.cpp, whose header
has the evidence for its edges.
*/
#include "fold_ShadowVolumes.h"
#include "CDrawBuffer.hpp"

void CopyRows(void * dest, const void * source, UINT rows, int stride);
#include <x86intrin.h>
#include "piii.h"

// The two triangles that join the edge (a, b) to the same edge on the vertices behind it (index + 1), as the
// original writes them: the words a | b << 16 and that plus one, then rotated and plus one.
static inline WORD * WriteEdge(WORD * out, DWORD edge) {
	DWORD * d = (DWORD *)out;
	d[0] = edge;
	edge++;
	d[1] = edge;
	edge = _rotl(edge, 16) + 1;
	d[2] = edge;
	return out + 6;
}

static inline void * AllocateZeroed(UINT size) {
	void * memory = VirtualAlloc(NULL, size, 0x3000, 4);
	if (memory != NULL) {
		memset(memory, 0, size);
	}
	return memory;
}

// Address: 0x0015AA70
// Status: matching
// Sets up the light vector (a 16 byte aligned vector inside g_lightVectorStorage, (1, -1, 1) until
// SetLightVector changes it) and makes the shader object of the shadow volumes.
HRESULT __stdcall InitShadowLight(CDrawFactory * self) {
	g_lightVector = (float *)(((DWORD)g_lightVectorStorage + 15) & ~15);
	g_lightVector[0] = 1.0f;
	g_lightVector[1] = -1.0f;
	g_lightVector[2] = 1.0f;
	return CreateShadowVolumeShader(g_drawGraphics);
}

// Address: 0x0015AAB0
// Status: matching
void __stdcall ReleaseShadowShader(CDrawFactory * self) {
	ReleaseShadowVolumeShader();
}

// Address: 0x0015AAC0
// Status: matching
// Adds the light vector g_lightVector to `stride / 2` vectors of `source` and writes them to every
// second vector of `dest` (starting with the second). Hand written SSE (asm).
void __fastcall ExtrudeVertices(float * dest, const float * source, int stride) {
	__m128 light = _mm_loadu_ps(g_lightVector);
	int count = stride >> 1;
	dest += 4;
	do {
		_mm_storeu_ps(dest, _mm_add_ps(_mm_loadu_ps(source), light));
		source += 4;
		dest += 8;
	} while (--count);
}

// Address: 0x0015AAF0
// Status: matching
// Sets the facing mark of each triangle: the dot product of its normal with the light vector
// g_lightVector is positive (0) or not (-1). Hand written SSE (asm).
void __fastcall MarkFacingTriangles(ShadowTriangle * triangles, UINT count) {
	float lx = g_lightVector[0], ly = g_lightVector[1], lz = g_lightVector[2];
	do {
		float dot = triangles->normal.x * lx + triangles->normal.y * ly + triangles->normal.z * lz;
		triangles->facing = dot > 0.0f ? 0 : 0xFFFFFFFF;
		triangles++;
	} while (--count);
}

// Address: 0x0015AB50
// Status: matching
// Hand written asm in the original, like the SSE builders: it saves ebx, esi, edi, ebp in that order (VC7
// pushes ebx, ebp, esi, edi) and uses ebp as a plain register. ecx: out, edx: t (0x20 byte records,
// `facing` at +0x1C), one stack word: count; returns the count in eax.
// Writes the side faces of the shadow volume: for each triangle that does not face the light
// (facing is 0) and each of its edges whose neighbouring triangle does, two triangles that join
// the edge to the same edge on the vertices behind it (index + 1). Returns the number of triangles.
int __fastcall WriteSideFaces(WORD * out, const ShadowTriangle * t, UINT count) {
	const ShadowTriangle * all = t;
	int written = 0;
	do {
		if (t->facing == 0) {
			if (all[t->neighbour[0]].facing != 0) {
				out = WriteEdge(out, *(const DWORD *)&t->index[0]);
				written += 2;
			}
			if (all[t->neighbour[1]].facing != 0) {
				out = WriteEdge(out, t->index[1] | (DWORD)t->index[2] << 16);
				written += 2;
			}
			if (all[t->neighbour[2]].facing != 0) {
				out = WriteEdge(out, *(const DWORD *)&t->index[2]);
				written += 2;
			}
		}
		t++;
	} while (--count);
	return written;
}

// Address: 0x0015ABF0
// Status: matching
// Hand written asm in the original (push order ebx, esi, edi, ebp; loops closed by `jmp`; the align fill
// after its `ret` is an assembler jmp over a lea, not the compiler's nops). ecx: out, edx: edges.
// Writes the triangles that close one end of the volume: starting from the edge (a, b) at the
// start of `edges` (records of six words from WriteSideFaces) it follows the edges that continue
// from b to their end and emits the triangle (a, c, b) for each. Returns the number of triangles.
int __fastcall WriteCap(WORD * out, const WORD * edges) {
	WORD a = edges[0];
	WORD b = edges[1];
	int written = 0;
	for (;;) {
		const WORD * e = edges + 6;
		while (e[0] != b) {
			e += 6;
		}
		WORD c = e[1];
		if (c == a) {
			return written;
		}
		out[0] = a;
		out[1] = c;
		out[2] = b;
		out += 3;
		b = c;
		written++;
	}
}

// Address: 0x0015AC40
// Status: matching
// Transforms `vector` by the 3x3 of `matrix`, scales the result to `length` (reciprocal estimate
// of its squared norm) and stores it in the light vector g_lightVector. Hand written SSE (asm).
void __fastcall SetLightVector(const float * vector, const float * matrix, float length) {
	float x = matrix[0] * vector[0] + matrix[1] * vector[1] + matrix[2] * vector[2];
	float y = matrix[4] * vector[0] + matrix[5] * vector[1] + matrix[6] * vector[2];
	float z = matrix[8] * vector[0] + matrix[9] * vector[1] + matrix[10] * vector[2];
	float s = Reciprocal(x * x + y * y + z * z) * length;
	g_lightVector[0] = x * s;
	g_lightVector[1] = y * s;
	g_lightVector[2] = z * s;
}

// Address: 0x0015AD10
// Status: matching
// The two locks' out values are block-scope locals: VC7 then homes both in the dead slot of `entry`
// (held in edi) and the function has no frame of its own; at function scope one of them takes a slot.
// Draws the shadow volume of an entry for the light of the current matrix: moves the volume's
// vertices along the light vector (ExtrudeVertices), marks the triangles that face away from the light
// (MarkFacingTriangles), writes the side faces and the two caps as indexed triangles (WriteSideFaces and
// WriteCap, the caps when bits 1 and 4 of caps are set) and draws them without a cull
// mode; the triangle count is kept in the entry for RedrawShadowVolume. The scale is the length of the
// light vector. The object itself is not used.
void __stdcall CShadowList::DrawShadowVolume(MeshEntry * entry, float scale) {
	CVertexBuffer * buffer = entry->buffer;
	float * light = (float *)g_drawGraphics->getManyThings(7, 0);
	SetLightVector(light, GetCurrentMatrixPointer(), scale);
	{
		BYTE * data = NULL;
		if (buffer->LockVertices(&data, 0) >= 0) {
			ExtrudeVertices((float *)data, (const float *)entry->vertices, buffer->GetBufferProperty(3));
			buffer->UnlockVertices();
		}
	}
	MarkFacingTriangles(entry->block, entry->triangleCount);
	int triangles = 0;
	{
		WORD * indices;
		if (entry->buffer->GetIndexData(&indices, 0) >= 0) {
			triangles = WriteSideFaces(indices, entry->block, entry->triangleCount);
			if (this->caps & 1) {
				triangles += WriteCap(indices + triangles * 3, indices);
			}
			if (this->caps & 4) {
				triangles += WriteCap(indices + triangles * 3, indices + 4);
			}
			entry->buffer->UnlockIndices();
		}
	}
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	g_drawGraphics->setLighting(0);
	buffer->SelectVertexShader();
	buffer->SetStreamSource(0);
	buffer->DrawIndexedTriangleList(triangles, 0);
	entry->drawnTriangleCount = triangles;
}

// Address: 0x0015AE20
// Status: matching
// Draws the triangles that DrawShadowVolume wrote for the entry again.
void __stdcall CShadowList::RedrawShadowVolume(MeshEntry * entry) {
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	g_drawGraphics->setLighting(0);
	CVertexBuffer * buffer = entry->buffer;
	buffer->SelectVertexShader();
	buffer->SetStreamSource(0);
	buffer->DrawIndexedTriangleList(entry->drawnTriangleCount, 0);
}

// Address: 0x0015AE70
// Status: matching
// Selects the caps DrawShadowVolume writes (bit 1: one end, bit 4: the other).
void __stdcall CShadowList::SetCaps(DWORD caps) {
	this->caps = caps;
}

