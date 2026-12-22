/* JSRF Decompilation: MUSASHI/DeviceCaps.cpp
CMGameGL, CBufferBase, CColourPacker, 0x001554F0-0x001560C0.
*/

#include "fold_DeviceCaps.h"
#include "GraphicsInitialize.hpp"

// Address: 0x001554F0
// Status: matching
// Callback of EnumerateDisplayModes that counts the display modes.
HRESULT __stdcall CountDisplayMode(D3DDISPLAYMODE * mode, UINT index, void * context) {
	++*(UINT *)context;
	return 0;
}

// Address: 0x00155500
// Status: matching
// Callback of EnumerateDisplayModes that packs a display mode into one word: width, height, and 0x20 for
// the format 0x1E (otherwise 0x10). The original writes every mode to the same word, ignoring
// the index (a defect of the original; getCapabilities passes the first slot of the list).
HRESULT __stdcall PackDisplayMode(D3DDISPLAYMODE * mode, UINT index, void * context) {
	DWORD value = (mode->Height & 0xFFF) | (mode->Width << 12);
	value <<= 8;
	if (mode->Format == D3DFMT_LIN_X8R8G8B8) *(DWORD *)context = value | 0x20;
	else *(DWORD *)context = value | 0x10;
	return 0;
}

// Address: 0x00155540
// Status: matching
void __stdcall CMGameGL::releaseSomething(void * allocation) {
	if (allocation != NULL && allocation != (void *)-1) GlobalFree(allocation);
}


