/* MUSASHI 0x0015AE80-0x0015E8CF: CreateShadowVolumeShader (the shader object; its table is a local array, whose
words the compiler stores one by one, zeros first), slots of the two shadow volume lists CShadowList and CShapeList,
the draw buffers, the vector buffers, the quad buffer and CBufferEntryList. CopyVertexLayout is static and matches with
the compiler's own convention. Part of the object that begins in CDrawBuffer.cpp, whose header has the evidence for the
edges ahead of this file.
0x0015B300-0x0015C72F: the rest of the slots of the lists CShapeList (AllocateEntries/ReleaseEntries: 0x10 byte
entries) and of the draw buffers CVertexDrawBuffer (vertices), COutlineDrawBuffer (outline segments with the
mode outlineKind) and CQuadDrawBuffer (quads), the vector buffers CPointVectorBuffer and CPointSpriteVectorBuffer, the quad
buffer CQuadBuffer (AddQuad-DrawQuads over BuildQuadVertices), their QueryInterface bodies and the
set-up functions InitDrawBuffer and InitVectorBuffer. The vertex builders WriteOutlineSegment-WriteOutlineEdgesAdvance and
BuildQuadVertices are hand written SSE in the original (naked asm here): the first are cdecl with six
(five) stack words, BuildQuadVertices takes ecx, edx and a stack word, and its second block starts at
a 16 byte boundary (a `mov edi, edi` pads it). The constants they read are twelve separate copies of
0.5f and of the sign mask in .rdata after CDrawFactory::iid (0x001E1768-0x001E1797,
g_halfWriteOutlineSegment ...), declared extern. The draw buffer slots reach the graphics object through slots
0x70, 0x108 and 0x11C and the vertex buffer through 0x4C-0x54 and 0x64; a tail call to slot 0x108
ends the draw functions (VC7 makes it a jmp). A vector append copies four words through a local
pointer (the struct copy has the other register assignment).
0x0015C730-0x0015D44F: the remaining slots of CBufferEntryList up to the draw functions. JoinEntries joins several
entries into one new entry (vertex buffer, index buffer with strip joins, memory block); SkinEntry
and SkinEntryByBone skin the vertices of an entry's memory block by a table of 0x40 byte matrices (the
first with weights) through the SSE helpers SkinVertices/SkinPositions and TransformVerticesByBone/TransformPositionsByBone;
InterpolateEntries interpolates two entries' blocks by a float (InterpolatePositions, InterpolateVertices: the second
normalises the direction); CopyEntryToBuffer copies the block back unchanged; IsLayoutSupported checks the layout
flags (the register convention is fastcall with the flags in ecx; no caller lies in this range). The
helpers are hand written SSE in the original (naked asm here, cdecl). The slots take the entries as
parameters (`ret 0x10` and the dead parameter slots hold the address-taken locals, as before).
0x0015D450-0x0015E8CF: the mesh functions of CBufferEntryList. MakeColouredEntry (slot 4) makes a list entry from a mesh
(MeshDescription: vertices in a user layout, indices): MakeMeshBuffer makes the vertex buffer (a thiscall member: it reads the
two texture stage words of the list; with the high bit of the flags it uses slot 0x1D8 of the graphics object), WriteBlendedVertices
writes the vertices (positions plus `t` times their second position, one colour word) and IsLayoutSupported checks the layout.
ConvertMeshVertices converts a mesh into another vertex layout (CheckMeshLayout checks a layout; TexCoordFloatCount, the size of a texture
coordinate set, and CopyRepeatedFloats, a repeating copy, are static with the compiler's own register convention). Their
callers lie in the next range. The destination layout check in ConvertMeshVertices is an inline expansion (CheckLayout) and the
constants of the colour call (slot 0x5C of the graphics object) are kept as in the original, including the read of the
second colour word one word further on. CheckMeshLayout is static (not inlined into its one caller).
The object does not end at 0x0015E8CF: the draw functions of CBufferEntryList follow in
0x0015E8D0-0x0015F17F (MakeEntryFromMesh ... InitKeys). It ends at 0x0015F18F:
CLinearCurve::CLinearCurve is a constructor that stores the vtable 0x001E1798 (the next object's class family), and
the data of this object (vtables, the interface ids up to CDrawFactory::iid, then the floats above)
ends at 0x001E1797 where that vtable begins.
*/
#include "fold_MeshLists.h"
#include "CDrawBuffer.hpp"

#include <stdint.h>
#include <string.h>
#include <xmmintrin.h>
#include "piii.h"
#include "MMatrix.hpp"  // SMMatrixExport and MGLSINCOS: the types of the matrix library's slot and sine table

// The matrix library's slot of the current matrix, as it declares it
typedef __typeof__(((SMMatrixExport *)0)->m_lplpCurrentMatrix) MeshMatrixSlot;

// The 16 bytes at p as four floats, aligned as the original's movaps needed
static inline __m128 MeshLoad(const void * p) { return _mm_loadu_ps((const float *)p); }

// The x of a vector in all four lanes
static inline __m128 MeshSplat(const float * p) { return _mm_set1_ps(*p); }

// The first three lanes of v to three floats at p (the fourth float of the vertex is not ours to write)
static inline void MeshStore3(void * p, __m128 v) {
	float * f = (float *)p;
	_mm_store_ss(f, v);
	_mm_store_ss(f + 1, _mm_shuffle_ps(v, v, 1));
	_mm_store_ss(f + 2, _mm_shuffle_ps(v, v, 2));
}

// The point v (x, y, z) moved by the 4x4 matrix m of four rows of 16 bytes: (x * row0 + row3) + (y * row1 + z * row2)
static inline __m128 MeshPoint(const float * v, const BYTE * m) {
	__m128 x = _mm_mul_ps(MeshSplat(v), MeshLoad(m));
	__m128 y = _mm_mul_ps(MeshSplat(v + 1), MeshLoad(m + 0x10));
	__m128 z = _mm_mul_ps(MeshSplat(v + 2), MeshLoad(m + 0x20));
	x = _mm_add_ps(x, MeshLoad(m + 0x30));
	y = _mm_add_ps(y, z);
	return _mm_add_ps(x, y);
}

// The direction v turned by the matrix m, without its translation: (x * row0 + y * row1) + z * row2
static inline __m128 MeshDirection(const float * v, const BYTE * m) {
	__m128 x = _mm_mul_ps(MeshSplat(v), MeshLoad(m));
	__m128 y = _mm_mul_ps(MeshSplat(v + 1), MeshLoad(m + 0x10));
	__m128 z = _mm_mul_ps(MeshSplat(v + 2), MeshLoad(m + 0x20));
	return _mm_add_ps(_mm_add_ps(x, y), z);
}

// The 0x30 bytes of one outline segment: the corner `c` - h and c + h, with the vector m between them
static inline void MeshSegment(BYTE * d, __m128 c, __m128 h, __m128 m) {
	__m128 low = _mm_sub_ps(c, h), high = _mm_add_ps(c, h);
	_mm_storel_pi((__m64 *)d, low);
	_mm_storeh_pi((__m64 *)(d + 8), low);
	_mm_storel_pi((__m64 *)(d + 0x10), m);
	_mm_storel_pi((__m64 *)(d + 0x18), high);
	_mm_storeh_pi((__m64 *)(d + 0x20), high);
	_mm_storeh_pi((__m64 *)(d + 0x28), m);
}

// The half width of a segment: scale * 0.5 in the first lane; swapped, in the second
static inline __m128 MeshHalf(float scale) { return _mm_mul_ss(_mm_set_ss(scale), _mm_set_ss(0.5f)); }
static inline __m128 MeshHalfSwapped(float scale) { __m128 h = MeshHalf(scale); return _mm_shuffle_ps(h, h, 0xE1); }

static inline void * AllocateZeroed(UINT size) {
	void * memory = VirtualAlloc(NULL, size, 0x3000, 4);
	if (memory != NULL) {
		memset(memory, 0, size);
	}
	return memory;
}

// The interface ids in the original's address order (0x001E16A8-0x001E1767): VC7 places them in definition
// order, and a function using two of them (CreateList) checks their relative offsets.
// Address: 0x001E16A8
const IID g_iidCQuad = { 0x3DC251B9, 0xCF98, 0x4ECD, { 0xB6, 0xB4, 0xBE, 0x88, 0x0E, 0xCB, 0x37, 0x48 } };
const IID CQuadBatch::iid = { 0x84EE01AB, 0x0D8C, 0x4736, { 0xB5, 0x89, 0xBE, 0x2F, 0xFB, 0xD7, 0x85, 0x05 } };
// Address: 0x001E16C8
const IID g_iidQuadDrawBuffer = { 0x35155249, 0xBBED, 0x40FC, { 0xBC, 0xD2, 0x63, 0x5A, 0xF0, 0x48, 0xAD, 0x6E } };
// Address: 0x001E16D8
const IID g_iidOutlineDrawBuffer = { 0x72E8E386, 0xA85D, 0x4C95, { 0x91, 0xD2, 0xA2, 0x97, 0xA1, 0x6B, 0x49, 0x7D } };
// Address: 0x001E16E8
const IID g_iidVertexDrawBuffer = { 0xE006E8D7, 0xA54F, 0x46C3, { 0x8F, 0x0F, 0x72, 0xE1, 0x19, 0xD8, 0xB1, 0x40 } };
// Address: 0x001E16F8
const IID g_iidPointSpriteVectorBuffer = { 0x0335ACA7, 0x09EA, 0x443B, { 0xA8, 0x9E, 0xA6, 0xD7, 0xDA, 0x58, 0xC3, 0x20 } };
// Address: 0x001E1708
const IID g_iidPointVectorBuffer = { 0xF095A984, 0x8897, 0x43F7, { 0x8B, 0xD2, 0x3B, 0xCA, 0xBE, 0x87, 0x35, 0x83 } };
// Address: 0x001E1718
const IID g_iidCQuadBuffer = { 0xFD215E54, 0x0014, 0x4A1D, { 0xB6, 0xC5, 0x04, 0xFA, 0x3B, 0x2F, 0x36, 0xF4 } };
// Address: 0x001E1728
const IID g_iidCShapeList = { 0x164C2DCE, 0xCAC2, 0x411E, { 0x99, 0xAA, 0x37, 0x45, 0xCC, 0x7D, 0x53, 0xCA } };
// Address: 0x001E1738
const IID g_iidCShadowList = { 0x7C987345, 0xCB07, 0x4F0F, { 0xBD, 0xEF, 0x9C, 0xE4, 0xAE, 0xDA, 0xB6, 0xB3 } };
// Address: 0x001E1748
const IID g_iidCBufferEntryList = { 0x0F40423A, 0x4FE6, 0x459E, { 0x90, 0xF4, 0x33, 0x17, 0x3E, 0x68, 0x11, 0x08 } };
const IID CDrawFactory::iid = { 0xF8F9C979, 0xD766, 0x44B6, { 0xAD, 0x4D, 0xC0, 0x7A, 0x13, 0x40, 0x51, 0x7B } };

