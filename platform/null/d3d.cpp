// Direct3D without a picture: textures, surfaces and buffers have their memory and their Xbox headers, states are kept
// where the game reads them back, the vertical blank comes 60 times a second, and draws do nothing.
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <algorithm>
#include <xtl.h>
#include "../platform.h"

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

UINT BitsPerPixel(DWORD format) {
	switch (format) {
	case 0x0C: return 4;                                                      // DXT1
	case 0x00: case 0x01: case 0x0B: case 0x0E: case 0x0F: case 0x13: case 0x19: case 0x1B: case 0x1F: return 8;
	case 0x06: case 0x07: case 0x12: case 0x1E: case 0x2A: case 0x2B: case 0x2E: case 0x2F: case 0x33:
	case 0x3A: case 0x3B: case 0x3C: case 0x3F: case 0x40: case 0x41: return 32;
	default: return 16;
	}
}
bool IsCompressed(DWORD format) { return format == 0x0C || format == 0x0E || format == 0x0F; }
bool IsLinear(DWORD format) {
	return (format >= 0x10 && format <= 0x18) || (format >= 0x1B && format <= 0x25) || (format >= 0x2E && format <= 0x31)
	    || format == 0x35 || format == 0x37 || (format >= 0x3D && format <= 0x41);
}

struct Layout {
	DWORD format;
	UINT width, height, depth, levels, pitch;   // pitch: of a linear one
	bool linear, cube;
	explicit Layout(const D3DPixelContainer * t) {
		format = t->Format >> 8 & 0xFF;
		linear = t->Size != 0;
		cube = (t->Format & 4) != 0;
		if (linear) {
			width = (t->Size & 0xFFF) + 1;
			height = (t->Size >> 12 & 0xFFF) + 1;
			pitch = ((t->Size >> 24) + 1) * 64;
			depth = levels = 1;
		} else {
			width = 1 << (t->Format >> 20 & 0xF);
			height = 1 << (t->Format >> 24 & 0xF);
			depth = 1 << (t->Format >> 28 & 0xF);
			levels = std::max(t->Format >> 16 & 0xF, (DWORD)1);
			pitch = 0;
		}
	}
	UINT Width(UINT level) const { return std::max(width >> level, 1u); }
	UINT Height(UINT level) const { return std::max(height >> level, 1u); }
	UINT Depth(UINT level) const { return std::max(depth >> level, 1u); }
	UINT Pitch(UINT level) const {
		if (linear) return pitch;
		if (IsCompressed(format)) return (Width(level) + 3) / 4 * (format == 0x0C ? 8 : 16);
		return Width(level) * BitsPerPixel(format) / 8;
	}
	UINT Slice(UINT level) const { return Pitch(level) * (IsCompressed(format) ? (Height(level) + 3) / 4 : Height(level)); }
	UINT Offset(UINT level) const {
		UINT offset = 0;
		for (UINT i = 0; i < level; i++) offset += Slice(i) * Depth(i);
		return offset;
	}
	UINT Bytes() const { return cube ? (Offset(levels) + 127 & ~127) * 6 : Offset(levels); }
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
Resource * NewTexture(DWORD type, UINT width, UINT height, UINT depth, UINT levels, DWORD format) {
	Resource * r = New(type);
	Encode(r, width, height, depth, levels, format, 0);
	r->memory = Contiguous(Layout(r).Bytes(), 0);
	r->Data = (DWORD)r->memory;
	return r;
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
	Layout layout(t);
	locked->Pitch = layout.Pitch(level);
	BYTE * bits = (BYTE *)t->Data + layout.Offset(level);
	if (rect && layout.linear) bits += rect->top * locked->Pitch + rect->left * BitsPerPixel(layout.format) / 8;
	locked->pBits = bits;
}

// ---- the device ----

Resource * s_back, * s_depth;
D3DMATRIX s_transforms[10];
D3DBaseTexture * s_textures[4];
D3DTILE s_tiles[8];
D3DGAMMARAMP s_gamma;
D3DVBLANKCALLBACK volatile s_callback;
DWORD s_shaders;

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
	s_back = NewTexture(COMMON_SURFACE, pp->BackBufferWidth, pp->BackBufferHeight, 1, 1, pp->BackBufferFormat);
	s_depth = NewTexture(COMMON_SURFACE, pp->BackBufferWidth, pp->BackBufferHeight, 1, 1, pp->AutoDepthStencilFormat);
}

}  // namespace

