/* JSRF Decompilation: MUSASHI/SmoothNormals.cpp
The object after CDrawBuffer: the order the compiler emits CDrawBuffer in ends there.
*/

#include "CDrawBuffer.hpp"


#include <x86intrin.h>

// 16-byte comparison of two interface ids (the compiler expands it to repe cmpsd)
static inline BOOL SameIID(const IID * a, const IID * b) {
	return memcmp(a, b, sizeof(IID)) == 0;
}
#include "CurveBase.hpp"
#include "PaddedVector.hpp"

// Address: 0x0015EB70
// Status: matching
// The scaling call is written in both arms of each coordinate test (VC7 merges the arms from the `fsub`
// on; a float local for the difference goes through memory), the bias is added to each rint result before
// the packing (the original's nested shifts), `meshFlags & 0x80` gives the jns, and the work is nested
// under `res >= 0`. The sums are zeroed with vZero (float zeros
// give immediates, memset a zero register per call), each triangle loop has its own counter, and the
// corners are read as tri[0..2] with no local for the first index: together these let the zero register
// live from the NULL tests through the sums and counters, spill the lock result at once, push the fourth
// register only after the lock and give the original's buffer/zero/constant registers (a local for
// tri[0] keeps it in a register of its own and permutes them).
// The vectors are 16 bytes apart (PaddedVector).
// Writes the smoothed direction vectors of every vertex of a mesh into the vertex buffer: for each vertex
// it sums, over the triangles that use it (strip or list, `mesh->primitiveKind` selects), the normalised
// difference vectors of the two other corners, scaled by ReciprocalEstimate of the difference of their coordinate
// at the position's second copy (the offset `meshOffset`: the second position in the mesh layout, in
// floats), once per component (x with y), and stores both sums, normalised and packed as bytes around 0x80,
// after the destination layout's own vertex data (`format` gives the same offset for the destination).
// Returns 1 without work when the buffer, the vertices or the indices are missing.
HRESULT __stdcall WriteSmoothNormals(void * unused, CVertexBuffer * buffer, DWORD format, const MeshDescription * mesh) {
	if (buffer == NULL || mesh->vertices == NULL || mesh->indices == NULL) {
		return 1;
	}
	BYTE * data = NULL;
	HRESULT res = buffer->LockVertices(&data, 0);
	if (res >= 0) {
		UINT stride = buffer->GetBufferProperty(2);
		DWORD meshFlags = mesh->flags;
		UINT meshOffset;
		switch (meshFlags & 0xE) {
		case 2:
			meshOffset = 3;
			break;
		case 6:
			meshOffset = 4;
			break;
		default:
			meshOffset = 5;
			break;
		}
		if (meshFlags & 0x10) {
			meshOffset += 3;
		}
		if (meshFlags & 0x40) {
			meshOffset += 1;
		}
		if (meshFlags & 0x80) {
			meshOffset += 1;
		}
		UINT destOffset;
		switch (format & 0xE) {
		case 2:
			destOffset = 3;
			break;
		case 6:
			destOffset = 4;
			break;
		default:
			destOffset = 5;
			break;
		}
		if (format & 0x10) {
			destOffset += 3;
		}
		UINT v = 0;
		if (mesh->vertexCount > 0) {
			do {
				PaddedVector sum0;
				vZero(&sum0);
				PaddedVector sum1;
				vZero(&sum1);
				if (mesh->primitiveKind == 1) {
					for (UINT i = 0; i < mesh->indexCount - 2; i++) {
						PaddedVector t;
						const WORD * tri = mesh->indices + i;
						const D3DVECTOR * p0;
						const D3DVECTOR * p1;
						const D3DVECTOR * p2;
						if (tri[0] == v) {
							p0 = (const D3DVECTOR *)(mesh->vertices + tri[0] * mesh->stride);
							p1 = (const D3DVECTOR *)(mesh->vertices + tri[1] * mesh->stride);
							p2 = (const D3DVECTOR *)(mesh->vertices + tri[2] * mesh->stride);
						} else if (tri[1] == v) {
							p0 = (const D3DVECTOR *)(mesh->vertices + tri[1] * mesh->stride);
							p1 = (const D3DVECTOR *)(mesh->vertices + tri[2] * mesh->stride);
							p2 = (const D3DVECTOR *)(mesh->vertices + tri[0] * mesh->stride);
						} else if (tri[2] == v) {
							p0 = (const D3DVECTOR *)(mesh->vertices + tri[2] * mesh->stride);
							p1 = (const D3DVECTOR *)(mesh->vertices + tri[0] * mesh->stride);
							p2 = (const D3DVECTOR *)(mesh->vertices + tri[1] * mesh->stride);
						} else {
							continue;
						}
						if (p0 == p1 || p1 == p2 || p2 == p0) {
							continue;
						}
						if ((&p1->x)[meshOffset] - (&p0->x)[meshOffset] != 0.0f) {
							vDiff(&t, (D3DVECTOR *)p1, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p1->x)[meshOffset] - (&p0->x)[meshOffset]));
						} else {
							vDiff(&t, (D3DVECTOR *)p2, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p2->x)[meshOffset] - (&p0->x)[meshOffset]));
						}
						vNormalized(&t, &t);
						vSum(&sum0, &sum0, &t);
						if ((&p1->x)[meshOffset + 1] - (&p0->x)[meshOffset + 1] != 0.0f) {
							vDiff(&t, (D3DVECTOR *)p1, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p1->x)[meshOffset + 1] - (&p0->x)[meshOffset + 1]));
						} else {
							vDiff(&t, (D3DVECTOR *)p2, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p2->x)[meshOffset + 1] - (&p0->x)[meshOffset + 1]));
						}
						vNormalized(&t, &t);
						vSum(&sum1, &sum1, &t);
					}
				} else {
					for (UINT i = 0; i < mesh->indexCount; i += 3) {
						PaddedVector t;
						const WORD * tri = mesh->indices + i;
						const D3DVECTOR * p0;
						const D3DVECTOR * p1;
						const D3DVECTOR * p2;
						if (tri[0] == v) {
							p0 = (const D3DVECTOR *)(mesh->vertices + tri[0] * mesh->stride);
							p1 = (const D3DVECTOR *)(mesh->vertices + tri[1] * mesh->stride);
							p2 = (const D3DVECTOR *)(mesh->vertices + tri[2] * mesh->stride);
						} else if (tri[1] == v) {
							p0 = (const D3DVECTOR *)(mesh->vertices + tri[1] * mesh->stride);
							p1 = (const D3DVECTOR *)(mesh->vertices + tri[2] * mesh->stride);
							p2 = (const D3DVECTOR *)(mesh->vertices + tri[0] * mesh->stride);
						} else if (tri[2] == v) {
							p0 = (const D3DVECTOR *)(mesh->vertices + tri[2] * mesh->stride);
							p1 = (const D3DVECTOR *)(mesh->vertices + tri[0] * mesh->stride);
							p2 = (const D3DVECTOR *)(mesh->vertices + tri[1] * mesh->stride);
						} else {
							continue;
						}
						if ((&p1->x)[meshOffset] - (&p0->x)[meshOffset] != 0.0f) {
							vDiff(&t, (D3DVECTOR *)p1, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p1->x)[meshOffset] - (&p0->x)[meshOffset]));
						} else {
							vDiff(&t, (D3DVECTOR *)p2, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p2->x)[meshOffset] - (&p0->x)[meshOffset]));
						}
						vNormalized(&t, &t);
						vSum(&sum0, &sum0, &t);
						if ((&p1->x)[meshOffset + 1] - (&p0->x)[meshOffset + 1] != 0.0f) {
							vDiff(&t, (D3DVECTOR *)p1, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p1->x)[meshOffset + 1] - (&p0->x)[meshOffset + 1]));
						} else {
							vDiff(&t, (D3DVECTOR *)p2, (D3DVECTOR *)p0);
							vProd(&t, &t, ReciprocalEstimate((&p2->x)[meshOffset + 1] - (&p0->x)[meshOffset + 1]));
						}
						vNormalized(&t, &t);
						vSum(&sum1, &sum1, &t);
					}
				}
				DWORD * out = (DWORD *)data + destOffset;
				vNormalized(&sum0, &sum0);
				int x = rint(sum0.x * 127.0f) + 0x80;
				int y = rint(sum0.y * 127.0f) + 0x80;
				int z = rint(sum0.z * 127.0f) + 0x80;
				out[0] = ((x << 8 | y) << 8) | z;
				vNormalized(&sum1, &sum1);
				x = rint(sum1.x * 127.0f) + 0x80;
				y = rint(sum1.y * 127.0f) + 0x80;
				z = rint(sum1.z * 127.0f) + 0x80;
				out[1] = ((x << 8 | y) << 8) | z;
				data += stride;
				v++;
			} while (v < mesh->vertexCount);
		}
		buffer->UnlockVertices();
	}
	return res;
}

