/* JSRF Decompilation: MUSASHI/MGameGL.cpp
MUSASHI's graphics object CMGameGL, the COM style wrapper over the Direct3D 8 device, and its
helper objects. Object 0x0014CDB0-0x00152DDF:
- 0x0014CDB0 the constructor, the IUnknown methods and the first slots of the vtable
  (0x001E0F00): clear, swap, the texture targets and the user pointer draw calls;
- 0x0014D410 the vertex/index buffer classes (vtables 0x001E10E8, 0x001E1150, 0x001E11B8);
- 0x0014D9B0 the vertex shader object (0x001E1220) and its shader constants;
- 0x0014E4F0 the texture size, swizzle and upload helpers and the texture loader;
- 0x0014FA40 the lights, the texture stage, render state and material slots;
- 0x00150D90 the state presets, the bitmap font CMGameGLFont (0x001E1248), the gamma ramp
  object GraphicsCOMChild (0x001E1270), the surface object (0x001E1290);
- 0x00152810 the texture and back buffer surfaces (0x001E12B8, 0x001E12D8) and the creator of
  the surfaces.
The light object (0x001E12F8), the pixel shader object (0x001E1328) and the slots up to getTransform
are DeviceLights's: the order the compiler emits this object in ends at 0x00152DE0, and their
vtables follow this object's in .rdata.

Evidence for the start. MMath ends with Hypot (0x0014CDAA) and the constructor
0x0014CDB0 is the first function to store the vtable 0x001E0F00; the constants of MMath end at
0x001E0EC4 and the vtable follows at 0x001E0F00 (the three float constants between belong to
other objects). The vtables of the helper objects follow CMGameGL's in .rdata (0x001E10E8-
0x001E12F7); their interface ids (0x001E1340-0x001E13E0) lie behind DeviceLights's vtables, so they
are defined in GraphicsInitialize.
The .data of the object starts at 0x0022E608 (see g_minusOne_MAYBE).
Evidence for the end: the order the compiler emits this object in ends at 0x00152DE0, and
the vtables of the light and pixel shader objects that follow lie behind this object's in .rdata. The calls
into 0x00154360-0x001564A0 are forward calls (callees are emitted before their callers), so DeviceLights,
which continues to getTransform (0x001542A0-0x00154355), ends before 0x00154360.

This was written in five pieces (0x0014CDB0, 0x0014D410, 0x0014D770, 0x0014F1E0,
0x00150D90) and merged into one unit: the static functions with custom register conventions
(0x0014E4F0, 0x0014E580, ...) only take their conventions when their callers are compiled
with them.

Compiled with the default flags (/GX). Evidence: `new` of a class with an inline constructor
tests the result of operator new a second time after the constructor (CreateBuffers,
WrapBuffers, CreateFont), which only /GX produces. The constructor of CMGameGL is declared
throw(): MGameGLCreate has no unwind frame around `new CMGameGL`, which /GX would give a
constructor that may throw.
*/

#include "fold_MGameGL.h"
#include "MGameGL.hpp"

#include "CSurface.hpp"

// An image surface of the device (CreateImageSurface)
struct CImageSurface : CSurfaceBase {
	CImageSurface();
	~CImageSurface();

	virtual ULONG   __stdcall Release();                                                          // 0x00152AE0
	virtual HRESULT __stdcall Lock(void * * bits, int * pitch, DWORD flags);                  // 0x00152740
	virtual void    __stdcall Unlock();                                                         // 0x00011C80 (the empty body of one argument)
	virtual HRESULT __stdcall CopyTo(CSurface * dest, POINT * destPoint, RECT * srcRect);   // 0x00152780
	virtual HRESULT __stdcall Fill(DWORD value);                                              // 0x001525D0
};

// A texture of the texture array, locked through a linear copy (surface) when its format is
// swizzled
struct CTextureSurface : CSurfaceBase {
	D3DTexture * texture;       // 0x18
	int          textureIndex;  // 0x1C
	UINT         bpp;           // 0x20, bytes per texel (2 or 4)
	void *       lockedBits;      // the bits of the texture while it is locked

	CTextureSurface();
	~CTextureSurface();

	virtual ULONG   __stdcall Release();                                                          // 0x00152B30
	virtual HRESULT __stdcall Lock(void * * bits, int * pitch, DWORD flags);                  // 0x00152960
	virtual void    __stdcall Unlock();                                                         // 0x00152A00
	virtual HRESULT __stdcall Fill(DWORD value);                                              // 0x00152630
	HRESULT ViewTexture(UINT index);                                                             // 0x00152810
};

// The back buffer of the device
struct CBackBuffer : CSurfaceBase {
	CBackBuffer();
	~CBackBuffer();

	virtual ULONG   __stdcall Release();                                                          // 0x00152B60
	virtual HRESULT __stdcall Lock(void * * bits, int * pitch, DWORD flags);                  // 0x001526D0 (the same body)
	virtual void    __stdcall Unlock();                                                         // 0x00011C80 (the empty body of one argument)
	virtual HRESULT __stdcall Fill(DWORD value);                                              // 0x001504B0 (the same body)
	HRESULT ViewBackBuffer();                                                                       // 0x00152A60
};

// Address: 0x0014CDB0
// Status: matching
// The scheduler places the stores: written in this order (the five globals cleared through ebx
// first, then the format table and g_caps, then the material slots), the compiler emits the
// format table's five dwords around the push of edi, the rep stosd over g_caps, the ebx
// stores and only then the table's last word (from ax). With the table cleared first, the word
// follows the rep stosd directly. The array at 0xA8 is cleared with memset (a loop gives the
// same rep stosd but loads the destination before the zero).
// Declared throw(): see the unit header (MGameGLCreate).
CMGameGL::CMGameGL() throw() {
	g_gameGL = 0;
	g_direct3D = 0;
	g_device = 0;
	g_someTextureArray = 0;
	g_lenOfSomeTextureArray = 0;
	memset(g_textureFormatSupported, 0, sizeof g_textureFormatSupported);
	memset(&g_caps, 0, sizeof g_caps);
	g_materialSlots = 0;
	g_materialSlotCount = 0;
	memset(&this->perfCounters, 0, 32);   // the counters, the cumulative count and the frequency
	LARGE_INTEGER freqInt;
	QueryPerformanceFrequency(&freqInt);
	this->perfFreq = (float)freqInt.u.LowPart;
	this->backBufferFormat = 0xFFFFFFFF;
	this->depthStencilFormat = 0xFFFFFFFF;
	this->textureArrayIndex = -1;
	this->someRenderTarget = 0;
	this->someZStencil = 0;
	this->window = 0;
	this->viewportWidth = 0;
	this->viewportHeight = 0;
	this->nearZ = 0.5f;
	this->farZ = 500.0f;
	this->fieldOfView = 0x4000;
	this->depthBias = 0.0f;
	this->focalLength = 0.0f;
	this->halfFovTangent = 0.0f;
	this->depthScale = 0.0f;
	this->inverseFarZ = 0.0f;
	this->pixelAspect = 1.0f;
	this->m_lplpMMatrixCurrentMatrix = 0;
	this->vertexStride = 0;
	SetRect(&this->viewportCorners, 0, 0, 0, 0);
	this->includeStencilForClearing = 0;
	this->pointSizeSupported = 0;
	this->vertexShadersSupported = 0;
	this->pixelShadersSupported = 0;
	this->indexedVertexBlendSupported = 0;
	this->bumpMapSupported = 0;
	this->volumeTextureSupported = 0;
	this->projectedTextureSupported = 0;
	this->tableFogSupported = 0;
	this->maxStreams = 1;
	memset(&this->savedParams, 0, sizeof this->savedParams);
	this->refCnt = 0;
}



// Address: 0x0014CF00
// Status: matching
ULONG __stdcall CMGameGL::AddRef() {
	return ++this->refCnt;
}

// 16-byte comparison of two interface ids (the compiler expands it to repe cmpsd)
static inline BOOL SameIID(const IID * a, const IID * b) {
	return memcmp(a, b, sizeof(IID)) == 0;
}

// Address: 0x0014CF20
// Status: matching
HRESULT __stdcall CMGameGL::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &CMGameGL::iid) || SameIID(riid, &IID_IUnknown)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0014CF80
// Status: matching
ULONG __stdcall CMGameGL::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->ReleaseDevice();
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x0014CFB0
// Status: matching
// Creates the graphics object and returns its CMGameGL interface through *out.
HRESULT __stdcall MGameGLCreate(CMGameGL * * out) {
	CMGameGL * gameGL = new CMGameGL;
	if (gameGL != 0) {
		HRESULT res = gameGL->QueryInterface(&CMGameGL::iid, (void * *)out);
		if (res >= 0) {
			return 0;
		}
		delete gameGL;
		*out = 0;
		return res;
	}
	*out = 0;
	return E_OUTOFMEMORY;
}

// Address: 0x0014D020
// Status: matching
void __stdcall CMGameGL::setClearColour(D3DCOLOR colour) {
	g_clearColour = colour;
}

// Address: 0x0014D030
// Status: matching
// flags -1 asks for the default: colour and depth (0xF1), plus the stencil if the object has one.
HRESULT __stdcall CMGameGL::clear(DWORD flags) {
	if (flags == 0xFFFFFFFF) {
		flags = 0xF1;
		if (this->includeStencilForClearing != 0) {
			flags = 0xF3;
		}
	}
	g_currentShader_MAYBE = 0;
	D3DDevice_Clear(0, 0, flags, g_clearColour, 1.0f, 0);
	return 0;
}

// Address: 0x0014D080
// Status: matching
// The slots 0xB0 and 0xB4 (stubs).
HRESULT __stdcall CMGameGL::return0() {
	return 0;
}

// Address: 0x0014D090
// Status: matching
HRESULT __stdcall CMGameGL::swapDefault() {
	this->calculatePerformance();
	unsetTexture(this);
	g_currentShader_MAYBE = 0;
	D3DDevice_Swap(0);
	this->resetPerfCounters();
	return 0;
}

// Address: 0x0014D0D0
// Status: matching
void __stdcall CMGameGL::swapFinish() {
	D3DDevice_Swap(4);
	this->resetPerfCounters();
}