extern "C" {

ULONG WINAPI D3DResource_AddRef(D3DResource * r) { return __sync_add_and_fetch(&r->Common, 1) & COMMON_COUNT; }
ULONG WINAPI D3DResource_Release(D3DResource * r) {
	if (!r || !(r->Common & COMMON_COUNT)) return 0;
	DWORD common = __sync_sub_and_fetch(&r->Common, 1);
	if (common & COMMON_COUNT) return common & COMMON_COUNT;
	if (common & COMMON_CREATED) {
		for (int i = 0; i < 4; i++)
			if (s_textures[i] == r) s_textures[i] = NULL;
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

HRESULT WINAPI D3DDevice_CreateTexture(UINT width, UINT height, UINT levels, DWORD, D3DFORMAT format, D3DPOOL, D3DTexture ** out) {
	*out = (D3DTexture *)(D3DPixelContainer *)NewTexture(COMMON_TEXTURE, width, height, 1, levels, format);
	return S_OK;
}
HRESULT WINAPI D3DDevice_CreateVolumeTexture(UINT width, UINT height, UINT depth, UINT levels, DWORD, D3DFORMAT format, D3DPOOL, D3DVolumeTexture ** out) {
	*out = (D3DVolumeTexture *)(D3DPixelContainer *)NewTexture(COMMON_TEXTURE, width, height, depth, levels, format);
	return S_OK;
}
HRESULT WINAPI D3DDevice_CreateImageSurface(UINT width, UINT height, D3DFORMAT format, D3DSurface ** out) {
	*out = NewTexture(COMMON_SURFACE, width, height, 1, 1, format);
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
	r->Data = texture->Data + layout.Offset(level);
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
	LockLevel(texture, level, locked, rect);
}
void WINAPI D3DVolumeTexture_LockBox(D3DVolumeTexture * texture, UINT level, D3DLOCKED_BOX * locked, const D3DBOX *, DWORD) {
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

DWORD WINAPI D3DDevice_Swap(DWORD flags) {
	if (flags == 2) return 0;   // D3DSWAP_COPY alone: the swap that ends the frame follows
	s_shownAt = WaitBlank(s_shownAt);
	return ++s_swaps;
}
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
void WINAPI D3DDevice_GetTransform(DWORD state, D3DMATRIX * matrix) {
	if (state < 10) *matrix = s_transforms[state];
}
void WINAPI D3DDevice_SetTransform(DWORD state, const D3DMATRIX * matrix) {
	if (state < 10) s_transforms[state] = *matrix;
}
void WINAPI D3DDevice_GetTexture2(DWORD stage, D3DBaseTexture ** out) {
	*out = s_textures[stage & 3];
	if (*out) D3DResource_AddRef(*out);
}
void WINAPI D3DDevice_SetTexture(DWORD stage, D3DBaseTexture * texture) { s_textures[stage & 3] = texture; }
// A shader's handle is odd, to tell it from a vertex format
HRESULT WINAPI D3DDevice_CreateVertexShader(const DWORD *, const DWORD *, DWORD * handle, DWORD) {
	*handle = 0x10001 + 16 * s_shaders++;
	return S_OK;
}
HRESULT WINAPI D3DDevice_CreatePixelShader(const D3DPIXELSHADERDEF *, DWORD * handle) {
	*handle = 0x10000 + 16 * s_shaders++;
	return S_OK;
}
void WINAPI D3DDevice_DeletePixelShader(DWORD) {}
void WINAPI D3DDevice_DeleteVertexShader(DWORD) {}

void WINAPI D3DDevice_Begin(DWORD) {}
void WINAPI D3DDevice_End() {}
void WINAPI D3DDevice_Clear(DWORD, const D3DRECT *, DWORD, DWORD, float, DWORD) {}
void WINAPI D3DDevice_CopyRects(D3DSurface *, const RECT *, UINT, D3DSurface *, const POINT *) {}
void WINAPI D3DDevice_DrawIndexedVertices(DWORD, UINT, const WORD *) {}
void WINAPI D3DDevice_DrawIndexedVerticesUP(DWORD, UINT, const void *, const void *, UINT) {}
void WINAPI D3DDevice_DrawVertices(DWORD, UINT, UINT) {}
void WINAPI D3DDevice_DrawVerticesUP(DWORD, UINT, const void *, UINT) {}
void WINAPI D3DDevice_SetIndices(D3DIndexBuffer * indices, UINT) { D3D__IndexData = indices ? (WORD *)indices->Data : NULL; }
void WINAPI D3DDevice_SetStreamSource(UINT, D3DResource *, UINT) {}
void WINAPI D3DDevice_SetRenderTarget(D3DSurface *, D3DSurface *) {}
void WINAPI D3DDevice_SetViewport(const D3DVIEWPORT8 *) {}
void WINAPI D3DDevice_SetMaterial(const D3DMATERIAL8 *) {}
HRESULT WINAPI D3DDevice_SetLight(DWORD, const D3DLIGHT8 *) { return S_OK; }
HRESULT WINAPI D3DDevice_LightEnable(DWORD, BOOL) { return S_OK; }
void WINAPI D3DDevice_SetPixelShader(DWORD) {}
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD, const void *, DWORD) {}
void WINAPI D3DDevice_SetVertexShader(DWORD) {}
void WINAPI D3DDevice_SetVertexShaderConstant(INT, const void *, DWORD) {}
void WINAPI D3DDevice_SetShaderConstantMode(DWORD) {}
void WINAPI D3DDevice_SetVertexData2f(INT, FLOAT, FLOAT) {}
void WINAPI D3DDevice_SetVertexData4f(INT, FLOAT, FLOAT, FLOAT, FLOAT) {}

// ---- states: the game reads these arrays ----

DWORD D3D__RenderState[D3DRS_MAX];
DWORD D3D__TextureState[4][32];
DWORD D3D__DirtyFlags;
WORD * D3D__IndexData;

void WINAPI D3DDevice_SetRenderState_Simple(DWORD, DWORD) {}
#define STATE(name, index) void WINAPI D3DDevice_SetRenderState_##name(DWORD value) { D3D__RenderState[D3DRS_##index] = value; }
STATE(BackFillMode, BACKFILLMODE)
STATE(CullMode, CULLMODE)
STATE(DoNotCullUncompressed, DONOTCULLUNCOMPRESSED)
STATE(Dxt1NoiseEnable, DXT1NOISEENABLE)
STATE(EdgeAntiAlias, EDGEANTIALIAS)
STATE(FillMode, FILLMODE)
STATE(FogColor, FOGCOLOR)
STATE(FrontFace, FRONTFACE)
STATE(LineWidth, LINEWIDTH)
STATE(LogicOp, LOGICOP)
STATE(MultiSampleAntiAlias, MULTISAMPLEANTIALIAS)
STATE(MultiSampleMask, MULTISAMPLEMASK)
STATE(MultiSampleMode, MULTISAMPLEMODE)
STATE(MultiSampleRenderTargetMode, MULTISAMPLERENDERTARGETMODE)
STATE(NormalizeNormals, NORMALIZENORMALS)
STATE(OcclusionCullEnable, OCCLUSIONCULLENABLE)
STATE(PSTextureModes, PSTEXTUREMODES)
STATE(RopZCmpAlwaysRead, ROPZCMPALWAYSREAD)
STATE(RopZRead, ROPZREAD)
STATE(ShadowFunc, SHADOWFUNC)
STATE(StencilCullEnable, STENCILCULLENABLE)
STATE(StencilEnable, STENCILENABLE)
STATE(StencilFail, STENCILFAIL)
STATE(TextureFactor, TEXTUREFACTOR)
STATE(TwoSidedLighting, TWOSIDEDLIGHTING)
STATE(VertexBlend, VERTEXBLEND)
STATE(YuvEnable, YUVENABLE)
STATE(ZBias, ZBIAS)
STATE(ZEnable, ZENABLE)
void WINAPI D3DDevice_SetTextureState_TexCoordIndex(DWORD stage, DWORD value) { D3D__TextureState[stage][D3DTSS_TEXCOORDINDEX] = value; }
void WINAPI D3DDevice_SetTextureState_BorderColor(DWORD stage, DWORD value) { D3D__TextureState[stage][D3DTSS_BORDERCOLOR] = value; }
void WINAPI D3DDevice_SetTextureState_ColorKeyColor(DWORD stage, DWORD value) { D3D__TextureState[stage][D3DTSS_COLORKEYCOLOR] = value; }
void WINAPI D3DDevice_SetTextureState_BumpEnv(DWORD stage, DWORD type, DWORD value) { D3D__TextureState[stage][type] = value; }

// The Xbox headers' tables (src/XDK/D3D/data_001C4160.cpp): a simple state's GPU command, and what a deferred one
// makes dirty
extern const DWORD D3DSIMPLERENDERSTATEENCODE[82] = {
	0x40260, 0x40264, 0x40268, 0x4026c, 0x40270, 0x40274, 0x40278, 0x4027c,
	0x40288, 0x4028c, 0x40a60, 0x40a64, 0x40a68, 0x40a6c, 0x40a70, 0x40a74,
	0x40a78, 0x40a7c, 0x40a80, 0x40a84, 0x40a88, 0x40a8c, 0x40a90, 0x40a94,
	0x40a98, 0x40a9c, 0x40aa0, 0x40aa4, 0x40aa8, 0x40aac, 0x40ab0, 0x40ab4,
	0x40ab8, 0x40abc, 0x40ac0, 0x40ac4, 0x40ac8, 0x40acc, 0x40ad0, 0x40ad4,
	0x40ad8, 0x40adc, 0x417f8, 0x41e20, 0x41e24, 0x41e40, 0x41e44, 0x41e48,
	0x41e4c, 0x41e50, 0x41e54, 0x41e58, 0x41e5c, 0x41e60, 0x41d90, 0x41e74,
	0x41e78, 0x40354, 0x4033c, 0x40304, 0x40300, 0x40340, 0x40344, 0x40348,
	0x4035c, 0x40310, 0x4037c, 0x40358, 0x40374, 0x40378, 0x40364, 0x40368,
	0x4036c, 0x40360, 0x40350, 0x4034c, 0x409f8, 0x40384, 0x40388, 0x40330,
	0x40334, 0x40338
};
extern const DWORD D3DDIRTYFROMRENDERSTATE[36] = {
	0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0x2000, 0xf, 0xf,
	0xf, 0xf, 0x1200, 0x3000, 0x1000, 0x1000, 0x1000, 0x1000,
	0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000,
	0x100, 0x100, 0x900, 0x100, 0x100, 0x100, 0x100, 0x100,
	0, 0, 0, 0
};
extern const DWORD D3DDIRTYFROMTEXTURESTATE[22] = {
	0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf,
	0xf, 0xf, 0xf, 0xf, 0x480f, 0x800, 0x800, 0x800,
	0x800, 0x800, 0x800, 0x800, 0x800, 0x400
};

}  // extern "C"
