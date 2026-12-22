// What MUSASHI still uses of Direct3D: textures, surfaces and buffers, with their memory and Xbox headers, the device's
// capabilities, and a vertical blank 60 times a second. Everything that draws is a renderer's (src/MUSASHI/Renderer.hpp).
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <algorithm>
#include <xtl.h>
#include "../platform.h"
#include "../texture.h"
#include "../../src/MUSASHI/Renderer.hpp"

// ---- resources ----
// A header's Common: the reference count, the type, and whether Direct3D made it (then the last release frees it)
#define COMMON_COUNT        0x0000FFFF
#define COMMON_TYPE         0x00070000
#define COMMON_VERTEXBUFFER 0x00000000
#define COMMON_INDEXBUFFER  0x00010000
#define COMMON_TEXTURE      0x00040000
#define COMMON_SURFACE      0x00050000
#define COMMON_CREATED      0x01000000

namespace {

struct Resource : D3DSurface {   // as large as the largest of them
	void * memory;
	D3DResource * parent;        // the texture that a surface is a level of
};

UINT Log2(UINT value) {
	UINT n = 0;
	while (1u << n < value) n++;
	return n;
}

void Encode(D3DPixelContainer * t, UINT width, UINT height, UINT depth, UINT levels, DWORD format, UINT pitch) {
	if (IsLinear(format)) {
		if (!pitch) pitch = width * BitsPerPixel(format) / 8 + 63 & ~63;
		t->Format = 1 | 2 << 4 | format << 8 | 1 << 16;
		t->Size = (width - 1) | (height - 1) << 12 | (pitch / 64 - 1) << 24;
	} else {
		UINT w = Log2(width), h = Log2(height), d = Log2(depth), chain = 1 + std::max(w, std::max(h, d));
		if (!levels || levels > chain) levels = chain;
		t->Format = 1 | (depth > 1 ? 3 : 2) << 4 | format << 8 | levels << 16 | w << 20 | h << 24 | d << 28;
		t->Size = 0;
	}
}

void * Contiguous(UINT bytes, UINT alignment) {
	void * memory = NULL;
	bytes = std::max(bytes, 1u);
	if (posix_memalign(&memory, std::max(alignment, 128u), bytes)) return NULL;
	return memset(memory, 0, bytes);
}

Resource * New(DWORD type) {
	Resource * r = (Resource *)calloc(1, sizeof *r);
	r->Common = 1 | type | COMMON_CREATED;
	return r;
}
void Remember(Resource * r) {
	r->memory = Contiguous(Layout(r).Bytes(), 0);
	r->Data = (DWORD)r->memory;
}
// target: something is drawn on it, which a renderer may keep elsewhere: it has memory once it is locked
Resource * NewTexture(DWORD type, UINT width, UINT height, UINT depth, UINT levels, DWORD format, bool target = false) {
	Resource * r = New(type);
	Encode(r, width, height, depth, levels, format, 0);
	if (!target || g_targetsInMemory) Remember(r);
	return r;
}
void Reach(D3DPixelContainer * t) {
	if (t->Data || !(t->Common & COMMON_CREATED)) return;
	Resource * r = (Resource *)t, * parent = (Resource *)r->parent;
	if (!parent) return Remember(r);
	if (!parent->Data) Remember(parent);
	r->Data = parent->Data;                    // targets have one level
}
Resource * NewBuffer(DWORD type, UINT bytes) {
	Resource * r = New(type);
	r->memory = Contiguous(bytes, 0);
	r->Data = (DWORD)r->memory;
	return r;
}
void Header(D3DResource * r, DWORD type, UINT data) {
	r->Common = 1 | type;
	r->Data = data;
	r->Lock = 0;
}
void Describe(const D3DPixelContainer * t, UINT level, D3DSURFACE_DESC * desc) {
	Layout layout(t);
	desc->Format = (D3DFORMAT)layout.format;
	desc->Type = D3DRTYPE_SURFACE;
	desc->Usage = 0;
	desc->Size = layout.Slice(level);
	desc->MultiSampleType = D3DMULTISAMPLE_NONE;
	desc->Width = layout.Width(level);
	desc->Height = layout.Height(level);
}
void LockLevel(D3DPixelContainer * t, UINT level, D3DLOCKED_RECT * locked, const RECT * rect) {
	Reach(t);
	Layout layout(t);
	locked->Pitch = layout.Pitch(level);
	BYTE * bits = (BYTE *)t->Data + layout.Offset(level);
	if (rect && layout.linear) bits += rect->top * locked->Pitch + rect->left * BitsPerPixel(layout.format) / 8;
	locked->pBits = bits;
}

// ---- the device ----

Resource * s_back, * s_depth;
D3DTILE s_tiles[8];
D3DGAMMARAMP s_gamma;
D3DVBLANKCALLBACK volatile s_callback;

const double REFRESH = 59.94;
pthread_mutex_t s_blankLock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t s_blank = PTHREAD_COND_INITIALIZER;
DWORD s_blanks, s_shownAt, s_swaps;

void * Blanks(void *) {
	double next = PlatformSeconds();
	for (;;) {
		next = std::max(next + 1 / REFRESH, PlatformSeconds() - 0.1);   // late ones are made up for, up to a point
		double left = next - PlatformSeconds();
		if (left > 0) usleep((useconds_t)(left * 1e6 / PlatformSpeed()));
		pthread_mutex_lock(&s_blankLock);
		D3DVBLANKDATA data = { ++s_blanks, s_swaps, 0 };
		pthread_cond_broadcast(&s_blank);
		pthread_mutex_unlock(&s_blankLock);
		D3DVBLANKCALLBACK callback = s_callback;
		if (callback) callback(&data);
	}
	return NULL;
}
// Waits for a vertical blank after the one numbered `last`; the number of the last one there was
DWORD WaitBlank(DWORD last) {
	pthread_mutex_lock(&s_blankLock);
	while (s_blanks == last) pthread_cond_wait(&s_blank, &s_blankLock);
	DWORD now = s_blanks;
	pthread_mutex_unlock(&s_blankLock);
	return now;
}

DWORD Now() {
	pthread_mutex_lock(&s_blankLock);
	DWORD now = s_blanks;
	pthread_mutex_unlock(&s_blankLock);
	return now;
}

void Targets(const D3DPRESENT_PARAMETERS * pp) {
	if (s_back) D3DResource_Release(s_back);
	if (s_depth) D3DResource_Release(s_depth);
	s_back = NewTexture(COMMON_SURFACE, pp->BackBufferWidth, pp->BackBufferHeight, 1, 1, pp->BackBufferFormat, true);
	s_depth = NewTexture(COMMON_SURFACE, pp->BackBufferWidth, pp->BackBufferHeight, 1, 1, pp->AutoDepthStencilFormat, true);
}

}  // namespace