// Address: 0x0014D0F0
// Status: matching
HRESULT __stdcall CMGameGL::getTextureArrayIndex(int * out) {
	if (out != 0) {
		*out = this->textureArrayIndex;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x0014D110
// Status: matching
// Swaps with a flip of the back buffers and reports the size and the format class of the one
// shown. The compiler homes frontBuf in the stack slot of this (which lives in edi); a
// separate local copy of the pointer gave an extra `mov ecx, [esp+4]` in the prologue.
HRESULT __stdcall CMGameGL::SwapBuffers(UINT * out, DWORD unused) {
	this->calculatePerformance();
	unsetTexture(this);
	g_currentShader_MAYBE = 0;
	D3DSurface * frontBuf = 0;
	D3DDevice_GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &frontBuf);
	if (frontBuf != 0) {
		D3DResource_Release((D3DResource *)frontBuf);
		D3DDevice_Swap(2);
		D3DSurface * backBuf = 0;
		D3DDevice_GetBackBuffer(-1, D3DBACKBUFFER_TYPE_MONO, &backBuf);
		if (backBuf != 0) {
			D3DResource_Release((D3DResource *)backBuf);
			if (out != 0) {
				D3DSURFACE_DESC desc;
				D3DSurface_GetDesc(frontBuf, &desc);
				out[0] = desc.Width;
				out[1] = desc.Height;
				out[2] = this->IndexFromFormat(desc.Format);
			}
			return 0;
		}
		D3DDevice_Swap(4);
	} else {
		D3DDevice_Swap(0);
	}
	this->resetPerfCounters();
	return E_FAIL;
}

// Address: 0x0014D1E0
// Status: matching
// Selects the vertex shader (or fixed function format) of the draw calls below and remembers
// the vertex stride.
HRESULT __stdcall CMGameGL::SetVertexShader(DWORD shader, DWORD stride) {
	this->vertexStride = stride;
	g_currentShader_MAYBE = shader;
	D3DDevice_SetVertexShader(shader);
	return 0;
}

// The unlock of the buffer base: folded into the stub 0x0014D080.
HRESULT __stdcall CBufferBase::UnlockVertices() {
	return 0;
}

// The draw calls below count the primitives and the calls in the frame counters.

// Address: 0x0014D200
// Status: matching
HRESULT __stdcall CMGameGL::DrawTriangleStrip(PVOID vertices, UINT vertexCount) {
	UINT triangles = vertexCount - 2;
	this->perfCounters.frameTriangleCnt += triangles;
	this->perfCounters.drawCallCount++;
	D3DDevice_DrawVerticesUP(D3DPT_TRIANGLESTRIP, triangles + 2, vertices, this->vertexStride);
	return 0;
}

// Address: 0x0014D230
// Status: matching
HRESULT __stdcall CMGameGL::DrawTriangleList(PVOID vertices, UINT vertexCount) {
	UINT triangles = vertexCount / 3;
	this->perfCounters.frameTriangleCnt += triangles;
	this->perfCounters.drawCallCount++;
	D3DDevice_DrawVerticesUP(D3DPT_TRIANGLELIST, triangles * 3, vertices, this->vertexStride);
	return 0;
}

// Address: 0x0014D270
// Status: matching
HRESULT __stdcall CMGameGL::DrawIndexedTriangleList(PVOID vertices, DWORD unused, PVOID indices, UINT indexCount) {
	UINT triangles = indexCount / 3;
	this->perfCounters.frameTriangleCnt += triangles;
	this->perfCounters.drawCallCount++;
	D3DDevice_DrawIndexedVerticesUP(D3DPT_TRIANGLELIST, triangles * 3, indices, vertices, this->vertexStride);
	return 0;
}

// Address: 0x0014D2B0
// Status: matching
HRESULT __stdcall CMGameGL::DrawLineStrip(PVOID vertices, UINT vertexCount) {
	UINT lines = vertexCount - 1;
	this->perfCounters.frameTriangleCnt += lines;
	this->perfCounters.drawCallCount++;
	D3DDevice_DrawVerticesUP(D3DPT_LINESTRIP, lines + 1, vertices, this->vertexStride);
	return 0;
}

// Address: 0x0014D2E0
// Status: matching
HRESULT __stdcall CMGameGL::DrawLineList(PVOID vertices, UINT vertexCount) {
	UINT lines = vertexCount >> 1;
	this->perfCounters.frameTriangleCnt += lines;
	this->perfCounters.drawCallCount++;
	D3DDevice_DrawVerticesUP(D3DPT_LINELIST, lines * 2, vertices, this->vertexStride);
	return 0;
}

// Address: 0x0014D310
// Status: matching
HRESULT __stdcall CMGameGL::DrawPoints(PVOID vertices, UINT vertexCount) {
	this->perfCounters.frameTriangleCnt += vertexCount;
	this->perfCounters.drawCallCount++;
	D3DDevice_DrawVerticesUP(D3DPT_POINTLIST, vertexCount, vertices, this->vertexStride);
	return 0;
}

// Address: 0x0014D340
// Status: matching
// Draws into a texture of the array (index) or back into the screen buffers (-1), and resets
// the viewport rectangle to the size of the target.
HRESULT __stdcall CMGameGL::setRenderTargetFromArray(int index) {
	HRESULT res = 0;
	if (index == -1) {
		D3DDevice_SetRenderTarget(this->someRenderTarget, this->someZStencil);
		this->textureArrayIndex = -1;
		SetRect(&this->viewportCorners, 0, 0, this->viewportWidth, this->viewportHeight);
	} else if ((UINT)index < g_lenOfSomeTextureArray) {
		D3DSurface * surface = 0;
		D3DTexture_GetSurfaceLevel(g_someTextureArray[index], 0, &surface);
		D3DSURFACE_DESC desc;
		D3DSurface_GetDesc(surface, &desc);
		D3DSurface * zStencil = g_someStencilArray[index];
		if (zStencil == 0) {
			zStencil = this->someZStencil;
		}
		D3DDevice_SetRenderTarget(surface, zStencil);
		D3DResource_Release((D3DResource *)surface);
		this->textureArrayIndex = index;
		SetRect(&this->viewportCorners, 0, 0, desc.Width, desc.Height);
	} else {
		res = 0x80070057;
	}
	return res;
}

// Address: 0x0014D410
// Status: matching
HRESULT __stdcall CVertexBuffer::QueryInterface(IID * riid, void * * ppvObject) {
	if (memcmp(riid, &g_iidVertexBuffer, sizeof(IID)) == 0) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0014D450
// Status: matching
HRESULT __stdcall CWrappedBuffer::QueryInterface(IID * riid, void * * ppvObject) {
	if (memcmp(riid, &g_iidWrappedBuffer, sizeof(IID)) == 0) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x0014D490
// Status: matching
// Slot 0 of the base class: no interface.
HRESULT __stdcall CBufferBase::QueryInterface(IID * riid, void * * ppvObject) {
	return 0x80004002;
}

// Address: 0x0014D4A0
// Status: matching
ULONG __stdcall CBufferBase::AddRef() {
	return ++this->refCount;
}

// Address: 0x0014D4B0
// Status: matching
// An out of line copy of the destructor of the base class (it stores the base vtable), called by
// the Release slots with the object in ecx. The failure paths of CreateBuffers and WrapBuffers
// inline the same destructor, so it is not the declared (inline) destructor itself.
void CBufferBase::CallDestructor() {
	this->~CBufferBase();
}

// Layout: stand-in (d3d8.h's D3DDevice::CreateVertexBuffer and CreateIndexBuffer, with its two texture releases
// below, are listed at the top of a unit; with their copies there the linker's sort of identical functions keeps
// other twins than the image's. The image's list has copies of the same four bodies here and ahead of
// freeFromSomeTextureArray.)
inline HRESULT __stdcall MCreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, D3DVertexBuffer * * ppVertexBuffer) {
	return D3DDevice_CreateVertexBuffer(Length, Usage, FVF, Pool, ppVertexBuffer);
}
inline HRESULT __stdcall MCreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, D3DIndexBuffer * * ppIndexBuffer) {
	return D3DDevice_CreateIndexBuffer(Length, Usage, Format, Pool, ppIndexBuffer);
}

// Address: 0x0014D4C0
// Status: matching
// Quality: stand-in (the usage is built in one variable and copied to a second only for the registers)
// The guard on the counts wraps the body with the failure return last: the original jumps to
// that return at the end after the pushes. The usage is built in one variable (flagsUsage, eax)
// and copied into the one the buffers use (usage, ebx), which gives the original's mov ebx, eax
// and puts the result in edi. The buffers are created through inline wrappers, as d3d8.h's
// device methods are; calling D3DDevice_CreateVertexBuffer directly rotates the scratch registers after the call
// by one (vertexBuffer in edx instead of eax).
// Creates the vertex buffer (vertexCount vertices of the format) and the index buffer
// (indexCount 16-bit indices) on the device and registers the object. Bit 0 of flags asks for
// write-only buffers (0x200), bit 3 for 0x40; a format with its low bits 4 clears the usage.
HRESULT CVertexBuffer::CreateBuffers(DWORD format, UINT vertexCount, UINT indexCount, DWORD flags) {
	if ((vertexCount | indexCount) != 0) {
		DWORD flagsUsage = indexCount != 0 ? 8 : 0;
		if ((flags & 1) != 0) {
			flagsUsage |= 0x200;
		}
		if ((flags & 8) != 0) {
			flagsUsage |= 0x40;
		}
		DWORD usage = flagsUsage;
		HRESULT res = 0x80004005;
		if (vertexCount != 0) {
			this->vertexFormat = format;
			this->vertexSize = this->GetVertexSize(format);
			if ((format & 0xE) == 4) {
				usage = 0;
			}
			D3DVertexBuffer * vertexBuffer = 0;
			res = MCreateVertexBuffer(this->vertexSize * vertexCount, usage, this->vertexFormat, D3DPOOL_DEFAULT, &vertexBuffer);
			if (res >= 0) {
				this->vertexBuffer = vertexBuffer;
				this->vertexCount = vertexCount;
			}
		}
		if (indexCount != 0) {
			D3DIndexBuffer * indexBuffer = 0;
			res |= MCreateIndexBuffer((indexCount * 2 + 0x1F) & 0xFFFFFFE0, usage, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &indexBuffer);
			if (res >= 0) {
				this->indexBuffer = indexBuffer;
				this->indexCount = indexCount;
				this->triangleCount = indexCount / 3;
			}
		}
		if (res >= 0) {
			g_gameGL->AddResource(this);
			return 0;
		}
		if (this->vertexBuffer != 0) {
			D3DResource_Release((D3DResource *)this->vertexBuffer);
			this->vertexBuffer = 0;
		}
		if (this->indexBuffer != 0) {
			D3DResource_Release((D3DResource *)this->indexBuffer);
			this->indexBuffer = 0;
		}
		return res;
	}
	return 0x80070057;
}

// Address: 0x0014D5F0
// Status: matching
// Quality: stand-in (the buffer is copied to a local only to fix the register of the argument)
// Releases both buffers (until the device has dropped the last reference) and unregisters the
// object.
void CBufferBase::ReleaseBuffers() {
	ULONG refs;
	if (this->vertexBuffer != 0) {
		do {
			// The local copy fixes the register the argument is loaded into.
			void * buffer = this->vertexBuffer;
			refs = D3DResource_Release((D3DResource *)buffer);
		} while (refs != 0);
		this->vertexBuffer = 0;
	}
	if (this->indexBuffer != 0) {
		do {
			refs = D3DResource_Release((D3DResource *)this->indexBuffer);
		} while (refs != 0);
		this->indexBuffer = 0;
	}
	g_gameGL->RemoveResource(this);
}

// Address: 0x0014D640
// Status: matching
// Wraps buffers that already exist in memory.
HRESULT CWrappedBuffer::WrapBuffers(WrapDescription * desc) {
	if ((desc->vertexMemory == 0 || desc->vertexCount == 0) && (desc->indexMemory == 0 || desc->indexCount == 0)) {
		return 0x80070057;
	}
	HRESULT res = 0;
	if (desc->vertexCount != 0) {
		this->vertexFormat = desc->format;
		this->vertexSize = this->GetVertexSize(desc->format);
		D3DVertexBuffer * vertexBuffer = new D3DVertexBuffer;
		if (vertexBuffer != 0) {
			XGSetVertexBufferHeader(0, 0, 0xFFFFFFFF, D3DPOOL_DEFAULT, vertexBuffer, 0);
			D3DResource_Register(vertexBuffer, (PVOID)desc->vertexMemory);
			this->vertexBuffer = vertexBuffer;
			this->vertexCount = desc->vertexCount;
		} else {
			res = 0x80004005;
		}
	}
	if (desc->indexCount != 0) {
		D3DIndexBuffer * indexBuffer = new D3DIndexBuffer;
		if (indexBuffer != 0) {
			XGSetIndexBufferHeader(0, 0, D3DFMT_UNKNOWN, D3DPOOL_DEFAULT, indexBuffer, 0);
			indexBuffer->Data = desc->indexMemory;
			indexBuffer->D3DResource::Lock = 0;
			this->indexBuffer = indexBuffer;
			this->indexCount = desc->indexCount;
			this->triangleCount = desc->indexCount / 3;
		} else {
			res = 0x80004005;
		}
	}
	if (res >= 0) {
		g_gameGL->AddResource(this);
		return 0;
	}
	if (this->vertexBuffer != 0) {
		delete this->vertexBuffer;
		this->vertexBuffer = 0;
	}
	if (this->indexBuffer != 0) {
		delete this->indexBuffer;
		this->indexBuffer = 0;
	}
	return res;
}

extern const IID g_iidPixelShader;
extern const IID g_iidVertexShader;
extern const IID g_iidWrappedBuffer;
extern const IID g_iidVertexBuffer;

// Address: 0x0014D770
// Status: matching
ULONG __stdcall CVertexBuffer::Release() {
	if (--this->refCount == 0) {
		this->ReleaseBuffers();
		this->CallDestructor();
		operator delete(this);
		return 0;
	}
	return this->refCount;
}

// Address: 0x0014D7A0
// Status: matching
ULONG __stdcall CWrappedBuffer::Release() {
	if (--this->refCount == 0) {
		if (this->vertexBuffer != NULL) {
			delete this->vertexBuffer;
			this->vertexBuffer = NULL;
		}
		if (this->indexBuffer != NULL) {
			delete this->indexBuffer;
			this->indexBuffer = NULL;
		}
		g_gameGL->RemoveResource(this);
		this->CallDestructor();
		operator delete(this);
		return 0;
	}
	return this->refCount;
}

// Address: 0x0014D800
// Status: matching
// Creates the helper object, asks it for its interface and initializes it. The result
// pointer goes through QueryInterface (the object lives on the stack as the out argument).
HRESULT __stdcall CMGameGL::CreateBuffers(DWORD format, UINT vertexCount, UINT indexCount, DWORD flags, CVertexBuffer * * out) {
	CVertexBuffer * obj = new CVertexBuffer(this);
	HRESULT hr;
	if (obj != NULL) {
		hr = obj->QueryInterface((IID *)&g_iidVertexBuffer, (void * *)&obj);
		if (hr >= 0) {
			hr = obj->CreateBuffers(format, vertexCount, indexCount, flags);
			if (hr >= 0) {
				*out = obj;
				return 0;
			}
		}
		if (obj != NULL) {
			delete obj;
		}
		*out = NULL;
		return hr;
	}
	*out = NULL;
	return 0x8007000E;
}

// Address: 0x0014D8E0
// Status: matching
// The same for the second helper class (IID 0x001E13B0), initialized with one argument.
HRESULT __stdcall CMGameGL::WrapBuffers(WrapDescription * desc, CWrappedBuffer * * out) {
	CWrappedBuffer * obj = new CWrappedBuffer(this);
	HRESULT hr;
	if (obj != NULL) {
		hr = obj->QueryInterface((IID *)&g_iidWrappedBuffer, (void * *)&obj);
		if (hr >= 0) {
			hr = obj->WrapBuffers(desc);
			if (hr >= 0) {
				*out = obj;
				return 0;
			}
		}
		if (obj != NULL) {
			delete obj;
		}
		*out = NULL;
		return hr;
	}
	*out = NULL;
	return 0x8007000E;
}

// The clear colour, then the vertex shader state of the device wrapper: the handle set last
// (cleared by the calls below) and its copy. They are the whole .bss of this object: what follows
// them starts on 32, and it is DeviceLights's.
// Address: 0x00264C14
D3DCOLOR g_clearColour = 0;
// Address: 0x00264C18
DWORD g_selectedShader_MAYBE = 0;
// Address: 0x00264C1C
DWORD g_currentShader_MAYBE = 0;

// Address: 0x0014D9B0
// Status: matching
// Unreferenced.
DWORD CMGameGL::ResetSelectedShader_MAYBE(MGLCLASS * params) {
	g_selectedShader_MAYBE = 0;
	return 0;
}

// Address: 0x0014D9C0
// Status: matching
// A __thiscall member of CMGameGL that ignores this (called by CMGameGL::ReleaseDevice).
void CMGameGL::ClearVertexShaderHandle() {
	g_selectedShader_MAYBE = 0;
}

// Address: 0x0014D9D0
// Status: matching
HRESULT __stdcall CMGameGL::setShaderConstantMode(DWORD mode) {
	if (mode != 1) {
		D3DDevice_SetShaderConstantMode(0);
		return 0;
	}
	D3DDevice_SetShaderConstantMode(1);
	return 0;
}

// Address: 0x0014D9F0
// Status: matching
// Selects the shader on the device and remembers its handle.
HRESULT __stdcall CVertexShader::SelectShader() {
	g_gameGL->vertexStride = this->vertexSize;
	g_selectedShader_MAYBE = this->sub.handle;
	g_currentShader_MAYBE = this->sub.handle;
	D3DDevice_SetVertexShader(this->sub.handle);
	return 0;
}

// Address: 0x0014DA20
// Status: matching
void __stdcall CVertexShader::ClearShaderHandle() {
	g_selectedShader_MAYBE = 0;
}

// The product of the scale and translation parts of two matrices, in the layout of the shader
// constants (four vectors; 0x00264C20).
extern float g_shaderProduct[16];

// Address: 0x0014DA30
// Status: matching
// Hand written SSE (asm): the diagonal products of two 4x4 matrices in shader constant layout. Taking the matrices in ecx and edx (the stack variable of
// SetShaderConstant that holds the world matrix, and the matrix of the device). Returns the output.
float * __fastcall MultiplyForShader(float * a, float * b) {
	float * out = g_shaderProduct;
	for (int r = 0; r < 4; r++) {
		const float * row = b + r * 4;
		float x = row[0] * a[0];
		float y = row[1] * a[5];
		float z = row[2] * a[10];
		float w = row[2] * a[11];
		if (r == 3) {
			x += a[12];
			y += a[13];
			z += a[14];
		}
		out[r] = x;
		out[4 + r] = y;
		out[8 + r] = z;
		out[12 + r] = w;
	}
	return out;
}

// Scratch for the shader constants (four vectors at 0x00264C60, and the material products
// after them). Aligned, which gives SetShaderConstant its frame pointer.
extern __declspec(align(32)) float g_shaderConstants[16];

// Address: 0x0014DB40
// Status: matching
// A static function of SetShaderConstant, so the compiler passes its arguments in registers of its
// choosing (edi, ebx, esi): the normalized vector of the three dot products of the rows of a
// matrix with a vector.
static void TransformDirection(D3DVECTOR * out, D3DVECTOR * v, float * m) {
	out->x = vDot((D3DVECTOR *)m, v);
	out->y = vDot((D3DVECTOR *)(m + 4), v);
	out->z = vDot((D3DVECTOR *)(m + 8), v);
	vNormalized(out, out);
}

// Address: 0x0014DB70
// Status: matching
// Quality: stand-in (the material is read as floats 0x11 and 0x12 through a cast, past its last member)
// The data path is the `else` of `if (pConstantData == NULL)`: written after the if instead,
// the compiler merges the E_INVALIDARG returns at the end of the function, while the original
// keeps the shared one right after the case blocks of the first switch.
// The cases are in the order of their blocks (0x20, 0x50, 0x60, ... for the lights) and
// TransformDirection is a static function, which makes the compiler pass its arguments in edi, ebx
// and esi.
// Sets a vertex shader constant: from the given data, or (no data) from the device state selected
// by the mode: 1-7 matrices (the transform product, the projection, the matrices of the device),
// 0x10-0x80 the lights, 0x100 and 0x200 the material, 0x1000-0x6000 rows and columns of the
// world matrix. Returns E_INVALIDARG for an unknown mode.
HRESULT __stdcall CVertexShader::SetShaderConstant(INT Register, const void * pConstantData, DWORD mode) {
	if (pConstantData == NULL) {
		if (mode & 0xF) {
			switch (mode) {
			case 1:
				g_gameGL->getTransform(1, (D3DMATRIX *)g_shaderConstants, 0);
				D3DDevice_SetVertexShaderConstant(Register, MultiplyForShader(g_shaderConstants, *g_gameGL->m_lplpMMatrixCurrentMatrix), 4);
				return 0;
			case 2:
				g_gameGL->GetTransposedCurrentMatrix(g_shaderConstants);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			case 3:
				g_gameGL->getTransform(1, (D3DMATRIX *)g_shaderConstants, 1);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			case 4:
				g_gameGL->getTransform(6, (D3DMATRIX *)g_shaderConstants, 1);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			case 5:
				g_gameGL->getTransform(7, (D3DMATRIX *)g_shaderConstants, 1);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			case 6:
				g_gameGL->getTransform(8, (D3DMATRIX *)g_shaderConstants, 1);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			case 7:
				g_gameGL->getTransform(9, (D3DMATRIX *)g_shaderConstants, 1);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			}
			return 0x80070057;
		} else if (mode & 0xF0) {
			D3DVECTOR * light;
			switch (mode) {
			case 0x20:
				D3DDevice_SetVertexShaderConstant(Register, &g_sceneLighting.diffuse, 1);
				D3DDevice_SetVertexShaderConstant(Register + 1, &g_sceneLighting.ambient, 1);
				TransformDirection((D3DVECTOR *)g_shaderConstants, (D3DVECTOR *)&g_sceneLighting.direction, *g_gameGL->m_lplpMMatrixCurrentMatrix);
				D3DDevice_SetVertexShaderConstant(Register + 2, g_shaderConstants, 1);
				TransformDirection((D3DVECTOR *)g_shaderConstants, (D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE, *g_gameGL->m_lplpMMatrixCurrentMatrix);
				D3DDevice_SetVertexShaderConstant(Register + 3, g_shaderConstants, 1);
				return 0;
			case 0x50:
				light = (D3DVECTOR *)&g_sceneLighting.direction;
				break;
			case 0x60:
				light = (D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE;
				break;
			case 0x70:
				D3DDevice_SetVertexShaderConstant(Register, &g_sceneLighting.diffuse, 1);
				return 0;
			case 0x80:
				D3DDevice_SetVertexShaderConstant(Register, &g_sceneLighting.ambient, 1);
				return 0;
			case 0x30:
				D3DDevice_SetVertexShaderConstant(Register, &g_sceneLighting.direction, 1);
				return 0;
			case 0x40:
				D3DDevice_SetVertexShaderConstant(Register, &g_sceneLighting.halfVector_MAYBE, 1);
				return 0;
			case 0x10:
				D3DDevice_SetVertexShaderConstant(Register, &g_sceneLighting.diffuse, 1);
				D3DDevice_SetVertexShaderConstant(Register + 1, &g_sceneLighting.ambient, 1);
				D3DDevice_SetVertexShaderConstant(Register + 2, &g_sceneLighting.direction, 1);
				D3DDevice_SetVertexShaderConstant(Register + 3, &g_sceneLighting.halfVector_MAYBE, 1);
				return 0;
			default:
				return 0x80070057;
			}
			TransformDirection((D3DVECTOR *)g_shaderConstants, light, *g_gameGL->m_lplpMMatrixCurrentMatrix);
			D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
			return 0;
		} else if (mode & 0xF00) {
			switch (mode) {
			case 0x200: {
				D3DMATERIAL8 * u = g_material;
				ElementMulAdd(g_shaderConstants, (float *)&g_sceneLighting.ambient, (float *)&u->Ambient, (float *)&u->Emissive);
				elementMul((D3DVECTOR *)&g_shaderConstants[4], (D3DVECTOR *)u, (D3DVECTOR *)&g_sceneLighting.light.Diffuse);
				g_shaderConstants[7] = u->Diffuse.a;
				elementMul((D3DVECTOR *)&g_shaderConstants[8], (D3DVECTOR *)&u->Specular, (D3DVECTOR *)&g_sceneLighting.light.Specular);
				g_shaderConstants[12] = u->Power;
				g_shaderConstants[13] = ((float *)u)[0x11];
				g_shaderConstants[14] = ((float *)u)[0x12];
				g_shaderConstants[15] = 0.0f;
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 4);
				return 0;
			}
			case 0x100:
				D3DDevice_SetVertexShaderConstant(Register, g_material, 5);
				return 0;
			}
			return 0x80070057;
		} else if (mode & 0xF000) {
			float * m;
			switch (mode) {
			case 0x3000:
				m = *g_gameGL->m_lplpMMatrixCurrentMatrix;
				g_shaderConstants[0] = m[2];
				g_shaderConstants[1] = m[6];
				g_shaderConstants[2] = m[10];
				g_shaderConstants[3] = m[14];
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
				return 0;
			case 0x2000:
				m = *g_gameGL->m_lplpMMatrixCurrentMatrix;
				g_shaderConstants[0] = m[1];
				g_shaderConstants[1] = m[5];
				g_shaderConstants[2] = m[9];
				g_shaderConstants[3] = m[13];
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
				return 0;
			case 0x1000:
				m = *g_gameGL->m_lplpMMatrixCurrentMatrix;
				g_shaderConstants[0] = m[0];
				g_shaderConstants[1] = m[4];
				g_shaderConstants[2] = m[8];
				g_shaderConstants[3] = m[12];
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
				return 0;
			case 0x4000:
				m = *g_gameGL->m_lplpMMatrixCurrentMatrix;
				g_shaderConstants[0] = m[0];
				g_shaderConstants[1] = m[4];
				g_shaderConstants[2] = m[8];
				vNormalized((D3DVECTOR *)g_shaderConstants, (D3DVECTOR *)g_shaderConstants);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
				return 0;
			case 0x6000:
				m = *g_gameGL->m_lplpMMatrixCurrentMatrix;
				g_shaderConstants[0] = m[2];
				g_shaderConstants[1] = m[6];
				g_shaderConstants[2] = m[10];
				vNormalized((D3DVECTOR *)g_shaderConstants, (D3DVECTOR *)g_shaderConstants);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
				return 0;
			case 0x5000:
				m = *g_gameGL->m_lplpMMatrixCurrentMatrix;
				g_shaderConstants[0] = m[1];
				g_shaderConstants[1] = m[5];
				g_shaderConstants[2] = m[9];
				vNormalized((D3DVECTOR *)g_shaderConstants, (D3DVECTOR *)g_shaderConstants);
				D3DDevice_SetVertexShaderConstant(Register, g_shaderConstants, 1);
				return 0;
			}
			return 0x80070057;
		}
		return 0x80070057;
	} else {
		D3DDevice_SetVertexShaderConstant(Register, pConstantData, mode);
		return 0;
	}
}

// Address: 0x0014E1F0
// Status: matching
ULONG __stdcall CVertexShader::AddRef() {
	return ++this->refCount;
}

// Address: 0x0014E200
// Status: matching
HRESULT __stdcall CVertexShader::QueryInterface(const IID * iid, void * * out) {
	if (memcmp(iid, &g_iidVertexShader, sizeof(IID)) == 0) {
		*out = this;
		this->AddRef();
		return 0;
	}
	*out = NULL;
	return 0x80004002;
}

// Address: 0x0014E240
// Status: matching
// Creates the shader of the device from the microcode (the declaration is a handle of a
// declaration of the table, or the address of one). Reuses the slot of its second argument
// for the handle.
HRESULT CVertexShader::CreateVertexShader(DWORD * out, DWORD * function) {
	DWORD declaration[20];
	DWORD * pDeclaration;
	DWORD handle;
	HRESULT hr = 0x80070057;
	if (function != NULL) {
		DWORD value = this->declaration;
		if (value & 0xFFFF0000) {
			pDeclaration = (DWORD *)value;
		} else {
			hr = this->sub.WriteVertexDeclaration(value, declaration, this->streamCount);
			pDeclaration = declaration;
			if (hr < 0) {
				return hr;
			}
		}
		handle = 0;
		hr = D3DDevice_CreateVertexShader(pDeclaration, function, &handle, 0);
		if (hr >= 0) {
			*out = handle;
		}
	}
	return hr;
}

// Address: 0x0014E2B0
// Status: matching
ULONG __stdcall CVertexShader::Release() {
	if (--this->refCount == 0) {
		D3DDevice_DeleteVertexShader(this->sub.handle);
		g_gameGL->RemoveResource(this);
		delete this;
		return 0;
	}
	return this->refCount;
}

// The surface's AddRef: folded into the shared body 0x0014E1F0.
ULONG __stdcall CSurface::AddRef() {
	return ++this->refCount;
}

// The back buffer's unlock does nothing: folded into the empty body at 0x00011C80.
void __stdcall CBackBuffer::Unlock() {
}

// Address: 0x0014E2F0
// Status: matching
// Every failure is a result that flows into the one join (`hr >= 0`), the file-open failure and
// the unknown mode included: the compiler then lays the join out after the mode 1 arm (mode 2
// jumps back into it), copies the flush/close into each memory arm and turns the two constant
// paths back into direct returns. Returning E_FAIL and E_NOTIMPL directly instead keeps the join
// after the mode 2 arm and swaps the registers of hr and the memory.
// Loads the shader: mode 1 takes the microcode at the given address, mode 2 reads it from the file
// of that name (bits 8-11 of the mode give the declaration count). The result is registered with
// the device.
HRESULT CVertexShader::LoadShader(DWORD declaration, DWORD * function, DWORD mode) {
	HRESULT hr;
	this->declaration = declaration;
	if (declaration & 0xFFFF0000) {
		this->vertexSize = 0;
	} else {
		this->vertexSize = this->sub.GetVertexSize(declaration);
	}
	this->streamCount = 1;
	if (mode & 0xF00) {
		this->streamCount = (mode >> 8) & 0xF;
		mode &= 0xFFFFF0FF;
	}
	if (mode == 1) {
		DWORD handle = this->declaration;
		hr = this->CreateVertexShader(&handle, function);
		if (hr >= 0) {
			this->sub.handle = handle;
		}
	} else if (mode == 2) {
		HANDLE hFile = CreateFile((LPCSTR)function, 0x80000000, 0, NULL, 3, 0x80, NULL);
		if (hFile != INVALID_HANDLE_VALUE) {
			DWORD size = GetFileSize(hFile, NULL);
			void * mem = GlobalAlloc(0x40, size);
			if (mem != NULL) {
				ReadBytes(hFile, mem, size);
				DWORD handle = this->declaration;
				hr = this->CreateVertexShader(&handle, (DWORD *)mem);
				if (hr >= 0) {
					this->sub.handle = handle;
				}
				GlobalFree(mem);
			} else {
				hr = 0x8007000E;
			}
			FlushFileBuffers(hFile);
			CloseHandle(hFile);
		} else {
			hr = 0x80004005;
		}
	} else {
		hr = 0x80004001;
	}
	if (hr >= 0) {
		g_gameGL->AddResource(this);
	}
	return hr;
}

// Address: 0x0014E430
// Status: matching
// CMGameGL slot 0xDC: creates a vertex shader object (declaration, microcode or file name,
// mode) and initializes it.
HRESULT __stdcall CMGameGL::CreateVertexShader(DWORD declaration, DWORD * function, DWORD mode, CVertexShader * * out) {
	CVertexShader * obj = new CVertexShader;
	HRESULT hr;
	if (obj != NULL) {
		hr = obj->QueryInterface(&g_iidVertexShader, (void * *)&obj);
		if (hr >= 0) {
			hr = obj->LoadShader(declaration, function, mode);
			if (hr >= 0) {
				*out = obj;
				return 0;
			}
		}
		if (obj != NULL) {
			delete obj;
		}
		*out = NULL;
		return hr;
	}
	*out = NULL;
	return 0x8007000E;
}

// The body of LevelSize, which the original has inline in TextureDataSize (both loops) and calls
// out of line from the level loaders LoadTextureLevel and LoadVolumeLevel. A plain `inline`
// LevelSize is inlined into LoadVolumeLevel as well, so the inline copy is a separate
// inline helper.
// Layout: stand-in (a second copy of LevelSize made inline only for the callers that expand it)
static inline UINT levelSizeInline(UINT width, UINT format) {
	if (format & 0x1C0300) {
		switch (format & 0xF) {
		case 4:
		case 6:
			return width * width / 16 * 16;
		}
		return width * width / 16 * 8;
	}
	UINT bpp = format & 0xF;
	if (bpp >= 5) {
		if (bpp > 6) {
			if (bpp == 0xF) {
				return width * width;
			}
		} else {
			return width * width * 4;
		}
	}
	return width * width * 2;
}

// Address: 0x0014E4F0
// Status: matching
// The size in bytes of a square level of a texture of the given width: bit 0x1C0300 of the format
// marks the compressed formats, whose levels are rounded to 16 texels. The compiler passes the
// arguments of this static function in eax and ecx. Written out again rather than calling
// levelSizeInline: the call through the inline helper changes the order of the tests.
static UINT LevelSize(UINT width, UINT format) {
	if (format & 0x1C0300) {
		switch (format & 0xF) {
		case 4:
		case 6:
			return width * width / 16 * 16;
		}
		return width * width / 16 * 8;
	}
	UINT bpp = format & 0xF;
	if (bpp >= 5) {
		if (bpp > 6) {
			if (bpp == 0xF) {
				return width * width;
			}
		} else {
			return width * width * 4;
		}
	}
	return width * width * 2;
}

// Address: 0x0014E540
// Status: matching
// The size in bytes of one row of a level of the given width (static, arguments in eax and ecx).
static UINT LevelRowSize(UINT width, UINT format) {
	if (format & 0x1C0300) {
		switch (format & 0xF) {
		case 4:
		case 6:
			return width / 4 * 16;
		}
		return width / 4 * 8;
	}
	UINT bpp = format & 0xF;
	if (bpp >= 5) {
		if (bpp > 6) {
			if (bpp == 0xF) {
				return width;
			}
		} else {
			return width * 4;
		}
	}
	return width * 2;
}

// Address: 0x0014E580
// Status: matching
// Releases a tile: finds the entry of the texture in the table of tiles (2-7 are used; the table is the
// first argument, in eax, the texture is on the stack and the caller cleans up: the custom
// convention of a static function, called by 0x0014F640) and, when the
// last reference goes, frees the tile and the texture.
static void ReleaseTile(TiledSurface * entry, D3DSurface * texture) {
	if (texture != NULL) {
		DWORD index;
		entry += 2;
		index = 2;
		do {
			if (entry->surface == texture) {
				break;
			}
			entry++;
			index++;
		} while (index < 8);
		if (--entry->refCount == 0) {
			D3DTILE tile;
			memset(&tile, 0, sizeof(tile));
			D3DDevice_GetTile(index, &tile);
			D3DDevice_SetTile(index, NULL);
			D3D_FreeContiguousMemory(tile.pMemory);
			delete texture;
			memset(entry, 0, sizeof(*entry));
		}
	}
}

// Address: 0x0014E600
// Status: matching
// The size of each level is LevelSize inline (levelSizeInline). The loops pass desc->flags,
// not the local flags: with the local, VC7 keeps the flags in ecx and hoists flags & 0xF out of
// the loops; re-reading the member keeps the flags in edi and recomputes flags & 0xF per level,
// as the original.
// CMGameGL slot 0x1D0: the size in bytes of all the levels of a texture of the description (a
// volume texture's levels are as deep as they are wide, halving down to 1). The size of a 2D
// texture is read as one DWORD at 0x04 (width and height together).
UINT __stdcall CMGameGL::TextureDataSize(TextureDesc * desc) {
	DWORD flags = desc->flags;
	UINT size = 0;
	UINT levels;
	UINT i;
	if (flags & 0x400) {
		levels = desc->levels;
	} else {
		levels = 1;
	}
	if (flags & 0x8000) {
		UINT width = desc->width;
		UINT depth = desc->height;
		for (i = 0; i < levels; i++) {
			size += levelSizeInline(width, desc->flags) * depth;
			depth >>= 1;
			width >>= 1;
			if (depth == 0) {
				depth = 1;
			}
		}
		return size;
	}
	UINT width = desc->dimensions;
	for (i = 0; i < levels; i++) {
		size += levelSizeInline(width, desc->flags);
		width >>= 1;
	}
	return size;
}

// Address: 0x0014E730
// Status: matching
// The layout follows the shape of the source: the 0x9C test is a guard whose `else` holds the
// two table lookups and the final return (this puts the width failure return right after the
// first test, as the original, where separate ifs or nesting the guard did not); the 0x4000
// formats test both supports before choosing (`!C && !D` fails, then C picks 0x28), which
// gives the original's test, test, failure, 0x28, 0x27 order; the lookups are do-while loops
// that leave with `break`.
// Checks a texture description against what the device supports and gives the two formats the
// texture is made in: the one of the memory (memoryFormat) and the one of the surface levels (surfaceFormat),
// which differ for the compressed formats (0x100, 0x200, ... in the upper bits). The
// dimensions must be powers of two.
HRESULT CMGameGL::ChooseTextureFormats(DWORD slot, TextureDesc * desc, int * memoryFormat, int * surfaceFormat) {
	UINT width = desc->dimensions & 0xFFFF;
	if ((width & (width - 1)) != 0) {
		return 0x80070057;
	}
	UINT height = desc->height;
	if (height != 0 && (height & (height - 1)) != 0) {
		return 0x80070057;
	}
	UINT format = desc->flags & 0xF;
	switch (format) {
	case 1:
		if (!g_textureFormatSupported[1]) {
			return 0x80070057;
		}
		*memoryFormat = 3;
		*surfaceFormat = 3;
		break;
	case 2:
		if (!g_textureFormatSupported[2]) {
			return 0x80070057;
		}
		*memoryFormat = 5;
		*surfaceFormat = 5;
		break;
	case 3:
		if (!g_textureFormatSupported[3]) {
			return 0x80070057;
		}
		*memoryFormat = 2;
		*surfaceFormat = 2;
		break;
	case 4:
		if (!g_textureFormatSupported[4]) {
			return 0x80070057;
		}
		*memoryFormat = 4;
		*surfaceFormat = 4;
		break;
	case 5:
		if (!g_textureFormatSupported[5]) {
			return 0x80070057;
		}
		*memoryFormat = 7;
		*surfaceFormat = 7;
		break;
	case 6:
		if (!g_textureFormatSupported[6]) {
			return 0x80070057;
		}
		*memoryFormat = 6;
		*surfaceFormat = 6;
		break;
	case 0xF:
		if (!g_textureFormatSupported[0xF]) {
			return 0x80070057;
		}
		*memoryFormat = 0;
		*surfaceFormat = 0;
		break;
	default:
		*memoryFormat = -1;
		*surfaceFormat = -1;
		break;
	}
	DWORD flags = desc->flags & 0xFFFF00;
	if (flags & 0x1C0300) {
		if (flags & 0x100) {
			if (format != 4 && format != 6) {
				if (!g_textureFormatSupported[0x7]) {
					return 0x80070057;
				}
				*surfaceFormat = 0xC;
			} else {
				if (!g_textureFormatSupported[0x8]) {
					return 0x80070057;
				}
				*surfaceFormat = 0xE;
			}
		} else {
			if (format != 4 && format != 6) {
				return 0x80070057;
			}
			if (flags & 0x200) {
				if (!g_textureFormatSupported[0x8]) {
					return 0x80070057;
				}
				*surfaceFormat = 0xE;
			} else if (flags & 0x40000) {
				if (!g_textureFormatSupported[0x9]) {
					return 0x80070057;
				}
				*surfaceFormat = 0xE;
			} else if (flags & 0x80000) {
				if (!g_textureFormatSupported[0xA]) {
					return 0x80070057;
				}
				*surfaceFormat = 0xF;
			} else if (flags & 0x100000) {
				if (!g_textureFormatSupported[0xB]) {
					return 0x80070057;
				}
				*surfaceFormat = 0xF;
			}
		}
	}
	if (flags & 0x4000) {
		if (this->bumpMapSupported == 0) {
			return 0x80070057;
		}
		if (!g_textureFormatSupported[0xC] && !g_textureFormatSupported[0xD]) {
			return 0x80070057;
		}
		if (g_textureFormatSupported[0xC]) {
			*memoryFormat = 0x28;
			*surfaceFormat = 0x28;
		} else {
			*memoryFormat = 0x27;
			*surfaceFormat = 0x27;
		}
	}
	if ((flags & 0x8000) && this->volumeTextureSupported == 0) {
		return 0x80070057;
	} else {
		if (flags & 0x20000) {
			UINT i = 0;
			do {
				if (*surfaceFormat == g_swizzleFormatPairs[i][0]) {
					*surfaceFormat = g_swizzleFormatPairs[i][1];
					break;
				}
				i++;
			} while (i < 7);
		}
		if (!(desc->flags & 0x10000)) {
			UINT i = 0;
			do {
				if (*memoryFormat == g_swizzleFormatPairs[i][0]) {
					*memoryFormat = g_swizzleFormatPairs[i][1];
					break;
				}
				i++;
			} while (i < 7);
		}
		return 0;
	}
}

// Address: 0x0014EA40
// Status: matching
// Symbol: ??0SwizzleCursor@@QAE@III@Z
// The constructor: it moves this into eax at entry and keeps it there to the ret. The struct is
// the XDK's Swizzler (XGraphics.h: the same nine DWORDs, and Swizzler(width, height, depth) with
// Init inlined is this body; i, j, k are axisBit, bit, next here), emitted out of line.
// Sets up the masks of the swizzled layout: the bits of the address are dealt out to the axes in
// turn, one per axis while the axis still has a bit left.
SwizzleCursor::SwizzleCursor(UINT width, UINT height, UINT depth) {
	this->height = height;
	this->width = width;
	this->depth = depth;
	this->maskZ = 0;
	this->maskY = 0;
	this->maskX = 0;
	this->curZ = 0;
	this->curY = 0;
	this->curX = 0;
	UINT axisBit = 1;
	UINT bit = 1;
	UINT next;
	do {
		next = 0;
		if (axisBit < width) {
			this->maskX |= bit;
			bit <<= 1;
			next = bit;
		}
		if (axisBit < height) {
			this->maskY |= bit;
			bit <<= 1;
			next = bit;
		}
		if (axisBit < depth) {
			this->maskZ |= bit;
			bit <<= 1;
			next = bit;
		}
		axisBit <<= 1;
	} while (next != 0);
}

// Address: 0x0014EAC0
// Status: matching
// The row pointer is a copy of src taken before the loops: advancing the parameter itself makes
// the compiler load it after the height test (and home the depth counter of SwizzleTexelsVolume
// elsewhere); the copy loads it first, as the original.
// Copies a 2D texture level into the swizzled layout, texel by texel (8, 16 or 32 bits each).
HRESULT __stdcall SwizzleTexels2D(SwizzleCursor * state, BYTE * dst, BYTE * src, int bpp) {
	if (bpp == 8) {
		UINT y;
		BYTE * line = src;
		state->curY = 0;
		for (y = 0; y < state->height; y++) {
			UINT x;
			state->curX = 0;
			for (x = 0; x < state->width; x++) {
				dst[state->curY | state->curX] = line[x];
				state->curX = (state->curX - state->maskX) & state->maskX;
			}
			line += state->width;
			state->curY = (state->curY - state->maskY) & state->maskY;
		}
		return 0;
	}
	if (bpp == 16) {
		UINT y;
		BYTE * line = src;
		state->curY = 0;
		for (y = 0; y < state->height; y++) {
			UINT x;
			state->curX = 0;
			for (x = 0; x < state->width; x++) {
				((WORD *)dst)[state->curY | state->curX] = ((WORD *)line)[x];
				state->curX = (state->curX - state->maskX) & state->maskX;
			}
			line += state->width * 2;
			state->curY = (state->curY - state->maskY) & state->maskY;
		}
		return 0;
	}
	if (bpp == 32) {
		UINT y;
		BYTE * line = src;
		state->curY = 0;
		for (y = 0; y < state->height; y++) {
			UINT x;
			state->curX = 0;
			for (x = 0; x < state->width; x++) {
				((DWORD *)dst)[state->curY | state->curX] = ((DWORD *)line)[x];
				state->curX = (state->curX - state->maskX) & state->maskX;
			}
			line += state->width * 4;
			state->curY = (state->curY - state->maskY) & state->maskY;
		}
		return 0;
	}
	return 0x80070057;
}

// Address: 0x0014EC20
// Status: matching
// The same for a volume texture level.
HRESULT __stdcall SwizzleTexelsVolume(SwizzleCursor * state, BYTE * dst, BYTE * src, int bpp) {
	if (bpp == 8) {
		UINT z;
		BYTE * line = src;
		state->curZ = 0;
		for (z = 0; z < state->depth; z++) {
			UINT y;
			state->curY = 0;
			for (y = 0; y < state->height; y++) {
				UINT x;
				state->curX = 0;
				for (x = 0; x < state->width; x++) {
					dst[state->curY | state->curZ | state->curX] = line[x];
					state->curX = (state->curX - state->maskX) & state->maskX;
				}
				line += state->width;
				state->curY = (state->curY - state->maskY) & state->maskY;
			}
			state->curZ = (state->curZ - state->maskZ) & state->maskZ;
		}
		return 0;
	}
	if (bpp == 16) {
		UINT z;
		BYTE * line = src;
		state->curZ = 0;
		for (z = 0; z < state->depth; z++) {
			UINT y;
			state->curY = 0;
			for (y = 0; y < state->height; y++) {
				UINT x;
				state->curX = 0;
				for (x = 0; x < state->width; x++) {
					((WORD *)dst)[state->curY | state->curZ | state->curX] = ((WORD *)line)[x];
					state->curX = (state->curX - state->maskX) & state->maskX;
				}
				line += state->width * 2;
				state->curY = (state->curY - state->maskY) & state->maskY;
			}
			state->curZ = (state->curZ - state->maskZ) & state->maskZ;
		}
		return 0;
	}
	if (bpp == 32) {
		UINT z;
		BYTE * line = src;
		state->curZ = 0;
		for (z = 0; z < state->depth; z++) {
			UINT y;
			state->curY = 0;
			for (y = 0; y < state->height; y++) {
				UINT x;
				state->curX = 0;
				for (x = 0; x < state->width; x++) {
					((DWORD *)dst)[state->curY | state->curZ | state->curX] = ((DWORD *)line)[x];
					state->curX = (state->curX - state->maskX) & state->maskX;
				}
				line += state->width * 4;
				state->curY = (state->curY - state->maskY) & state->maskY;
			}
			state->curZ = (state->curZ - state->maskZ) & state->maskZ;
		}
		return 0;
	}
	return 0x80070057;
}

// [.data] of the object: the format conversion pairs of ChooseTextureFormats, then the defaults used by
// the texture stage and material setters.
// Address: 0x0022E608
// Unreferenced; the first item of the object's .data (the section is 8-byte aligned, and the
// float array at 0x0022E668 needs this offset).
float g_minusOne_MAYBE = -1.0f;
// Address: 0x0022E60C
// Pairs of texture formats: the format of the memory (or the surface level) and the swizzled
// format the device takes for it.
int g_swizzleFormatPairs[7][2] = {
	{ 3, 0x1C }, { 5, 0x11 }, { 2, 0x10 }, { 4, 0x1D }, { 7, 0x1E }, { 6, 0x12 }, { 0, 0x13 }
};
// Address: 0x0022E644
// The default bump environment matrix.
float g_defaultBumpEnvMatrix[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
// Address: 0x0022E654
DWORD g_textureFilterModes_MAYBE[5] = { 1, 2, 0, 0, 5 };
// Address: 0x0022E668
// A material slot that is not in use: white diffuse, everything else zero.
D3DMATERIAL8 g_defaultMaterial = { { 1.0f, 1.0f, 1.0f, 1.0f } };

// Address: 0x0014EE50
// Status: matching
// A static function of the level loaders (the compiler's own convention: the flags in ecx, the
// size in eax, the destination in ebx, the source in edi, the depth on the stack). Copies a
// level into the swizzled layout of a 2D texture (depth not used) or a volume texture (bit
// 0x8000), with 8, 16 or 32 bits a texel by the format.
static HRESULT SwizzleLevel(BYTE * dst, BYTE * src, UINT size, DWORD flags, UINT depth) {
	UINT format;
	if (!(flags & 0x8000)) {
		SwizzleCursor state(size, size, 1);
		format = flags & 0xF;
		if (format >= 5) {
			if (format > 6) {
				if (format == 0xF) {
					return SwizzleTexels2D(&state, dst, src, 8);
				}
			} else {
				return SwizzleTexels2D(&state, dst, src, 32);
			}
		}
		return SwizzleTexels2D(&state, dst, src, 16);
	}
	SwizzleCursor state(size, size, depth);
	format = flags & 0xF;
	if (format >= 5) {
		if (format > 6) {
			if (format == 0xF) {
				return SwizzleTexelsVolume(&state, dst, src, 8);
			}
		} else {
			return SwizzleTexelsVolume(&state, dst, src, 32);
		}
	}
	return SwizzleTexelsVolume(&state, dst, src, 16);
}

// Address: 0x0014EF20
// Status: matching
// A static function of CMGameGL::LoadTexture (the description in eax). Loads one level of a 2D
// texture: locks the level of the texture (target) and reads it from the file (kind 0x2000000),
// compresses it (the compressed formats 0x1C0300, through XGCompressRect from the source
// format), copies it (kind 0x1000000, or the formats 0x30000 that are stored linear) or swizzles
// it; the source pointer advances past the level. A cube face (kind 0x3000000) goes to memory
// instead: target is then the address of a write pointer, which advances too, and the result is
// the size of the level. The size of a level is read as one DWORD at 0x04 (see TextureDataSize).
static HRESULT LoadTextureLevel(TextureDesc * desc, void * target, DWORD format, UINT level, BYTE * * source, DWORD destFormat) {
	D3DLOCKED_RECT rect;
	D3DSURFACE_DESC surfaceDesc;
	UINT size;
	UINT pitch;
	DWORD kind = desc->flags & 0xF000000;
	if (kind != 0x3000000) {
		D3DTexture_LockRect((D3DTexture *)target, level, &rect, NULL, 0);
		DWORD flags = desc->flags;
		UINT width = desc->dimensions >> level;
		size = LevelSize(width, flags);
		if (kind == 0x2000000) {
			if (flags & 0x1F0300) {
				ReadBytes((HANDLE)desc->data, rect.pBits, size);
				return 0;
			}
			void * mem = GlobalAlloc(0x40, size + 0x20);
			if (mem != NULL) {
				BYTE * aligned = (BYTE *)(((DWORD)mem + 0x1F) & 0xFFFFFFE0);
				ReadBytes((HANDLE)desc->data, aligned, size);
				SwizzleLevel((BYTE *)rect.pBits, aligned, desc->dimensions >> level, desc->flags, 0);
				GlobalFree(mem);
				return 0;
			}
			return 0x8007000E;
		}
		if (kind == 0x1000000) {
			memcpy(rect.pBits, *source, size);
			*source += size;
			return 0;
		} else if (flags & 0x1C0300) {
			pitch = width * 2;
			DWORD bpp = flags & 0xF;
			if (bpp == 5 || bpp == 6) {
				pitch <<= 1;
			}
			memset(&surfaceDesc, 0, sizeof surfaceDesc);
			D3DTexture_GetLevelDesc((D3DTexture *)target, level, &surfaceDesc);
			DWORD alpha = 0;
			if (surfaceDesc.Format == 0xE || surfaceDesc.Format == 0xF) {
				alpha = 1;
			}
			XGCompressRect(rect.pBits, (D3DFORMAT)surfaceDesc.Format, rect.Pitch, surfaceDesc.Width, surfaceDesc.Height, *source, (D3DFORMAT)format, pitch, 0.0f, alpha);
			*source += surfaceDesc.Height * pitch;
			return 0;
		} else if (flags & 0x30000) {
			memcpy(rect.pBits, *source, size);
			*source += size;
			return 0;
		} else {
			SwizzleLevel((BYTE *)rect.pBits, *source, width, flags, 0);
			*source += size;
			return 0;
		}
	}
	UINT width = desc->dimensions >> level;
	size = LevelSize(width, desc->flags);
	if (desc->flags & 0x1C0300) {
		pitch = width * 2;
		DWORD bpp = desc->flags & 0xF;
		if (bpp == 5 || bpp == 6) {
			pitch <<= 1;
		}
		DWORD alpha = 0;
		if (destFormat == 0xE || destFormat == 0xF) {
			alpha = 1;
		}
		XGCompressRect(*(BYTE * *)target, (D3DFORMAT)destFormat, LevelRowSize(width, desc->flags), width, width, *source, (D3DFORMAT)format, pitch, 0.0f, alpha);
		*source += width * pitch;
		*(BYTE * *)target += size;
	} else if (desc->flags & 0x30000) {
		memcpy(*(BYTE * *)target, *source, size);
		*source += size;
		*(BYTE * *)target += size;
	} else {
		SwizzleLevel(*(BYTE * *)target, *source, width, desc->flags, 0);
		*source += size;
		*(BYTE * *)target += size;
	}
	return size;
}

// Address: 0x0014F1E0
// Status: matching
// Quality: stand-in (the level is read through a pointer to it only to keep it in its stack slot)
// A static function of CMGameGL::LoadTexture (the description in eax, the texture in edx; the
// format argument is not used). Loads one level of a volume texture: read from the file (bit
// 0x2000000; through a 32 byte aligned buffer and swizzled when the format is not one of
// 0x1F0300), copied, or swizzled from memory. The sizes shift by the level through a pointer to
// it, which keeps the level in its own slot for the whole function.
static HRESULT LoadVolumeLevel(TextureDesc * desc, void * texture, DWORD format, int level, BYTE * * source) {
	int * mip = &level;
	DWORD kind = desc->flags & 0xF000000;
	D3DLOCKED_BOX box;
	D3DVolumeTexture_LockBox((D3DVolumeTexture *)texture, level, &box, NULL, 0);
	UINT width = (desc->dimensions & 0xFFFF) >> *mip;
	UINT depth = desc->height >> *mip;
	if (depth == 0) {
		depth = 1;
	}
	UINT size = LevelSize(width, desc->flags) * depth;
	if (kind & 0x2000000) {
		if (desc->flags & 0x1F0300) {
			DWORD read = 0;
			ReadFile((HANDLE)desc->data, box.pBits, size, &read, NULL);
			return 0;
		}
		void * mem = GlobalAlloc(0x40, size + 0x20);
		if (mem != NULL) {
			BYTE * aligned = (BYTE *)(((DWORD)mem + 0x1F) & 0xFFFFFFE0);
			ReadBytes((HANDLE)desc->data, aligned, size);
			SwizzleLevel((BYTE *)box.pBits, aligned, width, desc->flags, depth);
			GlobalFree(mem);
			return 0;
		}
		return 0x8007000E;
	}
	if (kind & 0x1000000) {
		memcpy(box.pBits, *source, size);
	} else if (desc->flags & 0x1F0300) {
		memcpy(box.pBits, *source, size);
	} else {
		SwizzleLevel((BYTE *)box.pBits, *source, width, desc->flags, depth);
	}
	*source += size;
	return 0;
}

// Slot 7 of the buffer base: folded into the stub 0x0014D080.
HRESULT __stdcall CBufferBase::UnlockIndices() {
	return 0;
}

// The free tile of the device with the lowest number from 2 on (tiles 0 and 1 belong to the
// frame buffers), or 0 when all are taken. The tiles are read into the caller's buffer.
static inline DWORD findFreeTile(D3DTILE * tile) {
	for (DWORD index = 2; index < 8; index++) {
		memset(tile, 0, sizeof *tile);
		D3DDevice_GetTile(index, tile);
		if (tile->pMemory == NULL) {
			return index;
		}
	}
	return 0;
}

// Address: 0x0014F340
// Status: matching
// Quality: stand-in (the back buffer's description is reused as a tile through a cast)
// A static function of CMGameGL::LoadTexture (registers for the sizes). Creates a depth buffer
// surface of the given size and format in tiled memory (or finds one in the table of the
// device, counting a user), registering a tile of the video memory after the highest tile in
// use. The tile is not flagged for compression (0x80000000) when the back buffer is twice
// the size of the front buffer in both directions. When the memory cannot be had the surface
// object is not freed.
static HRESULT CreateDepthSurface(UINT width, UINT height, UINT format, D3DSurface * * out, TiledSurface * table) {
	int doubled = 0;
	D3DSurface * back = NULL;
	D3DSURFACE_DESC desc;      // the back buffer, then the tiles read back (D3DTILE is smaller)
	D3DSURFACE_DESC frontDesc;
	D3DTILE best;
	D3DTILE newTile;
	D3DTILE * tile = (D3DTILE *)&desc;
	PVOID memory;
	UINT i;
	UINT bytes;
	DWORD index;
	D3DDevice_GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back);
	if (back != NULL) {
		D3DResource_Release(back);
		D3DSurface * front = NULL;
		D3DDevice_GetBackBuffer(-1, D3DBACKBUFFER_TYPE_MONO, &front);
		if (front != NULL) {
			D3DResource_Release(front);
			D3DSurface_GetDesc(back, &desc);
			D3DSurface_GetDesc(front, &frontDesc);
			if (desc.Width == frontDesc.Width * 2 && desc.Height == frontDesc.Height * 2) {
				doubled = 1;
			}
		}
	}
	for (i = 2; i < 8; i++) {
		if (table[i].size == width && table[i].size == height && table[i].format == format) {
			*out = table[i].surface;
			table[i].refCount++;
			return 0;
		}
	}
	D3DSurface * surface = new D3DSurface;
	XGSetSurfaceHeader(width, height, (D3DFORMAT)format, surface, 0, 0);
	bytes = (format == 0x30) ? 2 : 4;
	memory = D3D_AllocContiguousMemory(bytes * width * height, 0x4000);
	if (memory != NULL) {
		D3DResource_Register(surface, memory);
		*out = surface;
		index = findFreeTile(tile);
		if (index != 0) {
			D3DDevice_SetTile(index, NULL);
			memset(&frontDesc, 0, sizeof frontDesc);
			D3DSurface_GetDesc(surface, &frontDesc);
			memset(&best, 0, sizeof best);
			D3DDevice_GetTile(1, &best);
			for (i = 2; i < 8; i++) {
				memset(tile, 0, sizeof *tile);
				D3DDevice_GetTile(i, tile);
				if (tile->pMemory != NULL && tile->ZStartTag > best.ZStartTag) {
					best = *tile;
				}
			}
			memset(&newTile, 0, sizeof newTile);
			newTile.Flags = D3DTILE_FLAGS_ZBUFFER | D3DTILE_FLAGS_ZCOMPRESS | ((format == D3DFMT_LIN_D16) ? D3DTILE_FLAGS_Z16BITS : D3DTILE_FLAGS_Z32BITS);
			if (doubled) {
				newTile.Flags &= ~D3DTILE_FLAGS_ZCOMPRESS;
			}
			newTile.Pitch = frontDesc.Size / frontDesc.Height;
			newTile.Size = frontDesc.Size;
			newTile.pMemory = memory;
			newTile.ZOffset = 0;
			newTile.ZStartTag = ((best.Size >> 6) + best.ZStartTag + 0xFF) & 0xFFFFFF00;
			D3DDevice_SetTile(index, &newTile);
			table[index].size = frontDesc.Width;
			table[index].format = format;
			table[index].surface = surface;
			table[index].refCount = 1;
			return 0;
		}
		D3D_FreeContiguousMemory(memory);
		delete surface;
		*out = NULL;
		return 0x80004005;
	}
	*out = NULL;
	return 0x8007000E;
}


// Layout: stand-in (the copies of d3d8.h's two texture releases that stand here, as MCreateVertexBuffer says)
static inline ULONG ReleaseTexture(D3DTexture * texture) {
	return D3DResource_Release((D3DResource *)texture);
}
static inline ULONG ReleaseVolumeTexture(D3DVolumeTexture * texture) {
	return D3DResource_Release((D3DResource *)texture);
}

// Address: 0x0014F640
// Status: matching
// Releases the texture and the depth buffer tile of a slot.
void CMGameGL::freeFromSomeTextureArray(UINT index) {
	if (g_someTextureArray[index] != NULL) {
		if (!someTextureArrayItemIsVolumeTexture(index)) {
			while (ReleaseTexture(g_someTextureArray[index]) != 0) {
			}
			g_someTextureArray[index] = NULL;
		} else {
			while (ReleaseVolumeTexture((D3DVolumeTexture *)g_someTextureArray[index]) != 0) {
			}
			g_someTextureArray[index] = NULL;
		}
	}
	if (g_someStencilArray[index] != NULL) {
		ReleaseTile(g_tiles, g_someStencilArray[index]);
		g_someStencilArray[index] = NULL;
	}
}

// Address: 0x0014F6D0
// Status: matching
// Frees one slot of the texture array, or all of them (index -1).
void __stdcall CMGameGL::freeOneOrAllOfSomeTextureArray(int index) {
	if (index == -1) {
		for (UINT i = 0; i < g_lenOfSomeTextureArray; i++) {
			freeFromSomeTextureArray(i);
		}
	} else if ((UINT)index < g_lenOfSomeTextureArray) {
		freeFromSomeTextureArray(index);
	}
}

// Address: 0x0014F720
// Status: matching
// Loads a texture into a slot of the texture array from its description: a plain or cube texture
// (kind 0x3000000 reads six faces), a volume texture (bit 0x8000), a render target or a depth
// buffer (bits 0x800 and 0x1000, the latter in tiled memory through CreateDepthSurface).
// The loaders take the first format that ChooseTextureFormats gives (the one of the memory) and the
// textures are created in the second. The failures fall through to the one `return hr` at the
// end, and so does the volume arm; the plain arm returns behind its store.
// The mask is tested at once (0x9800), not as three tests. Every arm has its own counter and
// source pointer, and the depth arm reads the back buffer's size into locals.
HRESULT __stdcall CMGameGL::LoadTexture(UINT slot, TextureDesc * desc) {
	int sourceFormat;
	int format;
	UINT levels;
	HRESULT hr;
	DWORD kind;
	DWORD type;
	sourceFormat = -1;
	format = -1;
	hr = ChooseTextureFormats(slot, desc, &sourceFormat, &format);
	if (hr >= 0) {
		kind = desc->flags & 0xF000000;
		if (kind != 0x3000000) {
			freeFromSomeTextureArray(slot);
		}
		type = desc->flags & 0xFFFF00;
		if ((type & 0x9800) == 0) {
			if (type & 0x400) {
				levels = desc->levels;
			} else {
				levels = 1;
			}
			if (kind != 0x3000000) {
				D3DTexture * texture = NULL;
				hr = D3DDevice_CreateTexture(desc->dimensions, desc->dimensions, levels, 0, (D3DFORMAT)format, D3DPOOL_DEFAULT, &texture);
				if (hr >= 0) {
					BYTE * source = (BYTE *)desc->data;
					for (UINT i = 0; i < levels; i++) {
						LoadTextureLevel(desc, texture, sourceFormat, i, &source, -1);
					}
					g_someTextureArray[slot] = texture;
					return hr;
				}
			} else if (slot & 0xFFFF0000) {
				HRESULT size = 0;
				BYTE * faceSource = (BYTE *)desc->data;
				BYTE * dest = (BYTE *)slot;
				for (UINT i = 0; i < levels; i++) {
					size += LoadTextureLevel(desc, &dest, sourceFormat, i, &faceSource, format);
				}
				return size;
			} else {
				hr = 0x80070057;
			}
		} else if (type & 0x8000) {
			UINT volumeLevels = (type & 0x400) ? desc->levels : 1;
			UINT depth = desc->height != 0 ? desc->height : 1;
			D3DTexture * texture = NULL;
			hr = D3DDevice_CreateVolumeTexture(desc->width, desc->width, depth, volumeLevels, 0, (D3DFORMAT)format, D3DPOOL_DEFAULT, (D3DVolumeTexture * *)&texture);
			if (hr >= 0) {
				BYTE * source = (BYTE *)desc->data;
				for (UINT i = 0; i < volumeLevels; i++) {
					LoadVolumeLevel(desc, texture, sourceFormat, i, &source);
				}
				g_someTextureArray[slot] = texture;
			}
		} else if (type & 0x800) {
			D3DTexture * texture = NULL;
			hr = D3DDevice_CreateTexture(desc->dimensions, desc->dimensions, 1, 0, (D3DFORMAT)format, D3DPOOL_DEFAULT, &texture);
			if (hr >= 0) {
				g_someTextureArray[slot] = texture;
			}
		} else if (type & 0x1000) {
			D3DSURFACE_DESC backDesc;
			D3DSurface * stencil;
			D3DTexture * depthTexture = NULL;
			DWORD depthFormat = backBufferFormat;
			D3DSurface * back;
			if (desc->flags & 0xF) {
				depthFormat = FormatFromIndex(desc->flags & 0xF, 1);
			}
			hr = D3DDevice_CreateTexture(desc->dimensions, desc->dimensions, 1, D3DUSAGE_RENDERTARGET, (D3DFORMAT)depthFormat, D3DPOOL_DEFAULT, &depthTexture);
			if (hr >= 0) {
				hr = Direct3D::CheckDeviceFormat(0, D3DDEVTYPE_HAL, (D3DFORMAT)backBufferFormat, D3DUSAGE_RENDERTARGET, D3DRTYPE_TEXTURE, (D3DFORMAT)depthFormat);
				if (hr >= 0) {
					back = NULL;
					D3DDevice_GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back);
					D3DSurface_GetDesc(back, &backDesc);
					UINT width = backDesc.Width;
					UINT height = backDesc.Height;
					if (desc->dimensions > width || desc->dimensions > height) {
						hr = Direct3D::CheckDepthStencilMatch(0, D3DDEVTYPE_HAL, (D3DFORMAT)backBufferFormat, (D3DFORMAT)backBufferFormat, (D3DFORMAT)depthStencilFormat);
						if (hr >= 0) {
							stencil = NULL;
							hr = CreateDepthSurface(desc->dimensions, desc->dimensions, depthStencilFormat, &stencil, g_tiles);
							if (hr >= 0) {
								g_someStencilArray[slot] = stencil;
							}
						}
					}
					if (hr >= 0) {
						g_someTextureArray[slot] = depthTexture;
					}
				}
			}
		}
	}
	return hr;
}

// Address: 0x0014FA40
// Status: matching
// Sets the direction and the colour of the one light of the device.
HRESULT __stdcall CMGameGL::SetLight(D3DVECTOR * direction, D3DCOLOR colour) {
	g_sceneLighting.light.Direction.x = direction->x;
	g_sceneLighting.light.Direction.y = direction->y;
	g_sceneLighting.light.Direction.z = direction->z;
	vNormalized(&g_sceneLighting.light.Direction, &g_sceneLighting.light.Direction);
	g_sceneLighting.direction.x = g_sceneLighting.light.Direction.x;
	g_sceneLighting.direction.y = g_sceneLighting.light.Direction.y;
	g_sceneLighting.direction.z = g_sceneLighting.light.Direction.z;
	g_sceneLighting.halfVector_MAYBE.x = g_sceneLighting.light.Direction.x;
	g_sceneLighting.halfVector_MAYBE.y = g_sceneLighting.light.Direction.y;
	g_sceneLighting.halfVector_MAYBE.z = g_sceneLighting.light.Direction.z + 1.0f;
	vNormalized((D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE, (D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE);
	unpack3Scaled((D3DVECTOR *)&g_sceneLighting.light.Diffuse, colour);
	unpack3((D3DVECTOR *)&g_sceneLighting.light.Specular, colour);
	g_sceneLighting.diffuse.r = g_sceneLighting.light.Diffuse.r;
	g_sceneLighting.diffuse.g = g_sceneLighting.light.Diffuse.g;
	g_sceneLighting.diffuse.b = g_sceneLighting.light.Diffuse.b;
	D3DDevice_SetLight(0, &g_sceneLighting.light);
	return D3DDevice_LightEnable(0, colour != 0);
}

// Address: 0x0014FB20
// Status: matching
HRESULT __stdcall CMGameGL::setLightDirection(D3DVECTOR * direction) {
	g_sceneLighting.light.Direction.x = direction->x;
	g_sceneLighting.light.Direction.y = direction->y;
	g_sceneLighting.light.Direction.z = direction->z;
	vNormalized(&g_sceneLighting.light.Direction, &g_sceneLighting.light.Direction);
	g_sceneLighting.direction.x = g_sceneLighting.light.Direction.x;
	g_sceneLighting.direction.y = g_sceneLighting.light.Direction.y;
	g_sceneLighting.direction.z = g_sceneLighting.light.Direction.z;
	g_sceneLighting.halfVector_MAYBE.x = g_sceneLighting.light.Direction.x;
	g_sceneLighting.halfVector_MAYBE.y = g_sceneLighting.light.Direction.y;
	g_sceneLighting.halfVector_MAYBE.z = g_sceneLighting.light.Direction.z + 1.0f;
	vNormalized((D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE, (D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE);
	return D3DDevice_SetLight(0, &g_sceneLighting.light);
}

// Address: 0x0014FBB0
// Status: matching
HRESULT __stdcall CMGameGL::setLightColour(D3DCOLOR colour) {
	unpack3Scaled((D3DVECTOR *)&g_sceneLighting.light.Diffuse, colour);
	unpack3((D3DVECTOR *)&g_sceneLighting.light.Specular, colour);
	g_sceneLighting.diffuse.r = g_sceneLighting.light.Diffuse.r;
	g_sceneLighting.diffuse.g = g_sceneLighting.light.Diffuse.g;
	g_sceneLighting.diffuse.b = g_sceneLighting.light.Diffuse.b;
	D3DDevice_SetLight(0, &g_sceneLighting.light);
	return D3DDevice_LightEnable(0, colour != 0);
}

// Address: 0x0014FC20
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
// Resets the lighting: one white directional light (direction (1, -1, 1)), no ambient. The
// state block cleared first is the light and the values derived from it.
HRESULT CMGameGL::ResetLighting(void * unused) {
	memset(&g_sceneLighting, 0, sizeof(g_sceneLighting));
	g_sceneLighting.light.Type = D3DLIGHT_DIRECTIONAL;
	g_sceneLighting.light.Diffuse.r = 1.0f;
	g_sceneLighting.light.Diffuse.g = 1.0f;
	g_sceneLighting.light.Diffuse.b = 1.0f;
	g_sceneLighting.light.Specular.r = 1.0f;
	g_sceneLighting.light.Specular.g = 1.0f;
	g_sceneLighting.light.Specular.b = 1.0f;
	g_sceneLighting.light.Ambient.r = 0.0f;
	g_sceneLighting.light.Ambient.g = 0.0f;
	g_sceneLighting.light.Ambient.b = 0.0f;
	g_sceneLighting.light.Attenuation0 = 1.0f;
	g_sceneLighting.light.Direction.x = 1.0f;
	g_sceneLighting.light.Direction.y = -1.0f;
	g_sceneLighting.light.Direction.z = 1.0f;
	vNormalized(&g_sceneLighting.light.Direction, &g_sceneLighting.light.Direction);
	g_sceneLighting.direction.x = g_sceneLighting.light.Direction.x;
	g_sceneLighting.direction.y = g_sceneLighting.light.Direction.y;
	g_sceneLighting.direction.z = g_sceneLighting.light.Direction.z;
	g_sceneLighting.halfVector_MAYBE.x = g_sceneLighting.light.Direction.x;
	g_sceneLighting.halfVector_MAYBE.y = g_sceneLighting.light.Direction.y;
	g_sceneLighting.halfVector_MAYBE.z = g_sceneLighting.light.Direction.z + 1.0f;
	vNormalized((D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE, (D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE);
	g_sceneLighting.diffuse.r = 1.0f;
	g_sceneLighting.diffuse.g = 1.0f;
	g_sceneLighting.diffuse.b = 1.0f;
	g_sceneLighting.ambient.x = 0.0f;
	g_sceneLighting.ambient.y = 0.0f;
	g_sceneLighting.ambient.z = 0.0f;
	D3DDevice_SetLight(0, &g_sceneLighting.light);
	D3DDevice_LightEnable(0, TRUE);
	D3D__DirtyFlags |= D3DDIRTYFLAG_LIGHTS;
	D3D__RenderState[D3DRS_AMBIENT] = 0;
	return 0;
}

// Address: 0x0014FD70
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
// Resets the light. The store of the deferred state comes first in the source: the compiler
// sinks it below the rep stosd as an immediate 0 (written after the memset it reuses eax and
// the memset setup changes order).
void CMGameGL::ClearLight() {
	D3D__DirtyFlags |= D3DDIRTYFLAG_LIGHTS | D3DDIRTYFLAG_TRANSFORM;
	D3D__RenderState[D3DRS_LIGHTING] = FALSE;
	memset(&g_sceneLighting, 0, sizeof(g_sceneLighting));
}

// Address: 0x0014FDA0
// Status: matching
HRESULT __stdcall CMGameGL::EnableLight(BOOL enable) {
	return D3DDevice_LightEnable(0, enable);
}

// Address: 0x0014FDB0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
void __stdcall CMGameGL::setAmbient(D3DCOLOR colour) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_LIGHTS;
	D3D__RenderState[D3DRS_AMBIENT] = colour;
	unpack3((D3DVECTOR *)&g_sceneLighting.ambient, colour);
}

// Address: 0x0014FDE0
// Status: matching
HRESULT __stdcall CMGameGL::setTextureByIndex(UINT stage, int index) {
	if (index < (int)g_lenOfSomeTextureArray) {
		D3DTexture * texture;
		if (index != -1) {
			texture = g_someTextureArray[index];
		} else {
			texture = NULL;
		}
		D3DDevice_SetTexture(stage, texture);
		return 0;
	}
	return 0x80070057;
}

// Address: 0x0014FE30
// Status: matching
HRESULT __stdcall CMGameGL::setTexCoordIndex(DWORD stage, DWORD value) {
	D3DDevice_SetTextureState_TexCoordIndex(stage, value);
	return 0;
}

// Address: 0x0014FE50
// Status: matching
HRESULT __stdcall CMGameGL::SetTextureFactor(DWORD factor) {
	D3DDevice_SetRenderState_TextureFactor(factor);
	return 0;
}

// Address: 0x0014FE60
// Status: matching
// Sets the four bump environment matrix terms of a stage: from the given values or the default.
HRESULT __stdcall CMGameGL::SetBumpEnvMatrix(DWORD stage, DWORD * matrix) {
	if (matrix != NULL) {
		D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT00, matrix[0]);
		D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT01, matrix[1]);
		D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT10, matrix[2]);
		D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT11, matrix[3]);
		return 0;
	}
	D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT00, *(DWORD *)&g_defaultBumpEnvMatrix[0]);
	D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT01, *(DWORD *)&g_defaultBumpEnvMatrix[1]);
	D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT10, *(DWORD *)&g_defaultBumpEnvMatrix[2]);
	D3DDevice_SetTextureState_BumpEnv(stage, D3DTSS_BUMPENVMAT11, *(DWORD *)&g_defaultBumpEnvMatrix[3]);
	return 0;
}

