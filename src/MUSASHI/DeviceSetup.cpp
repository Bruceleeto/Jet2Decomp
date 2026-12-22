/* MUSASHI graphics support from a different compile, 0x00156120-0x001564AF.
*/
#include "GraphicsInitialize.hpp"

#include <x86intrin.h>
#include "piii.h"

// Address: 0x00156120
// Status: matching
// out = (red, green, blue) of the packed colour, each scaled by (alpha, 1 when it is 0, as a
// signed byte) / 255 with the reciprocal estimate rcpss.
void __fastcall unpack3Scaled(D3DVECTOR * out, DWORD packed) {
	DWORD alpha = packed >> 24;
	if (alpha == 0) {
		alpha = 1;
	}
	float s = (float)(signed char)alpha * Reciprocal(255.0f);
	out->x = (float)(((int)packed >> 16) & 0xFF) * s;
	out->y = (float)(((int)packed >> 8) & 0xFF) * s;
	out->z = (float)(packed & 0xFF) * s;
}

// Address: 0x00156190
// Status: matching
// Writes the Xbox vertex declaration (D3DVSD tokens) of a flexible vertex format into `out`, for
// `streams` streams one after the other; the register number runs on across them. Bits of the
// format: 0xE position (XYZ, XYZRHW, XYZB1..XYZB4), 0x10 normal, 0x40 diffuse, 0x80 specular,
// 0xF00 number of texture coordinate sets (all two floats), 0x1000 last blend weight is UBYTE4.
// Token types: 0x12 FLOAT1, 0x22 FLOAT2, 0x32 FLOAT3, 0x42 FLOAT4, 0x40 D3DCOLOR, 0x44 PBYTE4.
HRESULT VertexDeclaration::WriteVertexDeclaration(DWORD format, DWORD * out, DWORD streams) {
	DWORD reg = 0;
	for (DWORD stream = 0; stream < streams; stream++) {
		*out++ = stream | 0x20000000;
		switch (format & 0xE) {
		case 2:
			*out++ = reg++ | 0x40320000;
			break;
		case 4:
			*out++ = reg++ | 0x40420000;
			break;
		case 6:
			*out++ = reg++ | 0x40320000;
			if (format & 0x1000) *out++ = reg++ | 0x40440000;
			else *out++ = reg++ | 0x40120000;
			break;
		case 8:
			*out++ = reg++ | 0x40320000;
			if (format & 0x1000) {
				*out++ = reg++ | 0x40120000;
				*out++ = reg++ | 0x40440000;
			} else {
				*out++ = reg++ | 0x40220000;
			}
			break;
		case 10:
			*out++ = reg++ | 0x40320000;
			if (format & 0x1000) {
				*out++ = reg++ | 0x40220000;
				*out++ = reg++ | 0x40440000;
			} else {
				*out++ = reg++ | 0x40320000;
			}
			break;
		case 12:
			*out++ = reg++ | 0x40320000;
			if (format & 0x1000) {
				*out++ = reg++ | 0x40320000;
				*out++ = reg++ | 0x40440000;
			} else {
				*out++ = reg++ | 0x40420000;
			}
			break;
		default:
			return 0x80070057;
		}
		if (format & 0x10) *out++ = reg++ | 0x40320000;
		if (format & 0x40) *out++ = reg++ | 0x40400000;
		if (format & 0x80) *out++ = reg++ | 0x40400000;
		switch (format & 0xF00) {
		case 0x400:
			*out++ = reg++ | 0x40220000;
		case 0x300:
			*out++ = reg++ | 0x40220000;
		case 0x200:
			*out++ = reg++ | 0x40220000;
		case 0x100:
			*out++ = reg++ | 0x40220000;
		}
	}
	*out = 0xFFFFFFFF;
	return 0;
}

// Address: 0x001563A0
// Status: matching
// The size in bytes of a vertex of the flexible vertex format (the layout WriteVertexDeclaration
// describes); 0x80070057 for an invalid position type.
DWORD VertexFormat::GetVertexSize(DWORD format) {
	DWORD size;
	switch (format & 0xE) {
	case 2: size = 3; break;
	case 4: size = 4; break;
	case 6: size = 4; break;
	case 8: size = 5; break;
	case 10: size = 6; break;
	case 12: size = 7; break;
	default: return 0x80070057;
	}
	if (format & 0x10) size += 3;
	if (format & 0x40) size++;
	if (format & 0x80) size++;
	DWORD sets = 0;
	switch (format & 0xF00) {
	case 0x400: sets++;
	case 0x300: sets++;
	case 0x200: sets++;
	case 0x100: sets++;
	}
	size <<= 2;
	for (DWORD i = 0; i < sets; i++) {
		switch ((format >> (16 + i * 2)) & 3) {
		case 1: size += 12; break;
		case 2: size += 16; break;
		case 3: size += 4; break;
		default: size += 8; break;
		}
	}
	return size;
}