// Address: 0x0015F0F0
// Status: matching
// The size test is its own block with its own failure return: the return inside the nested block is what
// makes VC7 push esi at entry, before the stmxcsr (without it, or with all four tests in one condition, the
// push comes after the first return).
// Sets up the key descriptor for `count` keys at `points` (16 byte aligned, at least 4 keys): stores the SSE
// control register and refuses (0x8000FFFF) when exception bits 13-14 are set.
HRESULT __stdcall CurveBase::InitKeys(void * points, UINT stride, UINT count) {
	g_mxcsr = _mm_getcsr();
	if (g_mxcsr & 0x6000) {
		return 0x8000FFFF;
	}
	if (points != NULL && (stride & 3) == 0 && ((UINT)points & 0xF) == 0) {
		if (count >= 4) {
			this->keys = (CurveKeys *)(((UINT)this + 0x1F) & ~(UINT)0x1F);
			memset(this->keys, 0, sizeof(CurveKeys));
			this->keys->weights = NULL;
			this->keys->last = count - 1;
			this->keys->first = (BYTE *)points;
			this->keys->stride = stride;
			this->scale = (float)(UINT)this->keys->last;
			return 0;
		}
		return 0x80070057;
	}
	return 0x80070057;
}

// Address: 0x00265150
UINT g_mxcsr = 0;