// Sets one texture stage state directly and marks it dirty, as d3d8.h's inline
// D3DDevice_SetTextureStageState does. That inline gives the same bytes in every caller, but the
// copy the compiler leaves of it at the top of the unit moves the fold's keepers (docs/layout.md,
// "The fold"), as do d3d8.h's D3DDevice_SetRenderState and any static helper more or less: the
// state setters of this file are written out. The flags are updated before the store: in the other
// order the compiler merges the updates into one `or [mem]`.
// Layout: stand-in (a made-up copy of the SDK's texture state setter, for the registers)
static inline void setTextureState(UINT stage, DWORD state, DWORD value) {
	if (state == D3DTSS_COLOROP) {
		D3D__DirtyFlags |= (value < D3DTOP_BUMPENVMAP) ? D3DDIRTYFLAG_COMBINERS : (D3DDIRTYFLAG_COMBINERS | D3DDIRTYFLAG_SHADER_STAGE_PROGRAM | D3DDIRTYFLAG_TEXTURE_STATE);
	} else {
		D3D__DirtyFlags |= D3DDIRTYFLAG_COMBINERS;
	}
	D3D__TextureState[stage][state] = value;
}

// Address: 0x0014FEF0
// Status: matching
// Every state goes through setTextureState (flag update first, then the store): written out as
// plain stores with one |= per case the compiler emits `or [mem]` and merges the cases differently;
// with the helper it keeps the flags in a register and shares the common tails as the original.
// Sets the colour and alpha operations of a stage from one of ten presets; a value above 9 is a
// pointer to six explicit settings. Writes the texture state of the device directly and marks it
// dirty.
HRESULT __stdcall CMGameGL::setTextureOps(UINT stage, DWORD setting) {
	DWORD arg = stage ? D3DTA_CURRENT : D3DTA_DIFFUSE;
	switch (setting) {
	case 0:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_DISABLE);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
		return 0;
	case 1:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_MODULATE);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 2:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_MODULATE);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
		setTextureState(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 3:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_ADD);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 4:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_ADD);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_ADD);
		setTextureState(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 5:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
		setTextureState(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		return 0;
	case 6:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_BLENDTEXTUREALPHA);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 7:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_BUMPENVMAPLUMINANCE);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 8:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_BLENDFACTORALPHA);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	case 9:
		setTextureState(stage, D3DTSS_COLOROP, D3DTOP_BLENDFACTORALPHA);
		setTextureState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_COLORARG2, arg);
		setTextureState(stage, D3DTSS_ALPHAOP, D3DTOP_BLENDFACTORALPHA);
		setTextureState(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		setTextureState(stage, D3DTSS_ALPHAARG2, arg);
		return 0;
	default: {
		TextureOpSetting * ops = (TextureOpSetting *)setting;
		setTextureState(stage, D3DTSS_COLOROP, ops->colorOp);
		setTextureState(stage, D3DTSS_COLORARG1, ops->colorArg1);
		setTextureState(stage, D3DTSS_COLORARG2, ops->colorArg2);
		setTextureState(stage, D3DTSS_ALPHAOP, ops->alphaOp);
		setTextureState(stage, D3DTSS_ALPHAARG1, ops->alphaArg1);
		setTextureState(stage, D3DTSS_ALPHAARG2, ops->alphaArg2);
		return 0;
	}
	}
}