// 16-byte comparison of two interface ids (the compiler expands it to repe cmpsd)
static inline BOOL SameIID(const IID * a, const IID * b) {
	return memcmp(a, b, sizeof(IID)) == 0;
}

// Address: 0x0015AE80
// Status: matching
// Makes the shader object of the shadow volumes (g_shadowVolumeShader) from a table of one header word
// and ten instructions of four words.
HRESULT CreateShadowVolumeShader(CMGameGL * graphics) {
	DWORD program[41] = {
		0x000A2078,
		0x00000000, 0x00AC821B, 0x0836186C, 0x28200FF8,
		0x00000000, 0x038CA000, 0x24001800, 0x3F30F81C,
		0x00000000, 0x004CA01B, 0x34AA186C, 0x2F400FF8,
		0x00000000, 0x008C801B, 0x4436186C, 0x2F500FF8,
		0x00000000, 0x00EC001B, 0x5436186C, 0x20708800,
		0x00000000, 0x00EC201B, 0x5436186C, 0x20704800,
		0x00000000, 0x00EC401B, 0x5436186C, 0x20702800,
		0x00000000, 0x00EC601B, 0x5436186C, 0x20701800,
		0x00000000, 0x0647401B, 0xC4361BFF, 0x1078E800,
		0x00000000, 0x0087601B, 0xC400286C, 0x3070E801
	};
	return graphics->CreateVertexShader(0x12, program, 1, &g_shadowVolumeShader);
}

// Address: 0x0015AFF0
// Status: matching
// Releases the shader object (until its count is zero).
void ReleaseShadowVolumeShader() {
	if (g_shadowVolumeShader != NULL) {
		while (g_shadowVolumeShader->Release() != 0) {}
		g_shadowVolumeShader = NULL;
	}
}

// Address: 0x0015B010
// Status: matching
HRESULT __stdcall CShapeList::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidCShapeList)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0015B050
// Status: matching
// Copies the position of one source vertex (layout in `flags`) and, with bit 0x10, the further
// vector to a vertex of the list's buffer (6 words). A static function of this object, so it has
// a register convention (source eax, destination ecx, flags ebx).
static void CopyVertexLayout(const DWORD * source, DWORD * dest, DWORD flags) {
	switch (flags & 0xE) {
	case 6:
		dest[0] = source[0];
		dest[1] = source[1];
		dest[2] = source[2];
		source += 4;
		break;
	case 8:
		dest[0] = source[0];
		dest[1] = source[1];
		dest[2] = source[2];
		source += 5;
		break;
	default:
		dest[0] = source[0];
		dest[1] = source[1];
		dest[2] = source[2];
		source += 3;
		break;
	}
	if (flags & 0x10) {
		dest[3] = source[0];
		dest[4] = source[1];
		dest[5] = source[2];
	}
}

// Address: 0x0015B0B0
// Status: matching
// The two lock results go through `hr`, which the release test after the locks reads: that makes VC7
// compare them with the zero register (`cmp eax, edi`) and keeps the NULL entry of the release path in
// a register (`mov ebx, edi`) for the shared `return entry`. The index lock is a second `hr >= 0` test
// after the vertex block, so the index pointer's scope is apart from the vertex loop's and it shares
// the frame word with the spilled entry (push ecx frame); the nested ifs give the entry pushes and the
// single NULL return after the search loop; `data` advances before `source`.
// Turns a mesh into an entry of the list: finds a free entry, makes a vertex buffer for it, fills
// it with the vertices (position and further vector, 0x18 bytes each) and the indices, and keeps
// the mesh's last field in the entry. Returns the entry, or NULL when the mesh or the layout
// (it needs the further vector) is not acceptable or the buffer cannot be made.
MeshEntry * __stdcall CShapeList::MakeEntry(const MeshDescription * mesh) {
	if (mesh != NULL) {
		ShapeEntry * entry = NULL;
		for (UINT i = 0; i < this->count; i++) {
			if (((ShapeEntry *)this->entries)[i].buffer == NULL) {
				entry = &((ShapeEntry *)this->entries)[i];
				break;
			}
		}
		if (entry != NULL) {
			switch (mesh->flags & 0xE) {
			case 2:
			case 6:
			case 8:
				if (mesh->flags & 0x10) {
					CVertexBuffer * buffer = NULL;
					if (g_drawGraphics->CreateBuffers(0x12, mesh->vertexCount, mesh->indexCount, 0x100, &buffer) >= 0) {
						BYTE * data = NULL;
						HRESULT hr = buffer->LockVertices(&data, 0);
						if (hr >= 0) {
							const BYTE * source = mesh->vertices;
							for (UINT i = 0; i < mesh->vertexCount; i++) {
								CopyVertexLayout((const DWORD *)source, (DWORD *)data, mesh->flags);
								data += 0x18;
								source += mesh->stride;
							}
							buffer->UnlockVertices();
						}
						if (hr >= 0) {
							WORD * indices = NULL;
							hr = buffer->GetIndexData(&indices, 0);
							if (hr >= 0) {
								memcpy(indices, mesh->indices, mesh->indexCount * 2);
								buffer->UnlockIndices();
								entry->buffer = buffer;
								entry->primitiveKind = mesh->primitiveKind;
							}
						}
						if (hr < 0) {
							while (buffer->Release() != 0) {}
							entry = NULL;
						}
						return (MeshEntry *)entry;
					}
				}
			}
		}
	}
	return NULL;
}

// Address: 0x0015B210
// Status: matching
// Releases the entry's vertex buffer (until its count is zero).
void __stdcall CShapeList::FreeEntry(MeshEntry * entry) {
	if (entry->buffer != NULL) {
		while (entry->buffer->Release() != 0) {}
		entry->buffer = NULL;
	}
}

// Address: 0x0015B240
// Status: matching
void __stdcall CShapeList::DrawShadowVolume(MeshEntry * entry, float scale) {
	if (g_shadowVolumeShader->SelectShader() >= 0) {
		g_shadowVolumeShader->SetShaderConstant(0, NULL, 1);
		g_shadowVolumeShader->SetShaderConstant(4, NULL, 0x50);
		g_shadowScaleConstant[1] = scale;
		g_shadowVolumeShader->SetShaderConstant(5, g_shadowScaleConstant, 1);
		ShapeEntry * e = (ShapeEntry *)entry;
		CVertexBuffer * buffer = e->buffer;
		e->lastScale = scale;
		if (e->primitiveKind & 1) {
			buffer->SetStreamSource(0);
			buffer->DrawBufferIndexedStrip();
		} else {
			buffer->SetStreamSource(0);
			buffer->DrawBufferIndexedTriangles();
		}
		g_shadowVolumeShader->ClearShaderHandle();
	}
}

// Address: 0x0015B2E0
// Status: matching
// Draws the entry again with the scale of its last draw.
void __stdcall CShapeList::RedrawShadowVolume(MeshEntry * entry) {
	this->DrawShadowVolume(entry, ((ShapeEntry *)entry)->lastScale);
}


// Address: 0x0015B300
// Status: matching
// Allocates `count` entries of 0x10 bytes and registers the object.
HRESULT __stdcall AllocateEntries(CShapeList * self, UINT count, DWORD unused) {
	if (count != 0) {
		UINT size = count * sizeof(ShapeEntry);
		BYTE * buffer = (BYTE *)VirtualAlloc(NULL, size, 0x3000, 4);
		if (buffer != NULL) {
			memset(buffer, 0, size);
			self->entries = buffer;
			self->count = count;
			AddToRegistry(&self->refCnt, self);
			return 0;
		}
		return 0x8007000E;
	}
	return 0x80070057;
}

// Address: 0x0015B370
// Status: matching
// Lets the object clear every entry, frees them and unregisters the object.
void __stdcall CShapeList::ReleaseEntries() {
	if (this->entries != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			this->FreeEntry((MeshEntry *)&((ShapeEntry *)this->entries)[i]);
		}
		VirtualFree(this->entries, 0, 0x8000);
		this->entries = NULL;
		this->count = 0;
	}
	RemoveFromRegistry(&this->refCnt, this);
}

// Address: 0x0015B3E0
// Status: matching
// Releases the vertex buffer and unregisters the object.
void __stdcall CDrawBuffer::Destroy() {
	this->ReleaseBuffer();
	RemoveFromRegistry(this->stateStorage, this);
}

// Copies `rows` rows of 16 bytes from `source` (`stride` bytes apart) to `dest`, two at a time
// (an odd count starts with one): this file's copy of the helper of CDrawBuffer, into which the
// linker folds it (0x00158DF0).
static void __cdecl CopyRows(void *dest, const void *source, UINT rows, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	if (rows & 1) {
		_mm_storeu_ps((float *)d, MeshLoad(s));
		s += stride;
		d += 0x10;
		rows--;
	}
	for (; rows != 0; rows -= 2) {
		__m128 a = MeshLoad(s);
		__m128 b = MeshLoad(s + stride);
		_mm_storeu_ps((float *)d, a);
		_mm_storeu_ps((float *)(d + 0x10), b);
		s += (ptrdiff_t)stride * 2;
		d += 0x20;
	}
}

// Address: 0x0015B400
// Status: matching
// Copies `rows` vectors from `source` to the vertex buffer.
HRESULT __stdcall CVertexDrawBuffer::WriteVertices(const void * source, UINT rows, int stride) {
	void * data = NULL;
	HRESULT res = this->buffer->LockVertices((BYTE * *)&data, 0);
	if (res >= 0) {
		CopyRows(data, source, rows, stride);
		this->buffer->UnlockVertices();
		res = 0;
	}
	return res;
}

// Address: 0x0015B460
// Status: matching
// Draws the first `vertexCount` vertices (all when -1) as a line list.
void __stdcall CVertexDrawBuffer::DrawStrip(UINT vertexCount) {
	g_drawGraphics->SetCullMode(0);
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setWorldTransform(0, (D3DMATRIX *)-1);
	if (vertexCount == -1) {
		vertexCount = this->count;
	}
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	this->buffer->DrawLineStrip(vertexCount - 1);
}

// Address: 0x0015B4E0
// Status: matching
// Draws the first `vertexCount` vertices (all when -1) as a point list of half the count.
void __stdcall CVertexDrawBuffer::DrawList(UINT vertexCount) {
	g_drawGraphics->SetCullMode(0);
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setWorldTransform(0, (D3DMATRIX *)-1);
	if (vertexCount == -1) {
		vertexCount = this->count;
	}
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	this->buffer->DrawLineList(vertexCount >> 1);
	g_drawGraphics->SetCullMode(1);
}