// Address: 0x00155560
// Status: matching
// Asks whether the device capabilities (caps, from getCapabilities) support the Direct3D value
// `value` of the kind `query`; other queries return a capability itself.
UINT __stdcall CMGameGL::QueryCaps(D3DCAPS8 * caps, UINT query, UINT value) {
	if (caps != NULL && caps != (D3DCAPS8 *)-1) {
		UINT i;
		DWORD flags;
		switch (query) {
		case 0:
			{
				MGLCaps * list = (MGLCaps *)caps;
				for (i = 0; i < list->modeCount; i++) {
					if (list->modes[i] == value) return 1;
				}
			}
			break;
		case 1: return (caps->Caps2 & D3DCAPS2_FULLSCREENGAMMA) != 0;
		case 2: return (caps->DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) != 0;
		case 3: return (caps->DevCaps & D3DDEVCAPS_NPATCHES) != 0;
		case 0xB:
			for (i = 0; i < 3; i++) {
				if (value == g_cullCapBits[i].value) return (g_cullCapBits[i].mask & caps->PrimitiveMiscCaps) != 0;
			}
			return 0;
		case 7: return (caps->PrimitiveMiscCaps & D3DPMISCCAPS_MASKZ) != 0;
		case 4: return caps->RasterCaps & D3DPRASTERCAPS_DITHER;
		case 5: return (caps->RasterCaps & D3DPRASTERCAPS_FOGTABLE) != 0;
		case 6: return (caps->RasterCaps & D3DPRASTERCAPS_WBUFFER) != 0;
		case 8:
			for (i = 0; i < 8; i++) {
				if (value == g_compareCapBits[i].value) return (g_compareCapBits[i].mask & caps->ZCmpCaps) != 0;
			}
			return 0;
		case 9:
		case 10:
			if (query == 9) flags = caps->SrcBlendCaps;
			else flags = caps->DestBlendCaps;
			for (i = 0; i < 10; i++) {
				if (value == g_blendCapBits[i].value) return (g_blendCapBits[i].mask & flags) != 0;
			}
			return 0;
		case 0xC: return (caps->TextureCaps & D3DPTEXTURECAPS_ALPHA) != 0;
		case 0xD: return (caps->TextureCaps & D3DPTEXTURECAPS_CUBEMAP) != 0;
		case 0xE: return (caps->TextureCaps & D3DPTEXTURECAPS_MIPMAP) != 0;
		case 0xF: return (caps->TextureCaps & D3DPTEXTURECAPS_VOLUMEMAP) != 0;
		case 0x24: return (caps->TextureCaps & D3DPTEXTURECAPS_PROJECTED) != 0;
		case 0x10: return (caps->TextureFilterCaps & D3DPTFILTERCAPS_MAGFLINEAR) != 0;
		case 0x11: return (caps->TextureFilterCaps & D3DPTFILTERCAPS_MIPFPOINT) != 0;
		case 0x2E:
			for (i = 0; i < 4; i++) {
				if (value == g_textureFilterCapBits[i].value) return (g_textureFilterCapBits[i].mask & caps->TextureFilterCaps) != 0;
			}
			return 0;
		case 0x12: return (caps->TextureFilterCaps & D3DPTFILTERCAPS_MIPFLINEAR) != 0;
		case 0x27: return (caps->VolumeTextureFilterCaps & D3DPTFILTERCAPS_MAGFLINEAR) != 0;
		case 0x28: return (caps->VolumeTextureFilterCaps & D3DPTFILTERCAPS_MIPFPOINT) != 0;
		case 0x29: return (caps->VolumeTextureFilterCaps & D3DPTFILTERCAPS_MIPFLINEAR) != 0;
		case 0x13:
		case 0x26:
			if (query == 0x13) {
				flags = caps->TextureAddressCaps;
				DWORD mode = value & 0x300;
				if ((mode == 0x100 || mode == 0x200) && (flags & D3DPTADDRESSCAPS_INDEPENDENTUV) == 0) return 0;
			} else {
				flags = caps->VolumeTextureAddressCaps;
			}
			value &= 0xFFFFF8FF;
			for (i = 0; i < 3; i++) {
				if (value == g_addressCapBits[i].value) return (g_addressCapBits[i].mask & flags) != 0;
			}
			return 0;
		case 0x14: return caps->MaxTextureWidth;
		case 0x25: return caps->MaxVolumeExtent;
		case 0x15: return caps->MaxTextureRepeat;
		case 0x16:
			for (i = 0; i < 8; i++) {
				if (value == g_stencilOpCapBits[i].value) return (g_stencilOpCapBits[i].mask & caps->StencilCaps) != 0;
			}
			return 0;
		case 0x17:
			for (i = 0; i < 26; i++) {
				if (value == g_textureOpCapBits[i].value) return (g_textureOpCapBits[i].mask & caps->TextureOpCaps) != 0;
			}
			return 0;
		case 0x18: return caps->MaxSimultaneousTextures;
		case 0x1A: return caps->MaxVertexBlendMatrices;
		case 0x1B: return caps->MaxVertexBlendMatrixIndex;
		case 0x19: return caps->MaxActiveLights;
		case 0x1C: return caps->MaxPrimitiveCount;
		case 0x1D: return caps->MaxVertexIndex;
		case 0x1E: return (caps->VertexProcessingCaps & D3DVTXPCAPS_TWEENING) != 0;
		case 0x1F:
			if (caps->MaxPointSize > 1.0f) return 1;
			break;
		case 0x20: return caps->MaxStreams;
		case 0x21: return caps->MaxStreamStride;
		case 0x22: return caps->VertexShaderVersion & 0xFFFF;
		case 0x23: return caps->PixelShaderVersion & 0xFFFF;
		case 0x2A: return caps->VertexProcessingCaps & D3DVTXPCAPS_DIRECTIONALLIGHTS;
		case 0x2B: return caps->VertexProcessingCaps & D3DVTXPCAPS_POSITIONALLIGHTS;
		case 0x2C: return caps->VertexProcessingCaps & D3DVTXPCAPS_MATERIALSOURCE7;
		case 0x2D: return caps->VertexProcessingCaps & D3DVTXPCAPS_TEXGEN;
		}
	}
	return 0;
}