extern "C" {

ULONG WINAPI D3DResource_AddRef(D3DResource * r) { return __sync_add_and_fetch(&r->Common, 1) & COMMON_COUNT; }
ULONG WINAPI D3DResource_Release(D3DResource * r) {
	if (!r || !(r->Common & COMMON_COUNT)) return 0;
	DWORD common = __sync_sub_and_fetch(&r->Common, 1);
	if (common & COMMON_COUNT) return common & COMMON_COUNT;
	if (common & COMMON_CREATED) {
		if ((common & COMMON_TYPE) == COMMON_TEXTURE) RenderTextureFreed((D3DTexture *)r);
		D3DResource * parent = ((Resource *)r)->parent;
		free(((Resource *)r)->memory);
		free(r);
		if (parent) D3DResource_Release(parent);
	}
	return 0;
}
DWORD __stdcall D3DResource_GetType(D3DResource * r) {
	switch (r->Common & COMMON_TYPE) {
	case COMMON_VERTEXBUFFER: return D3DRTYPE_VERTEXBUFFER;
	case COMMON_INDEXBUFFER: return D3DRTYPE_INDEXBUFFER;
	case COMMON_SURFACE: return D3DRTYPE_SURFACE;
	case COMMON_TEXTURE: {
		DWORD format = ((D3DPixelContainer *)r)->Format;
		return format & 4 ? D3DRTYPE_CUBETEXTURE : (format >> 4 & 0xF) == 3 ? D3DRTYPE_VOLUMETEXTURE : D3DRTYPE_TEXTURE;
	}
	default: return 0;
	}
}
void WINAPI D3DResource_Register(D3DResource * r, void * base) { r->Data += (DWORD)base; }

void * WINAPI D3D_AllocContiguousMemory(SIZE_T bytes, DWORD alignment) { return Contiguous(bytes, alignment); }
void WINAPI D3D_FreeContiguousMemory(void * memory) { free(memory); }

HRESULT WINAPI D3DDevice_CreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL, D3DTexture ** out) {
	*out = (D3DTexture *)(D3DPixelContainer *)NewTexture(COMMON_TEXTURE, width, height, 1, levels, format, usage & D3DUSAGE_RENDERTARGET);
	return S_OK;
}
// One whose texels are the renderer's
D3DTexture * PlatformEmptyTexture(UINT width, UINT height) {
	Resource * r = New(COMMON_TEXTURE);
	Encode(r, width, height, 1, 1, D3DFMT_A8R8G8B8, 0);
	return (D3DTexture *)(D3DPixelContainer *)r;
}
HRESULT WINAPI D3DDevice_CreateVolumeTexture(UINT width, UINT height, UINT depth, UINT levels, DWORD, D3DFORMAT format, D3DPOOL, D3DVolumeTexture ** out) {
	*out = (D3DVolumeTexture *)(D3DPixelContainer *)NewTexture(COMMON_TEXTURE, width, height, depth, levels, format);
	return S_OK;
}
HRESULT WINAPI D3DDevice_CreateImageSurface(UINT width, UINT height, D3DFORMAT format, D3DSurface ** out) {
	*out = NewTexture(COMMON_SURFACE, width, height, 1, 1, format, true);   // the game's are depths of its targets
	return S_OK;
}
HRESULT WINAPI D3DDevice_CreateVertexBuffer(UINT bytes, DWORD, DWORD, DWORD, D3DVertexBuffer ** out) {
	*out = (D3DVertexBuffer *)(D3DResource *)NewBuffer(COMMON_VERTEXBUFFER, bytes);
	return S_OK;
}
HRESULT WINAPI D3DDevice_CreateIndexBuffer(UINT bytes, DWORD, DWORD, DWORD, D3DIndexBuffer ** out) {
	*out = (D3DIndexBuffer *)(D3DResource *)NewBuffer(COMMON_INDEXBUFFER, bytes);
	return S_OK;
}
void WINAPI D3DVertexBuffer_Lock(D3DVertexBuffer * buffer, UINT offset, UINT, BYTE ** data, DWORD) { *data = (BYTE *)buffer->Data + offset; }

