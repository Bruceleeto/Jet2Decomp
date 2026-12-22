/* MUSASHI graphics continuation, 0x154360-0x15611F.
The forward call 0x14DBE6 -> 0x154360 proves an object edge before this
continuation. No forward direct calls occur within this range.
The end: unpack3Scaled (0x156120) is hand-written SSE that this compiler cannot produce, so a
different object starts there (DeviceSetup). The functions from 0x155560 are the display mode
callbacks, the capability queries and the buffer object slots (vtable 0x001E10E8 and its two
derived tables) of the same graphics object, and the colour packing functions.
The interface ids of the graphics classes (0x001E1340-0x001E13EF) lie between DeviceLights's vtables
and CDrawFactory's, so in this object, DeviceCaps or DeviceSetup, none of which has other
read-only data; they are here, with the rest of CMGameGL.
*/
#include "fold_GraphicsInitialize.h"
#include "GraphicsInitialize.hpp"

// File-local storage of calculatePerformance, the first of this object's .bss.
static DWORD g_prevPerfCount = 0;
static UINT g_twoSecondFrameTimer = 0;

#include <x86intrin.h>

// Address: 0x00154360
// Status: matching
void CMGameGL::GetTransposedCurrentMatrix(float * out) {
	out[0] = (*this->m_lplpMMatrixCurrentMatrix)[0];
	out[1] = (*this->m_lplpMMatrixCurrentMatrix)[1];
	out[2] = (*this->m_lplpMMatrixCurrentMatrix)[2];
	out[3] = (*this->m_lplpMMatrixCurrentMatrix)[3];
	out[4] = (*this->m_lplpMMatrixCurrentMatrix)[4];
	out[5] = (*this->m_lplpMMatrixCurrentMatrix)[5];
	out[6] = (*this->m_lplpMMatrixCurrentMatrix)[6];
	out[7] = (*this->m_lplpMMatrixCurrentMatrix)[7];
	out[8] = (*this->m_lplpMMatrixCurrentMatrix)[8];
	out[9] = (*this->m_lplpMMatrixCurrentMatrix)[9];
	out[10] = (*this->m_lplpMMatrixCurrentMatrix)[10];
	out[11] = (*this->m_lplpMMatrixCurrentMatrix)[11];
	out[12] = (*this->m_lplpMMatrixCurrentMatrix)[12];
	out[13] = (*this->m_lplpMMatrixCurrentMatrix)[13];
	out[14] = (*this->m_lplpMMatrixCurrentMatrix)[14];
	out[15] = (*this->m_lplpMMatrixCurrentMatrix)[15];
	transpose((D3DMATRIX *)out);
}

// Address: 0x00154420
// Status: matching
UINT __stdcall CMGameGL::setTransform(UINT type, D3DMATRIX * matrix) {
	if (matrix == (D3DMATRIX *)-1) {
		D3DDevice_SetTransform((D3DTRANSFORMSTATETYPE)type, (D3DMATRIX *)*this->m_lplpMMatrixCurrentMatrix);
		return 0;
	}
	if (matrix != NULL) {
		if (type != 1) {
			D3DDevice_SetTransform((D3DTRANSFORMSTATETYPE)type, matrix);
			return 0;
		}
		g_projectionMatrix._11 = matrix->_11;
		g_projectionMatrix._12 = matrix->_12;
		g_projectionMatrix._13 = matrix->_13;
		g_projectionMatrix._14 = matrix->_14;
		g_projectionMatrix._21 = matrix->_21;
		g_projectionMatrix._22 = matrix->_22;
		g_projectionMatrix._23 = matrix->_23;
		g_projectionMatrix._24 = matrix->_24;
		g_projectionMatrix._31 = matrix->_31;
		g_projectionMatrix._32 = matrix->_32;
		g_projectionMatrix._33 = matrix->_33;
		g_projectionMatrix._34 = matrix->_34;
		g_projectionMatrix._41 = matrix->_41;
		g_projectionMatrix._42 = matrix->_42;
		g_projectionMatrix._43 = matrix->_43;
		g_projectionMatrix._44 = matrix->_44;
		D3DDevice_SetTransform(D3DTS_PROJECTION, matrix);
		return 0;
	}
	D3DDevice_SetTransform((D3DTRANSFORMSTATETYPE)type, &g_identityMatrix);
	return 0;
}