// Address: 0x001559D0
// Status: matching
// Quality: stand-in (volatile, see note)
// The original loads the context into ebp in the prologue; VC7 otherwise sinks the load to the loop. The volatile read
// holds it at the top.
// Calls `callback` for each display mode of the adapter whose format is one of the three the
// game accepts (0x1E, 0x11, 0x1C); a failing callback fails the enumeration. The first argument
// is not used.
HRESULT __cdecl EnumerateDisplayModes(void * adapter, AdapterModeCallback callback, void * context) {
	void * userContext = *(void * volatile *)&context;
	UINT found = 0;
	UINT count = Direct3D_GetAdapterModeCount(0);
	for (UINT mode = 0; mode < count; mode++) {
		D3DDISPLAYMODE info;
		memset(&info, 0, sizeof(info));
		if (Direct3D_EnumAdapterModes(0, mode, &info) >= 0
			&& (info.Format == 0x1E || info.Format == 0x11 || info.Format == 0x1C)) {
			if (callback(&info, found, userContext) < 0) return 0x80004005;
			found++;
		}
	}
	return 0;
}

// Address: 0x00155A60
// Status: matching
// The block has a single exit (`result != NULL ? result : -1`) and the library-in-use return is
// a separate `return -1` after it. Merged returns (an early `if (...) return -1`, or a shared
// final `return -1`) make VC7 push edi before the first branch instead of inside the block.
// Reads the capabilities of the Direct3D device before the device exists: a block that
// QueryCaps interprets (the caller frees it with releaseSomething), or -1 when the
// library is already in use.
MGLCaps * __stdcall CMGameGL::getCapabilities(DWORD unused) {
	if (g_direct3D == 0) {
		MGLCaps * result = NULL;
		g_direct3D = Direct3DCreate8(0);
		if (g_direct3D != 0) {
			UINT count = 0;
			EnumerateDisplayModes(g_direct3D, CountDisplayMode, &count);
			if (count != 0) {
				MGLCaps * caps = (MGLCaps *)GlobalAlloc(GPTR, count * 4 + sizeof(MGLCaps));
				if (caps != NULL) {
					EnumerateDisplayModes(g_direct3D, PackDisplayMode, caps->modes);
					caps->modeCount = count;
					if (Direct3D_GetDeviceCaps(0, D3DDEVTYPE_HAL, caps) >= 0) result = caps;
					else GlobalFree(caps);
				}
			}
			g_direct3D = 0;
		}
		return result != NULL ? result : (MGLCaps *)-1;
	}
	return (MGLCaps *)-1;
}

// The vtable slots below are members of CBufferBase, the base of the three buffer classes
// (0x001E10E8, 0x001E1150, 0x001E11B8). g_perfCounters points at the performance counters
// of the graphics object (frameTriangleCnt, then the count of draw calls).

// Address: 0x00155B20
// Status: matching
HRESULT __stdcall CBufferBase::SetStreamSource(UINT stream) {
	RenderSetStream(stream, (void *)this->vertexBuffer->Data, this->packed ? 0 : this->vertexSize);
	return 0;
}

// Address: 0x00155B40
// Status: matching
// Selects the vertex shader (or fixed function format) of the buffer, unless the shader calls
// have cleared it.
HRESULT __stdcall CBufferBase::SelectVertexShader() {
	if (g_selectedShader_MAYBE == 0) {
		if (g_currentShader_MAYBE != this->vertexFormat) {
			RenderSetVertexShader(this->vertexFormat);
			g_currentShader_MAYBE = this->vertexFormat;
		}
		return 0;
	}
	return 1;
}

// Address: 0x00155B80
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferStrip() {
	UINT triangles = this->vertexCount - 2;
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_TRIANGLESTRIP, triangles + 2, NULL);
	return 0;
}

// Address: 0x00155BC0
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferTriangles() {
	UINT triangles = this->vertexCount / 3;
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_TRIANGLELIST, triangles * 3, NULL);
	return 0;
}

// Address: 0x00155C00
// Status: matching
HRESULT __stdcall CBufferBase::DrawTriangleStrip(UINT triangles) {
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_TRIANGLESTRIP, triangles + 2, NULL);
	return 0;
}