// Address: 0x001564A0
// Status: matching
// A tail call to the empty member.
void CMGameGL::ReleaseCaches_MAYBE() {
	this->ReleaseStateBlocks_MAYBE();
}

// The initialization parameters as far as the original reads them (MGLCLASS has 0x38 bytes)
struct MGLCLASSPushBuffer : MGLCLASS {
	DWORD pushBufferSize;      // 0x38
	DWORD pushBufferAlignment; // 0x3C
};

// A float as the DWORD the state setters take.
static inline DWORD FtoDW(float f) {
	return *(DWORD *)&f;
}

// The deferred branch of d3d8.h's inline D3DDevice_SetRenderState: the state's flag from the
// table, then the value in the one array of render states. `index` counts from 0x52.
static inline void setDeferredRenderState(DWORD index, DWORD value) {
	D3D__DirtyFlags |= D3DDIRTYFROMRENDERSTATE[index];
	D3D__RenderState[0x52 + index] = value;
}

static inline void setTextureState(DWORD stage, DWORD type, DWORD value) {
	D3D__TextureState[stage][type] = value;
}

// Address: 0x001564B0
// Status: matching
// Quality: stand-in (the render and texture states are written into the device's arrays by number, and the SDK setters' bodies are expanded by hand)
// Puts the device into its default state: depth test (params->depthEnabled enables it), no blending,
// no fog, no lighting, stencil off (on and always passing when params->stencilBuffer is set), the
// four texture stages with their default operations, and every transform reset through the
// vtable. Returns what resetDiffuseVertexData returns when that is negative, else 0.
// The bump environment calls always name stage 1, not the stage of the loop.
// The deferred states are set one by one through the header's setter, each with the flag of its
// own, and the compiler makes of the flags what the original has: equal ones in a row once, the
// flag of the two arms of the capability test ahead of the test. The simple states and the
// texture stage words are written out as the header's inline leaves them; the texture stage
// words go through the setTextureState inline with `bit` computed before the last of them (the
// original shifts the constant 1 register there and stores that word as an immediate).
HRESULT CMGameGL::SetDefaultState(MGLCLASS * params) {
	D3DDevice_SetRenderState_ZEnable(params->depthEnabled);
	D3DDevice_SetRenderState_Simple(0x4035C, 1);
	D3D__RenderState[64] = 1;
	D3DDevice_SetRenderState_Simple(0x40354, 0x203);
	D3D__RenderState[57] = 0x203;
	D3DDevice_SetRenderState_ZBias(0);
	D3DDevice_SetRenderState_FillMode(0x1B02);
	D3DDevice_SetRenderState_Simple(0x4037C, 0x1D01);
	D3D__RenderState[66] = 0x1D01;
	D3DDevice_SetRenderState_CullMode(0x901);
	D3DDevice_SetRenderState_Simple(0x40310, 1);
	D3D__RenderState[65] = 1;
	setDeferredRenderState(11, 0);
	D3DDevice_SetRenderState_EdgeAntiAlias(0);
	D3DDevice_SetRenderState_VertexBlend(0);
	setDeferredRenderState(10, 0);
	setDeferredRenderState(23, 0);
	setDeferredRenderState(13, 1);
	setDeferredRenderState(21, 0);
	setDeferredRenderState(20, 0);
	setDeferredRenderState(19, 1);
	if (g_caps.VertexProcessingCaps & 2) {
		setDeferredRenderState(18, 2);
	} else {
		setDeferredRenderState(18, 1);
	}
	setDeferredRenderState(12, 0);
	D3DDevice_SetRenderState_NormalizeNormals(0);
	D3DDevice_SetRenderState_Simple(0x40304, 0);
	D3D__RenderState[59] = 0;
	D3DDevice_SetRenderState_Simple(0x40344, 0x302);
	D3D__RenderState[62] = 0x302;
	D3DDevice_SetRenderState_Simple(0x40348, 0x303);
	D3D__RenderState[63] = 0x303;
	D3DDevice_SetRenderState_TextureFactor(0xFFFFFFFF);
	D3DDevice_SetRenderState_Simple(0x40350, 0x8006);
	D3D__RenderState[74] = 0x8006;
	D3DDevice_SetRenderState_Simple(0x40300, 0);
	D3D__RenderState[60] = 0;
	D3DDevice_SetRenderState_Simple(0x40340, 0);
	D3D__RenderState[61] = 0;
	D3DDevice_SetRenderState_Simple(0x4033C, 0x204);
	D3D__RenderState[58] = 0x204;
	setDeferredRenderState(0, 0);
	D3DDevice_SetRenderState_FogColor(0xFFFFFF);
	setDeferredRenderState(5, 0);
	setDeferredRenderState(1, 3);
	setDeferredRenderState(4, FtoDW(1.0f));
	setDeferredRenderState(2, FtoDW(100.0f));
	setDeferredRenderState(3, FtoDW(500.0f));
	D3DDevice_SetRenderState_StencilEnable(0);
	if (params->stencilBuffer != 0) {
		D3DDevice_SetRenderState_StencilFail(0x1E00);
		D3DDevice_SetRenderState_Simple(0x40374, 0x1E00);
		D3D__RenderState[68] = 0x1E00;
		D3DDevice_SetRenderState_Simple(0x40378, 0x1E01);
		D3D__RenderState[69] = 0x1E01;
		D3DDevice_SetRenderState_Simple(0x40364, 0x207);
		D3D__RenderState[70] = 0x207;
		D3DDevice_SetRenderState_Simple(0x40368, 0);
		D3D__RenderState[71] = 0;
		D3DDevice_SetRenderState_Simple(0x4036C, 0xFFFFFFFF);
		D3D__RenderState[72] = 0xFFFFFFFF;
		D3DDevice_SetRenderState_Simple(0x40360, 0xFFFFFFFF);
		D3D__RenderState[73] = 0xFFFFFFFF;
	}
	setDeferredRenderState(26, 0);
	setDeferredRenderState(27, 0);
	setDeferredRenderState(24, FtoDW(1.0f));
	if (this->pointSizeSupported != 0) {
		setDeferredRenderState(25, FtoDW(0.0f));
		setDeferredRenderState(31, FtoDW(g_caps.MaxPointSize));
		setDeferredRenderState(28, FtoDW(0.0f));
		setDeferredRenderState(29, FtoDW(0.0f));
		setDeferredRenderState(30, FtoDW(1.0f));
	}
	D3DDevice_SetRenderState_LineWidth(FtoDW(1.0f));
	for (UINT stage = 0; stage < 4; stage++) {
		D3DDevice_SetTextureState_TexCoordIndex(stage, stage);
		setTextureState(stage, 12, 1);
		setTextureState(stage, 16, 1);
		setTextureState(stage, 3, 2);
		setTextureState(stage, 4, 2);
		setTextureState(stage, 5, 0);
		setTextureState(stage, 0, 1);
		UINT bit = 1 << stage;
		setTextureState(stage, 1, 1);
		D3D__DirtyFlags |= bit | 0x800;
		if (this->bumpMapSupported != 0 && stage < 2) {
			D3DDevice_SetTextureState_BumpEnv(1, D3DTSS_BUMPENVMAT00, FtoDW(1.0f));
			D3DDevice_SetTextureState_BumpEnv(1, D3DTSS_BUMPENVMAT01, 0);
			D3DDevice_SetTextureState_BumpEnv(1, D3DTSS_BUMPENVMAT10, 0);
			D3DDevice_SetTextureState_BumpEnv(1, D3DTSS_BUMPENVMAT11, FtoDW(1.0f));
			D3DDevice_SetTextureState_BumpEnv(1, D3DTSS_BUMPENVLSCALE, FtoDW(1.0f));
			D3DDevice_SetTextureState_BumpEnv(1, D3DTSS_BUMPENVLOFFSET, 0);
		}
		D3D__DirtyFlags |= 0x400;
		setTextureState(stage, 21, 0);
		D3DDevice_SetTextureState_ColorKeyColor(stage, 0);
		D3D__DirtyFlags |= bit;
		setTextureState(stage, 9, 0);
	}
	setTextureState(0, 14, 2);
	setTextureState(0, 15, 0);
	setTextureState(0, 12, 4);
	setTextureState(0, 18, 2);
	setTextureState(0, 19, 0);
	D3D__DirtyFlags |= 0x800;
	setTextureState(0, 16, 4);
	for (UINT i = 0; i < 4; i++) {
		this->setTransform(i + 6, NULL);
	}
	this->setTransform(0, NULL);
	for (UINT i = 2; i < 6; i++) {
		this->setTransform(i + 2, NULL);
	}
	this->setTransform(0, NULL);
	this->setTransform(1, NULL);
	HRESULT result = this->resetDiffuseVertexData(params);
	if (result < 0) {
		return result;
	}
	return 0;
}

