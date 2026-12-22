/* JSRF Decompilation: MUSASHI/CDrawBuffer.hpp
Declarations for CDrawBuffer.cpp (MUSASHI, 0x00156D60-): CDrawFactory, the 8-byte factory object
that CreateDrawFactory makes (vtable 0x001E13F0, reference count at +4), and the objects that
follow it: the quad (vtable 0x001E141C), the quad list CQuadBatch (vtable 0x001E144C)
and the list base class (vtable 0x001E1478) with its derived class (0x001E1498).

The vtable at 0x001E13F0 holds 11 slots for CDrawFactory; the
next vtable, 0x001E141C, begins with a second QueryInterface/AddRef/Release trio: 0x001577C0,
0x001576F0, 0x001579A0, so it belongs to the class of the objects CreateQuad makes).
*/

#ifndef CDRAWBUFFER_HPP
#define CDRAWBUFFER_HPP

#include <stdlib.h>
#include "GraphicsInitialize.hpp"
float * GetCurrentMatrixPointer();   // 0x001BA9B0 (MMatrix.hpp)

struct CQuadBatch;
struct CQuad;
struct CMeshList;
struct CDrawBuffer;
struct CVectorBuffer;
struct CQuadBuffer;
struct CBufferEntryList;

void CloseFile(HANDLE hFile);   // 0x00024370, closes the file

#include "CDrawFactory.hpp"

HRESULT __stdcall CreateDrawFactory(CMGameGL * graphics, CDrawFactory * * out);

// The graphics object the CDrawFactory objects draw with, set by Setup and cleared by
// Shutdown (0x00265110-0x0026511C are cleared together).
extern CMGameGL * g_drawGraphics;
extern CDrawFactory * g_setupDrawFactory;      // the CDrawFactory object that Setup set up
extern void * g_sinCosTable;            // field 1 of the library table 1 of the graphics object
extern void * g_currentMatrixSlot;            // field 1 of the library table 2
// The registry of the objects of this unit (AddToRegistry adds one, RemoveFromRegistry removes one,
// ReleaseRegistry releases them all): 0x200 entries to start with, grown by 0x200 when full.
extern void * * g_registry;
extern UINT g_registryCapacity;
// The texture transform kind of each of the (eight) texture stages, set by SetTextureTransformKind.
extern UINT g_textureTransformKinds[8];
// The texture transform SetTextureTransform builds: a 4x4 matrix of which it writes the first two columns.
// Aligned, which gives that function its frame pointer.
extern __declspec(align(32)) float g_textureTransform[16];

// The vertex buffer object that slot 0xD8 of the graphics object makes (the vtable of
// CVertexBuffer in MGameGL.hpp: +0x10 is LockVertices, the lock; +0x14 the unlock).
struct CVertexBuffer;
#include "CSurface.hpp"

// One of the four vertices of a quad (the vertex buffer InitQuad and the draw functions
// fill: screen position, depth and reciprocal w from the graphics object, diffuse colour,
// texture coordinates).
struct QuadVertexRec {
	float x;                   // 0x00
	float y;                   // 0x04
	float z;                   // 0x08
	float w;                   // 0x0C
	DWORD color;               // 0x10
	DWORD reserved;            // 0x14
	float u;                   // 0x18
	float v;                   // 0x1C
};

// The IIDs of two interfaces of this part of the object.
extern const IID g_iidCQuad;     // CQuad
extern const IID g_iidCShadowList;     // CShadowList
extern const IID g_iidCShapeList;     // CShapeList
extern const IID g_iidQuadDrawBuffer;     // CQuadDrawBuffer
extern const IID g_iidOutlineDrawBuffer;     // COutlineDrawBuffer
extern const IID g_iidVertexDrawBuffer;     // CVertexDrawBuffer
extern const IID g_iidPointSpriteVectorBuffer;     // CPointSpriteVectorBuffer
extern const IID g_iidPointVectorBuffer;     // CPointVectorBuffer