// Address: 0x00155C30
// Status: matching
HRESULT __stdcall CBufferBase::DrawTriangleList(UINT triangles) {
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_TRIANGLELIST, triangles * 3, NULL);
	return 0;
}

// Address: 0x00155C70
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferQuads() {
	g_perfCounters->frameTriangleCnt += this->vertexCount >> 2;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_QUADLIST, this->vertexCount, NULL);
	return 0;
}

// Address: 0x00155CB0
// Status: matching
HRESULT __stdcall CBufferBase::DrawQuadList(UINT quads) {
	g_perfCounters->frameTriangleCnt += quads;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_QUADLIST, quads * 4, NULL);
	return 0;
}

// Address: 0x00155CE0
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferLineStrip() {
	UINT lines = this->vertexCount - 1;
	g_perfCounters->frameTriangleCnt += lines;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_LINESTRIP, lines + 1, NULL);
	return 0;
}

// Address: 0x00155D20
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferLines() {
	UINT lines = this->vertexCount >> 1;
	g_perfCounters->frameTriangleCnt += lines;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_LINELIST, lines * 2, NULL);
	return 0;
}

// Address: 0x00155D60
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferPoints() {
	UINT points = this->vertexCount;
	g_perfCounters->frameTriangleCnt += points;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_POINTLIST, points, NULL);
	return 0;
}

// Address: 0x00155DA0
// Status: matching
HRESULT __stdcall CBufferBase::DrawLineStrip(UINT lines) {
	g_perfCounters->frameTriangleCnt += lines;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_LINESTRIP, lines + 1, NULL);
	return 0;
}

// Address: 0x00155DD0
// Status: matching
HRESULT __stdcall CBufferBase::DrawLineList(UINT lines) {
	g_perfCounters->frameTriangleCnt += lines;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_LINELIST, lines * 2, NULL);
	return 0;
}

// Address: 0x00155E00
// Status: matching
HRESULT __stdcall CBufferBase::DrawPointList(UINT points) {
	g_perfCounters->frameTriangleCnt += points;
	g_perfCounters->drawCallCount++;
	RenderDrawStream(D3DPT_POINTLIST, points, NULL);
	return 0;
}

// Address: 0x00155E30
// Status: matching
// Locks the whole vertex buffer.
HRESULT __stdcall CBufferBase::LockVertices(BYTE * * data, DWORD flags) {
	if (this->packed) this->Unpack();
	D3DVertexBuffer_Lock(this->vertexBuffer, 0, 0, data, flags);
	return 0;
}

void CBufferBase::Pack(bool strip) {
	if (this->packed || this->vertexBuffer == NULL) return;
	const void * vertices = (const void *)this->vertexBuffer->Data;
	UINT size = RenderPackedSize(vertices, this->vertexCount, this->vertexFormat);
	D3DVertexBuffer * smaller;
	if (size == 0 || D3DDevice_CreateVertexBuffer(size, 0, 0, D3DPOOL_DEFAULT, &smaller) < 0) return;
	RenderPack(vertices, this->vertexCount, this->vertexFormat, (void *)smaller->Data);
	D3DResource_Release((D3DResource *)this->vertexBuffer);
	this->vertexBuffer = smaller;
	this->packed = true;
	if (this->indexBuffer == NULL) return;
	const WORD * indices = (const WORD *)this->indexBuffer->Data;
	D3DIndexBuffer * fewer;
	size = RenderPackIndices(indices, this->indexCount, strip, (const void *)smaller->Data, NULL);
	if (size == 0 || D3DDevice_CreateIndexBuffer(size, 0, 0, D3DPOOL_DEFAULT, &fewer) < 0) return;
	RenderPackIndices(indices, this->indexCount, strip, (const void *)smaller->Data, (void *)fewer->Data);
	D3DResource_Release((D3DResource *)this->indexBuffer);
	this->indexBuffer = fewer;
	this->packedIndices = true;
}