HRESULT WINAPI D3DTexture_GetSurfaceLevel(D3DTexture * texture, UINT level, D3DSurface ** out) {
	Layout layout(texture);
	Resource * r = New(COMMON_SURFACE);
	if (layout.linear) r->Format = texture->Format, r->Size = texture->Size;
	else Encode(r, layout.Width(level), layout.Height(level), 1, 1, layout.format, 0);
	r->Data = texture->Data ? texture->Data + layout.Offset(level) : 0;
	r->Parent = texture;
	if (texture->Common & COMMON_CREATED) {
		r->parent = texture;
		D3DResource_AddRef(texture);
	}
	*out = r;
	return S_OK;
}
void WINAPI D3DSurface_GetDesc(D3DSurface * surface, D3DSURFACE_DESC * desc) { Describe(surface, 0, desc); }
void WINAPI D3DTexture_GetLevelDesc(D3DTexture * texture, UINT level, D3DSURFACE_DESC * desc) { Describe(texture, level, desc); }
void WINAPI D3DSurface_LockRect(D3DSurface * surface, D3DLOCKED_RECT * locked, const RECT * rect, DWORD) { LockLevel(surface, 0, locked, rect); }
void WINAPI D3DTexture_LockRect(D3DTexture * texture, UINT level, D3DLOCKED_RECT * locked, const RECT * rect, DWORD) {
	RenderTextureChanged(texture);
	LockLevel(texture, level, locked, rect);
}
void WINAPI D3DVolumeTexture_LockBox(D3DVolumeTexture * texture, UINT level, D3DLOCKED_BOX * locked, const D3DBOX *, DWORD) {
	RenderTextureChanged((D3DTexture *)(D3DPixelContainer *)texture);
	Layout layout(texture);
	locked->RowPitch = layout.Pitch(level);
	locked->SlicePitch = layout.Slice(level);
	locked->pBits = (BYTE *)texture->Data + layout.Offset(level);
}
void WINAPI XGSetSurfaceHeader(UINT width, UINT height, D3DFORMAT format, D3DSurface * surface, UINT data, UINT pitch) {
	Header(surface, COMMON_SURFACE, data);
	Encode(surface, width, height, 1, 1, format, pitch);
}
void WINAPI XGSetVertexBufferHeader(UINT, DWORD, DWORD, DWORD, D3DVertexBuffer * buffer, UINT data) { Header(buffer, COMMON_VERTEXBUFFER, data); }
void WINAPI XGSetIndexBufferHeader(UINT, DWORD, DWORD, DWORD, D3DIndexBuffer * buffer, UINT data) { Header(buffer, COMMON_INDEXBUFFER, data); }
HRESULT WINAPI XGCompressRect(LPVOID, D3DFORMAT, DWORD, UINT, UINT, LPVOID, D3DFORMAT, DWORD, FLOAT, DWORD) { return S_OK; }   // nothing to see