// Address: 0x0015B570
// Status: matching
// Appends a vector to the locked vertices.
HRESULT __stdcall CVertexDrawBuffer::AppendVector(const DWORD * vector) {
	DWORD * dest = this->locked;
	dest[0] = vector[0];
	dest[1] = vector[1];
	dest[2] = vector[2];
	dest[3] = vector[3];
	this->appendCount++;
	this->locked += 4;
	return 0;
}

// Address: 0x0015B5C0
// Status: matching
HRESULT __stdcall CVertexDrawBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidVertexDrawBuffer)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0015B600
// Status: matching
// Makes the vertex buffer of the draw buffer for `count` vertices and registers the object.
HRESULT __stdcall InitDrawBuffer(CDrawBuffer * self, UINT count, DWORD flags) {
	HRESULT res = self->CreateVertexBuffer(count, flags);
	if (res >= 0) {
		AddToRegistry(self->stateStorage, self);
		res = 0;
	}
	return res;
}

// Address: 0x0015B630
// Status: matching
// Sets the half width of the quads and the kind of the outline (1 or not).
void __stdcall COutlineDrawBuffer::SetScale(float scale, DWORD outlineKind) {
	this->scale = scale;
	this->outlineKind = outlineKind;
}

// Address: 0x0015B650
// Status: matching
void __stdcall COutlineDrawBuffer::DrawStrip(UINT vertexCount) {
	g_drawGraphics->SetCullMode(0);
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setWorldTransform(0, (D3DMATRIX *)-1);
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	if (vertexCount == -1) {
		vertexCount = this->count;
	}
	this->buffer->DrawTriangleStrip(vertexCount * 2 - 2);
	g_drawGraphics->SetCullMode(1);
}

// Address: 0x0015B6E0
// Status: matching
void __stdcall COutlineDrawBuffer::DrawList(UINT vertexCount) {
	g_drawGraphics->SetCullMode(0);
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setWorldTransform(0, (D3DMATRIX *)-1);
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	if (vertexCount == -1) {
		vertexCount = this->count;
	}
	this->buffer->DrawIndexedTriangleList(vertexCount & ~1, 0);
	g_drawGraphics->SetCullMode(1);
}

// Address: 0x0015B770
// Status: matching
// Hand written SSE (asm, cdecl): writes the six corner pairs of one outline segment (centre
// `source` -+ `scale` * 0.5, the vector table[selector & 1] in the middle).
void __cdecl WriteOutlineSegment(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad((const BYTE *)table + ((selector & 1) << 4));
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalf(scale), m);
}

// Address: 0x0015B7C0
// Status: matching
void __cdecl WriteOutlineSegmentSwapped(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad((const BYTE *)table + ((selector & 1) << 4));
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalfSwapped(scale), m);
}

// Address: 0x0015B810
// Status: matching
// Like WriteOutlineSegment with table[0], which it then advances by table[1] (xmm6 is not set by
// the original: the add into it is dead).
void __cdecl WriteOutlineSegmentAdvance(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad(table);
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalf(scale), m);
	_mm_storeu_ps((float *)table, _mm_add_ps(m, MeshLoad((const BYTE *)table + 0x10)));
}

// Address: 0x0015B860
// Status: matching
void __cdecl WriteOutlineSegmentAdvanceSwapped(float *dest, const float *source, UINT selector, const float *table, float scale) {
	__m128 m = MeshLoad(table);
	MeshSegment((BYTE *)dest, MeshLoad(source), MeshHalfSwapped(scale), m);
	_mm_storeu_ps((float *)table, _mm_add_ps(m, MeshLoad((const BYTE *)table + 0x10)));
}

// Address: 0x0015B8B0
// Status: matching
// Appends one outline segment (0x30 bytes) built from `vector` to the locked vertices.
HRESULT __stdcall COutlineDrawBuffer::AppendVector(const DWORD * vector) {
	if (this->stateFlags_MAYBE == 0) {
		if (this->outlineKind == 1) {
			WriteOutlineSegmentSwapped((float *)this->locked, (const float *)vector, this->appendCount, (const float *)this->current, this->scale);
		} else {
			WriteOutlineSegment((float *)this->locked, (const float *)vector, this->appendCount, (const float *)this->current, this->scale);
		}
	} else {
		if (this->outlineKind == 1) {
			WriteOutlineSegmentAdvanceSwapped((float *)this->locked, (const float *)vector, this->appendCount, (const float *)this->current, this->scale);
		} else {
			WriteOutlineSegmentAdvance((float *)this->locked, (const float *)vector, this->appendCount, (const float *)this->current, this->scale);
		}
	}
	this->appendCount++;
	this->locked += 12;
	return 0;
}

// Address: 0x0015B9A0
// Status: matching
HRESULT __stdcall COutlineDrawBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidOutlineDrawBuffer)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0015B9E0
// Status: matching
void __cdecl WriteOutlineSegments(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalf(scale);
	__m128 m[2] = { MeshLoad(table), MeshLoad((const BYTE *)table + 0x10) };
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m[i & 1]);
		s += stride;
		d += 0x30;
	}
}

// Address: 0x0015BA70
// Status: matching
void __cdecl WriteOutlineSegmentsSwapped(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalfSwapped(scale);
	__m128 m[2] = { MeshLoad(table), MeshLoad((const BYTE *)table + 0x10) };
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m[i & 1]);
		s += stride;
		d += 0x30;
	}
}

// Address: 0x0015BB00
// Status: matching
void __cdecl WriteOutlineSegmentsAdvance(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalf(scale);
	__m128 m = MeshLoad(table);
	__m128 step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x30;
	}
}

// Address: 0x0015BB90
// Status: matching
void __cdecl WriteOutlineSegmentsAdvanceSwapped(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 h = MeshHalfSwapped(scale);
	__m128 m = MeshLoad(table);
	__m128 step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 0; i < count; i++) {
		MeshSegment(d, MeshLoad(s), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x30;
	}
}

// Address: 0x0015BC20
// Status: matching
// Builds the outline segments of `rows` vectors in the vertex buffer.
HRESULT __stdcall COutlineDrawBuffer::WriteVertices(const void * source, UINT rows, int stride) {
	BYTE * data = NULL;
	HRESULT res = this->buffer->LockVertices(&data, 0);
	if (res >= 0) {
		if (this->stateFlags_MAYBE == 0) {
			if (this->outlineKind == 1) {
				WriteOutlineSegmentsSwapped((float *)data, (const float *)source, rows, stride, (const float *)this->current, this->scale);
			} else {
				WriteOutlineSegments((float *)data, (const float *)source, rows, stride, (const float *)this->current, this->scale);
			}
		} else {
			if (this->outlineKind == 1) {
				WriteOutlineSegmentsAdvanceSwapped((float *)data, (const float *)source, rows, stride, (const float *)this->current, this->scale);
			} else {
				WriteOutlineSegmentsAdvance((float *)data, (const float *)source, rows, stride, (const float *)this->current, this->scale);
			}
		}
		this->buffer->UnlockVertices();
		res = 0;
	}
	return res;
}

// Address: 0x0015BCD0
// Status: matching
void __stdcall CQuadDrawBuffer::DrawStrip(UINT quadCount) {
	g_drawGraphics->SetCullMode(0);
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setWorldTransform(0, (D3DMATRIX *)-1);
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	if (quadCount == -1) {
		quadCount = this->count;
	}
	this->buffer->DrawTriangleStrip(quadCount * 4 - 6);
	g_drawGraphics->SetCullMode(1);
}

// Address: 0x0015BD60
// Status: matching
void __stdcall CQuadDrawBuffer::DrawList(UINT quadCount) {
	g_drawGraphics->SetCullMode(0);
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setWorldTransform(0, (D3DMATRIX *)-1);
	this->buffer->SetStreamSource(0);
	this->buffer->SelectVertexShader();
	if (quadCount == -1) {
		quadCount = this->count;
	}
	this->buffer->DrawIndexedTriangleList(quadCount * 2 - 2, 0);
	g_drawGraphics->SetCullMode(1);
}

// Address: 0x0015BDF0
// Status: matching
HRESULT __stdcall CQuadDrawBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidQuadDrawBuffer)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0015BE30
// Status: matching
void __cdecl WriteOutlineEdges(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 along = MeshHalf(scale), across = MeshHalfSwapped(scale);
	__m128 m0 = MeshLoad(table), m1 = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 1; i < count; i++) {
		const float * p = (const float *)s;
		const float * q = (const float *)(s + stride);
		__m128 h = fabsf(q[0] - p[0]) > fabsf(q[1] - p[1]) ? across : along;
		MeshSegment(d, MeshLoad(p), h, m0);
		MeshSegment(d + 0x30, MeshLoad(q), h, m1);
		s += stride;
		d += 0x60;
	}
}

// Address: 0x0015BF30
// Status: matching
void __cdecl WriteOutlineEdgesAdvance(float *dest, const float *source, UINT count, int stride, const float *table, float scale) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	__m128 along = MeshHalf(scale), across = MeshHalfSwapped(scale);
	__m128 m = MeshLoad(table), step = MeshLoad((const BYTE *)table + 0x10);
	for (UINT i = 1; i < count; i++) {
		const float * p = (const float *)s;
		const float * q = (const float *)(s + stride);
		__m128 h = fabsf(q[0] - p[0]) > fabsf(q[1] - p[1]) ? across : along;
		MeshSegment(d, MeshLoad(p), h, m);
		m = _mm_add_ps(m, step);
		MeshSegment(d + 0x30, MeshLoad(q), h, m);
		m = _mm_add_ps(m, step);
		s += stride;
		d += 0x60;
	}
}

// Address: 0x0015C040
// Status: matching
// Builds the outline segments of `rows` vectors in the vertex buffer.
HRESULT __stdcall CQuadDrawBuffer::WriteVertices(const void * source, UINT rows, int stride) {
	BYTE * data = NULL;
	HRESULT res = this->buffer->LockVertices(&data, 0);
	if (res >= 0) {
		if (this->stateFlags_MAYBE == 0) {
			WriteOutlineEdges((float *)data, (const float *)source, rows, stride, (const float *)this->current, this->scale);
		} else {
			WriteOutlineEdgesAdvance((float *)data, (const float *)source, rows, stride, (const float *)this->current, this->scale);
		}
		this->buffer->UnlockVertices();
		res = 0;
	}
	return res;
}

// Address: 0x0015C0C0
// Status: matching
// Draws the first `vectorCount` vectors (all when -1) as a point list.
void __stdcall CPointVectorBuffer::DrawPoints(UINT vectorCount) {
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	if (vectorCount == -1) {
		vectorCount = this->count;
	}
	this->buffer->SelectVertexShader();
	this->buffer->SetStreamSource(0);
	this->buffer->DrawPointList(vectorCount);
}