void CBufferBase::Unpack() {
	if (this->packedIndices) {
		D3DIndexBuffer * words;
		if (D3DDevice_CreateIndexBuffer(this->indexCount * 2, 0, 0, D3DPOOL_DEFAULT, &words) < 0) return;
		RenderUnpackIndices((const void *)this->indexBuffer->Data, 0, this->indexCount, (WORD *)words->Data);
		D3DResource_Release((D3DResource *)this->indexBuffer);
		this->indexBuffer = words;
		this->packedIndices = false;
	}
	D3DVertexBuffer * whole;
	if (D3DDevice_CreateVertexBuffer(this->vertexSize * this->vertexCount, 0, 0, D3DPOOL_DEFAULT, &whole) < 0) return;
	RenderUnpack((const void *)this->vertexBuffer->Data, 0, this->vertexCount, (void *)whole->Data);
	D3DResource_Release((D3DResource *)this->vertexBuffer);
	this->vertexBuffer = whole;
	this->packed = false;
}

void CBufferBase::DrawIndices(D3DPRIMITIVETYPE type, UINT count, UINT first) {
	if (this->packedIndices) RenderDrawPacked(type, count, (const void *)this->indexBuffer->Data, first);
	else RenderDrawStream(type, count, (WORD *)this->indexBuffer->Data + first);
}

// Address: 0x00155E50
// Status: matching
// Properties of the buffer object: 1 vertex format, 2 vertex size, 3 vertex count, 4 index count,
// 5 and 6 the vertex and index buffer (with a reference added). 0 when the buffer is missing.
DWORD __stdcall CBufferBase::GetBufferProperty(UINT query) {
	switch (query) {
	case 1: return this->vertexFormat;
	case 2: return this->vertexSize;
	case 3: if (this->vertexBuffer != NULL) return this->vertexCount; break;
	case 4: if (this->indexBuffer != NULL) return this->indexCount; break;
	case 5:
		if (this->vertexBuffer != NULL) {
			D3DResource_AddRef((D3DResource *)this->vertexBuffer);
			return (DWORD)this->vertexBuffer;
		}
		break;
	case 6:
		if (this->indexBuffer != NULL) {
			D3DResource_AddRef((D3DResource *)this->indexBuffer);
			return (DWORD)this->indexBuffer;
		}
		break;
	}
	return 0;
}

// Address: 0x00155EF0
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferIndexedTriangles() {
	UINT triangles = this->triangleCount;
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	this->DrawIndices(D3DPT_TRIANGLELIST, triangles * 3, 0);
	return 0;
}

// Address: 0x00155F40
// Status: matching
HRESULT __stdcall CBufferBase::DrawIndexedTriangleList(UINT triangles, UINT firstIndex) {
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	this->DrawIndices(D3DPT_TRIANGLELIST, triangles * 3, firstIndex);
	return 0;
}

// Address: 0x00155F90
// Status: matching
HRESULT __stdcall CBufferBase::DrawBufferIndexedStrip() {
	UINT triangles = this->indexCount - 2;
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	this->DrawIndices(D3DPT_TRIANGLESTRIP, triangles + 2, 0);
	return 0;
}

// Address: 0x00155FE0
// Status: matching
HRESULT __stdcall CBufferBase::DrawIndexedTriangleStrip(UINT triangles, UINT firstIndex) {
	g_perfCounters->frameTriangleCnt += triangles;
	g_perfCounters->drawCallCount++;
	this->DrawIndices(D3DPT_TRIANGLESTRIP, triangles + 2, firstIndex);
	return 0;
}

// Address: 0x00156030
// Status: matching
// The data pointer of the index buffer; the third argument is not used.
HRESULT __stdcall CBufferBase::GetIndexData(WORD * * data, DWORD unused) {
	if (this->packedIndices) this->Unpack();
	*data = (WORD *)this->indexBuffer->Data;
	return 0;
}