// The objects CDrawFactory::CreateQuad makes (vtable 0x001E141C): a textured quad of four
// vertices on a render target texture.
struct CQuad {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x001577C0
	virtual ULONG __stdcall AddRef();                                                 // 0x001576F0
	virtual ULONG __stdcall Release();                                                // 0x001579A0
	virtual HRESULT __stdcall LoadRecords(void * source, int count, DWORD mode);     // 0x00157800
	virtual void __stdcall FreeRecords();                                            // 0x00157960
	virtual HRESULT __stdcall FillBitRowTable(DWORD color, DWORD inverted);               // 0x00157100
	virtual HRESULT __stdcall SetQuadDepth(DWORD color, float depth);                 // 0x001571E0
	virtual HRESULT __stdcall LockSurface();                                         // 0x001572D0
	virtual void __stdcall UnlockSurface();                                         // 0x00157300
	virtual void __stdcall DrawString(int x, int y, const WORD * text);                    // 0x0015A1C0
	virtual HRESULT __stdcall DrawQuad(const RECT * dest, const RECT * source);   // 0x00157320
	virtual HRESULT __stdcall DrawQuadAt(int x, int y, const RECT * source);        // 0x001574C0

	CQuad();                                  // 0x00157680
	~CQuad() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	BYTE storage[0x1010];                           // 0x04, registered with AddToRegistry, unregistered with RemoveFromRegistry
	CVertexBuffer * vertexBuffer;           // 0x1014
	CSurfaceBase * surface;                       // 0x1018, the surface of the texture
	int textureIndex;                                // 0x101C
	float size;                                      // 0x1020
	WORD (* bitRows)[8];                          // 0x1024, 0x10 aligned inside storage: 256 rows of eight words
	void * data;                                     // 0x1028
	int count;                                       // 0x102C
	void * bits;                                // 0x1030, the locked surface (LockSurface)
	int pitch;                                // 0x1034
	DWORD inverted;                                // 0x1038, bit 0 of FillBitRowTable's last argument
	ULONG refCnt;                                    // 0x103C
};
HRESULT __stdcall InitQuad(CQuad * self, int textureIndex, UINT size, DWORD unused);   // 0x00156E70
void __stdcall ReleaseQuad(CQuad * self);                                                 // 0x001570B0
HRESULT __stdcall AddToRegistry(void * node, void * self);     // 0x00159E90, adds self to the registry (node is not used)
HRESULT __stdcall RemoveFromRegistry(void * node, void * self);     // 0x00159F30, removes it (1 without a registry, E_NOINTERFACE when not found)
void __stdcall ReleaseRegistry(void * node);                      // 0x00159E20, releases every object in the registry and frees it

#include "CQuadBatch.hpp"
void __stdcall ReleaseBuffer(CQuadBatch * self);                                             // 0x00157BB0

// The plane normal of the triangle (a, b, c) (0x00186AD0, not written yet).
void __fastcall TriangleNormal(D3DVECTOR * out, const D3DVECTOR * a, const D3DVECTOR * b, const D3DVECTOR * c);

// A 16-byte vector.
struct DwordVector4 {
	DWORD x;
	DWORD y;
	DWORD z;
	DWORD w;
};

#include "MeshDescription.hpp"
// One triangle of the edge search table MakeEntry builds (the plane normal comes from
// TriangleNormal).
struct EdgeTriangle {
	WORD index[3];                                   // 0x00
	WORD wrapIndex;                                   // 0x06, the first index again
	D3DVECTOR normal;                                // 0x08
};
#include "CMeshList.hpp"

// The list of vtable 0x001E1498: entries are meshes that MakeEntry turns into a vertex buffer
// and the shadow tables above.
struct CShadowList : CMeshList {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00157DE0
	virtual ULONG __stdcall Release();                                                // 0x00158430
	virtual MeshEntry * __stdcall MakeEntry(const MeshDescription * mesh);            // 0x00158030
	virtual void __stdcall FreeEntry(MeshEntry * entry);                       // 0x001583F0
	virtual void __stdcall DrawShadowVolume(MeshEntry * entry, float scale);          // 0x0015AD10
	virtual void __stdcall SetCaps(DWORD caps);                               // 0x0015AE70
	virtual void __stdcall RedrawShadowVolume(MeshEntry * entry);                       // 0x0015AE20