// Address: 0x0015C120
// Status: matching
HRESULT __stdcall CPointVectorBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidPointVectorBuffer)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0015C160
// Status: matching
// Makes the vertex buffer of the vector buffer for `count` vectors and registers the object.
HRESULT __stdcall InitVectorBuffer(CVectorBuffer * self, UINT count, DWORD flags) {
	HRESULT res = self->CreateVectors(count, flags);
	if (res >= 0) {
		AddToRegistry(&self->buffer, self);
		res = 0;
	}
	return res;
}

// Address: 0x0015C190
// Status: matching
// Releases the vertex buffer (until its count is zero) and unregisters the object.
void __stdcall CVectorBuffer::Destroy() {
	if (this->buffer != NULL) {
		while (this->buffer->Release() != 0) {}
		this->buffer = NULL;
		this->count = 0;
	}
	RemoveFromRegistry(&this->buffer, this);
}

// Address: 0x0015C1C0
// Status: matching
// Draws the first `vectorCount` vectors (all when -1) as a point list, with the point size of
// `scale` set around the call.
void __stdcall CPointSpriteVectorBuffer::DrawPoints(UINT vectorCount) {
	g_drawGraphics->setLighting(0);
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	if (vectorCount == -1) {
		vectorCount = this->count;
	}
	if (g_drawGraphics->EnablePointSprites(this->scale) >= 0) {
		this->buffer->SelectVertexShader();
		this->buffer->SetStreamSource(0);
		this->buffer->DrawPointList(vectorCount);
		g_drawGraphics->ResetStage3();
	}
}

// Address: 0x0015C240
// Status: matching
HRESULT __stdcall CPointSpriteVectorBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidPointSpriteVectorBuffer)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0015C280
// Status: matching
// Builds the four vertices (0x18 bytes: position, colour, two more words) of a quad at `dest`.
// The block is the 0x60 byte entry desc->block of the memory copy `memory` (four vertices of
// 0x18 bytes). The x and y of each vertex are scaled by (scaleX, scaleY), rotated when
// desc->angle is not zero ((angle >> 1) & 0x7FF8 is the byte offset of a (sin, cos) pair in the
// table g_sinCosTable) and moved by desc->xyz transformed with the matrix that g_currentMatrixSlot points
// to; the colour is desc->color and the two words at +0x0C and +0x10 of each block vertex are
// copied. Hand written SSE (asm, unrolled), with registers ecx (dest), edx (desc) and one stack
// word (memory).
void __fastcall BuildQuadVertices(DWORD *dest, const QuadDesc *desc, const BYTE *memory) {
	// the current matrix, through the type the matrix library declares for its slot
	MeshMatrixSlot slot = (MeshMatrixSlot)g_currentMatrixSlot;
	const BYTE * matrix = (const BYTE *)*slot;
	__m128 moved = MeshPoint(&desc->x, matrix);
	float tx = _mm_cvtss_f32(moved);
	float ty = _mm_cvtss_f32(_mm_shuffle_ps(moved, moved, 1));
	float tz = _mm_cvtss_f32(_mm_shuffle_ps(moved, moved, 2));
	const BYTE * block = memory + (size_t)desc->block * 0x60;
	const float scaleX = desc->scaleX, scaleY = desc->scaleY;
	BYTE * out = (BYTE *)dest;
	if (desc->angle == 0) {
		for (int i = 0; i < 4; i++, block += 0x18, out += 0x18) {
			const float * v = (const float *)block;
			((float *)out)[0] = v[0] * scaleX + tx;
			((float *)out)[1] = v[1] * scaleY + ty;
			((float *)out)[2] = v[2] + tz;
			((DWORD *)out)[3] = desc->color;
			((DWORD *)out)[4] = ((const DWORD *)block)[3];
			((DWORD *)out)[5] = ((const DWORD *)block)[4];
		}
	} else {
		const MGLSINCOS * angle = (const MGLSINCOS *)((const BYTE *)g_sinCosTable + ((((int)desc->angle >> 1)) & 0x7ff8));
		const float sine = angle->sin, cosine = angle->cos;
		for (int i = 0; i < 4; i++, block += 0x18, out += 0x18) {
			const float * v = (const float *)block;
			float px = v[0] * scaleX, py = v[1] * scaleY;
			((float *)out)[0] = (px * cosine - py * sine) + tx;
			((float *)out)[1] = (py * cosine + px * sine) + ty;
			((float *)out)[2] = v[2] + tz;
			((DWORD *)out)[3] = desc->color;
			((DWORD *)out)[4] = ((const DWORD *)block)[3];
			((DWORD *)out)[5] = ((const DWORD *)block)[4];
		}
	}
}

// Address: 0x0015C5D0
// Status: matching
// Adds one quad to the locked vertices.
HRESULT __stdcall CQuadBuffer::AddQuad(const QuadDesc * desc) {
	this->used++;
	BuildQuadVertices(this->cursor, desc, this->mem);
	this->cursor += 0x18;
	return 0;
}

// Address: 0x0015C600
// Status: matching
// Locks the vertices and fills them with `count` quads, `stride` bytes apart in `desc`.
HRESULT __stdcall CQuadBuffer::FillQuads(const QuadDesc * desc, UINT count, UINT stride) {
	DWORD * vertices = NULL;
	if (this->buffer->LockVertices((BYTE * *)&vertices, 0) >= 0) {
		const BYTE * source = (const BYTE *)desc;
		for (UINT i = 0; i < count; i++) {
			BuildQuadVertices(vertices, (const QuadDesc *)source, this->mem);
			vertices += 0x18;
			source += stride;
		}
		this->used = count;
		this->buffer->UnlockVertices();
	}
	return 0;
}

// Address: 0x0015C670
// Status: matching
// Makes one quad in the vertices, unlocks them and draws it.
HRESULT __stdcall CQuadBuffer::DrawOneQuad(const QuadDesc * desc) {
	this->cursor = NULL;
	HRESULT res = this->buffer->LockVertices((BYTE * *)&this->cursor, 0);
	if (res >= 0) {
		BuildQuadVertices(this->cursor, desc, this->mem);
		this->buffer->UnlockVertices();
		g_drawGraphics->setTransform(6, 0);
		this->buffer->SelectVertexShader();
		this->buffer->SetStreamSource(0);
		res = this->buffer->DrawQuadList(1);
	}
	return res;
}

// Address: 0x0015C6E0
// Status: matching
// Draws the first `count` quads (all that were appended when -1).
HRESULT __stdcall CQuadBuffer::DrawQuads(UINT count) {
	g_drawGraphics->setTransform(6, 0);
	this->buffer->SelectVertexShader();
	this->buffer->SetStreamSource(0);
	if (count == -1) {
		count = this->used;
	}
	return this->buffer->DrawQuadList(count);
}

// The first entry of the list without a vertex buffer, or NULL.
static inline BufferEntry * freeEntry(CBufferEntryList * self) {
	for (UINT i = 0; i < self->count; i++) {
		if (self->entries[i].buffer == NULL) {
			return &self->entries[i];
		}
	}
	return NULL;
}

// Address: 0x0015C730
// Status: matching
// Quality: stand-in (the index lock writes through the vertex pointer cast to WORD * *, only to share its stack slot)
// The free entry comes from the inline freeEntry (keeps the `cmp eax, ebp` NULL test of the original) and
// indexTotal is declared with vertexTotal (its home is written only before the totals loop). The memory
// block comes from AllocateZeroed (the original tests the pointer twice) and the index lock reuses
// `vertices` (one slot for both locks). `data` is declared before the final `res >= 0` test: the failed
// locks then jump to that test (past the NULL store) and the zero for `buffer` is made only after the
// totals loop (declared inside, the zero register is hoisted above the loop and its zero-trip test
// compares with it). `cursor += bytes` once after the part lock, `last` declared after `dest`, the block
// size written at both uses (a `size` local takes the other slot of the pair) and the old protection in
// the block that protects the memory, apart from the copy loop (its slot is then the dead home of
// partCount) give the original's frame. A pointer of its own for the index lock makes the frame 0x3C.
// Joins the entries `parts` (all of the same layout) into one new entry of the list: a vertex buffer
// that holds their vertices one after the other and their indices (triangle strips, which it joins
// with degenerate triangles) and, when the first has one, a read-only memory block with their
// vertices. Returns the entry, or NULL when there is no free entry, the entries differ or an
// allocation fails.
BufferEntry * __stdcall CBufferEntryList::JoinEntries(BufferEntry * * parts, UINT partCount, DWORD unused) {
	BufferEntry * entry = freeEntry(this);
	if (entry != NULL) {
		UINT layout = parts[0]->buffer->GetBufferProperty(1);
		UINT stride = parts[0]->buffer->GetBufferProperty(2);
		BufferEntry * first = parts[0];
		BYTE * data0 = first->data;
		UINT format = first->format;
		UINT vertexSize = first->vertexSize;
		DWORD flags0 = first->flags;
		DWORD bufferFlags = first->bufferFlags;
		for (UINT i = 1; i < partCount; i++) {
			if (layout != parts[i]->buffer->GetBufferProperty(1)) {
				return NULL;
			}
			if (data0 != NULL) {
				if (parts[i]->data == NULL) {
					return NULL;
				}
			} else if (parts[i]->data != NULL) {
				return NULL;
			}
			if (format != parts[i]->format || flags0 != parts[i]->flags || bufferFlags != parts[i]->bufferFlags) {
				return NULL;
			}
		}
		UINT vertexTotal = 0;
		UINT indexTotal = 0;
		for (UINT i = 0; i < partCount; i++) {
			CVertexBuffer * part = parts[i]->buffer;
			vertexTotal += part->GetBufferProperty(3);
			indexTotal += part->GetBufferProperty(4);
			if (flags0 == 1 && i < partCount - 1) {
				indexTotal += (part->GetBufferProperty(4) & 1) | 2;
			}
		}
		if (parts[0]->buffer->GetBufferProperty(4) == 0) {
			indexTotal = 0;
		}
		CVertexBuffer * buffer = NULL;
		HRESULT res = g_drawGraphics->CreateBuffers(layout, vertexTotal, indexTotal, bufferFlags, &buffer);
		if (res >= 0) {
			BYTE * vertices = NULL;
			res = buffer->LockVertices(&vertices, 0);
			if (res >= 0) {
				BYTE * cursor = vertices;
				for (UINT i = 0; i < partCount; i++) {
					CVertexBuffer * part = parts[i]->buffer;
					UINT bytes = part->GetBufferProperty(3) * stride;
					BYTE * source = NULL;
					res = part->LockVertices(&source, 0);
					if (res >= 0) {
						memcpy(cursor, source, bytes);
						part->UnlockVertices();
					}
					cursor += bytes;
				}
				buffer->UnlockVertices();
				if (res >= 0 && indexTotal != 0) {
					res = buffer->GetIndexData((WORD * *)&vertices, 0);
					if (res >= 0) {
						WORD * dest = (WORD *)vertices;
						DWORD last = 0;
						UINT offset = 0;
						UINT previous = 0;
						for (UINT i = 0; i < partCount; i++) {
							CVertexBuffer * part = parts[i]->buffer;
							UINT n = part->GetBufferProperty(4);
							WORD * source = NULL;
							res = part->GetIndexData(&source, 0);
							if (res >= 0) {
								if (flags0 == 1 && i != 0) {
									if (previous & 1) {
										dest[0] = last;
										dest[1] = last;
										dest[2] = source[0] + offset;
										dest += 3;
									} else {
										dest[0] = last;
										dest[1] = source[0] + offset;
										dest += 2;
									}
								}
								for (UINT k = 0; k < n; k++) {
									dest[k] = source[k] + offset;
								}
								last = source[n - 1] + offset;
								previous = n;
								part->UnlockIndices();
							}
							offset += part->GetBufferProperty(3);
							dest += n;
						}
						buffer->UnlockIndices();
					}
				}
			}
			BYTE * data = NULL;
			if (res >= 0) {
				if (data0 != NULL) {
					data = (BYTE *)AllocateZeroed(vertexTotal * vertexSize);
					if (data == NULL) {
						goto fail;
					}
					BYTE * cursor = data;
					for (UINT i = 0; i < partCount; i++) {
						UINT bytes = parts[i]->buffer->GetBufferProperty(3) * vertexSize;
						memcpy(cursor, parts[i]->data, bytes);
						cursor += bytes;
					}
				}
				if (data != NULL) {
					DWORD old = 0;
					VirtualProtect(data, vertexTotal * vertexSize, 2, &old);
				}
				entry->buffer = buffer;
				entry->data = data;
				entry->format = format;
				entry->vertexSize = vertexSize;
				entry->flags = flags0;
				entry->bufferFlags = bufferFlags;
				return entry;
			}
fail:
			while (buffer->Release() != 0) {}
		}
	}
	return NULL;
}