// Address: 0x00150130
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetTexCoordGen(DWORD stage, DWORD value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_TRANSFORM;
	D3D__TextureState[stage][D3DTSS_TEXTURETRANSFORMFLAGS] = value & 0xFFFF;
	D3DDevice_SetTextureState_TexCoordIndex(stage, value & 0xFFFF0000);
	return 0;
}

/// Sets one of the texture states below 0xC (marked dirty per stage), as the XDK setter does.
// Layout: stand-in (a made-up copy of the SDK's texture state setter)
static inline void setStageState(DWORD stage, DWORD type, DWORD value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
	D3D__TextureState[stage][type] = value;
}

// The three address modes (U, V, W) of a stage.
static inline void setAddressModes(DWORD stage, DWORD mode) {
	setStageState(stage, 0, mode);
	setStageState(stage, 1, mode);
	setStageState(stage, 2, mode);
}

// Address: 0x00150170
// Status: matching
// Sets the address modes of a stage (0 clamp, 1 wrap, 2 mirror); the bits 0x700 (which of U, V, W)
// are defaulted but not tested. Each case is written out with its constant: VC7 keeps the mode in
// a register and cross-jumps the three tails, which leaves `mov esi, edx` in the wrap case (the
// constant 1 of the dirty bit equals the mode); one mode variable after the switch does not.
HRESULT __stdcall CMGameGL::SetAddressMode(UINT stage, UINT value) {
	if ((value & 0x700) == 0) {
		value |= 0x700;
	}
	switch (value & 0xFFFFF8FF) {
	case 0:
		setAddressModes(stage, 3);
		return 0;
	case 1:
		setAddressModes(stage, 1);
		return 0;
	case 2:
		setAddressModes(stage, 2);
		return 0;
	}
	return 0x80070057;
}