	inline CShadowList();
	inline ~CShadowList();
	inline void Delete_MAYBE(); // never called; places the deleting destructor

	DWORD caps;                                  // 0x10
};

// The list of vtable 0x001E14B8.
struct CShapeList : CMeshList {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015B010
	virtual ULONG __stdcall Release();                                                // 0x00158460
	virtual MeshEntry * __stdcall MakeEntry(const MeshDescription * mesh);            // 0x0015B0B0
	virtual void __stdcall FreeEntry(MeshEntry * entry);                       // 0x0015B210
	virtual void __stdcall DrawShadowVolume(MeshEntry * entry, float scale);          // 0x0015B240
	virtual void __stdcall RedrawShadowVolume(MeshEntry * entry);                       // 0x0015B2E0

	inline CShapeList();
	inline ~CShapeList();
	inline void Delete_MAYBE(); // never called; places the deleting destructor
	void __stdcall ReleaseEntries();                                                    // 0x0015B370
};
HRESULT __stdcall AllocateEntries(CShapeList * self, UINT count, DWORD unused);       // 0x0015B300

// The base of the draw buffers (vtable 0x001E14D8, 0x128 bytes, reference count at +0x124): a
// vertex buffer of `count` entries with a current and a saved 16-byte state in the aligned area
// at +4. Its QueryInterface and the stubs are shared bodies; the three classes below derive from
// it (the interface ids 0x001E16C8, 0x001E16D8 and 0x001E16E8).
struct CDrawBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00157F00 (shared body)
	virtual ULONG __stdcall AddRef();                                                 // 0x00158A30
	virtual ULONG __stdcall Release();                                                // 0x0014D080 (shared body)
	virtual HRESULT __stdcall BeginWrite();                                         // 0x001588F0
	virtual DWORD __stdcall EndWrite();                                           // 0x00158960
	virtual HRESULT __stdcall AppendVector(const DWORD * vector);                     // 0x00158A50
	virtual HRESULT __stdcall WriteVertices(const void * source, UINT rows, int stride);   // 0x00158A60
	virtual void __stdcall Clear();                                            // 0x00158780
	virtual void __stdcall SetScale(float scale, DWORD unused);                  // 0x001587F0
	virtual void __stdcall SetState(const DWORD * state, DWORD flags);          // 0x00158810
	virtual void __stdcall DrawStrip(UINT vertexCount);                                    // 0x00157F20
	virtual void __stdcall DrawList(UINT vertexCount);                                    // 0x00157F20

	CDrawBuffer();                                  // 0x001589D0
	inline ~CDrawBuffer();                                 // 0x00158A70
	HRESULT __stdcall CreateVertexBuffer(UINT count, DWORD flags);                          // 0x001585D0
	void __stdcall ReleaseBuffer();                                                    // 0x00158750
	void __stdcall Destroy();                                                    // 0x0015B3E0

	BYTE stateStorage[0x100];                            // 0x04, the 16 byte aligned states at +0x114 and +0x118 lie inside
	CVertexBuffer * buffer;                 // 0x104
	UINT count;                                      // 0x108
	float scale;                                     // 0x10C
	DWORD stateFlags_MAYBE;                                 // 0x110
	DWORD * current;                                 // 0x114, 8 words
	DWORD * saved;                                   // 0x118, 4 words used
	DWORD * locked;                                  // 0x11C
	DWORD appendCount;                                 // 0x120
	ULONG refCnt;                                    // 0x124
};
HRESULT __stdcall InitDrawBuffer(CDrawBuffer * self, UINT count, DWORD flags);         // 0x0015B600

