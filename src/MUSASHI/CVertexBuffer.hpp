/* JSRF Decompilation: MUSASHI/CVertexBuffer.hpp
The vertex and index buffer objects of the graphics object (MGameGL.cpp, GraphicsInitialize): CMGameGL makes them
(CreateBuffers) and MUSASHI's drawing objects and the game's models lock and draw them. */

#ifndef CVERTEXBUFFER_HPP
#define CVERTEXBUFFER_HPP

#include <xtl.h>
#include <stddef.h>
#include "SGraphicsPerformanceCounters.hpp"
#include "CMGameGL.hpp"
#include "VertexFormat.hpp"

extern SGraphicsPerformanceCounters * g_perfCounters;   // set to the graphics object's counters by the constructors of the buffer classes

// Vertex/index buffer objects. Vtable 0x001E10E8 (26 slots): the base of the two helper classes,
// the reference count at 0x20, the buffers at 0x04 and 0x08. The virtual methods are declared in
// slot order (the compiler emits the vtable); slots 3-25 are the shared slots of the next object
// (GraphicsInitialize). The slots 2, 5 and 7 hold the stub 0x0014D080 (CMGameGL::return0), defined
// in MGameGL.cpp with that body: Release of the base, and the two unlocks.
struct CBufferBase : VertexFormat {
	D3DVertexBuffer * vertexBuffer; // 0x04
	D3DIndexBuffer * indexBuffer;   // 0x08
	DWORD        vertexFormat;      // 0x0C
	DWORD        vertexSize;        // 0x10, the bytes of one vertex
	UINT         vertexCount;       // 0x14
	UINT         indexCount;        // 0x18
	UINT         triangleCount;     // 0x1C, indexCount / 3
	ULONG        refCount;      // 0x20
	bool         packed;        // not of the original: the vertices are the renderer's (Renderer.hpp)
	bool         packedIndices; // and so are the indices

	CBufferBase() : vertexBuffer(NULL), indexBuffer(NULL), vertexFormat(0), vertexSize(0), vertexCount(0),
		indexCount(0), triangleCount(0), refCount(0), packed(false), packedIndices(false) {}
	~CBufferBase() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor
	void Pack(bool strip);   // not of the original: of a buffer that is only drawn from here on
	void Unpack();           // for one that is locked after all
	void DrawIndices(D3DPRIMITIVETYPE type, UINT count, UINT first);
	void CallDestructor();                                                       // 0x0014D4B0
	void ReleaseBuffers();                                                       // 0x0014D5F0

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x00 0x0014D490
	virtual ULONG   __stdcall AddRef();                                         // 0x04 0x0014D4A0
	virtual ULONG   __stdcall Release();                                        // 0x08 0x0014D080 (shared body)
	virtual DWORD   __stdcall GetBufferProperty(UINT query);                         // 0x0C 0x00155E50
	virtual HRESULT __stdcall LockVertices(BYTE * * data, DWORD flags);         // 0x10 0x00155E30, locks the vertices
	virtual HRESULT __stdcall UnlockVertices();                                       // 0x14 0x0014D080 (shared body), the unlock
	virtual HRESULT __stdcall GetIndexData(WORD * * data, DWORD unused);        // 0x18 0x00156030, locks the indices
	virtual HRESULT __stdcall UnlockIndices();                                       // 0x1C 0x0014D080 (shared body)
	virtual HRESULT __stdcall SetStreamSource(UINT stream);                        // 0x20 0x00155B20
	virtual HRESULT __stdcall SelectVertexShader();                                   // 0x24 0x00155B40
	virtual HRESULT __stdcall DrawBufferStrip();                                   // 0x28 0x00155B80
	virtual HRESULT __stdcall DrawBufferTriangles();                                   // 0x2C 0x00155BC0
	virtual HRESULT __stdcall DrawBufferIndexedTriangles();                                   // 0x30 0x00155EF0
	virtual HRESULT __stdcall DrawTriangleStrip(UINT triangles);                     // 0x34 0x00155C00
	virtual HRESULT __stdcall DrawTriangleList(UINT triangles);                     // 0x38 0x00155C30
	virtual HRESULT __stdcall DrawIndexedTriangleList(UINT triangles, UINT firstIndex);    // 0x3C 0x00155F40
	virtual HRESULT __stdcall DrawBufferLineStrip();                                   // 0x40 0x00155CE0
	virtual HRESULT __stdcall DrawBufferLines();                                   // 0x44 0x00155D20
	virtual HRESULT __stdcall DrawBufferPoints();                                   // 0x48 0x00155D60
	virtual HRESULT __stdcall DrawLineStrip(UINT lines);                         // 0x4C 0x00155DA0
	virtual HRESULT __stdcall DrawLineList(UINT lines);                         // 0x50 0x00155DD0
	virtual HRESULT __stdcall DrawPointList(UINT points);                        // 0x54 0x00155E00
	virtual HRESULT __stdcall DrawBufferIndexedStrip();                                   // 0x58 0x00155F90
	virtual HRESULT __stdcall DrawIndexedTriangleStrip(UINT triangles, UINT firstIndex);    // 0x5C 0x00155FE0
	virtual HRESULT __stdcall DrawBufferQuads();                                   // 0x60 0x00155C70
	virtual HRESULT __stdcall DrawQuadList(UINT quads);                         // 0x64 0x00155CB0
};

// Vtable 0x001E1150: QueryInterface 0x0014D410, Release 0x0014D770. Creates the buffers on the
// device.
struct CVertexBuffer : CBufferBase {
	CVertexBuffer(CMGameGL * graphics) {
		if (graphics != NULL) {
			g_perfCounters = &graphics->perfCounters;
		}
	}
	~CVertexBuffer() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x0014D410
	virtual ULONG   __stdcall Release();                                        // 0x0014D770
	HRESULT CreateBuffers(DWORD format, UINT vertexCount, UINT indexCount, DWORD flags);   // 0x0014D4C0
};

#endif