// Address: 0x001501F0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetTextureFilter(UINT stage, UINT value) {
	if (value < 5) {
		D3D__TextureState[stage][D3DTSS_MAGFILTER] = g_textureFilterModes_MAYBE[value];
		D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
		D3D__TextureState[stage][D3DTSS_MINFILTER] = value ? D3DTEXF_LINEAR : D3DTEXF_POINT;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00150240
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetMipFilterPoint(UINT stage, BOOL value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
	D3D__TextureState[stage][D3DTSS_MIPFILTER] = value ? D3DTEXF_POINT : D3DTEXF_NONE;
	return 0;
}

// Address: 0x00150280
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetMipFilterLinear(UINT stage, BOOL value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
	D3D__TextureState[stage][D3DTSS_MIPFILTER] = value ? D3DTEXF_LINEAR : D3DTEXF_NONE;
	return 0;
}

// Address: 0x001502C0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::setMipMapLODBias(UINT stage, float value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
	D3D__TextureState[stage][D3DTSS_MIPMAPLODBIAS] = *(DWORD *)&value;
	return 0;
}

// Address: 0x001502F0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
// Sets one texture stage state: the common ones are written to the device state and marked
// dirty, the others go through the device functions.
HRESULT __stdcall CMGameGL::SetTextureState(DWORD stage, int type, DWORD value) {
	if (type < D3DTSS_DEFERRED_TEXTURE_STATE_MAX) {
		D3D__DirtyFlags |= D3DDIRTYFLAG_TEXTURE_STATE_0 << stage;
		D3D__TextureState[stage][type] = value;
		return 0;
	}
	if (type == D3DTSS_COLOROP) {
		D3D__DirtyFlags |= (value < D3DTOP_BUMPENVMAP) ? D3DDIRTYFLAG_COMBINERS : (D3DDIRTYFLAG_COMBINERS | D3DDIRTYFLAG_SHADER_STAGE_PROGRAM | D3DDIRTYFLAG_TEXTURE_STATE);
		D3D__TextureState[stage][D3DTSS_COLOROP] = value;
		return 0;
	}
	if (type < D3DTSS_DEFERRED_MAX) {
		D3D__DirtyFlags |= D3DDIRTYFROMTEXTURESTATE[type];
		D3D__TextureState[stage][type] = value;
		return 0;
	}
	if (type == D3DTSS_TEXCOORDINDEX) {
		D3DDevice_SetTextureState_TexCoordIndex(stage, value);
		return 0;
	}
	if (type == D3DTSS_BORDERCOLOR) {
		D3DDevice_SetTextureState_BorderColor(stage, value);
		return 0;
	}
	if (type == D3DTSS_COLORKEYCOLOR) {
		D3DDevice_SetTextureState_ColorKeyColor(stage, value);
		return 0;
	}
	if (type <= D3DTSS_BUMPENVLOFFSET) {
		D3DDevice_SetTextureState_BumpEnv(stage, (D3DTEXTURESTAGESTATETYPE)type, value);
	}
	return 0;
}

// Address: 0x001503F0
// Status: matching
HRESULT __stdcall CMGameGL::SetFillMode(int mode) {
	switch (mode) {
	case 0:
		D3DDevice_SetRenderState_FillMode(0x1B01);
		return 0;
	case 1:
		D3DDevice_SetRenderState_FillMode(0x1B02);
		return 0;
	case 2:
		D3DDevice_SetRenderState_FillMode(0x1B00);
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00150440
// Status: matching
HRESULT __stdcall CMGameGL::SetCullMode(int mode) {
	switch (mode) {
	case 0:
		D3DDevice_SetRenderState_CullMode(0);
		return 0;
	case 2:
		D3DDevice_SetRenderState_CullMode(0x900);
		return 0;
	}
	D3DDevice_SetRenderState_CullMode(0x901);
	return 0;
}

// Address: 0x00150480
// Status: matching
HRESULT __stdcall CMGameGL::SetEdgeAntiAlias(DWORD value) {
	D3DDevice_SetRenderState_EdgeAntiAlias(value);
	return 0;
}

// Address: 0x00150490
// Status: matching
HRESULT __stdcall CMGameGL::IgnoreSetting_MAYBE(DWORD unused) {
	return 1;
}

// Folded into the stub 0x0014D080.
HRESULT __stdcall CMGameGL::ReturnZeroAlt() {
	return 0;
}

// Address: 0x001504A0
// Status: matching
HRESULT __stdcall CMGameGL::SetFogColour(D3DCOLOR colour) {
	D3DDevice_SetRenderState_FogColor(colour);
	return 0;
}

// Address: 0x001504B0
// Status: matching
HRESULT __stdcall CMGameGL::NotSupported_MAYBE(DWORD unused) {
	return 0x80004001;
}

// Address: 0x001504C0
// Status: matching
HRESULT __stdcall CMGameGL::SetNormalizeNormals(DWORD value) {
	D3DDevice_SetRenderState_NormalizeNormals(value);
	return 0;
}

// Address: 0x001504D0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
// Sets a render state by its D3DRENDERSTATETYPE number: the simple and the deferred ones are
// stored in the device state, the rest have their own device functions.
HRESULT __stdcall CMGameGL::setRenderState(int state, DWORD val) {
	if (state < D3DRS_SIMPLE_MAX) {
		D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[state], val);
		D3D__RenderState[state] = val;
		return 0;
	}
	if (state < D3DRS_DEFERRED_MAX) {
		D3D__DirtyFlags |= D3DDIRTYFROMRENDERSTATE[state - D3DRS_SIMPLE_MAX];
		D3D__RenderState[state] = val;
		return 0;
	}
	if (state == D3DRS_PSTEXTUREMODES) {
		D3DDevice_SetRenderState_PSTextureModes(val);
		return 0;
	}
	if (state == D3DRS_VERTEXBLEND) {
		D3DDevice_SetRenderState_VertexBlend(val);
		return 0;
	}
	if (state == D3DRS_FOGCOLOR) {
		D3DDevice_SetRenderState_FogColor(val);
		return 0;
	}
	if (state == D3DRS_FILLMODE) {
		D3DDevice_SetRenderState_FillMode(val);
		return 0;
	}
	if (state == D3DRS_BACKFILLMODE) {
		D3DDevice_SetRenderState_BackFillMode(val);
		return 0;
	}
	if (state == D3DRS_TWOSIDEDLIGHTING) {
		D3DDevice_SetRenderState_TwoSidedLighting(val);
		return 0;
	}
	if (state == D3DRS_NORMALIZENORMALS) {
		D3DDevice_SetRenderState_NormalizeNormals(val);
		return 0;
	}
	if (state == D3DRS_ZENABLE) {
		D3DDevice_SetRenderState_ZEnable(val);
		return 0;
	}
	if (state == D3DRS_STENCILENABLE) {
		D3DDevice_SetRenderState_StencilEnable(val);
		return 0;
	}
	if (state == D3DRS_STENCILFAIL) {
		D3DDevice_SetRenderState_StencilFail(val);
		return 0;
	}
	if (state == D3DRS_CULLMODE) {
		D3DDevice_SetRenderState_CullMode(val);
		return 0;
	}
	if (state == D3DRS_FRONTFACE) {
		D3DDevice_SetRenderState_FrontFace(val);
		return 0;
	}
	if (state == D3DRS_TEXTUREFACTOR) {
		D3DDevice_SetRenderState_TextureFactor(val);
		return 0;
	}
	if (state == D3DRS_ZBIAS) {
		D3DDevice_SetRenderState_ZBias(val);
		return 0;
	}
	if (state == D3DRS_LOGICOP) {
		D3DDevice_SetRenderState_LogicOp(val);
		return 0;
	}
	if (state == D3DRS_EDGEANTIALIAS) {
		D3DDevice_SetRenderState_EdgeAntiAlias(val);
		return 0;
	}
	if (state == D3DRS_MULTISAMPLEANTIALIAS) {
		D3DDevice_SetRenderState_MultiSampleAntiAlias(val);
		return 0;
	}
	if (state == D3DRS_MULTISAMPLEMASK) {
		D3DDevice_SetRenderState_MultiSampleMask(val);
		return 0;
	}
	if (state == D3DRS_MULTISAMPLEMODE) {
		D3DDevice_SetRenderState_MultiSampleMode(val);
		return 0;
	}
	if (state == D3DRS_MULTISAMPLERENDERTARGETMODE) {
		D3DDevice_SetRenderState_MultiSampleRenderTargetMode(val);
		return 0;
	}
	if (state == D3DRS_SHADOWFUNC) {
		D3DDevice_SetRenderState_ShadowFunc(val);
		return 0;
	}
	if (state == D3DRS_LINEWIDTH) {
		D3DDevice_SetRenderState_LineWidth(val);
		return 0;
	}
	if (state == D3DRS_DXT1NOISEENABLE) {
		D3DDevice_SetRenderState_Dxt1NoiseEnable(val);
		return 0;
	}
	if (state == D3DRS_YUVENABLE) {
		D3DDevice_SetRenderState_YuvEnable(val);
		return 0;
	}
	if (state == D3DRS_OCCLUSIONCULLENABLE) {
		D3DDevice_SetRenderState_OcclusionCullEnable(val);
		return 0;
	}
	if (state == D3DRS_STENCILCULLENABLE) {
		D3DDevice_SetRenderState_StencilCullEnable(val);
		return 0;
	}
	if (state == D3DRS_ROPZCMPALWAYSREAD) {
		D3DDevice_SetRenderState_RopZCmpAlwaysRead(val);
		return 0;
	}
	if (state == D3DRS_ROPZREAD) {
		D3DDevice_SetRenderState_RopZRead(val);
		return 0;
	}
	if (state == D3DRS_DONOTCULLUNCOMPRESSED) {
		D3DDevice_SetRenderState_DoNotCullUncompressed(val);
	}
	return 0;
}

// Address: 0x001507C0
// Status: matching
HRESULT __stdcall CMGameGL::getRenderState(int state, DWORD * out) {
	*out = D3D__RenderState[state];
	return 1;
}

// Address: 0x001507E0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetSmoothShading(BOOL value) {
	DWORD v = value ? D3DSHADE_GOURAUD : D3DSHADE_FLAT;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SHADEMODE], v);
	D3D__RenderState[D3DRS_SHADEMODE] = v;
	return 0;
}