// Address: 0x00154520
// Status: matching
UINT __stdcall CMGameGL::setWorldTransform(UINT index, D3DMATRIX * matrix) {
	return this->setTransform(index + 6, matrix);
}

// Address: 0x00154540
// Status: matching
UINT __stdcall CMGameGL::setTextureTransform(UINT index, D3DMATRIX * matrix) {
	return this->setTransform(index + 2, matrix);
}

// Address: 0x00154560
// Status: matching
// Computes diffuse/specular vertex lighting from the current material or the
// supplied packed vertex colours, including the enabled point-light list.
HRESULT __stdcall CMGameGL::ComputeVertexLighting(DWORD * out, float * position, float * normal, DWORD * colours) {
	struct {
		D3DVECTOR4 diffuse;
		D3DVECTOR4 specular;
		D3DVECTOR4 ambient;
		D3DVECTOR4 direction;
		D3DVECTOR4 colour;
		D3DVECTOR4 work;
	} lighting;
	if (out != NULL && normal != NULL) {
		float alpha;
		TransformNormal(&lighting.direction.x, normal);
		vNormalized((D3DVECTOR *)&lighting.direction, (D3DVECTOR *)&lighting.direction);
		*(D3DVECTOR *)&lighting.ambient = *(D3DVECTOR *)&g_sceneLighting.ambient;
		elementMul((D3DVECTOR *)&lighting.ambient, (D3DVECTOR *)&lighting.ambient, (D3DVECTOR *)&g_sceneLighting.light.Ambient);
		float diffuseScale = fmax(-vDot((D3DVECTOR *)&lighting.direction, (D3DVECTOR *)&g_sceneLighting.direction), 0.0f);
		float specularScale = fmax(-vDot((D3DVECTOR *)&lighting.direction, (D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE), 0.0f);
		vProd((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&g_sceneLighting.light.Diffuse, diffuseScale);
		if (colours != NULL) {
			vProd((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&g_sceneLighting.light.Specular, specularScale);
			unpack4(&lighting.colour, colours[0]);
			unpack3((D3DVECTOR *)&lighting.work, colours[1]);
			alpha = lighting.colour.w;
			elementMul((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.colour);
			vSum((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.ambient);
			elementMul((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&lighting.work);
			vSum((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&lighting.ambient);
		} else {
			D3DMATERIAL8 * material = g_material;
			vProd((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&g_sceneLighting.light.Specular, FloatPow(specularScale, material->Power));
			alpha = material->Diffuse.a;
			elementMul((D3DVECTOR *)&lighting.ambient, (D3DVECTOR *)&lighting.ambient, (D3DVECTOR *)&material->Ambient);
			elementMul((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&material->Diffuse);
			vSum((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&material->Emissive);
			vSum((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&lighting.ambient);
			elementMul((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&material->Specular);
			vSum((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&material->Ambient);
		}
		if (g_pointLightList != NULL && position != NULL) {
			TransformVertex(&lighting.work.x, position);
			for (LightSlot ** slot = g_pointLightList; *slot != NULL; slot++) {
				D3DLIGHT8 * light = &(*slot)->light;
				vDiff((D3DVECTOR *)&lighting.colour, (D3DVECTOR *)&lighting.work, &light->Position);
				float distance = vNorm((D3DVECTOR *)&lighting.colour);
				if (distance < light->Range) {
					vNormalized((D3DVECTOR *)&lighting.colour, (D3DVECTOR *)&lighting.colour);
					float amount = fmax(-vDot((D3DVECTOR *)&lighting.direction, (D3DVECTOR *)&lighting.colour), 0.0f);
					amount = ReciprocalEstimate(distance * light->Attenuation2 * distance) * amount;
					vAddProd((D3DVECTOR *)&lighting.diffuse, (D3DVECTOR *)&light->Diffuse, amount);
					vAddProd((D3DVECTOR *)&lighting.specular, (D3DVECTOR *)&light->Specular, amount);
				}
			}
		}
		lighting.diffuse.x = FSat(lighting.diffuse.x, 0.0f, 1.0f);
		lighting.diffuse.y = FSat(lighting.diffuse.y, 0.0f, 1.0f);
		lighting.diffuse.z = FSat(lighting.diffuse.z, 0.0f, 1.0f);
		lighting.diffuse.w = alpha;

		lighting.specular.x = FSat(lighting.specular.x, 0.0f, 1.0f);
		lighting.specular.y = FSat(lighting.specular.y, 0.0f, 1.0f);
		lighting.specular.z = FSat(lighting.specular.z, 0.0f, 1.0f);
		out[0] = this->sub.PackColour(&lighting.diffuse);
		out[1] = this->sub.scalePack((D3DVECTOR *)&lighting.specular);
		return 0;
	}
	return 0x80070057;
}

// Address: 0x001548E0
// Status: matching
BOOL __stdcall CMGameGL::isTextureFormatSupported(UINT index) {
	return g_textureFormatSupported[index] != 0;
}

// Address: 0x00154900
// Status: matching
DWORD CMGameGL::FormatFromIndex(DWORD format, BOOL flag) {
	if (flag) {
		if (format < 16) return g_swizzledFormats[format];
	} else {
		if (format < 16) return g_memoryFormats[format];
	}
	return -1;
}

// Address: 0x00154930
// Status: matching
UINT CMGameGL::IndexFromFormat(DWORD format) {
	UINT i;
	for (i = 0; i < 16; i++) if (g_memoryFormats[i] == format) return i;
	for (i = 1; i < 16; i++) if (g_swizzledFormats[i] == format) return i;
	return -1;
}

// Address: 0x00154970
// Status: matching
BOOL CMGameGL::IsFormatListed(DWORD format) {
	for (UINT i = 0; i < 16; i++) if (g_swizzledFormats[i] == format) return TRUE;
	return FALSE;
}

// Address: 0x001549A0
// Status: matching
// Allocates one block for the texture array and the depth buffer array behind it (nine bytes a
// slot) and notes for each of the sixteen formats whether the device takes it as a texture and
// as a volume texture.
// The checks go through the inline method of d3d8.h (MGameGL.hpp), which is what puts the
// scratch registers of the two loops and of the stores behind them where the original has them.
HRESULT CMGameGL::AllocTextureArrays(MGLCLASS * params, DWORD format) {
	g_memoryFormats[0] = format;
	UINT size = params->textureSlots * (sizeof(D3DTexture *) + sizeof(D3DSurface *) + 1);
	D3DTexture ** allocation = (D3DTexture **)VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (allocation != NULL) {
		memset(allocation, 0, size);
		memset(g_textureFormatSupported, 0, sizeof g_textureFormatSupported);
		UINT i;
		for (i = 0; i < 16; i++) {
			if (Direct3D::CheckDeviceFormat(0, D3DDEVTYPE_HAL, (D3DFORMAT)format, 0, D3DRTYPE_TEXTURE, (D3DFORMAT)g_memoryFormats[i]) >= 0) g_textureFormatSupported[i] = 0xFF;
		}
		memset(g_volumeFormatSupported, 0, sizeof g_volumeFormatSupported);
		for (i = 0; i < 16; i++) {
			if (Direct3D::CheckDeviceFormat(0, D3DDEVTYPE_HAL, (D3DFORMAT)format, 0, D3DRTYPE_VOLUMETEXTURE, (D3DFORMAT)g_memoryFormats[i]) >= 0) g_volumeFormatSupported[i] = 0xFF;
		}
		g_someTextureArray = allocation;
		g_someStencilArray = (D3DSurface **)(allocation + params->textureSlots);
		g_lenOfSomeTextureArray = params->textureSlots;
		memset(g_tiles, 0, sizeof(g_tiles));
		return 0;
	}
	g_someTextureArray = NULL;
	g_someStencilArray = NULL;
	g_lenOfSomeTextureArray = 0;
	return 0x8007000E;
}

// Address: 0x00154AE0
// Status: matching
void __fastcall unsetTexture(CMGameGL * self) {
	D3DDevice_SetTexture(0, NULL);
	D3DDevice_SetTexture(1, NULL);
	D3DDevice_SetTexture(2, NULL);
}

// Address: 0x00154B00
// Status: matching
BOOL CMGameGL::someTextureArrayItemIsVolumeTexture(UINT index) {
	D3DTexture * texture = g_someTextureArray[index];
	UINT type = D3DResource_GetType(texture);
	return type == 4;
}

// Address: 0x00154B20
// Status: matching
// The original clears the whole 22-byte format table g_textureFormatSupported with one memset (five dwords
// and a word) after the pointer resets: the evidence that 0x264F50..0x264F65 is one object.
void CMGameGL::freeSomeTextureArray() {
	if (g_someTextureArray != NULL) {
		D3DDevice_SetTexture(0, NULL);
		D3DDevice_SetTexture(1, NULL);
		D3DDevice_SetTexture(2, NULL);
		this->freeOneOrAllOfSomeTextureArray(-1);
		VirtualFree(g_someTextureArray, 0, 0x8000);
		g_someTextureArray = NULL;
		g_someStencilArray = NULL;
		g_lenOfSomeTextureArray = 0;
		memset(g_textureFormatSupported, 0, sizeof g_textureFormatSupported);
		memset(g_tiles, 0, sizeof(g_tiles));
	}
}

// Address: 0x00154BB0
// Status: matching
void __stdcall CMGameGL::WaitForVBlank(UINT mode) {
	D3DRASTER_STATUS status;
	if (mode != 2) {
		do { D3DDevice_GetRasterStatus(&status); } while ((UINT)status.InVBlank == mode);
		return;
	}
	do { D3DDevice_GetRasterStatus(&status); } while (!status.InVBlank);
	do { D3DDevice_GetRasterStatus(&status); } while (status.ScanLine == 0);
}

// Address: 0x00154C10
// Status: matching
// SSE rounding wrapper: the original is only CVTSS2SI and RET, like tint
// in the vector math library, and follows MXCSR rounding mode.
int ROUND(float value) {
	return _mm_cvtss_si32(_mm_set_ss(value));
}

// Address: 0x00154C20
// Status: matching
void CMGameGL::resetPerfCounters() {
	this->perfCounters.frameTriangleCnt = 0;
	this->perfCounters.drawCallCount = 0;
	this->perfCounters.always0_1 = 0;
	this->perfCounters.always0_2 = 0;
}

// Address: 0x00154C30
// Status: matching
// The two timers are file-local statics: only then may the load of the frame timer move above the
// store of cumulativeTriangleCount (a global may alias it), which leaves that add split in registers
// instead of folding into `add [mem],reg`.
void CMGameGL::calculatePerformance() {
	this->cumulativeTriangleCount = this->perfCounters.frameTriangleCnt + this->cumulativeTriangleCount;
	if (g_twoSecondFrameTimer++ == 120) {
		LARGE_INTEGER counter;
		QueryPerformanceCounter(&counter);
		float rate = this->perfFreq / (float)(counter.u.LowPart - g_prevPerfCount);
		this->perfCounters.fps = ROUND((float)g_twoSecondFrameTimer * rate);
		this->perfCounters.trianglesPerSecond = ROUND((float)this->cumulativeTriangleCount * rate);
		this->cumulativeTriangleCount = 0;
		g_prevPerfCount = counter.u.LowPart;
		g_twoSecondFrameTimer = 0;
	}
}

// Address: 0x00154CF0
// Status: matching
UINT __stdcall CMGameGL::getPerfCounters(SGraphicsPerformanceCounters * out) {
	if (out != NULL) {
		out->fps = this->perfCounters.fps;
		out->trianglesPerSecond = this->perfCounters.trianglesPerSecond;
		out->frameTriangleCnt = this->perfCounters.frameTriangleCnt;
		out->drawCallCount = this->perfCounters.drawCallCount;
		out->always0_1 = 0;
		out->always0_2 = 0;
		return 1;
	}
	return 0x80070057;
}

// Address: 0x00154D30
// Status: matching
HRESULT CMGameGL::StoreParams(MGLCLASS * params) {
	this->window = params->window;
	this->viewportWidth = params->width;
	SetRect(&this->viewportCorners, 0, 0, this->viewportWidth, this->viewportHeight = params->height);
	memcpy(&this->savedParams, params, sizeof(*params));
	return 0;
}

// Address: 0x00154D70
// Status: matching
HRESULT __stdcall CMGameGL::ImportLibrary(UINT which, void * library) {
	switch (which) {
	case 1: return MMath_ImportLibrary((SMMathExport *)library);
	case 2: {
		HRESULT result = MMatrix_ImportLibrary((SMMatrixExport *)library);
		if (result >= 0) {
			this->m_lplpMMatrixCurrentMatrix = ((SMMatrixExport *)library)->m_lplpCurrentMatrix;
			this->setSomeGlobals();
		}
		return result;
	}
	default: return 0x80070057;
	}
}

// Address: 0x00154DC0
// Status: matching
void * __stdcall CMGameGL::ExportLibrary(UINT which) {
	switch (which) {
	case 0: this->AddRef(); return this;
	case 1: return MMath_ExportLibrary();
	case 2: return MMatrix_ExportLibrary();
	default: return NULL;
	}
}

// Address: 0x00154E00
// Status: matching
HRESULT CMGameGL::InitializeLibraries(MGLCLASS * params) {
	if (params->m_MMath == NULL || params->m_MMatrix == NULL) return 0x80070057;
	HRESULT result = this->ImportLibrary(1, params->m_MMath);
	if (result >= 0) return this->ImportLibrary(2, params->m_MMatrix);
	return result;
}

// Address: 0x00154E40
// Status: matching
HRESULT CMGameGL::AllocResourceTable(MGLCLASS * params) {
	void ** allocation = (void **)GlobalAlloc(GPTR, 512 * sizeof(void *));
	if (allocation != NULL) {
		g_resources = allocation;
		g_resourceCount = 512;
		return 0;
	}
	return 0x8007000E;
}

// Address: 0x00154E70
// Status: matching
void CMGameGL::ReleaseResources() {
	if (g_resourceCount != 0) {
		for (UINT i = 0; i < g_resourceCount; i++) {
			if (g_resources[i] != NULL) {
				do {
					IUnknown * resource = (IUnknown *)g_resources[i];
					if (resource->Release() == 0) break;
				} while (true);
				g_resources[i] = NULL;
			}
		}
		if (g_resources != NULL) {
			GlobalFree(g_resources);
			g_resources = NULL;
			g_resourceCount = 0;
		}
	}
}

// Address: 0x00154EE0
// Status: matching
HRESULT CMGameGL::AddResource(void * object) {
	if (g_resourceCount != 0) {
	void ** allocation;
	do {
		for (UINT i = 0; i < g_resourceCount; i++) {
			if (g_resources[i] == NULL) {
				g_resources[i] = object;
				return 0;
			}
		}
		allocation = (void **)GlobalAlloc(GPTR, (g_resourceCount + 512) * sizeof(void *));
		// The original copies before checking allocation, preserving its failure defect.
		memcpy(allocation, g_resources, g_resourceCount * sizeof(void *));
		GlobalFree(g_resources);
		g_resources = allocation;
		g_resourceCount += 512;
	} while (allocation != NULL);
	return 0x8007000E;
	}
	return 1;
}

// Address: 0x00154F80
// Status: matching
HRESULT CMGameGL::RemoveResource(void * object) {
	if (g_resourceCount != 0) {
	for (UINT i = 0; i < g_resourceCount; i++) {
		if (g_resources[i] == object) {
			g_resources[i] = NULL;
			return 0;
		}
	}
	return 0x80004002;
	}
	return 1;
}

// Address: 0x00154FD0
// Status: matching
HRESULT CMGameGL::ReleaseDevice() {
	setGammaRamp();
	this->ClearVertexShaderHandle();
	this->ClearLight();
	this->ReleaseStateBlocks_MAYBE();
	this->ReleaseCaches_MAYBE();
	this->ReleaseResources();
	this->FreeMaterialSlots();
	this->freeSomeTextureArray();
	if (g_direct3D != 0) {
		if (g_device != 0) {
			while (D3DDevice_Release() != 0) {}
			g_device = 0;
		}
		if (g_recreating == 0) g_direct3D = 0;
	}
	return 0;
}

// Address: 0x00155050
// Status: matching
HRESULT __stdcall CMGameGL::SetDisplayMode(MGLCLASS * params, BOOL recreate) {
	if (params != NULL) {
	MGLCLASS state = this->savedParams;
	state.width = params->width;
	state.height = params->height;
	state.colorBits = params->colorBits;
	state.backBufferCount = params->backBufferCount;
	state.multiSampleType = params->multiSampleType;
	if (recreate) {
		g_recreating = 1;
		this->ReleaseDevice();
		HRESULT result = this->Initialize(&state);
		g_recreating = 0;
		return result;
	}
	this->StoreParams(&state);
	HRESULT result = 0x80004005;
	this->backBufferFormat = this->FindDisplayFormat(&state);
	if (this->backBufferFormat != (DWORD)-1) {
		this->depthStencilFormat = this->FindDepthFormat(&state, this->backBufferFormat, &this->includeStencilForClearing);
		if (this->depthStencilFormat != (DWORD)-1) {
			result = this->CreateOrResetDevice(&state, FALSE);
			if (result >= 0) this->SetDefaultViewport(&state);
		}
	}
	return result;
	}
	return 0x80070057;
}

// Address: 0x00155150
// Status: matching
// Both surface cases spell out the ownership adjustment; the compiler shares their tails.
DWORD __stdcall CMGameGL::getManyThings(UINT type, void * outOrIndex) {
	D3DSurface * surface = NULL;
	D3DVECTOR4 doubled;
	switch (type) {
	case 0: return (DWORD)g_direct3D;
	case 1: D3DDevice_AddRef(); return g_device;
	case 2:
		D3DDevice_GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &surface);
		if (D3DResource_AddRef(surface) >= 2) D3DResource_Release(surface);
		return (DWORD)surface;
	case 3:
		if (D3DDevice_GetDepthStencilSurface(&surface) < 0) break;
		if (D3DResource_AddRef(surface) >= 2) D3DResource_Release(surface);
		return (DWORD)surface;
	case 4:
		if ((UINT)outOrIndex < g_lenOfSomeTextureArray) {
			D3DTexture * texture = g_someTextureArray[(UINT)outOrIndex];
			D3DResource_AddRef(texture);
			return (DWORD)texture;
		}
		break;
	case 5: if (outOrIndex != NULL) *(D3DLIGHT8 *)outOrIndex = g_sceneLighting.light; return (DWORD)&g_sceneLighting.light;
	case 6: if (outOrIndex != NULL) *(D3DMATERIAL8 *)outOrIndex = *g_material; return (DWORD)g_material;
	case 7: if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.direction; return (DWORD)&g_sceneLighting.direction;
	case 8: if (outOrIndex != NULL) *(D3DVECTOR *)outOrIndex = *(D3DVECTOR *)&g_sceneLighting.halfVector_MAYBE; return (DWORD)&g_sceneLighting.halfVector_MAYBE;
	case 9: return this->sub.scalePack((D3DVECTOR *)&g_sceneLighting.diffuse);
	case 10: vProd((D3DVECTOR *)&doubled, (D3DVECTOR *)&g_sceneLighting.ambient, 2.0f); return this->sub.scalePack((D3DVECTOR *)&doubled);
	case 11: *(float *)outOrIndex = this->nearZ; break;
	case 12: *(float *)outOrIndex = this->farZ; break;
	case 13: *(float *)outOrIndex = this->focalLength; break;
	case 14: return this->fieldOfView;
	}
	return 0;
}

// Address: 0x00155380
// Status: matching
HRESULT __stdcall CMGameGL::Initialize(MGLCLASS * params) {
	if (g_direct3D == 0 || g_recreating != 0) {
	if (params != NULL) {
		this->window = params->window;
		this->viewportWidth = params->width;
		SetRect(&this->viewportCorners, 0, 0, this->viewportWidth, this->viewportHeight = params->height);
		DWORD recreating = g_recreating;
		memcpy(&this->savedParams, params, sizeof(*params));
		HRESULT result = 0x80004005;
		if (recreating == 0) {
			result = this->InitializeLibraries(params);
			if (result < 0) goto failed;
			g_direct3D = Direct3DCreate8(0);
			result = 0x80004005;
			g_gameGL = this;
			this->backBufferFormat = this->FindDisplayFormat(params);
			if (this->backBufferFormat == (DWORD)-1) goto failed;
			this->depthStencilFormat = this->FindDepthFormat(params, this->backBufferFormat, &this->includeStencilForClearing);
			if (this->depthStencilFormat == (DWORD)-1) goto failed;
			result = this->AllocTextureArrays(params, this->backBufferFormat);
			if (result < 0) goto failed;
			result = this->AllocMaterials(params);
			if (result < 0) goto failed;
			result = this->CreateOrResetDevice(params, TRUE);
			if (result < 0) goto failed;
			result = this->AllocResourceTable(params);
			if (result < 0) goto failed;
			result = this->SetDefaultState(params);
			if (result < 0) goto failed;
			this->SetDefaultViewport(params);
			this->ResetLighting(params);
			this->ResetSelectedShader_MAYBE(params);
			this->SaveGammaRamp(params);
			this->resetPerfCounters();
			return 0;
		}
failed:
		g_recreating = 0;
		this->ReleaseDevice();
		return result;
	}
	return 0x80070057;
	}
	return 0x800401F1;
}

// Address: 0x001E1340
const IID CMGameGLFont::iid = { 0xD29BA4AD, 0xB51F, 0x4695, { 0x84, 0x8B, 0x63, 0xF1, 0x5C, 0x70, 0xB4, 0xD5 } };
// Address: 0x001E1350
const IID GraphicsCOMChild::iid = { 0x848D7AA9, 0x5907, 0x40AF, { 0xBD, 0x75, 0x08, 0xD2, 0xEF, 0x7F, 0xC3, 0x06 } };
// Address: 0x001E1360
extern const IID g_iidBackBuffer = { 0xC985D55F, 0xD673, 0x4D56, { 0xBF, 0x80, 0x19, 0xD1, 0xEE, 0x1A, 0x1A, 0x45 } };
// Address: 0x001E1370
extern const IID g_iidTextureSurface = { 0x041A7126, 0x9430, 0x446C, { 0x9F, 0x0D, 0xE5, 0xD3, 0xF8, 0xB6, 0x8E, 0x90 } };
// Address: 0x001E1380
extern const IID g_iidImageSurface = { 0x8476B96F, 0xF51D, 0x46E8, { 0xB7, 0x48, 0x7C, 0x1A, 0xBF, 0x53, 0x0A, 0x26 } };
// Address: 0x001E1390
extern const IID g_iidPixelShader = { 0x121DBBE1, 0x67A9, 0x486D, { 0xB3, 0x10, 0x26, 0x79, 0x77, 0x92, 0x3B, 0x75 } };
// Address: 0x001E13A0
extern const IID g_iidVertexShader = { 0x1752DAAE, 0xB33C, 0x4428, { 0xB5, 0x9A, 0x8A, 0x74, 0x05, 0xD9, 0xB1, 0x83 } };
// Address: 0x001E13B0
extern const IID g_iidWrappedBuffer = { 0x825F2A5F, 0x71EF, 0x4076, { 0xBD, 0xCD, 0x5F, 0x9B, 0xB3, 0xFD, 0x79, 0x17 } };
// Address: 0x001E13C0
extern const IID g_iidVertexBuffer = { 0xB32F5B75, 0x5812, 0x469D, { 0xA6, 0xC9, 0x63, 0x7C, 0xCB, 0x22, 0x25, 0x74 } };
// Address: 0x001E13D0
extern const IID g_iidDeviceLights = { 0xA1A51E3F, 0x533D, 0x48C7, { 0x9C, 0xD0, 0xC5, 0xF5, 0xF8, 0xF1, 0x2D, 0x81 } };
// Address: 0x001E13E0
const IID CMGameGL::iid = { 0x658fa560, 0x6e06, 0x4ed9, { 0xa5, 0xfc, 0xd5, 0xe4, 0x55, 0x9a, 0x6b, 0x4a } };

// Address: 0x0022E700
__declspec(align(32)) D3DMATRIX g_identityMatrix = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

// Address: 0x0022E740
DWORD g_memoryFormats[16] = { 0xffffffff, 3, 5, 2, 4, 7, 6, 0xc, 0xe, 0xe, 0xf, 0xf, 0x28, 0x27, 0x64, 0 };

// Address: 0x0022E780
DWORD g_swizzledFormats[16] = { 0xffffffff, 0x1c, 0x11, 0x10, 0x1d, 0x1e, 0x12, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x64, 0x13 };

extern BYTE g_volumeFormatSupported[22];

// Address: 0x00265000
D3DCAPS8 g_caps = { (D3DDEVTYPE)0 };

// Address: 0x002650D4
DWORD g_device = 0;

// Address: 0x002650D8
CMGameGL * g_gameGL = 0;

// Address: 0x002650DC
IDirect3D8 * g_direct3D = NULL;

// Address: 0x002650E0
DWORD g_recreating = 0;

// Address: 0x002650E4
void ** g_resources = 0;

// Address: 0x002650E8
UINT g_resourceCount = 0;