// The classes of vtables 0x001E1508, 0x001E1538 and 0x001E1568; the slots they override are
// QueryInterface and Release (the same body three times, folded by the linker) and the ones in
// the next range.
struct CVertexDrawBuffer : CDrawBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015B5C0
	virtual ULONG __stdcall Release();                                                // 0x00158C80
	virtual HRESULT __stdcall AppendVector(const DWORD * vector);                     // 0x0015B570
	virtual HRESULT __stdcall WriteVertices(const void * source, UINT rows, int stride);   // 0x0015B400
	virtual void __stdcall DrawStrip(UINT vertexCount);                                // 0x0015B460
	virtual void __stdcall DrawList(UINT vertexCount);                                // 0x0015B4E0

	inline CVertexDrawBuffer();
	inline ~CVertexDrawBuffer();
	inline void Delete_MAYBE(); // never called; places the deleting destructor
};
struct COutlineDrawBuffer : CDrawBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015B9A0
	virtual ULONG __stdcall Release();                                                // 0x00158C80 (folded)
	virtual HRESULT __stdcall AppendVector(const DWORD * vector);                     // 0x0015B8B0
	virtual HRESULT __stdcall WriteVertices(const void * source, UINT rows, int stride);   // 0x0015BC20
	virtual void __stdcall SetScale(float scale, DWORD outlineKind);                  // 0x0015B630
	virtual void __stdcall DrawStrip(UINT vertexCount);                                // 0x0015B650
	virtual void __stdcall DrawList(UINT vertexCount);                                // 0x0015B6E0

	inline COutlineDrawBuffer();
	inline ~COutlineDrawBuffer();
	inline void Delete_MAYBE(); // never called; places the deleting destructor

	DWORD outlineKind;                                 // 0x128
};
struct CQuadDrawBuffer : CDrawBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015BDF0
	virtual ULONG __stdcall Release();                                                // 0x00158C80 (folded)
	virtual HRESULT __stdcall BeginWrite();                                         // 0x00150FD0 (shared body)
	virtual DWORD __stdcall EndWrite();                                           // 0x0014D080 (shared body)
	virtual HRESULT __stdcall AppendVector(const DWORD * vector);                     // 0x001504B0 (shared body)
	virtual HRESULT __stdcall WriteVertices(const void * source, UINT rows, int stride);   // 0x0015C040
	virtual void __stdcall DrawStrip(UINT vertexCount);                                // 0x0015BCD0
	virtual void __stdcall DrawList(UINT vertexCount);                                // 0x0015BD60

	inline CQuadDrawBuffer();
	inline ~CQuadDrawBuffer();
	inline void Delete_MAYBE(); // never called; places the deleting destructor
};

// The base of the vector buffers (vtable 0x001E1598, 0x1C bytes, reference count at +0x18): a
// vertex buffer of `count` 16-byte vectors that BeginAppend locks and AppendVector appends to.
// Derived: 0x001E15C0 and 0x001E15E8 (interface ids 0x001E1708 and 0x001E16F8).
struct CVectorBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00157F00 (shared body)
	virtual ULONG __stdcall AddRef();                                                 // 0x00158EE0
	virtual ULONG __stdcall Release();                                                // 0x0014D080 (shared body)
	virtual HRESULT __stdcall BeginAppend();                                         // 0x00158D70
	virtual UINT __stdcall EndAppend();                                            // 0x00158D90
	virtual HRESULT __stdcall AppendVector(const DWORD * vector);                     // 0x00158DB0
	virtual HRESULT __stdcall WriteVectors(const void * source, UINT rows, int stride);   // 0x00158E30
	virtual void __stdcall Clear();                                            // 0x00158E80
	virtual void __stdcall SetScale(float scale);                                 // 0x00158ED0
	virtual void __stdcall DrawPoints(UINT vectorCount);                                    // 0x00157F20

	inline CVectorBuffer();
	inline ~CVectorBuffer();                                 // 0x00158EF0
	HRESULT __stdcall CreateVectors(UINT count, DWORD flags);                          // 0x00158CB0
	void __stdcall Destroy();                                                    // 0x0015C190

	CVertexBuffer * buffer;                 // 0x04
	UINT count;                                      // 0x08
	float scale;                                     // 0x0C
	DwordVector4 * cursor;                            // 0x10, the locked memory, advanced by AppendVector
	UINT used;                                       // 0x14
	ULONG refCnt;                                    // 0x18
};
HRESULT __stdcall InitVectorBuffer(CVectorBuffer * self, UINT count, DWORD flags);         // 0x0015C160
struct CPointVectorBuffer : CVectorBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015C120
	virtual ULONG __stdcall Release();                                                // 0x00159050
	virtual void __stdcall DrawPoints(UINT vectorCount);                                // 0x0015C0C0

	inline CPointVectorBuffer();
	inline ~CPointVectorBuffer();
	inline void Delete_MAYBE(); // never called; places the deleting destructor
};
struct CPointSpriteVectorBuffer : CVectorBuffer {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x0015C240
	virtual ULONG __stdcall Release();                                                // 0x00159050 (folded)
	virtual void __stdcall DrawPoints(UINT vectorCount);                                // 0x0015C1C0