// Folded into 0x001504B0.
HRESULT __stdcall CMGameGL::NotSupportedAlt_MAYBE(DWORD unused) {
	return 0x80004001;
}

// Address: 0x00150810
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetDitherEnable(DWORD value) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DITHERENABLE], value);
	D3D__RenderState[D3DRS_DITHERENABLE] = value;
	return 0;
}

// Address: 0x00150830
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::setSpecularEnable(BOOL value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_LIGHTS | D3DDIRTYFLAG_SPECFOG_COMBINER;
	D3D__RenderState[D3DRS_SPECULARENABLE] = value;
	return 0;
}

// Address: 0x00150850
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::setLighting(BOOL value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_LIGHTS | D3DDIRTYFLAG_TRANSFORM;
	D3D__RenderState[D3DRS_LIGHTING] = value;
	return 0;
}

// Address: 0x00150870
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetColorVertex(DWORD value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_LIGHTS;
	D3D__RenderState[D3DRS_COLORVERTEX] = value;
	return 0;
}

// Address: 0x00150890
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::setAlphaBlendEnabled(BOOL value) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ALPHABLENDENABLE], value);
	D3D__RenderState[D3DRS_ALPHABLENDENABLE] = value;
	return 0;
}

// Address: 0x001508B0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetBlendFunc(DWORD src, DWORD dst) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SRCBLEND], src);
	D3D__RenderState[D3DRS_SRCBLEND] = src;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DESTBLEND], dst);
	D3D__RenderState[D3DRS_DESTBLEND] = dst;
	return 0;
}

// Address: 0x001508F0
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetAlphaTestEnable(DWORD value) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ALPHATESTENABLE], value);
	D3D__RenderState[D3DRS_ALPHATESTENABLE] = value;
	return 0;
}

// Address: 0x00150910
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetDepthWriteEnable(DWORD value) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZWRITEENABLE], value);
	D3D__RenderState[D3DRS_ZWRITEENABLE] = value;
	return 0;
}

// Address: 0x00150930
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetDepthFunc(DWORD value) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZFUNC], value);
	D3D__RenderState[D3DRS_ZFUNC] = value;
	return 0;
}

// Address: 0x00150950
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::setFogEnable(BOOL value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_SPECFOG_COMBINER;
	D3D__RenderState[D3DRS_FOGENABLE] = value;
	return 0;
}

// Address: 0x00150970
// Status: matching
// Quality: stand-in (the SDK's state setter is expanded by hand into its dirty flags and state array)
HRESULT __stdcall CMGameGL::SetFogTable(DWORD start, DWORD end, float density) {
	if (density != 0.0f) {
		D3D__RenderState[D3DRS_FOGSTART] = start;
		D3D__DirtyFlags |= D3DDIRTYFLAG_SPECFOG_COMBINER;
		D3D__RenderState[D3DRS_FOGEND] = end;
		D3D__RenderState[D3DRS_FOGTABLEMODE] = D3DFOG_LINEAR;
		D3D__RenderState[D3DRS_FOGDENSITY] = *(DWORD *)&density;
		return 0;
	}
	D3D__DirtyFlags |= D3DDIRTYFLAG_SPECFOG_COMBINER;
	D3D__RenderState[D3DRS_FOGTABLEMODE] = D3DFOG_NONE;
	return 0;
}

// Address: 0x001509D0
// Status: matching
// A static function of IsSameMaterial (registers: ecx and eax): are the three values equal?
static BOOL IsSameVector3(DWORD * a, DWORD * b) {
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

// Address: 0x001509F0
// Status: matching
// Quality: stand-in (the materials are compared as DWORD arrays by word index where their members belong)
// A static function of StoreMaterial (registers: edi and esi, the flags on the stack): are two
// materials equal? With bit 0 of the flags the ambient and emissive colours and the power are
// compared too. The values are compared as raw dwords, the power as a float.
static BOOL IsSameMaterial(DWORD * a, DWORD * b, UINT flags) {
	if (a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3] &&
	    a[8] == b[8] && a[9] == b[9] && a[10] == b[10]) {
		if (!(flags & 1)) {
			return TRUE;
		}
		if (a[4] == b[4] && a[5] == b[5] && a[6] == b[6] &&
		    IsSameVector3(&a[12], &b[12]) && *(float *)&a[16] == *(float *)&b[16]) {
			return TRUE;
		}
	}
	return FALSE;
}

// The image surface's unlock does nothing: folded into the empty body at 0x00011C80.
void __stdcall CImageSurface::Unlock() {
}

// Address: 0x00150A70
// Status: matching
// Stores a material in a slot and makes it the one in use through setMaterial. The material is
// given as the packed colours (diffuse, specular, ambient, emissive, then the power) or, with
// bit 8 of the flags, as a D3DMATERIAL8. With bit 0 or 1 of the flags an identical material
// already in a slot is reused, else the first free slot is taken (else the given index).
UINT __stdcall CMGameGL::StoreMaterial(UINT index, float * data, UINT flags) {
	D3DMATERIAL8 material;
	UINT i;
	if (index < g_materialSlotCount) {
		if (flags & 0x100) {
			material = *(D3DMATERIAL8 *)data;
		} else {
			PackedMaterial * packed = (PackedMaterial *)data;
			unpack4((D3DVECTOR4 *)&material.Diffuse, packed->diffuse);
			unpack3((D3DVECTOR *)&material.Ambient, packed->ambient);
			unpack3((D3DVECTOR *)&material.Specular, packed->specular);
			unpack3((D3DVECTOR *)&material.Emissive, packed->emissive);
			material.Power = packed->power;
		}
		if (flags & 3) {
			for (i = 0; i < g_materialSlotCount; i++) {
				if (g_materialSlots[i].inUse != 0 && IsSameMaterial((DWORD *)&material, (DWORD *)&g_materialSlots[i], flags)) {
					this->setMaterial(i);
					return i;
				}
			}
			for (i = 0; i < g_materialSlotCount; i++) {
				if (g_materialSlots[i].inUse == 0) {
					index = i;
					break;
				}
			}
		}
		g_materialSlots[index].material = material;
		g_materialSlots[index].inUse = 1;
		this->setMaterial(index);
		return index;
	}
	return 0x80070057;
}

// Address: 0x00150BB0
// Status: matching
// Frees a material slot.
HRESULT CMGameGL::FreeMaterial(UINT index) {
	if (index < g_materialSlotCount) {
		g_materialSlots[index].material = g_defaultMaterial;
		g_materialSlots[index].inUse = 0;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00150C00
// Status: matching
// Frees one material slot, or all of them (index -1).
HRESULT __stdcall CMGameGL::FreeMaterials(int index) {
	if (index == -1) {
		for (UINT i = 0; i < g_materialSlotCount; i++) {
			if (i < g_materialSlotCount) {
				g_materialSlots[i].material = g_defaultMaterial;
				g_materialSlots[i].inUse = 0;
			}
		}
		return 0;
	}
	return FreeMaterial(index);
}

// Address: 0x00150C70
// Status: matching
// The slot address is written twice (stored, then passed): VC7 shares the computation, and the
// two expressions put the table pointer in ecx where a reread of g_material gives edx.
static MaterialSlot s_spareMaterial;
static MaterialSlot * Slot(UINT index) { return index < g_materialSlotCount ? &g_materialSlots[index] : &s_spareMaterial; }
int __stdcall CMGameGL::setMaterial(UINT index) {
	g_material = &Slot(index)->material;
	D3DDevice_SetMaterial(&Slot(index)->material);
	return 0;
}

// Address: 0x00150CA0
// Status: matching
// Sets one part of a material slot (what: 1 diffuse, 2 specular, 4 ambient, 8 emissive, 0x10 the
// power, 0x20 all of them from packed colours, 0x100 all of them from a D3DMATERIAL8). The data
// is a packed colour, the power, or a pointer.
HRESULT __stdcall CMGameGL::SetMaterialPart(int index, UINT what, UINT data) {
	MaterialSlot * slot = Slot(index);
	switch (what) {
	case 1:
		unpack4((D3DVECTOR4 *)&slot->material.Diffuse, data);
		return 0;
	case 2:
		unpack3((D3DVECTOR *)&slot->material.Specular, data);
		return 0;
	case 4:
		unpack3((D3DVECTOR *)&slot->material.Ambient, data);
		return 0;
	case 8:
		unpack3((D3DVECTOR *)&slot->material.Emissive, data);
		return 0;
	case 0x10:
		slot->material.Power = *(float *)&data;
		return 0;
	case 0x20: {
		PackedMaterial * packed = (PackedMaterial *)data;
		unpack4((D3DVECTOR4 *)&slot->material.Diffuse, packed->diffuse);
		unpack3((D3DVECTOR *)&slot->material.Ambient, packed->ambient);
		unpack3((D3DVECTOR *)&slot->material.Specular, packed->specular);
		unpack3((D3DVECTOR *)&slot->material.Emissive, packed->emissive);
		slot->material.Power = packed->power;
		return 0;
	}
	case 0x100:
		slot->material = *(D3DMATERIAL8 *)data;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00150D90
// Status: matching
// Reads one property of a material slot: 1 diffuse, 2 specular, 4 ambient, 8 emissive (each
// packed to a colour), 0x10 the power, 0x20 all five (a colour each plus the power) and 0x100
// the whole structure.
HRESULT __stdcall CMGameGL::GetMaterialPart(int index, UINT what, DWORD * out) {
	D3DMATERIAL8 * m = &Slot(index)->material;
	switch (what) {
	case 4:
		*out = this->sub.scalePack((D3DVECTOR *)&m->Ambient);
		return 0;
	case 2:
		*out = this->sub.scalePack((D3DVECTOR *)&m->Specular);
		return 0;
	case 1:
		*out = this->sub.PackColour((D3DVECTOR4 *)&m->Diffuse);
		return 0;
	case 8:
		*out = this->sub.scalePack((D3DVECTOR *)&m->Emissive);
		return 0;
	case 0x100:
		memcpy(out, m, sizeof(D3DMATERIAL8));
		return 0;
	case 0x20:
		out[0] = this->sub.PackColour((D3DVECTOR4 *)&m->Diffuse);
		out[1] = this->sub.scalePack((D3DVECTOR *)&m->Specular);
		out[2] = this->sub.scalePack((D3DVECTOR *)&m->Ambient);
		out[3] = this->sub.scalePack((D3DVECTOR *)&m->Emissive);
		out[4] = *(DWORD *)&m->Power;
		return 0;
	case 0x10:
		*out = *(DWORD *)&m->Power;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00150EA0
// Status: matching
// Allocates zeroed committed memory.
void * __cdecl AllocZeroedMemory(UINT size) {
	void * p = VirtualAlloc(0, size, 0x3000, 4);
	if (p != 0) {
		memset(p, 0, size);
	}
	return p;
}

// Address: 0x00150EE0
// Status: matching
// Allocates the table of the materials (the count is in the creation parameters) and selects
// the first slot.
HRESULT CMGameGL::AllocMaterials(MGLCLASS * params) {
	HRESULT hr;
	UINT count = params->materialCount;
	if (count != 0) {
		UINT size = count * sizeof(MaterialSlot);
		MaterialSlot * table = (MaterialSlot *)VirtualAlloc(0, size, 0x3000, 4);
		if (table != 0) {
			memset(table, 0, size);
			g_materialSlots = table;
			g_materialSlotCount = params->materialCount;
			this->FreeMaterials(-1);
			hr = 0;
		} else {
			hr = 0x8007000E;
		}
	} else {
		g_materialSlots = 0;
		g_materialSlotCount = 0;
		hr = 1;
	}
	return hr;
}

// Address: 0x00150F70
// Status: matching
void CMGameGL::FreeMaterialSlots() {
	if (g_materialSlots != 0) {
		VirtualFree(g_materialSlots, 0, 0x8000);
		g_materialSlots = 0;
		g_materialSlotCount = 0;
	}
}

// Address: 0x00150FA0
// Status: matching
HRESULT __stdcall CMGameGL::SetLineWidth(DWORD value) {
	D3DDevice_SetRenderState_LineWidth(value);
	return 0;
}

// Address: 0x00150FB0
// Status: matching
HRESULT __stdcall CMGameGL::SetVertexBlend(int value) {
	D3DDevice_SetRenderState_VertexBlend(value != 0);
	return 0;
}

// Address: 0x00150FD0
// Status: matching
// Not implemented.
HRESULT __stdcall CMGameGL::NotSupportedNoArgs_MAYBE() {
	return 0x80004001;
}

// Sets a deferred render state of the point sprites as the XDK setter does.
// Layout: stand-in (a made-up copy of the SDK's deferred state setter)
static inline void setDeferredRenderState(D3DRENDERSTATETYPE state, DWORD value) {
	D3D__DirtyFlags |= D3DDIRTYFLAG_POINTPARAMS;
	D3D__RenderState[state] = value;
}

// Folded into 0x00150FD0.
HRESULT __stdcall CMGameGL::NotSupportedNoArgsAlt_MAYBE() {
	return 0x80004001;
}

// Address: 0x00150FE0
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand, and the floats are stored through DWORD casts of locals kept for the stack slots)
// Copies the texture stage 0 settings of the first stage to the fourth, binds the first texture
// there and sets the deferred state that depends on the viewport height and this->focalLength.
// The squared scale goes through a float local passed as a DWORD to the setter model: that
// stores it in the dead slot of this and copies it as a dword, as the original does (a float
// parameter or a direct store gives fstp to the state). The colour operation read before the
// copies (in index order) gives the original load order; the dirty flags in two steps (0x100 in
// the setter) and the ternary mask (sbb/and with no neg) give the rest.
HRESULT __stdcall CMGameGL::EnablePointSprites(float pointSize) {
	D3DBaseTexture * tex = 0;
	D3DDevice_GetTexture2(0, &tex);
	D3DDevice_SetTexture(3, tex);
	D3DResource_Release((D3DResource *)tex);
	float h = (float)g_viewport.Height;
	DWORD colorOp = D3D__TextureState[0][D3DTSS_COLOROP];
	D3D__TextureState[3][D3DTSS_COLORARG1] = D3D__TextureState[0][D3DTSS_COLORARG1];
	D3D__TextureState[3][D3DTSS_COLORARG2] = D3D__TextureState[0][D3DTSS_COLORARG2];
	D3D__TextureState[3][D3DTSS_ALPHAOP] = D3D__TextureState[0][D3DTSS_ALPHAOP];
	D3D__TextureState[3][D3DTSS_ALPHAARG1] = D3D__TextureState[0][D3DTSS_ALPHAARG1];
	D3D__TextureState[3][D3DTSS_ALPHAARG2] = D3D__TextureState[0][D3DTSS_ALPHAARG2];
	D3D__DirtyFlags |= ((colorOp < D3DTOP_BUMPENVMAP) ? D3DDIRTYFLAG_COMBINERS : (D3DDIRTYFLAG_COMBINERS | D3DDIRTYFLAG_SHADER_STAGE_PROGRAM | D3DDIRTYFLAG_TEXTURE_STATE)) | D3DDIRTYFLAG_COMBINERS | D3DDIRTYFLAG_POINTPARAMS;
	D3D__TextureState[3][D3DTSS_COLOROP] = colorOp;
	D3D__RenderState[D3DRS_POINTSPRITEENABLE] = TRUE;
	h = h / this->focalLength;
	D3D__RenderState[D3DRS_POINTSCALEENABLE] = TRUE;
	D3D__RenderState[D3DRS_POINTSIZE] = *(DWORD *)&pointSize;
	float scale = h * h;
	setDeferredRenderState(D3DRS_POINTSCALE_C, *(DWORD *)&scale);
	return 0;
}

// Address: 0x001510D0
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
HRESULT __stdcall CMGameGL::ResetStage3() {
	D3DDevice_SetTexture(3, 0);
	D3D__TextureState[3][D3DTSS_COLOROP] = D3DTOP_DISABLE;
	D3D__TextureState[3][D3DTSS_ALPHAOP] = D3DTOP_DISABLE;
	D3D__DirtyFlags |= D3DDIRTYFLAG_COMBINERS | D3DDIRTYFLAG_POINTPARAMS;
	*(float *)&D3D__RenderState[D3DRS_POINTSIZE] = 1.0f;
	D3D__RenderState[D3DRS_POINTSPRITEENABLE] = FALSE;
	D3D__RenderState[D3DRS_POINTSCALEENABLE] = FALSE;
	return 0;
}

// Address: 0x00151120
// Status: matching
HRESULT __stdcall CMGameGL::setStencilEnable(BOOL value) {
	D3DDevice_SetRenderState_StencilEnable(value);
	return 0;
}

// Address: 0x00151130
// Status: matching
HRESULT __stdcall CMGameGL::resetDiffuseVertexData() {
	g_diffuseVertexData.x = 0.0f;
	g_diffuseVertexData.y = 0.0f;
	g_diffuseVertexData.z = 0.0f;
	g_diffuseVertexData.w = 0.5f;
	return 0;
}

// Address: 0x00151160
// Status: matching
HRESULT __stdcall CMGameGL::setDiffuseVertexData(DWORD packed) {
	unpack4(&g_diffuseVertexData, packed);
	return 0;
}

// Address: 0x00151180
// Status: matching
HRESULT __stdcall CMGameGL::setReverseCull(DWORD value) {
	g_reverseCull = value;
	D3DDevice_SetRenderState_StencilEnable(1);
	return 0;
}

// Address: 0x001511A0
// Status: matching
HRESULT __stdcall CMGameGL::EnableStencil() {
	D3DDevice_SetRenderState_StencilEnable(1);
	return 0;
}

// Address: 0x001511B0
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
HRESULT __stdcall CMGameGL::setStencilSettings(DWORD pass, DWORD func, DWORD ref) {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILREF], ref);
	D3D__RenderState[D3DRS_STENCILREF] = ref;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILPASS], pass);
	D3D__RenderState[D3DRS_STENCILPASS] = pass;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILFUNC], func);
	D3D__RenderState[D3DRS_STENCILFUNC] = func;
	return 0;
}

// Address: 0x00151200
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
// The preset for ordinary alpha blended drawing: culls according to g_reverseCull and
// restores the blend, stencil and depth test state.
HRESULT __stdcall CMGameGL::SetAlphaBlendState() {
	if (g_reverseCull == 1) {
		D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZFUNC], D3DCMP_GREATEREQUAL);
		D3D__RenderState[D3DRS_ZFUNC] = D3DCMP_GREATEREQUAL;
		D3DDevice_SetRenderState_CullMode(0x900);
	} else {
		D3DDevice_SetRenderState_CullMode(0x901);
	}
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ALPHABLENDENABLE], TRUE);
	D3D__RenderState[D3DRS_ALPHABLENDENABLE] = TRUE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SRCBLEND], D3DBLEND_ZERO);
	D3D__RenderState[D3DRS_SRCBLEND] = D3DBLEND_ZERO;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DESTBLEND], D3DBLEND_ONE);
	D3D__RenderState[D3DRS_DESTBLEND] = D3DBLEND_ONE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZWRITEENABLE], FALSE);
	D3D__RenderState[D3DRS_ZWRITEENABLE] = FALSE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILFUNC], D3DCMP_ALWAYS);
	D3D__RenderState[D3DRS_STENCILFUNC] = D3DCMP_ALWAYS;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILPASS], D3DSTENCILOP_INCRSAT);
	D3D__RenderState[D3DRS_STENCILPASS] = D3DSTENCILOP_INCRSAT;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILREF], 1);
	D3D__RenderState[D3DRS_STENCILREF] = 1;
	return 0;
}

// Address: 0x001512E0
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
HRESULT __stdcall CMGameGL::SetStencilDecrementState() {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILPASS], D3DSTENCILOP_DECRSAT);
	D3D__RenderState[D3DRS_STENCILPASS] = D3DSTENCILOP_DECRSAT;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILREF], 1);
	D3D__RenderState[D3DRS_STENCILREF] = 1;
	D3DDevice_SetRenderState_CullMode(g_reverseCull == 1 ? 0x901 : 0x900);
	return 0;
}