// Address: 0x00156050
// Status: matching
// Packs a colour (x, y, z, w in 0..1) into the four bytes w, x, y, z of a D3DCOLOR.
DWORD CColourPacker::PackColour(D3DVECTOR4 * v) {
	int x = rint(v->x * 255.0f);
	int y = rint(v->y * 255.0f);
	int z = rint(v->z * 255.0f);
	int w = rint(v->w * 255.0f);
	return (((w << 8 | x) << 8 | y) << 8) | z;
}

// Address: 0x001560C0
// Status: matching
// Packs a colour (x, y, z in 0..1) into the bytes x, y, z of a D3DCOLOR.
DWORD CColourPacker::scalePack(D3DVECTOR * v) {
	int x = rint(v->x * 255.0f);
	int y = rint(v->y * 255.0f);
	int z = rint(v->z * 255.0f);
	return z | (x << 8 | y) << 8;
}

// Address: 0x0022E7C0
CapBit g_textureOpCapBits[26] = {
	{ D3DTEXOPCAPS_ADD, D3DTOP_ADD },
	{ D3DTEXOPCAPS_ADDSIGNED, D3DTOP_ADDSIGNED },
	{ D3DTEXOPCAPS_ADDSIGNED2X, D3DTOP_ADDSIGNED2X },
	{ D3DTEXOPCAPS_ADDSMOOTH, D3DTOP_ADDSMOOTH },
	{ D3DTEXOPCAPS_BLENDCURRENTALPHA, D3DTOP_BLENDCURRENTALPHA },
	{ D3DTEXOPCAPS_BLENDDIFFUSEALPHA, D3DTOP_BLENDDIFFUSEALPHA },
	{ D3DTEXOPCAPS_BLENDFACTORALPHA, D3DTOP_BLENDFACTORALPHA },
	{ D3DTEXOPCAPS_BLENDTEXTUREALPHA, D3DTOP_BLENDTEXTUREALPHA },
	{ D3DTEXOPCAPS_BLENDTEXTUREALPHAPM, D3DTOP_BLENDTEXTUREALPHAPM },
	{ D3DTEXOPCAPS_BUMPENVMAP, D3DTOP_BUMPENVMAP },
	{ D3DTEXOPCAPS_BUMPENVMAPLUMINANCE, D3DTOP_BUMPENVMAPLUMINANCE },
	{ D3DTEXOPCAPS_DISABLE, D3DTOP_DISABLE },
	{ D3DTEXOPCAPS_DOTPRODUCT3, D3DTOP_DOTPRODUCT3 },
	{ D3DTEXOPCAPS_LERP, D3DTOP_LERP },
	{ D3DTEXOPCAPS_MODULATE, D3DTOP_MODULATE },
	{ D3DTEXOPCAPS_MODULATE2X, D3DTOP_MODULATE2X },
	{ D3DTEXOPCAPS_MODULATE4X, D3DTOP_MODULATE4X },
	{ D3DTEXOPCAPS_MODULATEALPHA_ADDCOLOR, D3DTOP_MODULATEALPHA_ADDCOLOR },
	{ D3DTEXOPCAPS_MODULATECOLOR_ADDALPHA, D3DTOP_MODULATECOLOR_ADDALPHA },
	{ D3DTEXOPCAPS_MODULATEINVALPHA_ADDCOLOR, D3DTOP_MODULATEINVALPHA_ADDCOLOR },
	{ D3DTEXOPCAPS_MODULATEINVCOLOR_ADDALPHA, D3DTOP_MODULATEINVCOLOR_ADDALPHA },
	{ D3DTEXOPCAPS_MULTIPLYADD, D3DTOP_MULTIPLYADD },
	{ D3DTEXOPCAPS_PREMODULATE, D3DTOP_PREMODULATE },
	{ D3DTEXOPCAPS_SELECTARG1, D3DTOP_SELECTARG1 },
	{ D3DTEXOPCAPS_SELECTARG2, D3DTOP_SELECTARG2 },
	{ D3DTEXOPCAPS_SUBTRACT, D3DTOP_SUBTRACT }
};