	inline CPointSpriteVectorBuffer();
	inline ~CPointSpriteVectorBuffer();
	inline void Delete_MAYBE(); // never called; places the deleting destructor
};

// VirtualProtect (0x00145A99), not in the headers.

// The IIDs of the two classes below.
extern const IID g_iidCQuadBuffer;     // CQuadBuffer
extern const IID g_iidCBufferEntryList;     // CBufferEntryList

// What the quad buffers CQuadBuffer are handed for one quad (0x20 bytes, read by BuildQuadVertices):
// a position, the rotation as an angle index into the table g_sinCosTable, the colour, the index of
// the block of the memory copy that the quad is built from (0x60 bytes each) and its scale.
struct QuadDesc {
	float x;                                         // 0x00
	float y;                                         // 0x04
	float z;                                         // 0x08
	DWORD angle;                                     // 0x0C, zero: no rotation; (angle >> 1) & 0x7FF8 is the byte offset of a (sin, cos) pair in g_sinCosTable
	DWORD color;                                     // 0x10
	UINT block;                                      // 0x14
	float scaleX;                                    // 0x18
	float scaleY;                                    // 0x1C
};
// BuildQuadVertices (SSE, naked): builds the four vertices (0x18 bytes) of a quad at `dest` from block
// desc->block of `memory` (the model matrix of g_currentMatrixSlot applied to the position, the offsets
// scaled and rotated).
void __fastcall BuildQuadVertices(DWORD * dest, const QuadDesc * desc, const BYTE * memory);   // 0x0015C280

#include "CQuadBuffer.hpp"
HRESULT __stdcall CreateBuffers(CQuadBuffer * self, DWORD count, UINT blocks, DWORD flags);   // 0x001591C0
void __stdcall FreeBuffers(CQuadBuffer * self);                                            // 0x001592D0

#include "CBufferEntryList.hpp"
HRESULT __stdcall AllocEntries(CBufferEntryList * self, UINT count, DWORD unused);              // 0x00159BB0
void __stdcall FreeEntries(CBufferEntryList * self);                                            // 0x00159C20

// Hand written SSE helpers of the slots 0x0015CE20-0x0015D1C0 (cdecl, nothing kept in registers):
// `count` vertices of `stride` bytes. The first four transform the position (and the direction
// vectors at +0xC) of each vertex by the 0x40 byte matrix its bone index (the low byte of the word
// at +0xC or +0x10, the second index in bits 8-15) selects from `matrices`, and blend the two
// by the weight; the last three interpolate two vertex arrays by `t` (the second normalises the
// direction at `directionOffset`).
void SkinVertices(float * dest, const float * source, const float * matrices, UINT count, int stride);   // 0x0015CBF0
void SkinPositions(float * dest, const float * source, const float * matrices, UINT count, int stride);   // 0x0015CD40
void TransformVerticesByBone(float * dest, const float * source, const float * matrices, UINT count, int stride);   // 0x0015CEC0
void TransformPositionsByBone(float * dest, const float * source, const float * matrices, UINT count, int stride);   // 0x0015CF80
void InterpolatePositions(float * dest, const float * from, const float * to, UINT count, int stride, float t);   // 0x0015D0A0
void InterpolateVertices(float * dest, const float * from, const float * to, UINT count, int stride, float t, int directionOffset);   // 0x0015D100
HRESULT __fastcall IsLayoutSupported(DWORD flags);                                                // 0x0015D3F0 (the vertex layout flags in ecx)