// Address: 0x0015CBF0
// Status: matching
// Skins `count` vertices: the position (with the matrix of the first bone index, translation included) and the
// direction (without it) of each are blended with those of the second bone by the weight at +0xC.
void __cdecl SkinVertices(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		UINT index = ((const DWORD *)s)[4];
		const BYTE * first = bones + ((index & 0xff) << 6);
		const BYTE * second = bones + (((index >> 8) & 0xff) << 6);
		__m128 position0 = MeshPoint(v, first);
		__m128 direction0 = MeshDirection(v + 5, first);
		__m128 position1 = MeshPoint(v, second);
		__m128 direction1 = MeshDirection(v + 5, second);
		__m128 weight = MeshSplat(v + 3);
		position1 = _mm_add_ps(position1, _mm_mul_ps(_mm_sub_ps(position0, position1), weight));
		MeshStore3(d, position1);
		direction1 = _mm_add_ps(direction1, _mm_mul_ps(_mm_sub_ps(direction0, direction1), weight));
		MeshStore3(d + 0xc, direction1);
		d += (ptrdiff_t)stride - 8;
		s += stride;
	}
}

// Address: 0x0015CD40
// Status: matching
// As SkinVertices for vertices that have only a position.
void __cdecl SkinPositions(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		UINT index = ((const DWORD *)s)[4];
		const BYTE * first = bones + ((index & 0xff) << 6);
		const BYTE * second = bones + (((index >> 8) & 0xff) << 6);
		__m128 position0 = MeshPoint(v, first);
		__m128 position1 = MeshPoint(v, second);
		__m128 weight = MeshSplat(v + 3);
		position1 = _mm_add_ps(position1, _mm_mul_ps(_mm_sub_ps(position0, position1), weight));
		MeshStore3(d, position1);
		d += (ptrdiff_t)stride - 8;
		s += stride;
	}
}

// Address: 0x0015CE20
// Status: matching
// Skins the entry's vertices from its memory block by the matrices into the vertex buffer.
void __stdcall CBufferEntryList::SkinEntry(BufferEntry * entry, const float * matrices, DWORD unused) {
	BYTE * data = NULL;
	UINT count = 0;
	UINT flags = 0;
	if (this->LockVertices(entry, &data, &count, &flags) >= 0) {
		if (flags & 0x10) {
			SkinVertices((float *)data, (const float *)entry->data, matrices, count, entry->vertexSize);
		} else {
			SkinPositions((float *)data, (const float *)entry->data, matrices, count, entry->vertexSize);
		}
		this->UnlockVertices(entry);
	}
}

// Address: 0x0015CEC0
// Status: matching
// Transforms the position and the direction of each vertex by the matrix its bone index (low byte of the word at +0xC) selects.
void __cdecl TransformVerticesByBone(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		const BYTE * m = bones + ((((const DWORD *)s)[3] & 0xff) << 6);
		__m128 position = MeshPoint(v, m);
		__m128 direction = MeshDirection(v + 4, m);
		MeshStore3(d, position);
		MeshStore3(d + 0xc, direction);
		d += (ptrdiff_t)stride - 4;
		s += stride;
	}
}

// Address: 0x0015CF80
// Status: matching
// As TransformVerticesByBone for vertices that have only a position.
void __cdecl TransformPositionsByBone(float *dest, const float *source, const float *matrices, UINT count, int stride) {
	BYTE * d = (BYTE *)dest;
	const BYTE * s = (const BYTE *)source;
	const BYTE * bones = (const BYTE *)matrices;
	for (UINT i = 0; i < count; i++) {
		const float * v = (const float *)s;
		const BYTE * m = bones + ((((const DWORD *)s)[3] & 0xff) << 6);
		MeshStore3(d, MeshPoint(v, m));
		d += (ptrdiff_t)stride - 4;
		s += stride;
	}
}

// Address: 0x0015D000
// Status: matching
// As SkinEntry without the weights.
void __stdcall CBufferEntryList::SkinEntryByBone(BufferEntry * entry, const float * matrices, DWORD unused) {
	BYTE * data = NULL;
	UINT count = 0;
	UINT flags = 0;
	if (this->LockVertices(entry, &data, &count, &flags) >= 0) {
		if (flags & 0x10) {
			TransformVerticesByBone((float *)data, (const float *)entry->data, matrices, count, entry->vertexSize);
		} else {
			TransformPositionsByBone((float *)data, (const float *)entry->data, matrices, count, entry->vertexSize);
		}
		this->UnlockVertices(entry);
	}
}

// Address: 0x0015D0A0
// Status: matching
// Interpolates the positions of two vertex arrays by t.
void __cdecl InterpolatePositions(float *dest, const float *from, const float *to, UINT count, int stride, float t) {
	BYTE * d = (BYTE *)dest;
	const BYTE * a = (const BYTE *)from;
	const BYTE * b = (const BYTE *)to;
	__m128 factor = _mm_set1_ps(t);
	for (UINT i = 0; i < count; i++) {
		__m128 f = _mm_loadu_ps((const float *)a);
		__m128 r = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(_mm_loadu_ps((const float *)b), f), factor), f);
		MeshStore3(d, r);
		a += stride;
		b += stride;
		d += stride;
	}
}

// Address: 0x0015D100
// Status: matching
// Interpolates the positions of two vertex arrays by t, and the directions at directionOffset, which it normalises.
void __cdecl InterpolateVertices(float *dest, const float *from, const float *to, UINT count, int stride, float t, int directionOffset) {
	BYTE * d = (BYTE *)dest;
	const BYTE * a = (const BYTE *)from;
	const BYTE * b = (const BYTE *)to;
	__m128 factor = _mm_set1_ps(t);
	for (UINT i = 0; i < count; i++) {
		__m128 fromPosition = _mm_loadu_ps((const float *)a);
		__m128 toPosition = _mm_loadu_ps((const float *)b);
		__m128 fromDirection = _mm_loadu_ps((const float *)(a + directionOffset));
		__m128 toDirection = _mm_loadu_ps((const float *)(b + directionOffset));
		_mm_prefetch((const char *)d, _MM_HINT_NTA);
		__m128 position = _mm_add_ps(fromPosition, _mm_mul_ps(_mm_sub_ps(toPosition, fromPosition), factor));
		__m128 direction = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(toDirection, fromDirection), factor), fromDirection);
		float x = _mm_cvtss_f32(direction);
		float y = _mm_cvtss_f32(_mm_shuffle_ps(direction, direction, 1));
		float z = _mm_cvtss_f32(_mm_shuffle_ps(direction, direction, 2));
		float r = ReciprocalSqrt((x * x + y * y) + z * z);
		MeshStore3(d, position);
		float * out = (float *)(d + directionOffset);
		out[0] = x * r;
		out[1] = y * r;
		out[2] = z * r;
		a += stride;
		b += stride;
		d += stride;
	}
}


// Address: 0x0015D1C0
// Status: matching
// The vertex buffer's vtable up to the lock (slot 4), for the stand-in of InterpolateEntries
struct BufferLockSlot {
	void * leadingSlots[4];
	HRESULT (__stdcall * lock)(CVertexBuffer * self, BYTE * * data, DWORD flags);   // 0x10, LockVertices
};

// The lock is called through the vtable pointer read into a local before `data` is cleared: the original
// loads it before the lock's argument pushes and stores the NULL after them (a call of the method stores first).
void __stdcall CBufferEntryList::InterpolateEntries(BufferEntry * from, BufferEntry * to, float t) {
	CVertexBuffer * buffer = from->buffer;
	// Quality: stand-in (the vtable is read ahead of clearing data, which no form of the method call does; read through a view of the lock's slot)
	const BufferLockSlot * vtbl = *(const BufferLockSlot * const *)buffer;
	BYTE * data = NULL;
	if (vtbl->lock(buffer, &data, 0) >= 0) {
		UINT count = buffer->GetBufferProperty(3);
		UINT stride = buffer->GetBufferProperty(2);
		UINT flags = buffer->GetBufferProperty(1);
		if (flags & 0x10) {
			switch (flags & 0xE) {
			case 6:
				InterpolateVertices((float *)data, (const float *)from->data, (const float *)to->data, count, stride, t, 0x10);
				break;
			case 8:
				InterpolateVertices((float *)data, (const float *)from->data, (const float *)to->data, count, stride, t, 0x14);
				break;
			default:
				InterpolateVertices((float *)data, (const float *)from->data, (const float *)to->data, count, stride, t, 0xC);
				break;
			}
		} else {
			InterpolatePositions((float *)data, (const float *)from->data, (const float *)to->data, count, stride, t);
		}
		buffer->UnlockVertices();
	}
}