// Address: 0x0022E890
CapBit g_stencilOpCapBits[8] = {
	{ D3DSTENCILCAPS_KEEP, D3DSTENCILOP_KEEP },
	{ D3DSTENCILCAPS_ZERO, D3DSTENCILOP_ZERO },
	{ D3DSTENCILCAPS_REPLACE, D3DSTENCILOP_REPLACE },
	{ D3DSTENCILCAPS_INCRSAT, D3DSTENCILOP_INCRSAT },
	{ D3DSTENCILCAPS_DECRSAT, D3DSTENCILOP_DECRSAT },
	{ D3DSTENCILCAPS_INVERT, D3DSTENCILOP_INVERT },
	{ D3DSTENCILCAPS_INCR, D3DSTENCILOP_INCR },
	{ D3DSTENCILCAPS_DECR, D3DSTENCILOP_DECR }
};

// Address: 0x0022E8D0
CapBit g_addressCapBits[3] = {
	{ D3DPTADDRESSCAPS_CLAMP, 0 },
	{ D3DPTADDRESSCAPS_WRAP, 1 },
	{ D3DPTADDRESSCAPS_MIRROR, 2 }
};

// Address: 0x0022E8E8
CapBit g_textureFilterCapBits[4] = {
	{ D3DPTFILTERCAPS_MAGFPOINT, 0 },
	{ D3DPTFILTERCAPS_MAGFLINEAR, 1 },
	{ D3DPTFILTERCAPS_MAGFAFLATCUBIC, 3 },
	{ D3DPTFILTERCAPS_MAGFGAUSSIANCUBIC, 4 }
};

// Address: 0x0022E908
CapBit g_blendCapBits[10] = {
	{ D3DPBLENDCAPS_ZERO, D3DBLEND_ZERO },
	{ D3DPBLENDCAPS_ONE, D3DBLEND_ONE },
	{ D3DPBLENDCAPS_SRCCOLOR, D3DBLEND_SRCCOLOR },
	{ D3DPBLENDCAPS_INVSRCCOLOR, D3DBLEND_INVSRCCOLOR },
	{ D3DPBLENDCAPS_SRCALPHA, D3DBLEND_SRCALPHA },
	{ D3DPBLENDCAPS_INVSRCALPHA, D3DBLEND_INVSRCALPHA },
	{ D3DPBLENDCAPS_DESTCOLOR, D3DBLEND_DESTCOLOR },
	{ D3DPBLENDCAPS_INVDESTCOLOR, D3DBLEND_INVDESTCOLOR },
	{ D3DPBLENDCAPS_DESTALPHA, D3DBLEND_DESTALPHA },
	{ D3DPBLENDCAPS_INVDESTALPHA, D3DBLEND_INVDESTALPHA }
};

// Address: 0x0022E958
CapBit g_compareCapBits[8] = {
	{ D3DPCMPCAPS_ALWAYS, D3DCMP_ALWAYS },
	{ D3DPCMPCAPS_EQUAL, D3DCMP_EQUAL },
	{ D3DPCMPCAPS_GREATER, D3DCMP_GREATER },
	{ D3DPCMPCAPS_GREATEREQUAL, D3DCMP_GREATEREQUAL },
	{ D3DPCMPCAPS_LESS, D3DCMP_LESS },
	{ D3DPCMPCAPS_LESSEQUAL, D3DCMP_LESSEQUAL },
	{ D3DPCMPCAPS_NEVER, D3DCMP_NEVER },
	{ D3DPCMPCAPS_NOTEQUAL, D3DCMP_NOTEQUAL }
};

// Address: 0x0022E998
CapBit g_cullCapBits[3] = {
	{ D3DPMISCCAPS_CULLCCW, 1 },
	{ D3DPMISCCAPS_CULLCW, 2 },
	{ D3DPMISCCAPS_CULLNONE, 0 }
};

// The performance counters the buffer classes count into (g_perfCounters); their constructors set it to
// (argument + 4).
// Address: 0x002650EC
SGraphicsPerformanceCounters * g_perfCounters;