// Address: 0x00151330
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays, and the corners are assigned out of order only to place the locals' stack slots)
// Draws a screen quad (the whole viewport, or the rectangle given) as a triangle strip in the
// diffuse colour of g_diffuseVertexData with texture coordinates 0..1.
HRESULT __stdcall CMGameGL::DrawScreenQuad(RECT * rect) {
	float x1, x2, y2, y1;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SRCBLEND], D3DBLEND_SRCALPHA);
	D3D__RenderState[D3DRS_SRCBLEND] = D3DBLEND_SRCALPHA;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DESTBLEND], D3DBLEND_INVSRCALPHA);
	D3D__RenderState[D3DRS_DESTBLEND] = D3DBLEND_INVSRCALPHA;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILPASS], D3DSTENCILOP_KEEP);
	D3D__RenderState[D3DRS_STENCILPASS] = D3DSTENCILOP_KEEP;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILFUNC], D3DCMP_LESSEQUAL);
	D3D__RenderState[D3DRS_STENCILFUNC] = D3DCMP_LESSEQUAL;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILREF], 1);
	D3D__RenderState[D3DRS_STENCILREF] = 1;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZFUNC], D3DCMP_LESSEQUAL);
	D3D__RenderState[D3DRS_ZFUNC] = D3DCMP_LESSEQUAL;
	D3DDevice_SetRenderState_CullMode(0x901);
	D3DDevice_SetVertexShader(0x1C4);
	D3DDevice_Begin(D3DPT_TRIANGLESTRIP);
	D3DDevice_SetVertexData4f(3, g_diffuseVertexData.x, g_diffuseVertexData.y, g_diffuseVertexData.z, g_diffuseVertexData.w);
	D3DDevice_SetVertexData4f(4, 0.0f, 0.0f, 0.0f, 0.0f);
	if (rect != 0) {
		x1 = (float)rect->left;
		y1 = (float)rect->top;
		x2 = (float)rect->right;
		y2 = (float)rect->bottom;
	} else {
		y1 = 0.0f;  // y1 before x1 fixes the stack slots of the locals
		x1 = 0.0f;
		x2 = (float)this->viewportWidth;
		y2 = (float)this->viewportHeight;
	}
	D3DDevice_SetVertexData2f(9, 0.0f, 0.0f);
	D3DDevice_SetVertexData4f(-1, x1, y1, 0.5f, 0.5f);
	D3DDevice_SetVertexData2f(9, 1.0f, 0.0f);
	D3DDevice_SetVertexData4f(-1, x2, y1, 0.5f, 0.5f);
	D3DDevice_SetVertexData2f(9, 0.0f, 1.0f);
	D3DDevice_SetVertexData4f(-1, x1, y2, 0.5f, 0.5f);
	D3DDevice_SetVertexData2f(9, 1.0f, 1.0f);
	D3DDevice_SetVertexData4f(-1, x2, y2, 0.5f, 0.5f);
	D3DDevice_End();
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZWRITEENABLE], TRUE);
	D3D__RenderState[D3DRS_ZWRITEENABLE] = TRUE;
	D3DDevice_SetRenderState_StencilEnable(0);
	return 0;
}

// Address: 0x00151520
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
HRESULT __stdcall CMGameGL::SetStencilReplaceState() {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ALPHABLENDENABLE], TRUE);
	D3D__RenderState[D3DRS_ALPHABLENDENABLE] = TRUE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SRCBLEND], D3DBLEND_ZERO);
	D3D__RenderState[D3DRS_SRCBLEND] = D3DBLEND_ZERO;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DESTBLEND], D3DBLEND_ONE);
	D3D__RenderState[D3DRS_DESTBLEND] = D3DBLEND_ONE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZWRITEENABLE], FALSE);
	D3D__RenderState[D3DRS_ZWRITEENABLE] = FALSE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILPASS], D3DSTENCILOP_REPLACE);
	D3D__RenderState[D3DRS_STENCILPASS] = D3DSTENCILOP_REPLACE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILREF], 1);
	D3D__RenderState[D3DRS_STENCILREF] = 1;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILFUNC], D3DCMP_ALWAYS);
	D3D__RenderState[D3DRS_STENCILFUNC] = D3DCMP_ALWAYS;
	return 0;
}

// Address: 0x001515D0
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
// Blend preset with a stencil function: mode 1 is D3DCMP_LESSEQUAL, 2 is D3DCMP_GREATER.
HRESULT __stdcall CMGameGL::SetTranslucentDepth(int mode) {
	DWORD func;
	switch (mode) {
	case 2:
		func = D3DCMP_GREATER;
		break;
	case 1:
		func = D3DCMP_LESSEQUAL;
		break;
	default:
		return 0x80070057;
	}
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SRCBLEND], D3DBLEND_SRCALPHA);
	D3D__RenderState[D3DRS_SRCBLEND] = D3DBLEND_SRCALPHA;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DESTBLEND], D3DBLEND_INVSRCALPHA);
	D3D__RenderState[D3DRS_DESTBLEND] = D3DBLEND_INVSRCALPHA;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZWRITEENABLE], TRUE);
	D3D__RenderState[D3DRS_ZWRITEENABLE] = TRUE;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILPASS], D3DSTENCILOP_KEEP);
	D3D__RenderState[D3DRS_STENCILPASS] = D3DSTENCILOP_KEEP;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_STENCILFUNC], func);
	D3D__RenderState[D3DRS_STENCILFUNC] = func;
	return 0;
}

// Address: 0x00151670
// Status: matching
// Quality: stand-in (the SDK's state setters are expanded by hand into the dirty flags and state arrays)
HRESULT __stdcall CMGameGL::SetTranslucent() {
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_SRCBLEND], D3DBLEND_SRCALPHA);
	D3D__RenderState[D3DRS_SRCBLEND] = D3DBLEND_SRCALPHA;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_DESTBLEND], D3DBLEND_INVSRCALPHA);
	D3D__RenderState[D3DRS_DESTBLEND] = D3DBLEND_INVSRCALPHA;
	D3DDevice_SetRenderState_Simple(D3DSIMPLERENDERSTATEENCODE[D3DRS_ZWRITEENABLE], TRUE);
	D3D__RenderState[D3DRS_ZWRITEENABLE] = TRUE;
	D3DDevice_SetRenderState_StencilEnable(0);
	return 0;
}

// Address: 0x001516D0
// Status: matching
// Builds the glyph table and the texture of the font from the font data: 0x600 bytes of glyph
// metrics, then a 128x128 bitmap of 2-bit pixels, which is expanded to 8-bit alpha (0, 0x44,
// 0x88, 0xFF) and handed to the graphics object as the texture of the given index.
HRESULT CMGameGLFont::BuildFont(FontGlyph * dest, int index, BYTE * data) {
	memcpy(dest, data, 96 * sizeof(FontGlyph));
	BYTE * mem = (BYTE *)GlobalAlloc(0x40, 0x4020);
	if (mem != 0) {
		BYTE * pix = (BYTE *)(((UINT)mem + 0x1F) & 0xFFFFFFE0);
		BYTE * src = data + 0x600;
		BYTE * p = pix;
		for (int row = 0; row < 128; row++) {
			for (int col = 0; col < 32; col++) {
				BYTE b = *src++;
				BYTE v;
				switch (b >> 6) {
				case 0: v = 0; break;
				case 1: v = 0x44; break;
				case 2: v = 0x88; break;
				default: v = 0xFF; break;
				}
				p[0] = v;
				switch ((b >> 4) & 3) {
				case 0: v = 0; break;
				case 1: v = 0x44; break;
				case 2: v = 0x88; break;
				default: v = 0xFF; break;
				}
				p[1] = v;
				switch ((b >> 2) & 3) {
				case 0: v = 0; break;
				case 1: v = 0x44; break;
				case 2: v = 0x88; break;
				default: v = 0xFF; break;
				}
				p[2] = v;
				switch (b & 3) {
				case 0: v = 0; break;
				case 1: v = 0x44; break;
				case 2: v = 0x88; break;
				default: v = 0xFF; break;
				}
				p[3] = v;
				p += 4;
			}
		}
		TextureDesc desc;
		desc.data = pix;
		desc.dimensions = 0x80;   // 128 wide, height 0 (square)
		desc.flags = 0xF;
		desc.levels = 0;
		HRESULT hr = g_gameGL->LoadTexture(index, &desc);
		GlobalFree(mem);
		return hr;
	}
	return 0x8007000E;
}

// Address: 0x00151820
// Status: matching
void __stdcall CMGameGLFont::setSomeThings(int fixedScale, DWORD colour) {
	this->scale = (float)fixedScale * 0.0625f;
	unpack4(&this->rgba, colour);
}

// Address: 0x00151840
// Status: matching
// Draws the text as a list of textured quads at (x, y) in the colour of the font. A glyph is
// 16 bytes: the texture coordinates (u, v), the width and a spare word.
void __stdcall CMGameGLFont::draw(int x, int y, char * str) {
	g_gameGL->setTextureByIndex(0, this->textureIndex);
	D3DDevice_SetVertexShader(0x1C4);
	D3DDevice_Begin(D3DPT_QUADLIST);
	D3DDevice_SetVertexData4f(3, this->rgba.x, this->rgba.y, this->rgba.z, this->rgba.w);
	D3DDevice_SetVertexData4f(4, 0.0f, 0.0f, 0.0f, 0.0f);
	float x0 = (float)x;
	float y0 = (float)y;
	float y1 = this->scale * 16.0f + y0;
	while (*str != 0) {
		FontGlyph * g = &this->glyphs[*str - 0x20];
		float u = g->u;
		float v = g->v;
		float x1 = g->width * this->scale + x0;
		str++;
		float u1 = g->width * 0.007874016f + u;
		float v1 = v + 0.12598425f;
		D3DDevice_SetVertexData2f(9, u, v);
		D3DDevice_SetVertexData4f(-1, x0, y0, 0.01f, 100.0f);
		D3DDevice_SetVertexData2f(9, u1, v);
		D3DDevice_SetVertexData4f(-1, x1, y0, 0.01f, 100.0f);
		D3DDevice_SetVertexData2f(9, u1, v1);
		D3DDevice_SetVertexData4f(-1, x1, y1, 0.01f, 100.0f);
		D3DDevice_SetVertexData2f(9, u, v1);
		D3DDevice_SetVertexData4f(-1, x0, y1, 0.01f, 100.0f);
		x0 = x1;
	}
	D3DDevice_End();
}

// Address: 0x001519D0
// Status: matching
void __stdcall CMGameGLFont::drawDecimal(int x, int y, int val) {
	wsprintf(g_buf, "%d", val);
	this->draw(x, y, g_buf);
}

// Address: 0x00151A00
// Status: matching
void __stdcall CMGameGLFont::drawPaddedHex(int x, int y, UINT val) {
	wsprintf(g_buf, "%08x", val);
	this->draw(x, y, g_buf);
}

// Address: 0x00151A30
// Status: matching
// Draws a float with six significant digits.
void __stdcall CMGameGLFont::drawUnknown(int x, int y, float val) {
	char text[32];
	_gcvt(val, 6, text);
	char * d = g_buf;
	char * s = text;
	while (*s != 0) {
		*d++ = *s++;
	}
	*d = 0;
	this->draw(x, y, g_buf);
}

// The font's AddRef: folded into the shared body 0x0014D4A0.
ULONG __stdcall CMGameGLFont::AddRef() {
	return ++this->refCnt;
}

// Address: 0x00151A90
// Status: matching
void __cdecl CMGameGLFont::drawFormat(int x, int y, char * fmt, ...) {
	va_list arguments;
	va_start(arguments, fmt);
	wvsprintfA(g_buf, fmt, arguments);
	va_end(arguments);
	this->draw(x, y, g_buf);
}