// Copies the positions (and directions) of an entry's memory block back into the vertex buffer.
// The buffer is a parameter here: a pointer the function was given cannot point at `data`, so the
// read of its vtable is free to come ahead of the store that clears `data`, as in the original;
// read out of the entry inside the function it could, and the store stays in front. `source`
// advances ahead of `data` in both loops.
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes)
static __forceinline void copyBlockBack(CVertexBuffer * buffer, BufferEntry * entry) {
	UINT stride = buffer->GetBufferProperty(2);
	UINT count = buffer->GetBufferProperty(3);
	BYTE * data = NULL;
	HRESULT hr = buffer->LockVertices(&data, 0);
	if (hr >= 0) {
		DWORD flags = buffer->GetBufferProperty(1);
		const BYTE * source;
		if (flags & 0x10) {
			int offset;
			switch (flags & 0xE) {
			case 6:
				offset = 0x10;
				break;
			case 8:
				offset = 0x14;
				break;
			default:
				offset = 0xC;
				break;
			}
			source = (const BYTE *)entry->data;
			do {
				vCopy(data, source);
				vCopy(data + offset, source + offset);
				source += stride;
				data += stride;
			} while (--count != 0);
		} else {
			source = (const BYTE *)entry->data;
			do {
				vCopy(data, source);
				source += stride;
				data += stride;
			} while (--count != 0);
		}
		buffer->UnlockVertices();
	}
}

// Address: 0x0015D2E0
// Status: matching
// Copies the positions (and directions) of the entry's memory block back into its vertex buffer.
void __stdcall CBufferEntryList::CopyEntryToBuffer(BufferEntry * entry) {
	copyBlockBack(entry->buffer, entry);
}


// Address: 0x0015D3F0
// Status: matching
// Whether the layout is supported. The texture set count is a sparse switch (the compare tree with the
// shared `je` of the 0x100 and 0x400 leaves); `if (!(flags & 0x10)) break;` before it, not an `if`
// around it, puts the failure block after the tree.
HRESULT __fastcall IsLayoutSupported(DWORD flags) {
	switch (flags & 0xE) {
	case 8:
		if (!(flags & 0x1000)) {
			break;
		}
	case 2:
	case 6:
		if (!(flags & 0x10)) {
			break;
		}
		switch (flags & 0xF00) {
		case 0:
		case 0x100:
		case 0x200:
		case 0x300:
		case 0x400:
			return 0;
		}
	}
	return 0x80004001;
}

// The number of floats of texture coordinate set `set` of a vertex layout (two bits of the flags
// from bit 16 on: 1 is three floats, 2 four, 3 one, 0 two).
// Layout: stand-in (a second copy of TexCoordFloatCount made inline only for the caller that expands it)
static inline int TexCoordSize(DWORD flags, int set) {
	switch ((flags >> (set * 2 + 16)) & 3) {
	case 1:
		return 3;
	case 2:
		return 4;
	case 3:
		return 1;
	}
	return 2;
}

// Address: 0x0015D450
// Status: matching
// The set count is an if/else-if chain (cmp 0x100, 0x200, ... in order) and TexCoordSize a switch (the
// dec/je chain); a sparse switch over the count and if tests in the helper gave a compare tree and setne
// and moved every register. `destKind` inside the loop gives the original's hoisting after the zero-trip
// test and the reload at the loop head, and the copy of `destBuffer` the shrink-wrapped pushes.
// Adds `t` times the second position (at +3, +4 or +5 floats, by the mesh's position kind) to the
// position of every vertex of a mesh and writes the vertices in the layout `destFlags` (positions of 3,
// 4 or 5 floats, a diffuse colour word that is `color` for all). The mesh's own normal and colours are
// skipped, not copied: the vertices only carry positions and the colour.
HRESULT __stdcall WriteBlendedVertices(CBufferEntryList * self, float * destBuffer, DWORD destFlags, const MeshDescription * mesh, DWORD color, float t) {
	UINT i;
	const float * source = (const float *)mesh->vertices;
	float * dest = destBuffer;
	for (i = 0; i < mesh->vertexCount; i++) {
		DWORD kind = mesh->flags & 0xE;
		DWORD destKind = destFlags & 0xE;
		if (destKind == 2) {
			if (kind == 2) {
				dest[0] = t * source[3] + source[0];
				dest[1] = t * source[4] + source[1];
				dest[2] = t * source[5] + source[2];
				source += 3;
			} else if (kind == 6) {
				dest[0] = t * source[4] + source[0];
				dest[1] = t * source[5] + source[1];
				dest[2] = t * source[6] + source[2];
				source += 4;
			} else {
				dest[0] = t * source[5] + source[0];
				dest[1] = t * source[6] + source[1];
				dest[2] = t * source[7] + source[2];
				source += 5;
			}
			dest += 3;
		} else if (destKind == 6) {
			if (kind == 2) {
				dest[0] = t * source[3] + source[0];
				dest[1] = t * source[4] + source[1];
				dest[2] = t * source[5] + source[2];
				dest[3] = 0.0f;
				source += 3;
			} else if (kind == 6) {
				dest[0] = t * source[4] + source[0];
				dest[1] = t * source[5] + source[1];
				dest[2] = t * source[6] + source[2];
				if (mesh->flags & 0x1000) {
					if (destFlags & 0x1000) {
						dest[3] = source[3];
					} else {
						dest[3] = 0.0f;
					}
				} else {
					if (destFlags & 0x1000) {
						dest[3] = 0.0f;
					} else {
						dest[3] = source[3];
					}
				}
				source += 4;
			} else {
				dest[0] = t * source[5] + source[0];
				dest[1] = t * source[6] + source[1];
				dest[2] = t * source[7] + source[2];
				if (mesh->flags & 0x1000) {
					if (destFlags & 0x1000) {
						dest[3] = source[4];
					} else {
						dest[3] = source[3];
					}
				} else {
					if (destFlags & 0x1000) {
						dest[3] = 0.0f;
					} else {
						dest[3] = source[3];
					}
				}
				source += 5;
			}
			dest += 4;
		} else {
			if (kind == 2) {
				dest[0] = t * source[3] + source[0];
				dest[1] = t * source[4] + source[1];
				dest[2] = t * source[5] + source[2];
				dest[3] = 0.0f;
				dest[4] = 0.0f;
				source += 3;
			} else if (kind == 6) {
				dest[0] = t * source[4] + source[0];
				dest[1] = t * source[5] + source[1];
				dest[2] = t * source[6] + source[2];
				if (mesh->flags & 0x1000) {
					if (destFlags & 0x1000) {
						dest[3] = 0.0f;
						dest[4] = source[3];
					} else {
						dest[3] = source[3];
						dest[4] = source[3];
					}
				} else {
					if (destFlags & 0x1000) {
						dest[3] = source[3];
						dest[4] = 0.0f;
					} else {
						dest[3] = source[3];
						dest[4] = source[3];
					}
				}
				source += 4;
			} else {
				dest[0] = t * source[5] + source[0];
				dest[1] = t * source[6] + source[1];
				dest[2] = t * source[7] + source[2];
				dest[3] = source[3];
				dest[4] = source[4];
				source += 5;
			}
			dest += 5;
		}
		*(DWORD *)dest = color;
		dest++;
		if (mesh->flags & 0x10) {
			source += 3;
		}
		if (mesh->flags & 0x40) {
			source += 1;
		}
		if (mesh->flags & 0x80) {
			source += 1;
		}
		DWORD sets = mesh->flags & 0xF00;
		if (sets == 0x100) {
			source += TexCoordSize(mesh->flags, 0);
		} else if (sets == 0x200) {
			source += TexCoordSize(mesh->flags, 0);
			source += TexCoordSize(mesh->flags, 1);
		} else if (sets == 0x300) {
			source += TexCoordSize(mesh->flags, 0);
			source += TexCoordSize(mesh->flags, 1);
			source += TexCoordSize(mesh->flags, 2);
		} else if (sets == 0x400) {
			source += TexCoordSize(mesh->flags, 0);
			source += TexCoordSize(mesh->flags, 1);
			source += TexCoordSize(mesh->flags, 2);
			source += TexCoordSize(mesh->flags, 3);
		}
	}
	return 0;
}

// Address: 0x0015D950
// Status: matching
// Makes the vertex buffer for a mesh: without the high bit of `flags` the plain buffer of slot 0xD8, with
// it slot 0x1D8 with a description that carries the two texture stage words of the list.
HRESULT CBufferEntryList::MakeMeshBuffer(const MeshDescription * mesh, DWORD format, DWORD bufferFlags, int flags, CVertexBuffer * * out) {
	if (!((DWORD)flags & 0x80000000)) {
		return g_drawGraphics->CreateBuffers(format, mesh->vertexCount, mesh->indexCount, bufferFlags, (CVertexBuffer * *)out);
	}
	WrapDescription description;
	description.vertexMemory = this->vertexMemory;
	description.format = format;
	description.vertexCount = mesh->vertexCount;
	description.indexMemory = this->indexMemory;
	description.indexCount = mesh->indexCount;
	description.reserved = 0;
	return g_drawGraphics->WrapBuffers(&description, (CWrappedBuffer * *)out);
}