HRESULT __stdcall WriteBlendedVertices(CBufferEntryList * self, float * dest, DWORD destFlags, const MeshDescription * mesh, DWORD color, float t);   // 0x0015D450
HRESULT __stdcall ConvertMeshVertices(CBufferEntryList * self, DWORD * dest, DWORD destFlags, const MeshDescription * mesh, DWORD flags);   // 0x0015DCE0
HRESULT __stdcall WriteSmoothNormals(void * unused, CVertexBuffer * buffer, DWORD format, const MeshDescription * mesh);   // 0x0015EB70

// Helpers of this part
ULONG ChangeProtection(LPVOID address, SIZE_T size, DWORD protect);                              // 0x00159140 (cdecl), returns the old protection
HRESULT __stdcall SetGraphicsObject(void * node, CMGameGL * graphics, CDrawFactory * com);         // 0x00159F80
void __fastcall CopyGlyphColours(float * dest, const BYTE * indices, const float * table, int stride);   // 0x0015A170 (SSE, naked)
// The set-up and shut-down steps of the CDrawFactory object that lie in the next range, and the
// folded empty function the original calls for the others.
HRESULT __stdcall InitShadowLight(CDrawFactory * self);                                           // 0x0015AA70
HRESULT __stdcall InitDrawPart2_MAYBE(CDrawFactory * self);   // empty in this build: CMGameGL::return0, folded
HRESULT __stdcall InitDrawPart4_MAYBE(CDrawFactory * self);   // empty in this build: CMGameGL::return0, folded
HRESULT __stdcall InitDrawPart5_MAYBE(CDrawFactory * self);   // empty in this build: CMGameGL::return0, folded
HRESULT __stdcall InitDrawPart6_MAYBE(CDrawFactory * self);   // empty in this build: CMGameGL::return0, folded
HRESULT __stdcall InitDrawPart7_MAYBE(CDrawFactory * self);   // empty in this build: CMGameGL::return0, folded
HRESULT __stdcall InitDrawPart8_MAYBE(CDrawFactory * self);   // empty in this build: CMGameGL::return0, folded
void __stdcall ReleaseDrawPart2_MAYBE(CDrawFactory * self);   // empty in this build: folded with CActBase::DrawListDefault
void __stdcall ReleaseDrawPart4_MAYBE(CDrawFactory * self);   // empty in this build: folded with CActBase::DrawListDefault
void __stdcall ReleaseDrawPart5_MAYBE(CDrawFactory * self);   // empty in this build: folded with CActBase::DrawListDefault
void __stdcall ReleaseDrawPart6_MAYBE(CDrawFactory * self);   // empty in this build: folded with CActBase::DrawListDefault
void __stdcall ReleaseDrawPart7_MAYBE(CDrawFactory * self);   // empty in this build: folded with CActBase::DrawListDefault
void __stdcall ReleaseDrawPart8_MAYBE(CDrawFactory * self);   // empty in this build: folded with CActBase::DrawListDefault
void __stdcall ReleaseShadowShader(CDrawFactory * self);                                              // 0x0015AAB0
HRESULT CreateShadowVolumeShader(CMGameGL * graphics);                                                    // 0x0015AE80 (cdecl)
void ReleaseShadowVolumeShader();                                                                         // 0x0015AFF0

// The shadow volume code (the lists of vtable 0x001E1498 and 0x001E14B8): the light vector (a
// 16 byte aligned vector inside g_lightVectorStorage, set by InitShadowLight and SetLightVector) and the
// object that g_shadowVolumeShader holds (made by CreateShadowVolumeShader with a table of a header word and ten instructions of
// four words).
extern float * g_lightVector;
extern float g_lightVectorStorage[8];
#include "CVertexShader.hpp"
extern CVertexShader * g_shadowVolumeShader;
// The constants CShapeList::DrawShadowVolume hands to the shader object: the second float is the scale of the
// drawn list entry. Aligned, which gives that function its frame pointer.
extern __declspec(align(32)) float g_shadowScaleConstant[4];