// Address: 0x00151AC0
// Status: matching
HRESULT __stdcall CMGameGLFont::QueryInterface(IID * riid, void * * ppvObject) {
	if (memcmp(riid, &CMGameGLFont::iid, sizeof(IID)) == 0) {
		*ppvObject = this;
		this->AddRef();
		return 0;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x00151B00
// Status: matching
// Loads the glyph table and the texture: mode 1 takes the font data at the address given,
// mode 2 reads it from the file of that name. An index of -1 takes the last texture slot.
// The original pushes ebp/edi only after the VirtualAlloc test and places the out-of-memory return
// last: a single join (`hr >= 0`) after the mode chain, and the open-failure arm written after the
// success arm, give that layout.
int CMGameGLFont::Initialize(int index, char * source, int mode) {
	FontGlyph * mem = (FontGlyph *)VirtualAlloc(0, 96 * sizeof(FontGlyph), 0x3000, 4);
	if (mem != 0) {
		memset(mem, 0, 96 * sizeof(FontGlyph));
		if (index == -1) {
			index = g_lenOfSomeTextureArray - 1;
		}
		this->textureIndex = index;
		HANDLE hFile;
		DWORD size;
		void * buf;
		HRESULT hr;
		if (mode == 1) {
			hr = this->BuildFont(mem, index, (BYTE *)source);
		} else if (mode == 2) {
			hFile = CreateFile(source, 0x80000000, 0, 0, 3, 0x80, 0);
			if (hFile != INVALID_HANDLE_VALUE) {
				size = GetFileSize(hFile, 0);
				buf = GlobalAlloc(0x40, size);
				if (buf != 0) {
					ReadBytes(hFile, buf, size);
					hr = this->BuildFont(mem, this->textureIndex, (BYTE *)buf);
					GlobalFree(buf);
				} else {
					hr = 0x8007000E;
				}
				FlushFileBuffers(hFile);
				CloseHandle(hFile);
			} else {
				hr = 0x80004005;
			}
		} else {
			hr = 0x80070057;
		}
		if (hr >= 0) {
			this->glyphs = mem;
			g_gameGL->AddResource(this);
		} else {
			VirtualFree(mem, 0, 0x8000);
		}
		return hr;
	}
	return 0x8007000E;
}

inline CMGameGLFont::CMGameGLFont() {
	this->rgba.x = 255.0f;
	this->rgba.y = 255.0f;
	this->rgba.z = 255.0f;
	this->rgba.w = 1.0f;
	this->glyphs = 0;
	this->textureIndex = 0;
	this->scale = 1.0f;
	this->refCnt = 0;
}

// The back buffer cannot be filled: folded into 0x001504B0.
HRESULT __stdcall CBackBuffer::Fill(DWORD value) {
	return 0x80004001;
}

inline CMGameGLFont::~CMGameGLFont() {
}

// Never called: the deleting destructor comes out behind the first function that deletes the class.
// Layout: stand-in (a method nothing calls, kept only to place the deleting destructor)
inline void CMGameGLFont::Delete_MAYBE() {
	delete this;
}

// Address: 0x00151C40
// Status: matching
ULONG __stdcall CMGameGLFont::Release() {
	if (--this->refCnt == 0) {
		g_gameGL->freeOneOrAllOfSomeTextureArray(this->textureIndex);
		if (this->glyphs != 0) {
			VirtualFree(this->glyphs, 0, 0x8000);
			this->glyphs = 0;
		}
		g_gameGL->RemoveResource(this);
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00151CA0
// Status: matching
// The second test of the result of operator new after the inline constructor (join at
// 0x151CE7) is what /GX generates around a constructor call.
HRESULT __stdcall CMGameGL::CreateFont(int index, char * fontPath, int mode, CMGameGLFont * * out) {
	CMGameGLFont * font = new CMGameGLFont;
	HRESULT hr;
	if (font != 0) {
		hr = font->QueryInterface((IID *)&CMGameGLFont::iid, (void * *)&font);
		if (hr >= 0) {
			hr = font->Initialize(index, fontPath, mode);
			if (hr >= 0) {
				*out = font;
				return 0;
			}
		}
		if (font != 0) {
			delete font;
		}
		*out = 0;
		return hr;
	}
	*out = 0;
	return 0x8007000E;
}

// Address: 0x00151D70
// Status: matching
HRESULT __stdcall GraphicsCOMChild::QueryInterface(IID * riid, void * * ppvObject) {
	if (memcmp(riid, &GraphicsCOMChild::iid, sizeof(IID)) == 0) {
		*ppvObject = this;
		this->AddRef();
		return 0;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x00151DB0
// Status: matching
// Copies the second ramp (the one the object was created from) over the first.
void __stdcall GraphicsCOMChild::setFirstToSecond() {
	memcpy(&this->gammaRamp1, &this->gammaRamp2, sizeof(D3DGAMMARAMP));
}

// Address: 0x00151DD0
// Status: matching
// The positive arm computes the slope and the offset before the loop, both divided by the same
// difference (one float local as the divisor turns the second division into a multiplication).
// Builds a 256 entry ramp from a contrast and a luminance (both between -1 and 1) and stores
// it in the red, green and/or blue channel of the first ramp. A contrast of 1 gives a step at
// 128, a positive contrast steepens the slope around the middle, a negative one flattens it.
HRESULT __stdcall GraphicsCOMChild::setGammaRampChannel(float contrast, float luminance, Channel channel) {
	BYTE table[256];
	if (contrast <= 1.0f && contrast >= -1.0f && luminance <= 1.0f && luminance >= -1.0f) {
		if (contrast == 1.0f) {
			memset(table, 0, 128);
			memset(table + 128, 0xFF, 128);
		} else if (contrast >= 0.0f) {
			float n = contrast * 128.0f;
			float m = 255.0f - contrast * 128.0f;
			float slope = 255.0f / (m - n);
			float offset = (m * 0.0f - n * 255.0f) / (m - n);
			UINT i = 0;
			do {
				float x = FSat((float)i * slope + offset, 0.0f, 255.0f);
				table[i] = (BYTE)tint(x);
				i++;
			} while (i < 256);
		} else {
			if (contrast <= 1.0f) {
				float n = contrast * -128.0f;
				float m = contrast * 128.0f + 255.0f;
				float slope = (m - n) * 0.003921569f;
				float offset = (n * 255.0f - m * 0.0f) * 0.003921569f;
				UINT i = 0;
				do {
					float x = FSat((float)i * slope + offset, 0.0f, 255.0f);
					table[i] = (BYTE)tint(x);
					i++;
				} while (i < 256);
			}
		}
		if (luminance != 0.0f) {
			int add = tint(luminance * 255.0f);
			UINT i = 0;
			do {
				table[i] = (BYTE)clamp(table[i] + add, 0, 255);
				i++;
			} while (i < 256);
		}
		if (channel == CHANNEL_R || channel == CHANNEL_ALL) {
			memcpy(this->gammaRamp1.red, table, 256);
		}
		if (channel == CHANNEL_G || channel == CHANNEL_ALL) {
			memcpy(this->gammaRamp1.green, table, 256);
		}
		if (channel == CHANNEL_B || channel == CHANNEL_ALL) {
			memcpy(this->gammaRamp1.blue, table, 256);
		}
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00152060
// Status: matching
// Makes a working copy of the channel 1 (red), 2 (green) or 3 (blue) and returns its entries;
// the copy is written back by freeSomeMember.
HRESULT __stdcall GraphicsCOMChild::allocateSomeMember(BYTE * * out, UINT channel) {
	if (this->allocatedSomething == 0) {
		if (out != 0) {
			RampCopy * mem = (RampCopy *)GlobalAlloc(0x40, sizeof(RampCopy));
			if (mem != 0) {
				this->allocatedSomething = mem;
				switch (channel) {
				case 1:
					mem->channel = this->gammaRamp1.red;
					break;
				case 2:
					mem->channel = this->gammaRamp1.green;
					break;
				case 3:
					mem->channel = this->gammaRamp1.blue;
					break;
				default:
					GlobalFree(mem);
					this->allocatedSomething = 0;
					return 0x80070057;
				}
				memcpy(this->allocatedSomething->entries, this->allocatedSomething->channel, 256);
				*out = this->allocatedSomething->entries;
				return 0;
			}
			return 0x8007000E;
		}
		return 0x80070057;
	}
	return 0x80004005;
}

// Address: 0x00152110
// Status: matching
// Writes the working copy back to its channel and frees it.
void __stdcall GraphicsCOMChild::freeSomeMember() {
	if (this->allocatedSomething != 0) {
		memcpy(this->allocatedSomething->channel, this->allocatedSomething->entries, 256);
		GlobalFree(this->allocatedSomething);
		this->allocatedSomething = 0;
	}
}

// Address: 0x00152150
// Status: matching
ULONG __stdcall GraphicsCOMChild::AddRef() {
	return ++this->refCnt;
}

// Address: 0x00152170
// Status: matching
// Saves the gamma ramp of the device (restored by setGammaRamp when the graphics object goes).
HRESULT CMGameGL::SaveGammaRamp(MGLCLASS * params) {
	g_gammaRamp = 0;
	D3DGAMMARAMP * ramp = (D3DGAMMARAMP *)GlobalAlloc(GPTR, sizeof(D3DGAMMARAMP));
	if (ramp != 0) {
		D3DDevice_GetGammaRamp(ramp);
		g_gammaRamp = ramp;
		return 0;
	}
	return 0x8007000E;
}

// Address: 0x001521B0
// Status: matching
void __cdecl setGammaRamp() {
	if (g_gammaRamp != 0) {
		D3DDevice_SetGammaRamp(1, g_gammaRamp);
		GlobalFree(g_gammaRamp);
	}
	g_gammaRamp = 0;
}

// Address: 0x001521E0
// Status: matching
// Reads the current ramp of the device into both ramps and registers the object.
HRESULT GraphicsCOMChild::ReadGammaRamps() {
	D3DDevice_GetGammaRamp(&this->gammaRamp2);
	D3DDevice_GetGammaRamp(&this->gammaRamp1);
	g_gameGL->AddResource(this);
	return 0;
}

// Address: 0x00152210
// Status: matching
void __stdcall GraphicsCOMChild::commitGammaRamp() {
	D3DDevice_SetGammaRamp(1, &this->gammaRamp1);
}

inline GraphicsCOMChild::GraphicsCOMChild() {
	memset(&this->gammaRamp2, 0, sizeof(D3DGAMMARAMP));
	memset(&this->gammaRamp1, 0, sizeof(D3DGAMMARAMP));
	this->allocatedSomething = 0;
	this->refCnt = 0;
}

// Unregisters the object from the device.
inline GraphicsCOMChild::~GraphicsCOMChild() {
	g_gameGL->RemoveResource(this);
}

// Never called: the deleting destructor comes out behind the first function that deletes the class.
// Layout: stand-in (a method nothing calls, kept only to place the deleting destructor)
inline void GraphicsCOMChild::Delete_MAYBE() {
	delete this;
}

// Address: 0x00152230
// Status: matching
ULONG __stdcall GraphicsCOMChild::Release() {
	if (--this->refCnt == 0) {
		delete this;
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00152270
// Status: matching
// The destructor unregisters the object (as Release shows), so the failure path is a plain
// delete; the null test is delete's own (an explicit `if (child != 0)` swaps esi and edi).
HRESULT __stdcall CMGameGL::createChild(GraphicsCOMChild * * out) {
	HRESULT hr;
	if (g_gammaRamp != 0) {
		GraphicsCOMChild * child = new GraphicsCOMChild;
		if (child != 0) {
			hr = child->QueryInterface((IID *)&GraphicsCOMChild::iid, (void * *)&child);
			if (hr >= 0) {
				hr = child->ReadGammaRamps();
				if (hr >= 0) {
					*out = child;
					return 0;
				}
			}
			delete child;
			*out = 0;
			return hr;
		}
		*out = 0;
		return 0x8007000E;
	}
	return 0x80004001;
}

inline CSurface::CSurface() : surface(NULL), width(0), height(0), format(0xFFFFFFFF), refCount(0) {}
inline CSurface::~CSurface() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CSurface::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

inline CSurfaceBase::CSurfaceBase() {}
inline CSurfaceBase::~CSurfaceBase() {}

inline CImageSurface::CImageSurface() {}
inline CImageSurface::~CImageSurface() {}

inline CTextureSurface::CTextureSurface() {
	this->texture = NULL;
	this->textureIndex = -1;
	this->bpp = 0;
	this->lockedBits = NULL;
}
inline CTextureSurface::~CTextureSurface() {}

inline CBackBuffer::CBackBuffer() {}
inline CBackBuffer::~CBackBuffer() {}

// Address: 0x00152360
// Status: matching
// The other two interfaces are tested in the `else` of the first, through a BOOL local: then
// the second success block is allocated like the first and VC7 cross-jumps the two (the
// original lays the success block after the first comparison.
// Answers the three interfaces of the surface object.
HRESULT __stdcall CSurface::GetInterface(IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidImageSurface)) {
		*ppvObject = this;
		this->AddRef();
		return 0;
	} else {
		BOOL other = SameIID(riid, &g_iidTextureSurface) || SameIID(riid, &g_iidBackBuffer);
		if (other) {
			*ppvObject = this;
			this->AddRef();
			return 0;
		}
		*ppvObject = 0;
		return 0x80004002;
	}
}

// Address: 0x001523D0
// Status: matching
// Fills the locked bits of the surface with a value: 32 bit pixels when the pitch holds the
// width, otherwise 16 bit ones (the value's low half repeated).
void CSurface::FillBits(void * dest, int pitch, DWORD value) {
	UINT row = 0;
	if ((UINT)abs(pitch) >= this->width * 4) {
		if (this->height > 0) {
			do {
				UINT x = 0;
				if (this->width > 0) {
					do {
						((UINT *)dest)[x] = value;
						x++;
					} while (x < this->width);
				}
				dest = (BYTE *)dest + pitch;
				row++;
			} while (row < this->height);
		}
	} else {
		value &= 0xFFFF;
		value |= value << 16;
		if (this->height > 0) {
			do {
				UINT x = 0;
				if ((this->width >> 1) > 0) {
					do {
						((UINT *)dest)[x] = value;
						x++;
					} while (x < (this->width >> 1));
				}
				dest = (BYTE *)dest + pitch;
				row++;
			} while (row < this->height);
		}
	}
}

// Address: 0x00152470
// Status: matching
// The row pointer is a copy of dest taken first (walking the parameter itself loads it after
// the height test), as in SwizzleTexels2D.
// Copies a texture out of swizzled memory (src) into linear memory (dest), 8, 16 or 32 bits
// per pixel. The offsets into the swizzled data advance by the carry trick on the masks.
HRESULT __stdcall UnswizzleTexels(SwizzleCursor * swizzler, BYTE * dest, BYTE * src, int bpp) {
	if (bpp == 8) {
		UINT y;
		BYTE * line = dest;
		swizzler->curY = 0;
		for (y = 0; y < swizzler->height; y++) {
			UINT x;
			swizzler->curX = 0;
			for (x = 0; x < swizzler->width; x++) {
				line[x] = src[swizzler->curX | swizzler->curY];
				swizzler->curX = (swizzler->curX - swizzler->maskX) & swizzler->maskX;
			}
			line += swizzler->width;
			swizzler->curY = (swizzler->curY - swizzler->maskY) & swizzler->maskY;
		}
		return 0;
	}
	if (bpp == 0x10) {
		UINT y;
		BYTE * line = dest;
		swizzler->curY = 0;
		for (y = 0; y < swizzler->height; y++) {
			UINT x;
			swizzler->curX = 0;
			for (x = 0; x < swizzler->width; x++) {
				((WORD *)line)[x] = ((WORD *)src)[swizzler->curX | swizzler->curY];
				swizzler->curX = (swizzler->curX - swizzler->maskX) & swizzler->maskX;
			}
			line += swizzler->width * 2;
			swizzler->curY = (swizzler->curY - swizzler->maskY) & swizzler->maskY;
		}
		return 0;
	}
	if (bpp == 0x20) {
		UINT y;
		BYTE * line = dest;
		swizzler->curY = 0;
		for (y = 0; y < swizzler->height; y++) {
			UINT x;
			swizzler->curX = 0;
			for (x = 0; x < swizzler->width; x++) {
				((DWORD *)line)[x] = ((DWORD *)src)[swizzler->curX | swizzler->curY];
				swizzler->curX = (swizzler->curX - swizzler->maskX) & swizzler->maskX;
			}
			line += swizzler->width * 4;
			swizzler->curY = (swizzler->curY - swizzler->maskY) & swizzler->maskY;
		}
		return 0;
	}
	return 0x80070057;
}

// Address: 0x001525D0
// Status: matching
// Fills the surface with a colour (locks it, fills it, unlocks it).
HRESULT __stdcall CImageSurface::Fill(DWORD value) {
	void * bits = 0;
	int pitch = 0;
	HRESULT hr = this->Lock(&bits, &pitch, 0);
	if (hr >= 0) {
		this->FillBits(bits, pitch, value);
		this->Unlock();
	}
	return hr;
}

// Address: 0x00152630
// Status: matching
// The same with lock flag 0x20.
HRESULT __stdcall CTextureSurface::Fill(DWORD value) {
	void * bits = 0;
	int pitch = 0;
	HRESULT hr = this->Lock(&bits, &pitch, 0x20);
	if (hr >= 0) {
		this->FillBits(bits, pitch, value);
		this->Unlock();
	}
	return hr;
}

// Address: 0x00152690
// Status: matching
// An out of line copy of the destructor of the base class (it stores the base vtable), called by
// the Release slots; the failure paths of CreateSurface inline the destructor instead.
void CSurface::CallDestructor() {
	this->~CSurface();
}

// Address: 0x001526A0
// Status: matching
// Returns the width, height and format.
HRESULT __stdcall CSurfaceBase::GetDesc(DWORD * out) {
	if (out != 0) {
		out[0] = this->width;
		out[1] = this->height;
		out[2] = this->format;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x001526D0
// Status: matching
// Slot 0x18 (copy): not implemented.
HRESULT __stdcall CSurfaceBase::CopyTo(CSurface * dest, POINT * destPoint, RECT * srcRect) {
	return 0x80004001;
}

// Address: 0x001526E0
// Status: matching
// Creates the image surface of the given size and format and registers the object.
HRESULT CSurface::CreateImageSurface(UINT width, UINT height, DWORD format) {
	this->width = width;
	this->height = height;
	this->format = format;
	DWORD d3dFormat = g_gameGL->FormatFromIndex(format, 0);
	D3DSurface * surf = 0;
	HRESULT hr = D3DDevice_CreateImageSurface(width, height, (D3DFORMAT)d3dFormat, &surf);
	if (hr >= 0) {
		this->surface = surf;
		g_gameGL->AddResource(this);
	}
	return hr;
}

// The back buffer cannot be locked: folded into 0x001526D0.
HRESULT __stdcall CBackBuffer::Lock(void * * bits, int * pitch, DWORD flags) {
	return 0x80004001;
}

// Address: 0x00152740
// Status: matching
// Locks the whole surface and returns the bits and the pitch.
HRESULT __stdcall CImageSurface::Lock(void * * bits, int * pitch, DWORD flags) {
	D3DLOCKED_RECT locked;
	D3DSurface_LockRect(this->surface, &locked, 0, 0);
	if (bits != 0) {
		*bits = locked.pBits;
	}
	if (pitch != 0) {
		*pitch = locked.Pitch;
	}
	return 0;
}

// Release of the buffer base: folded into the stub 0x0014D080.
ULONG __stdcall CBufferBase::Release() {
	return 0;
}

// Address: 0x00152780
// Status: matching
// Copies the source rectangle (all of it when null) of this surface to the other one.
HRESULT __stdcall CImageSurface::CopyTo(CSurface * dest, POINT * destPoint, RECT * srcRect) {
	RECT rc;
	D3DSURFACE_DESC desc;
	memset(&desc, 0, sizeof desc);
	D3DSurface_GetDesc(this->surface, &desc);
	if (srcRect == 0) {
		SetRect(&rc, 0, 0, desc.Width, desc.Height);
	} else {
		CopyRect(&rc, srcRect);
	}
	if (dest == 0) {
		return 0x80004001;
	}
	D3DDevice_CopyRects(this->surface, &rc, 1, dest->surface, destPoint);
	return 0;
}

// Address: 0x00152810
// Status: matching
// Makes the object a view of a texture of the array: 4 bytes a texel for the formats 6, 7, 0x12
// and 0x1E, 2 for the others; the compressed ones (0xC, 0xE, 0xF) cannot be locked. A swizzled
// texture gets a linear copy (surface) to be locked through.
HRESULT CTextureSurface::ViewTexture(UINT index) {
	this->textureIndex = index;
	// The flag in a local fixes the branch layout.
	int inRange = index < g_lenOfSomeTextureArray && g_someTextureArray[index] != NULL;
	if (inRange) {
		D3DSURFACE_DESC desc;
		memset(&desc, 0, sizeof desc);
		D3DTexture_GetLevelDesc(g_someTextureArray[index], 0, &desc);
		HRESULT hr = 0;
		switch (desc.Format) {
		case 0xC:
		case 0xE:
		case 0xF:
			return 0x80004002;
		case 6:
		case 7:
		case 0x12:
		case 0x1E:
			this->bpp = 4;
			break;
		default:
			this->bpp = 2;
			break;
		}
		D3DTexture * texture = g_someTextureArray[this->textureIndex];
		void * copy = NULL;
		if (g_gameGL->IsFormatListed(desc.Format) || (copy = AllocZeroedMemory(desc.Width * desc.Height * this->bpp))) {
			this->surface = (D3DSurface *)copy;
			this->texture = texture;
			this->width = desc.Width;
			this->height = desc.Height;
			this->format = g_gameGL->IndexFromFormat(desc.Format);
			g_gameGL->AddResource(this);
		} else {
			hr = 0x8007000E;
		}
		return hr;
	}
	return 0x80070057;
}

// Address: 0x00152960
// Status: matching
// Slot 0x10 (lock): locks the texture and returns its bits, or for a swizzled texture copies it
// into the linear copy and returns that (the texture stays locked until the unlock).
HRESULT __stdcall CTextureSurface::Lock(void * * bits, int * pitch, DWORD flags) {
	D3DLOCKED_RECT locked;
	D3DTexture_LockRect(this->texture, 0, &locked, NULL, flags & 0xFFFFFFDF);
	BYTE * copy = (BYTE *)this->surface;
	if (copy != NULL) {
		SwizzleCursor state(this->width, this->width, 1);
		if (this->bpp == 4) {
			UnswizzleTexels(&state, copy, (BYTE *)locked.pBits, 32);
		} else {
			UnswizzleTexels(&state, copy, (BYTE *)locked.pBits, 16);
		}
		if (bits != NULL) {
			*bits = this->surface;
		}
		this->lockedBits = locked.pBits;
	} else if (bits != NULL) {
		*bits = locked.pBits;
	}
	if (pitch != NULL) {
		*pitch = locked.Pitch;
	}
	return 0;
}

// Address: 0x00152A00
// Status: matching
// Slot 0x14 (unlock): swizzles the linear copy back into the texture.
void __stdcall CTextureSurface::Unlock() {
	BYTE * copy = (BYTE *)this->surface;
	if (copy != NULL) {
		SwizzleCursor state(this->width, this->width, 1);
		if (this->bpp == 4) {
			SwizzleTexels2D(&state, (BYTE *)this->lockedBits, copy, 32);
		} else {
			SwizzleTexels2D(&state, (BYTE *)this->lockedBits, copy, 16);
		}
	}
}

// Address: 0x00152A60
// Status: matching
// Makes the object a view of the back buffer (holding one reference of it at most).
HRESULT CBackBuffer::ViewBackBuffer() {
	this->width = g_gameGL->viewportWidth;
	this->height = g_gameGL->viewportHeight;
	this->format = g_gameGL->IndexFromFormat(g_gameGL->backBufferFormat);
	D3DSurface * back = NULL;
	D3DDevice_GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &back);
	if (D3DResource_AddRef(back) >= 2) {
		D3DResource_Release(back);
	}
	this->surface = back;
	g_gameGL->AddResource(this);
	return 0;
}

// Address: 0x00152AE0
// Status: matching
ULONG __stdcall CImageSurface::Release() {
	if (--this->refCount == 0) {
		if (this->surface != NULL) {
			while (D3DResource_Release(this->surface) != 0) {
			}
			this->surface = NULL;
		}
		g_gameGL->RemoveResource(this);
		this->CallDestructor();
		operator delete(this);
		return 0;
	}
	return this->refCount;
}

// Address: 0x00152B30
// Status: matching
// The linear copy is not freed.
ULONG __stdcall CTextureSurface::Release() {
	if (--this->refCount == 0) {
		g_gameGL->RemoveResource(this);
		this->CallDestructor();
		operator delete(this);
		return 0;
	}
	return this->refCount;
}

// Address: 0x00152B60
// Status: matching
// Drops the reference ViewBackBuffer kept (the AddRef tells whether there is one besides the
// device's).
ULONG __stdcall CBackBuffer::Release() {
	if (--this->refCount == 0) {
		if (this->surface != NULL) {
			if (D3DResource_AddRef(this->surface) >= 2) {
				D3DResource_Release(this->surface);
			}
			D3DResource_Release(this->surface);
		}
		g_gameGL->RemoveResource(this);
		this->CallDestructor();
		operator delete(this);
		return 0;
	}
	return this->refCount;
}

// Address: 0x00152BC0
// Status: matching
// Each failure path deletes the object and falls through to the shared `*out = NULL; return hr;`
// at the end, which the compiler copies back into each delete path. Writing the clear and the
// return into each delete block instead makes it cross-jump the three failure tails into one
// (and leave the success tails of types 1 and 2 apart).
// CMGameGL slot 0xE8: creates a surface object: 1 an image surface (width, height, format), 2 a
// view of the texture of the array whose index is given as the format, 3 the back buffer.
HRESULT __stdcall CMGameGL::CreateSurface(UINT width, UINT height, DWORD format, int type, CSurface * * out) {
	HRESULT hr = 0x80004002;
	if (type == 1) {
		CSurfaceBase * surface = new CImageSurface;
		if (surface != NULL) {
			hr = surface->GetInterface((IID *)&g_iidImageSurface, (void * *)&surface);
			if (hr >= 0) {
				hr = ((CImageSurface *)surface)->CreateImageSurface(width, height, format);
				if (hr >= 0) {
					*out = surface;
					return 0;
				}
			}
			if (surface != NULL) {
				delete (CImageSurface *)surface;
			}
		} else {
			hr = 0x8007000E;
		}
	} else if (type == 2) {
		CSurfaceBase * surface = new CTextureSurface;
		if (surface != NULL) {
			hr = surface->GetInterface((IID *)&g_iidTextureSurface, (void * *)&surface);
			if (hr >= 0) {
				hr = ((CTextureSurface *)surface)->ViewTexture(format);
				if (hr >= 0) {
					*out = surface;
					return 0;
				}
			}
			if (surface != NULL) {
				delete (CTextureSurface *)surface;
			}
		} else {
			hr = 0x8007000E;
		}
	} else if (type == 3) {
		CBackBuffer * back = new CBackBuffer;
		if (back != NULL) {
			hr = back->GetInterface((IID *)&g_iidBackBuffer, (void * *)&back);
			if (hr >= 0) {
				hr = back->ViewBackBuffer();
				if (hr >= 0) {
					*out = back;
					return 0;
				}
			}
			if (back != NULL) {
				delete back;
			}
		} else {
			hr = 0x8007000E;
		}
	}
	*out = NULL;
	return hr;
}

extern SceneLighting g_sceneLighting;

extern MaterialSlot * g_materialSlots;

extern UINT g_materialSlotCount;

extern BYTE g_textureFormatSupported[22];

extern D3DCAPS8 g_caps;

extern DWORD g_device;

extern CMGameGL * g_gameGL;

extern IDirect3D8 * g_direct3D;

extern float g_someMin;
// Address: 0x0022E6AC
float g_someMin = 0.5f;

extern float g_someMax;
// Address: 0x0022E6B0
float g_someMax = 500.0f;

extern D3DCOLOR g_clearColour;

extern D3DMATERIAL8 * g_material;

extern D3DVECTOR4 g_diffuseVertexData;

extern BOOL g_reverseCull;

extern char g_buf[256];

extern D3DGAMMARAMP * g_gammaRamp;

extern D3DVIEWPORT8 g_viewport;

extern D3DTexture * * g_someTextureArray;

extern D3DSurface * * g_someStencilArray;

extern UINT g_lenOfSomeTextureArray;

extern TiledSurface g_tiles[8];