// Address: 0x0015D9E0
// Status: matching
// As in MakeEntryFromMesh: the free entry comes from the inline freeEntry and the index lock reuses `data` without
// clearing it. The entry keeps `wide` (bit 8 of `flags`) at +0x14, like MakeEntryFromMesh does.
// Makes a list entry from a mesh: finds a free entry, makes the vertex buffer and fills it with the vertices
// moved by `weight` times their second position (WriteBlendedVertices, `color` is the diffuse colour written),
// copies the indices, and, when `flags` ask for a system memory copy (bits 1-3), keeps a read-only copy in
// the layout those bits select (bit 2 adds two words per vertex, bit 3 one).
BufferEntry * __stdcall CBufferEntryList::MakeColouredEntry(DWORD color, float weight, const MeshDescription * mesh, DWORD flags) {
	if (mesh != NULL) {
		DWORD layout = mesh->flags;
		if (IsLayoutSupported(layout) >= 0) {
			BufferEntry * entry = freeEntry(this);
			if (entry != NULL) {
				DWORD format;
				DWORD wide = 0;
				if (flags & 0x100) {
					wide = 0x100;
				}
				if (flags & 0xC) {
					format = 0x42;
				} else {
					switch (layout & 0xE) {
					case 6:
						format = 0x46;
						break;
					case 8:
						format = 0x1048;
						break;
					default:
						format = 0x42;
						break;
					}
				}
				CVertexBuffer * buffer = NULL;
				if (this->MakeMeshBuffer(mesh, format, wide, flags, &buffer) >= 0) {
					BYTE * data = NULL;
					HRESULT res = buffer->LockVertices(&data, 0);
					if (res >= 0) {
						if (mesh->vertices != NULL) {
							res = WriteBlendedVertices(this, (float *)data, format, mesh, color, weight);
						}
						buffer->UnlockVertices();
						if (res >= 0 && mesh->indexCount != 0) {
							res = buffer->GetIndexData((WORD * *)&data, 0);
							if (res >= 0) {
								if (mesh->indices != NULL) {
									memcpy(data, mesh->indices, mesh->indexCount * 2);
								}
								buffer->UnlockIndices();
							}
						}
					}
					UINT vertexSize = 0;
					BYTE * memory = NULL;
					if (res >= 0) {
						if (flags & 0xE) {
							vertexSize = buffer->GetBufferProperty(2);
							if (flags & 4) {
								vertexSize += 8;
								format = 0x1048;
							} else if (flags & 8) {
								vertexSize += 4;
								format = 0x1046;
							}
							memory = (BYTE *)AllocZeroedMemory(mesh->vertexCount * vertexSize);
							if (memory == NULL) {
								goto release;
							}
							if (mesh->vertices != NULL) {
								WriteBlendedVertices(this, (float *)memory, format, mesh, 0, weight);
							}
							ChangeProtection(memory, mesh->vertexCount * vertexSize, 2);
						}
						entry->vertexSize = vertexSize;
						entry->data = memory;
						entry->buffer = buffer;
						entry->format = format;
						entry->flags = mesh->primitiveKind;
						entry->bufferFlags = wide;
						return entry;
					}
release:
					while (buffer->Release() != 0) {}
				}
			}
		}
	}
	return NULL;
}

// Checks the vertex layout flags of a mesh the conversion ConvertMeshVertices reads: the position kinds 2 and 6
// (and 8 with bit 12) with up to four sets of texture coordinates. The conversion expands it inline for
// its destination layout.
static inline bool KnownSets(DWORD sets) {
	switch (sets) {
	case 0:
	case 0x100:
	case 0x200:
	case 0x300:
	case 0x400:
		return true;
	}
	return false;
}

// Layout: stand-in (a second copy of CheckMeshLayout made inline only for the caller that expands it)
static inline HRESULT CheckLayout(DWORD flags) {
	switch (flags & 0xE) {
	case 8:
		if (!(flags & 0x1000)) {
			break;
		}
	case 2:
	case 6:
		if (KnownSets(flags & 0xF00)) {
			return 0;
		}
	}
	return 0x80004001;
}

// Address: 0x0015DC20
// Status: matching
// A static function (the compiler's own convention puts `flags` in ecx, as the __fastcall of the
// earlier claim did): only as a static function does VC7 copy the masked sets to eax for the inner
// switch (`mov eax, ecx`). It is not inlined into its one caller, ConvertMeshVertices, which expands
// CheckLayout for its other check.
static HRESULT CheckMeshLayout(DWORD flags) {
	switch (flags & 0xE) {
	case 8:
		if (!(flags & 0x1000)) {
			break;
		}
	case 2:
	case 6:
		switch (flags & 0xF00) {
		case 0:
		case 0x100:
		case 0x200:
		case 0x300:
		case 0x400:
			return 0;
		}
	}
	return 0x80004001;
}

// Address: 0x0015DC70
// Status: matching
// The number of floats of texture coordinate set `set` (see TexCoordSize); the compiler's own register
// convention (flags in eax, set in ecx).
static int TexCoordFloatCount(DWORD flags, int set) {
	switch ((flags >> (set * 2 + 16)) & 3) {
	case 1:
		return 3;
	case 2:
		return 4;
	case 3:
		return 1;
	}
	return 2;
}

// Address: 0x0015DCA0
// Status: matching
// Fills `count` floats of `dest` from the `period` floats at `source`, repeating them.
static void CopyRepeatedFloats(UINT count, UINT period, const DWORD * source, DWORD * dest) {
	if (count >= period) {
		for (UINT i = 0; i < count; i++) {
			dest[i] = source[i % period];
		}
	} else {
		for (UINT i = 0; i < count; i++) {
			dest[i] = source[i];
		}
	}
}

// Address: 0x0015DCE0
// Status: matching
// The check of the destination layout is the inline expansion of CheckLayout, the mesh's is the call.
// The loop walks a copy of `destBuffer`, so the counter takes the parameter's slot. Skip counts are
// if/else chains (a switch gives a compare tree); each next set pointer is formed before `dest`
// advances. With four destination sets and none in the mesh the original writes eight zero words but
// advances `dest` by six (reproduced).
// Converts the vertices of a mesh to the vertex layout `destFlags` (positions of 3, 4 or 5 floats, the
// normal, diffuse and specular colour and up to four sets of texture coordinates; sets that are missing
// are filled, those of another size repeated). With bit 0 of `flags` the colours go through the slot
// 0x5C of the graphics object, with bit 9 the mesh must carry a normal and a texture set.
HRESULT __stdcall ConvertMeshVertices(CBufferEntryList * self, DWORD * destBuffer, DWORD destFlags, const MeshDescription * mesh, DWORD flags) {
	if (CheckLayout(destFlags) >= 0) {
		DWORD destKind = destFlags & 0xE;
		DWORD destSets = destFlags & 0xF00;
		if (CheckMeshLayout(mesh->flags) >= 0
			&& (!(flags & 1) || ((destFlags & 0xC0) && (mesh->flags & 0x10)))
			&& (!(flags & 0x200) || ((destFlags & 0x10) && (destFlags & 0x40) && (destFlags & 0x80) && destSets != 0 && (mesh->flags & 0x10) && (mesh->flags & 0xF00)))) {
			DWORD * dest = destBuffer;
			const DWORD * source = (const DWORD *)mesh->vertices;
			for (UINT i = 0; i < mesh->vertexCount; i++) {
				const DWORD * vertex = source;
				DWORD srcKind = mesh->flags & 0xE;
				if (destKind == 2) {
					if (srcKind == 2) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						source += 3;
					} else if (srcKind == 6) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						source += 4;
					} else {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						source += 5;
					}
					dest += 3;
				} else if (destKind == 6) {
					if (srcKind == 2) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						dest[3] = 0;
						source += 3;
					} else if (srcKind == 6) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						if (mesh->flags & 0x1000) {
							if (destFlags & 0x1000) {
								dest[3] = source[3];
							} else {
								dest[3] = 0;
							}
						} else {
							if (destFlags & 0x1000) {
								dest[3] = 0;
							} else {
								dest[3] = source[3];
							}
						}
						source += 4;
					} else {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						if (mesh->flags & 0x1000) {
							if (destFlags & 0x1000) {
								dest[3] = source[4];
							} else {
								dest[3] = source[3];
							}
						} else {
							if (destFlags & 0x1000) {
								dest[3] = 0;
							} else {
								dest[3] = source[3];
							}
						}
						source += 5;
					}
					dest += 4;
				} else {
					if (srcKind == 2) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						dest[3] = 0;
						dest[4] = 0;
						source += 3;
					} else if (srcKind == 6) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						if (mesh->flags & 0x1000) {
							if (destFlags & 0x1000) {
								dest[3] = 0;
								dest[4] = source[3];
							} else {
								dest[3] = source[3];
								dest[4] = source[3];
							}
						} else {
							if (destFlags & 0x1000) {
								dest[3] = source[3];
								dest[4] = 0;
							} else {
								dest[3] = source[3];
								dest[4] = source[3];
							}
						}
						source += 4;
					} else {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						dest[3] = source[3];
						dest[4] = source[4];
						source += 5;
					}
					dest += 5;
				}
				const DWORD * afterPosition = source;
				DWORD srcNormal = mesh->flags & 0x10;
				if (destFlags & 0x10) {
					if (srcNormal) {
						dest[0] = source[0];
						dest[1] = source[1];
						dest[2] = source[2];
						source += 3;
						dest += 3;
					} else {
						dest[0] = 0;
						dest[1] = 0;
						((float *)dest)[2] = 1.0f;
						dest += 3;
					}
				} else if (srcNormal) {
					source += 3;
				}
				if (flags & 1) {
					DWORD colors[2];
					if (mesh->flags & 0xC0) {
						if (mesh->flags & 0x40) {
							colors[0] = source[0];
							source++;
							if (mesh->flags & 0x80) {
								colors[1] = source[1];
								source++;
							} else {
								colors[1] = 0;
							}
						} else {
							if (mesh->flags & 0x80) {
								colors[0] = 0xFFFFFFFF;
								colors[1] = source[0];
								source++;
							}
						}
						g_drawGraphics->ComputeVertexLighting(colors, (float *)vertex, (float *)afterPosition, colors);
					} else {
						g_drawGraphics->ComputeVertexLighting(colors, (float *)vertex, (float *)afterPosition, NULL);
					}
					if (destFlags & 0x40) {
						*dest = colors[0];
						dest++;
					}
					if (destFlags & 0x80) {
						*dest = colors[1];
						dest++;
					}
				} else {
					DWORD srcDiffuse = mesh->flags & 0x40;
					if (destFlags & 0x40) {
						if (srcDiffuse) {
							*dest = *source;
							source++;
							dest++;
						} else {
							*dest = 0xFFFFFFFF;
							dest++;
						}
					} else if (srcDiffuse) {
						source++;
					}
					DWORD srcSpecular = mesh->flags & 0x80;
					if (destFlags & 0x80) {
						if (srcSpecular) {
							*dest = *source;
							source++;
							dest++;
						} else {
							*dest = 0;
							dest++;
						}
					} else if (srcSpecular) {
						source++;
					}
				}
				DWORD srcSets = mesh->flags & 0xF00;
				if (destSets == 0) {
					if (srcSets == 0x100) {
						source += TexCoordFloatCount(mesh->flags, 0);
					} else if (srcSets == 0x200) {
						source += TexCoordFloatCount(mesh->flags, 1) + TexCoordFloatCount(mesh->flags, 0);
					} else if (srcSets == 0x300) {
						source += TexCoordFloatCount(mesh->flags, 2) + TexCoordFloatCount(mesh->flags, 1) + TexCoordFloatCount(mesh->flags, 0);
					} else if (srcSets == 0x400) {
						source += TexCoordFloatCount(mesh->flags, 3) + TexCoordFloatCount(mesh->flags, 2) + TexCoordFloatCount(mesh->flags, 1) + TexCoordFloatCount(mesh->flags, 0);
					}
				} else if (destSets == 0x100) {
					if (srcSets == 0) {
						dest[0] = dest[1] = 0;
						dest += 2;
					} else {
						UINT srcSize = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						source += srcSize;
						dest += destSize;
						if (srcSets == 0x200) {
							source += TexCoordFloatCount(mesh->flags, 1);
						} else if (srcSets == 0x300) {
							source += TexCoordFloatCount(mesh->flags, 2) + TexCoordFloatCount(mesh->flags, 1);
						} else if (srcSets == 0x400) {
							source += TexCoordFloatCount(mesh->flags, 3) + TexCoordFloatCount(mesh->flags, 2) + TexCoordFloatCount(mesh->flags, 1);
						}
					}
				} else if (destSets == 0x200) {
					if (srcSets == 0) {
						dest[0] = dest[1] = 0;
						dest[2] = dest[3] = 0;
						dest += 4;
					} else if (srcSets == 0x100) {
						UINT srcSize = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						source += srcSize;
						dest += destSize;
					} else {
						UINT srcSize = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						const DWORD * second = source + srcSize;
						dest += destSize;
						srcSize = TexCoordFloatCount(mesh->flags, 1);
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, srcSize, second, dest);
						dest += destSize;
						source = second + srcSize;
						if (srcSets == 0x300) {
							source += TexCoordFloatCount(mesh->flags, 2);
						} else if (srcSets == 0x400) {
							source += TexCoordFloatCount(mesh->flags, 3) + TexCoordFloatCount(mesh->flags, 2);
						}
					}
				} else if (destSets == 0x300) {
					if (srcSets == 0) {
						dest[0] = dest[1] = 0;
						dest[2] = dest[3] = 0;
						dest[4] = dest[5] = 0;
						dest += 6;
					} else if (srcSets == 0x100) {
						UINT srcSize = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						source += srcSize;
						dest += destSize;
					} else if (srcSets == 0x200) {
						UINT size0 = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, size0, source, dest);
						const DWORD * second = source + size0;
						dest += destSize;
						UINT size1 = TexCoordFloatCount(mesh->flags, 1);
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, size1, second, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, size1, second, dest);
						source = second + size1;
						dest += destSize;
					} else {
						UINT size0 = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, size0, source, dest);
						const DWORD * second = source + size0;
						dest += destSize;
						UINT size1 = TexCoordFloatCount(mesh->flags, 1);
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, size1, second, dest);
						const DWORD * third = second + size1;
						dest += destSize;
						UINT size2 = TexCoordFloatCount(mesh->flags, 2);
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, size2, third, dest);
						source = third + size2;
						dest += destSize;
						if (srcSets == 0x400) {
							source += TexCoordFloatCount(mesh->flags, 3);
						}
					}
				} else {
					if (destSets != 0x400) {
						return 0x8000FFFF;
					}
					if (srcSets == 0) {
						dest[0] = dest[1] = 0;
						dest[2] = dest[3] = 0;
						dest[4] = dest[5] = 0;
						dest[6] = dest[7] = 0;
						dest += 6; // sic: eight words written, six skipped (original defect)
					} else if (srcSets == 0x100) {
						UINT srcSize = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 3);
						CopyRepeatedFloats(destSize, srcSize, source, dest);
						source += srcSize;
						dest += destSize;
					} else if (srcSets == 0x200) {
						UINT size0 = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, size0, source, dest);
						const DWORD * second = source + size0;
						dest += destSize;
						UINT size1 = TexCoordFloatCount(mesh->flags, 1);
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, size1, second, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, size1, second, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 3);
						CopyRepeatedFloats(destSize, size1, second, dest);
						source = second + size1;
						dest += destSize;
					} else if (srcSets == 0x300) {
						UINT size0 = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, size0, source, dest);
						const DWORD * second = source + size0;
						dest += destSize;
						UINT size1 = TexCoordFloatCount(mesh->flags, 1);
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, size1, second, dest);
						const DWORD * third = second + size1;
						dest += destSize;
						UINT size2 = TexCoordFloatCount(mesh->flags, 2);
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, size2, third, dest);
						dest += destSize;
						destSize = TexCoordFloatCount(destFlags, 3);
						CopyRepeatedFloats(destSize, size2, third, dest);
						source = third + size2;
						dest += destSize;
					} else {
						UINT size0 = TexCoordFloatCount(mesh->flags, 0);
						UINT destSize = TexCoordFloatCount(destFlags, 0);
						CopyRepeatedFloats(destSize, size0, source, dest);
						const DWORD * second = source + size0;
						dest += destSize;
						UINT size1 = TexCoordFloatCount(mesh->flags, 1);
						destSize = TexCoordFloatCount(destFlags, 1);
						CopyRepeatedFloats(destSize, size1, second, dest);
						const DWORD * third = second + size1;
						dest += destSize;
						UINT size2 = TexCoordFloatCount(mesh->flags, 2);
						destSize = TexCoordFloatCount(destFlags, 2);
						CopyRepeatedFloats(destSize, size2, third, dest);
						const DWORD * fourth = third + size2;
						dest += destSize;
						UINT size3 = TexCoordFloatCount(mesh->flags, 3);
						destSize = TexCoordFloatCount(destFlags, 3);
						CopyRepeatedFloats(destSize, size3, fourth, dest);
						dest += destSize;
						source = fourth + size3;
					}
				}
			}
			return 0;
		}
	}
	return 0x80004001;
}