// ---- the device ----

DWORD WINAPI Direct3DCreate8(DWORD) { return 1; }
void WINAPI Direct3D_SetPushBufferSize(DWORD, DWORD) {}
UINT WINAPI Direct3D_GetAdapterModeCount(UINT) { return 4; }
HRESULT WINAPI Direct3D_EnumAdapterModes(UINT, UINT index, D3DDISPLAYMODE * mode) {
	static const DWORD formats[4] = { 0x1E, 0x11, 0x12, 0x1C };   // linear X8R8G8B8, R5G6B5, A8R8G8B8, X1R5G5B5
	if (index >= 4) return E_FAIL;
	mode->Width = 640;
	mode->Height = 480;
	mode->RefreshRate = 60;
	mode->Flags = 0;
	mode->Format = (D3DFORMAT)formats[index];
	return S_OK;
}
HRESULT WINAPI Direct3D_CheckDeviceFormat(UINT, DWORD, DWORD, DWORD, DWORD, DWORD) { return S_OK; }
HRESULT WINAPI Direct3D_CheckDepthStencilMatch(UINT, DWORD, DWORD, DWORD, DWORD) { return S_OK; }
HRESULT WINAPI Direct3D_GetDeviceCaps(UINT, DWORD, D3DCAPS8 * caps) {
	memset(caps, 0xFF, sizeof *caps);   // all of the features
	caps->DeviceType = D3DDEVTYPE_HAL;
	caps->AdapterOrdinal = 0;
	caps->MaxTextureWidth = caps->MaxTextureHeight = caps->MaxTextureAspectRatio = 4096;
	caps->MaxVolumeExtent = 512;
	caps->MaxTextureRepeat = 8192;
	caps->MaxAnisotropy = 4;
	caps->MaxVertexW = 1e10f;
	caps->GuardBandLeft = caps->GuardBandTop = -1e8f;
	caps->GuardBandRight = caps->GuardBandBottom = 1e8f;
	caps->ExtentsAdjust = 0;
	caps->FVFCaps = 4;
	caps->MaxTextureBlendStages = caps->MaxSimultaneousTextures = 4;
	caps->MaxActiveLights = 8;
	caps->MaxUserClipPlanes = 0;
	caps->MaxVertexBlendMatrices = 4;
	caps->MaxVertexBlendMatrixIndex = 0;
	caps->MaxPointSize = 64;
	caps->MaxPrimitiveCount = caps->MaxVertexIndex = 0xFFFF;
	caps->MaxStreams = 16;
	caps->MaxStreamStride = 255;
	caps->VertexShaderVersion = 0xFFFE0101;
	caps->MaxVertexShaderConst = 192;
	caps->PixelShaderVersion = 0xFFFF0101;
	caps->MaxPixelShaderValue = 1;
	return S_OK;
}
HRESULT WINAPI Direct3D_CreateDevice(UINT, DWORD, void *, DWORD, D3DPRESENT_PARAMETERS * pp, struct D3DDevice ** out) {
	static int device;
	Targets(pp);
	pthread_t thread;
	pthread_create(&thread, NULL, Blanks, NULL);
	pthread_detach(thread);
	*out = (struct D3DDevice *)&device;
	return S_OK;
}
HRESULT WINAPI D3DDevice_Reset(D3DPRESENT_PARAMETERS * pp) {
	Targets(pp);
	return S_OK;
}
ULONG WINAPI D3DDevice_AddRef() { return 2; }
ULONG WINAPI D3DDevice_Release() { return 0; }