// Address: 0x001569A0
// Status: matching
// The mode is zeroed with memset in the loop and every match leaves through one return of
// mode.Format (a return in each branch lets VC7 return the constant 0x1E).
// The pixel format of the display mode with the size of params and a colour depth of 32 bits
// (X8R8G8B8, linear) or 16 bits (R5G6B5 or X1R5G5B5, linear); -1 if there is none.
int CMGameGL::FindDisplayFormat(MGLCLASS * params) {
	UINT count = Direct3D_GetAdapterModeCount(0);
	D3DDISPLAYMODE mode;
	for (UINT i = 0; i < count; i++) {
		memset(&mode, 0, sizeof mode);
		if (Direct3D_EnumAdapterModes(0, i, &mode) >= 0 && mode.Width == params->width && mode.Height == params->height) {
			if (params->colorBits == 0x20) {
				if (mode.Format == 0x1E) goto found;
			} else if (params->colorBits == 0x10) {
				if (mode.Format == 0x11 || mode.Format == 0x1C) goto found;
			}
		}
	}
	return -1;
found:
	return mode.Format;
}

extern DWORD g_depthFormats[4];   // 0x30 (D16) without and 0x2E (D24S8) with stencil bits

// Address: 0x00156A30
// Status: matching
// The first depth buffer format of the list (with or without stencil bits, by params->stencilBuffer)
// that the device accepts next to the render target format `format`; *stencil tells whether it has
// stencil bits. -1 if none does.
int CMGameGL::FindDepthFormat(MGLCLASS * params, DWORD format, BOOL * stencil) {
	DWORD * formats = &g_depthFormats[1];
	if (params->stencilBuffer == 0) {
		formats = &g_depthFormats[0];
	}
	for (UINT i = 0; i < 1; i++) {
		if (Direct3D::CheckDeviceFormat(0, D3DDEVTYPE_HAL, (D3DFORMAT)format, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, (D3DFORMAT)formats[i]) >= 0) {
			if (Direct3D::CheckDepthStencilMatch(0, D3DDEVTYPE_HAL, (D3DFORMAT)format, (D3DFORMAT)format, (D3DFORMAT)formats[i]) >= 0) {
				if (stencil != NULL) {
					*stencil = params->stencilBuffer != 0;
				}
				return formats[i];
			}
		}
	}
	return -1;
}