// A vector with the padding word the compiler leaves between the vectors of WriteSmoothNormals.


// Address: 0x0015E8D0
// Status: matching
// The free entry comes from the inline freeEntry (its NULL return keeps the `test esi, esi` after the search),
// and the index lock reuses `data` without clearing it again (the original's frame has no slot for a separate
// index pointer and stores no NULL before the second lock).
// Makes a list entry from a mesh as MakeColouredEntry does, in the vertex layout `layout` (converted from the
// mesh's layout with ConvertMeshVertices unless they are equal; bits 2-3 of `flags` force the plain layout 0x42 with
// a vertex colour), with the vertex directions of WriteSmoothNormals when bit 9 of `flags` is set, and a read-only
// system memory copy of the vertices when bits 1-3 are set (the stride of the buffer plus eight or four
// bytes). Bit 8 of `flags` makes the buffer wide (stored in the entry).
BufferEntry * __stdcall CBufferEntryList::MakeEntryFromMesh(DWORD layout, const MeshDescription * mesh, DWORD flags) {
	HRESULT res;
	if (mesh != NULL) {
		BufferEntry * entry = freeEntry(this);
		if (entry != NULL) {
			DWORD wide = 0;
			if (flags & 0x100) {
				wide = 0x100;
			}
			DWORD origLayout = layout;
			if (flags & 0xC) {
				layout = (layout & 0xFFFFEFF3) | 2;
			}
			CVertexBuffer * buffer = NULL;
			if (this->MakeMeshBuffer(mesh, layout, wide, flags, &buffer) >= 0) {
				BYTE * data = NULL;
				res = buffer->LockVertices(&data, 0);
				if (res >= 0) {
					if (mesh->vertices != NULL) {
						if (layout == mesh->flags) {
							memcpy(data, mesh->vertices, mesh->stride * mesh->vertexCount);
						} else {
							res = ConvertMeshVertices(this, (DWORD *)data, layout, mesh, flags);
						}
					}
					buffer->UnlockVertices();
					if (flags & 0x200) {
						res = WriteSmoothNormals(this, buffer, layout, mesh);
					}
					if (res >= 0 && mesh->indexCount != 0) {
						res = buffer->GetIndexData((WORD * *)&data, 0);
						if (res >= 0) {
							if (mesh->indices != NULL) {
								memcpy(data, mesh->indices, mesh->indexCount * 2);
							}
							buffer->UnlockIndices();
						}
					}
				}
				UINT vertexSize = 0;
				BYTE * memory = NULL;
				if (res >= 0) {
					if (flags & 0xE) {
						vertexSize = buffer->GetBufferProperty(2);
						if (flags & 4) {
							vertexSize += 8;
						} else if (flags & 8) {
							vertexSize += 4;
						}
						memory = (BYTE *)AllocZeroedMemory(mesh->vertexCount * vertexSize);
						if (memory == NULL) {
							goto release;
						}
						if (mesh->vertices != NULL) {
							if (origLayout == mesh->flags) {
								memcpy(memory, mesh->vertices, mesh->stride * mesh->vertexCount);
							} else {
								ConvertMeshVertices(this, (DWORD *)memory, origLayout, mesh, flags);
							}
						}
						ChangeProtection(memory, mesh->vertexCount * vertexSize, 2);
					}
					entry->buffer = buffer;
					entry->data = memory;
					entry->vertexSize = vertexSize;
					entry->format = origLayout;
					entry->flags = mesh->primitiveKind;
					entry->bufferFlags = wide;
					return entry;
				}
release:
				while (buffer->Release() != 0) {}
			}
		}
	}
	return NULL;
}

// Address: 0x001E1768
const float g_halfWriteOutlineSegment = 0.5f;

// Address: 0x001E176C
const float g_halfWriteOutlineSegmentSwapped = 0.5f;

// Address: 0x001E1770
const float g_halfWriteOutlineSegmentAdvance = 0.5f;

// Address: 0x001E1774
const float g_halfWriteOutlineSegmentAdvanceSwapped = 0.5f;

// Address: 0x001E1778
const float g_halfWriteOutlineSegments = 0.5f;

// Address: 0x001E177C
const float g_halfWriteOutlineSegmentsSwapped = 0.5f;

// Address: 0x001E1780
const float g_halfWriteOutlineSegmentsAdvance = 0.5f;

// Address: 0x001E1784
const float g_halfWriteOutlineSegmentsAdvanceSwapped = 0.5f;

// Address: 0x001E1788
const DWORD g_absMaskWriteOutlineEdges = 0x7fffffff;

// Address: 0x001E178C
const float g_halfWriteOutlineEdges = 0.5f;

// Address: 0x001E1790
const DWORD g_absMaskWriteOutlineEdgesAdvance = 0x7fffffff;

// Address: 0x001E1794
const float g_halfWriteOutlineEdgesAdvance = 0.5f;

// Address: 0x0022E9C0
float g_textureTransform[16] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

// Address: 0x0022EA00
float g_shadowScaleConstant[4] = { 0.0f, 1.0f, 0.0f, 0.0f };

// Address: 0x002650F0
UINT g_textureTransformKinds[8] = { 0 };

// Address: 0x00265110
CMGameGL * g_drawGraphics = 0;

// Address: 0x00265114
CDrawFactory * g_setupDrawFactory = 0;

// Address: 0x00265118
void * g_sinCosTable = 0;

// Address: 0x0026511C
void * g_currentMatrixSlot = 0;

// Address: 0x00265120
void * * g_registry = 0;

// Address: 0x00265124
UINT g_registryCapacity = 0;

// Address: 0x00265128
float * g_lightVector = 0;

// Address: 0x0026512C
float g_lightVectorStorage[8] = { 0 };

// Address: 0x0026514C
CVertexShader * g_shadowVolumeShader = 0;
