// The renderer that draws nothing: it keeps what the game reads back, and ends a frame at each vertical blank.
#include <xtl.h>
#include "../platform.h"
#include "../../src/MUSASHI/Renderer.hpp"

static D3DMATRIX s_transforms[10];
static D3DTexture * s_textures[4];
static DWORD s_programs;

void RenderStart(UINT, UINT) {}
void RenderSwap(DWORD flags) {
	if (flags != 2) PlatformEndFrame();
}
void RenderClear(DWORD, D3DCOLOR, float, DWORD) {}
void RenderSetTarget(D3DTexture *) {}
void RenderSetViewport(const D3DVIEWPORT8 *) {}
void RenderSetTexture(DWORD stage, D3DTexture * texture) { s_textures[stage & 3] = texture; }
D3DTexture * RenderGetTexture(DWORD stage) { return s_textures[stage & 3]; }
void RenderTextureChanged(D3DTexture *) {}
void RenderTextureFreed(D3DTexture * texture) {
	for (D3DTexture *& bound : s_textures)
		if (bound == texture) bound = NULL;
}
void RenderSetTransform(DWORD type, const D3DMATRIX * matrix) { if (type < 10) s_transforms[type] = *matrix; }
void RenderGetTransform(DWORD type, D3DMATRIX * matrix) { if (type < 10) *matrix = s_transforms[type]; }
void RenderSetMaterial(const D3DMATERIAL8 *) {}
HRESULT RenderSetLight(DWORD, const D3DLIGHT8 *) { return S_OK; }
HRESULT RenderEnableLight(DWORD, BOOL) { return S_OK; }
void RenderSetVertexShader(DWORD) {}
DWORD RenderCreateVertexProgram(const DWORD *, const DWORD *) { return 0x10001 + 16 * s_programs++; }
void RenderDeleteVertexProgram(DWORD) {}
void RenderSetVertexConstants(int, const void *, UINT) {}
void RenderSetPixelProgram(DWORD) {}
DWORD RenderCreatePixelProgram(const D3DPIXELSHADERDEF *) { return 0x10000 + 16 * s_programs++; }
void RenderDeletePixelProgram(DWORD) {}
void RenderSetPixelConstants(DWORD, const void *, UINT) {}
void RenderDraw(D3DPRIMITIVETYPE, UINT, const void *, UINT, const WORD *) {}
void RenderSetStream(UINT, const void *, UINT) {}
void RenderDrawStream(D3DPRIMITIVETYPE, UINT, const WORD *) {}
void RenderDrawPacked(D3DPRIMITIVETYPE, UINT, const void *, UINT) {}
UINT RenderPackIndices(const WORD *, UINT, bool, const void *, void *) { return 0; }
void RenderUnpackIndices(const void *, UINT, UINT, WORD *) {}
void RendererPad(XINPUT_GAMEPAD *) {}
UINT RenderPackedSize(const void *, UINT, DWORD) { return 0; }
void RenderSightOpen(const void *, const char *) {}
void RenderSightClose(const void *) {}
void RenderSightModel(const void *, UINT) {}
void RenderSightFrom(const void *, const float *) {}
void RenderPack(const void *, UINT, DWORD, void *) {}
UINT RenderUnpack(const void *, UINT, UINT, void *) { return 0; }
D3DTexture * RenderConverted(const TextureDesc *) { return NULL; }

const bool g_targetsInMemory = false;
const char * const g_discFolder = "game", * const g_cacheFolder = "cache";