// Address: 0x00156AB0
// Status: matching
// The body sits in `if (hr >= 0) { ... } else return hr;` (an early return lets VC7 push ebp
// late), the two alignment tests return separately, the width and the height are locals, the
// interval is stored last and the window handle goes through a local (each moves registers).
// Reads the device capabilities into g_caps, sets the feature flags of the object from them
// (this+0x84..0xA4), then creates the device (create) or resets it with the presentation
// parameters from `params` and the video settings of the console, and fetches the back buffer and
// the depth buffer. Fails with E_INVALIDARG when the push buffer alignment is not a power of two
// that divides its size.
HRESULT CMGameGL::CreateOrResetDevice(MGLCLASS * params, BOOL create) {
	memset(&g_caps, 0, sizeof g_caps);
	HRESULT hr = Direct3D_GetDeviceCaps(0, D3DDEVTYPE_HAL, &g_caps);
	if (hr >= 0) {
		if (g_caps.MaxStreams != 0) {
			this->maxStreams = g_caps.MaxStreams;
		} else {
			this->maxStreams = 1;
		}
		if (g_caps.MaxPointSize > 1.0f) this->pointSizeSupported = 1;
		if (g_caps.VertexShaderVersion >= 0xFFFE0100) this->vertexShadersSupported = 1;
		if (g_caps.PixelShaderVersion >= 0xFFFF0100) this->pixelShadersSupported = 1;
		if (g_caps.MaxVertexBlendMatrixIndex >= 2) this->indexedVertexBlendSupported = 1;
		if (g_caps.TextureOpCaps & 0x600000) this->bumpMapSupported = 1;
		if (g_caps.TextureCaps & 0x2000) this->volumeTextureSupported = 1;
		if (g_caps.TextureCaps & 0x400) this->projectedTextureSupported = 1;
		if (g_caps.RasterCaps & 0x100) this->tableFogSupported = 1;
		MGLCLASSPushBuffer * init = (MGLCLASSPushBuffer *)params;
		if (init->size == sizeof(MGLCLASSPushBuffer)) {
			if ((init->pushBufferAlignment & (init->pushBufferAlignment - 1)) != 0) {
				return 0x80070057;
			}
			if (init->pushBufferSize % init->pushBufferAlignment != 0) {
				return 0x80070057;
			}
			Direct3D_SetPushBufferSize(init->pushBufferSize, init->pushBufferAlignment);
		}
		D3DPRESENT_PARAMETERS pp;
		memset(&pp, 0, sizeof pp);
		DWORD standard = XGetVideoStandard();
		DWORD videoFlags = XGetVideoFlags();
		DWORD unknown = XGetAVPack();
		UINT width = this->viewportWidth;
		UINT height = this->viewportHeight;
		pp.BackBufferWidth = width;
		pp.BackBufferHeight = height;
		pp.BackBufferFormat = (D3DFORMAT)this->backBufferFormat;
		pp.BackBufferCount = init->backBufferCount;
		pp.MultiSampleType = D3DMULTISAMPLE_NONE;
		if (init->multiSampleType != 0) {
			if (init->multiSampleType != 1) {
				pp.MultiSampleType = init->multiSampleType;
			}
			pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
		} else {
			pp.SwapEffect = D3DSWAPEFFECT_COPY;
		}
		pp.hDeviceWindow = NULL;
		pp.Windowed = FALSE;
		pp.AutoDepthStencilFormat = (D3DFORMAT)this->depthStencilFormat;
		pp.EnableAutoDepthStencil = TRUE;
		pp.Flags = 0;
		pp.FullScreen_RefreshRateInHz = 0;
		pp.FullScreen_PresentationInterval = init->vsync != 0 ? 1 : 0x80000000;
		if ((standard == 2 || standard == 1) && videoFlags == 0 && width == 0x280 && height == 0x1E0) {
			pp.Flags = 0x100;
		}
		if (standard == 3 && (videoFlags & 0x40) != 0) {
			pp.FullScreen_RefreshRateInHz = 60;
		}
		if (unknown == 1) {
			if (width == 0x280 && height == 0x1E0) {
				pp.Flags = ((BYTE)videoFlags & 8) != 0 ? 0x40 : 0x20;
			}
			if ((videoFlags & 2) != 0 && width == 0x500 && height == 0x2D0) {
				pp.Flags = 0x50;
			}
			if ((videoFlags & 4) != 0 && width == 0x780 && height == 0x438) {
				pp.Flags = 0x30;
			}
		}
		HRESULT result;
		if (create) {
			void * window = (void *)this->window;
			result = Direct3D_CreateDevice(0, D3DDEVTYPE_HAL, window, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, (D3DDevice * *)&g_device);
		} else {
			result = D3DDevice_Reset(&pp);
		}
		if (result >= 0) {
			D3DDevice_GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &this->someRenderTarget);
			D3DResource_Release(this->someRenderTarget);
			D3DDevice_GetDepthStencilSurface(&this->someZStencil);
			D3DResource_Release(this->someZStencil);
		}
		return result;
	} else {
		return hr;
	}
}

// Not implemented: folded into the stub 0x00167CB0 of the controller object, so the image does not show where
// it stood. Behind CMGameGL's last members it is late enough in the link for the linker to prefer the
// controller's copy (docs/layout.md, "The fold").
HRESULT __stdcall CMGameGL::NotSupportedPair_MAYBE(DWORD a, DWORD b) {
	return 0x80004001;
}

// Address: 0x0022E9B0
DWORD g_depthFormats[4] = { 0x30, 0x2e };