// An entry of the list of vtable 0x001E14B8 (0x10 bytes, free while the vertex buffer is NULL).
struct ShapeEntry {
	CVertexBuffer * buffer;                 // 0x00
	DWORD primitiveKind;                                  // 0x04, the mesh's last field; bit 0 selects the draw call
	float lastScale;                                  // 0x08, the scale of the last draw
	DWORD unused_0x0C;                                  // 0x0C
};

// Hand written SSE helpers of the shadow volume code and the quad lists (register conventions)
void __fastcall BuildQuads(float * dest, const float * source, float u, float v, int count, float du);   // 0x0015A3A0
void __fastcall BuildCornerQuads(float * dest, const float * source, float u, float v, int count, float du);   // 0x0015A430
void __fastcall BuildTriangleQuads(float * dest, const float * source, float u, float v, int count, float du);   // 0x0015A4D0
void __fastcall BuildQuad(float * dest, const float * source, float u, float v);                         // 0x0015A6A0
void __fastcall BuildCornerQuad(float * dest, const float * source, float u, float v);                         // 0x0015A720
void __fastcall BuildTriangle(float * dest, const float * source, float u, float v);                         // 0x0015A7B0
void __fastcall BuildTriangleQuad(float * dest, const float * source, float u, float v);                         // 0x0015A810
void __fastcall ExtrudeVertices(float * dest, const float * source, int stride);                               // 0x0015AAC0
void __fastcall MarkFacingTriangles(ShadowTriangle * triangles, UINT count);                                   // 0x0015AAF0
void __fastcall SetLightVector(const float * vector, const float * matrix, float length);                     // 0x0015AC40
// The vertex builders of the draw buffers COutlineDrawBuffer and CQuadDrawBuffer (hand written SSE, cdecl,
// no registers kept): a quad outline of `count` rows (from the 16 byte vectors `source`, `stride`
// bytes apart) of 0x30 bytes each; `table` holds the current state (two vectors), `scale` the
// half width. The first four write the single entries of AppendVector (selector: 0 or 1).
void WriteOutlineSegment(float * dest, const float * source, UINT selector, const float * table, float scale);   // 0x0015B770
void WriteOutlineSegmentSwapped(float * dest, const float * source, UINT selector, const float * table, float scale);   // 0x0015B7C0
void WriteOutlineSegmentAdvance(float * dest, const float * source, UINT selector, const float * table, float scale);   // 0x0015B810
void WriteOutlineSegmentAdvanceSwapped(float * dest, const float * source, UINT selector, const float * table, float scale);   // 0x0015B860
void WriteOutlineSegments(float * dest, const float * source, UINT count, int stride, const float * table, float scale);   // 0x0015B9E0
void WriteOutlineSegmentsSwapped(float * dest, const float * source, UINT count, int stride, const float * table, float scale);   // 0x0015BA70
void WriteOutlineSegmentsAdvance(float * dest, const float * source, UINT count, int stride, const float * table, float scale);   // 0x0015BB00
void WriteOutlineSegmentsAdvanceSwapped(float * dest, const float * source, UINT count, int stride, const float * table, float scale);   // 0x0015BB90
void WriteOutlineEdges(float * dest, const float * source, UINT count, int stride, const float * table, float scale);   // 0x0015BE30
void WriteOutlineEdgesAdvance(float * dest, const float * source, UINT count, int stride, const float * table, float scale);   // 0x0015BF30
// The constants those builders read (in the original each has its own copy in .rdata after
// CDrawFactory::iid): half sizes 0.5f and the mask of the sign bit.
extern const float g_halfWriteOutlineSegment;
extern const float g_halfWriteOutlineSegmentSwapped;
extern const float g_halfWriteOutlineSegmentAdvance;
extern const float g_halfWriteOutlineSegmentAdvanceSwapped;
extern const float g_halfWriteOutlineSegments;
extern const float g_halfWriteOutlineSegmentsSwapped;
extern const float g_halfWriteOutlineSegmentsAdvance;
extern const float g_halfWriteOutlineSegmentsAdvanceSwapped;
extern const DWORD g_absMaskWriteOutlineEdges;
extern const float g_halfWriteOutlineEdges;
extern const DWORD g_absMaskWriteOutlineEdgesAdvance;
extern const float g_halfWriteOutlineEdgesAdvance;

#endif