void WINAPI D3DDevice_BlockUntilVerticalBlank() { WaitBlank(Now()); }
void WINAPI D3DDevice_SetVerticalBlankCallback(D3DVBLANKCALLBACK callback) { s_callback = callback; }
void WINAPI D3DDevice_GetRasterStatus(D3DRASTER_STATUS * status) {
	double phase = fmod(PlatformSeconds() * REFRESH, 1);
	status->InVBlank = phase > 0.9;
	status->ScanLine = phase > 0.9 ? 0 : (UINT)(phase / 0.9 * 480) + 1;
}
void WINAPI D3DDevice_GetBackBuffer(INT, DWORD, D3DSurface ** out) {
	D3DResource_AddRef(s_back);
	*out = s_back;
}
HRESULT WINAPI D3DDevice_GetDepthStencilSurface(D3DSurface ** out) {
	D3DResource_AddRef(s_depth);
	*out = s_depth;
	return S_OK;
}
void WINAPI D3DDevice_GetGammaRamp(D3DGAMMARAMP * ramp) { *ramp = s_gamma; }
void WINAPI D3DDevice_SetGammaRamp(DWORD, const D3DGAMMARAMP * ramp) { s_gamma = *ramp; }
void WINAPI D3DDevice_GetTile(DWORD index, D3DTILE * tile) { *tile = s_tiles[index & 7]; }
void WINAPI D3DDevice_SetTile(DWORD index, const D3DTILE * tile) {
	if (tile) s_tiles[index & 7] = *tile;
	else memset(&s_tiles[index & 7], 0, sizeof *tile);
}
void WINAPI D3DDevice_CopyRects(D3DSurface *, const RECT *, UINT, D3DSurface *, const POINT *) {}   // no caller in the game

}  // extern "C"

void PlatformEndFrame() {
	PlatformStart();
#ifdef HEAP
	PlatformHeapFrame();
#endif
	s_shownAt = WaitBlank(s_shownAt);
	s_swaps++;
}
