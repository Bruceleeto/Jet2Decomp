/* JSRF Decompilation: MUSASHI/DeviceLights.cpp
The object after MGameGL: the order the compiler emits MGameGL in ends there.
*/

#include "fold_DeviceLights.h"
#include "MGameGL.hpp"

#include <x86intrin.h>
#include "piii.h"

static inline float RcpSS(float x) { return Reciprocal(x); }

// Address: 0x00152DE0
// Status: matching
// Frees a light of the table and switches it off (S_FALSE when it was free).
HRESULT __stdcall CDeviceLights::FreeLight(UINT index) {
	if (index < g_lightTableCount) {
		if (g_lightTable[index].light.Type != 0) {
			memset(&g_lightTable[index], 0, sizeof(LightSlot));
			return D3DDevice_LightEnable(index + 1, FALSE);
		}
		return 1;
	}
	return 0x80070057;
}

// Address: 0x00152E30
// Status: matching
// Slot 0x10: frees one light, or all of them (index -1).
HRESULT __stdcall CDeviceLights::FreeLights(int index) {
	if (index == -1) {
		for (UINT i = 0; i < g_lightTableCount; i++) {
			if (i < g_lightTableCount) {
				LightSlot * slot = &g_lightTable[i];
				if (slot->light.Type != 0) {
					memset(slot, 0, sizeof *slot);
					D3DDevice_LightEnable(i + 1, FALSE);
				}
			}
		}
		return 0;
	}
	return this->FreeLight(index);
}

// Address: 0x00152E90
// Status: matching
// Slot 0x18: reads a property of a light: 1 the colours (packed), 2 the position, 3 the range, 4 the
// attenuation, 5 the direction, -1 all of them (the layout of LightDesc). The attenuation
// and the range are read into locals: the original loads Attenuation2 first and the range once.
HRESULT __stdcall CDeviceLights::GetLightProperty(UINT index, UINT what, DWORD * out) {
	D3DLIGHT8 * light = &g_lightTable[index].light;
	switch (what) {
	case 3:
		*(float *)out = light->Range;
		return 0;
	case 2:
		*(float *)&out[0] = light->Position.x;
		*(float *)&out[1] = light->Position.y;
		*(float *)&out[2] = light->Position.z;
		return 0;
	case 1:
		out[0] = this->scalePack((D3DVECTOR *)&light->Diffuse);
		out[1] = this->scalePack((D3DVECTOR *)&light->Specular);
		return 0;
	case 4: {
		float attenuation = light->Attenuation2;
		float range = light->Range;
		*(float *)out = ReciprocalEstimate(range * range * attenuation);
		return 0;
	}
	case 0xFFFFFFFF:
		out[0] = this->scalePack((D3DVECTOR *)&light->Diffuse);
		out[1] = this->scalePack((D3DVECTOR *)&light->Specular);
		*(float *)&out[2] = light->Position.x;
		*(float *)&out[3] = light->Position.y;
		*(float *)&out[4] = light->Position.z;
		*(float *)&out[5] = light->Range;
		{
			float attenuation = light->Attenuation2;
			float range = light->Range;
			*(float *)&out[6] = ReciprocalEstimate(range * range * attenuation);
		}
		return 0;
	case 5:
		*(float *)&out[0] = light->Direction.x;
		*(float *)&out[1] = light->Direction.y;
		*(float *)&out[2] = light->Direction.z;
		break;
	}
	return 0;
}

// Address: 0x00152FE0
// Status: matching
// Slot 0x20: moves the point lights (one, or all with index -1) to the transformed position
// (the position given is kept in the direction).
HRESULT __stdcall CDeviceLights::TransformLights(int index) {
	if (index == -1) {
		for (UINT i = 0; i < g_lightTableCount; i++) {
			D3DLIGHT8 * light = &g_lightTable[i].light;
			if (light->Type == 1) {
				TransformVertex(&light->Position.x, &light->Direction.x);
				D3DDevice_SetLight(i + 1, light);
			}
		}
		return 0;
	}
	if ((UINT)index < g_lightTableCount) {
		D3DLIGHT8 * light = &g_lightTable[index].light;
		if (light->Type == 1) {
			TransformVertex(&light->Position.x, &light->Direction.x);
			return D3DDevice_SetLight(index + 1, light);
		}
	}
	return 0x80070057;
}

// Address: 0x00153080
// Status: matching
// Switches a light on or off (when it is not already).
void __stdcall CDeviceLights::SetLightEnabled(UINT index, BOOL enable) {
	if (enable) {
		if (g_lightTable[index].enabled == 0 && D3DDevice_LightEnable(index + 1, TRUE) >= 0) {
			g_lightTable[index].enabled = 1;
		}
	} else if (g_lightTable[index].enabled != 0 && D3DDevice_LightEnable(index + 1, FALSE) >= 0) {
		g_lightTable[index].enabled = 0;
	}
}

// Address: 0x001530F0
// Status: matching
// Slot 0x1C: switches one light, or all of them (index -1), on or off.
HRESULT __stdcall CDeviceLights::SetLightsEnabled(int index, BOOL enable) {
	if (index == -1) {
		for (UINT i = 0; i < g_lightTableCount; i++) {
			if (g_lightTable[i].light.Type != 0) {
				this->SetLightEnabled(i, enable);
			}
		}
		return 0;
	}
	if ((UINT)index < g_lightTableCount && g_lightTable[index].light.Type != 0) {
		this->SetLightEnabled(index, enable);
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00153180
// Status: matching
// Hand written SSE (asm, no frame): does the sphere (centre and radius) reach into the range of
// the point light?
static BOOL __cdecl IsSphereInLightRange(D3DLIGHT8 * light, D3DVECTOR4 * sphere) {
	float x = light->Position.x - sphere->x;
	float y = light->Position.y - sphere->y;
	float z = light->Position.z - sphere->z;
	float reach = light->Range + sphere->w;
	return x * x + y * y + z * z > reach * reach ? 0 : 1;
}

// Address: 0x001531E0
// Status: matching
// Slot 0x24: lists the point lights that are on (NULL terminated) and returns their number.
int __stdcall CDeviceLights::ListEnabledPointLights() {
	LightSlot * * list = g_pointLightList;
	for (UINT i = 0; i < g_lightTableCount; i++) {
		LightSlot * slot = &g_lightTable[i];
		if (slot->enabled && slot->light.Type == 1) {
			*list++ = slot;
		}
	}
	*list = NULL;
	return list - g_pointLightList;
}

// Address: 0x00153240
// Status: matching
// Slot 0x28: switches on the listed point lights that reach the sphere and off the others;
// returns the number switched on.
int __stdcall CDeviceLights::UpdateLightsForSphere(D3DVECTOR4 * sphere) {
	LightSlot * * list = g_pointLightList;
	int count = 0;
	for (LightSlot * slot = *list; slot != NULL; slot = *++list) {
		if (IsSphereInLightRange(&slot->light, sphere)) {
			D3DDevice_LightEnable(slot->index + 1, TRUE);
			count++;
		} else {
			D3DDevice_LightEnable(slot->index + 1, FALSE);
		}
	}
	return count;
}

// Address: 0x001532A0
// Status: matching
// Slot 0x2C: switches all the listed point lights on and empties the list; returns their number.
int __stdcall CDeviceLights::EnableListedLights() {
	LightSlot * * list = g_pointLightList;
	for (LightSlot * slot = *list; slot != NULL; slot = *++list) {
		D3DDevice_LightEnable(slot->index + 1, TRUE);
	}
	*g_pointLightList = NULL;
	return list - g_pointLightList;
}

// Address: 0x001532F0
// Status: matching
ULONG __stdcall CDeviceLights::AddRef() {
	return ++this->refCount;
}

extern const IID g_iidPixelShader;
extern const IID g_iidDeviceLights;

// Address: 0x00153300
// Status: matching
HRESULT __stdcall CDeviceLights::QueryInterface(IID * riid, void * * ppvObject) {
	if (memcmp(riid, &g_iidDeviceLights, sizeof(IID)) == 0) {
		*ppvObject = this;
		this->AddRef();
		return 0;
	}
	*ppvObject = NULL;
	return 0x80004002;
}

// Address: 0x00153340
// Status: matching
// Allocates the light table (count entries, the list of the point lights after it) and
// registers the object. There is one table: a second light object fails.
HRESULT __stdcall CDeviceLights::AllocLightTable(UINT count) {
	if (g_pointLightList == NULL) {
		if (count != 0) {
			UINT size = count * (sizeof(LightSlot) + sizeof(LightSlot *));
			LightSlot * table = (LightSlot *)VirtualAlloc(NULL, size, 0x3000, 4);
			if (table != NULL) {
				memset(table, 0, size);
				g_lightTableCount = count;
				g_lightTable = table;
				g_pointLightList = (LightSlot * *)(table + count);
				g_gameGL->AddResource(this);
				return 0;
			}
			return 0x8007000E;
		}
		return 0x80070057;
	}
	return 0x800401F1;
}

// Address: 0x001533D0
// Status: matching
// Slot 0x0C: sets a light of the table from a description (a point light, or a directional one
// with flag 0x100; the position is kept in the direction too) and switches it on or off.
HRESULT __stdcall CDeviceLights::SetLightFromDesc(UINT index, LightDesc * desc, BOOL enable) {
	if (index < g_lightTableCount && desc != NULL) {
		D3DLIGHT8 light;
		memset(&light, 0, sizeof light);
		if (desc->flags & 0x100) {
			light.Type = D3DLIGHT_DIRECTIONAL;
			light.Attenuation0 = 1.0f;
		} else {
			light.Type = D3DLIGHT_POINT;
			light.Attenuation0 = 0.0f;
			light.Attenuation1 = 0.0f;
			float attenuation = desc->attenuation;
			float range = desc->range;
			light.Attenuation2 = ReciprocalEstimate(range * range * attenuation);
		}
		unpack3Scaled((D3DVECTOR *)&light.Diffuse, desc->diffuse);
		unpack3Scaled((D3DVECTOR *)&light.Specular, desc->specular);
		light.Position.x = desc->position.x;
		light.Position.y = desc->position.y;
		light.Position.z = desc->position.z;
		light.Direction.x = desc->position.x;
		light.Direction.y = desc->position.y;
		light.Direction.z = desc->position.z;
		light.Range = desc->range;
		light.Falloff = 1.0f;
		HRESULT hr = D3DDevice_SetLight(index + 1, &light);
		if (hr < 0) {
			return hr;
		}
		g_lightTable[index].light = light;
		if (D3DDevice_LightEnable(index + 1, enable) >= 0 && enable) {
			g_lightTable[index].enabled = 1;
			g_lightTable[index].index = index;
		}
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00153520
// Status: matching
// Slot 0x14: sets a property of a light (what as in GetLightProperty; 2 and 5 both set the position
// and the direction) and hands it to the device.
HRESULT __stdcall CDeviceLights::SetLightProperty(UINT index, UINT what, DWORD data) {
	D3DLIGHT8 * light = &g_lightTable[index].light;
	switch (what) {
	case 3:
		light->Range = *(float *)&data;
		break;
	case 1:
		unpack3Scaled((D3DVECTOR *)&light->Diffuse, ((DWORD *)data)[0]);
		unpack3Scaled((D3DVECTOR *)&light->Specular, ((DWORD *)data)[1]);
		break;
	case 4: {
		float attenuation = *(float *)&data;
		light->Attenuation2 = ReciprocalEstimate(light->Range * light->Range * attenuation);
		break;
	}
	case 0xFFFFFFFF: {
		LightDesc * desc = (LightDesc *)data;
		unpack3Scaled((D3DVECTOR *)&light->Diffuse, desc->diffuse);
		unpack3Scaled((D3DVECTOR *)&light->Specular, desc->specular);
		if (light->Type == 1) {
			light->Position.x = desc->position.x;
			light->Position.y = desc->position.y;
			light->Position.z = desc->position.z;
		} else {
			light->Direction.x = desc->position.x;
			light->Direction.y = desc->position.y;
			light->Direction.z = desc->position.z;
		}
		light->Range = desc->range;
		float attenuation = desc->attenuation;
		float range = desc->range;
		light->Attenuation2 = ReciprocalEstimate(range * range * attenuation);
		break;
	}
	case 2:
	case 5: {
		D3DVECTOR * position = (D3DVECTOR *)data;
		light->Position.x = position->x;
		light->Position.y = position->y;
		light->Position.z = position->z;
		light->Direction.x = position->x;
		light->Direction.y = position->y;
		light->Direction.z = position->z;
		break;
	}
	}
	return D3DDevice_SetLight(index + 1, light);
}

// Address: 0x00153670
// Status: matching
// Frees the light table with the last reference.
ULONG __stdcall CDeviceLights::Release() {
	if (--this->refCount == 0) {
		if (g_lightTable != NULL) {
			VirtualFree(g_lightTable, 0, 0x8000);
			g_lightTable = NULL;
			g_lightTableCount = 0;
			g_pointLightList = NULL;
			g_gameGL->RemoveResource(this);
		}
		delete this;
		return 0;
	}
	return this->refCount;
}

// Address: 0x001536E0
// Status: matching
// CMGameGL slot 0xE4: creates the light object with a table of count lights.
HRESULT __stdcall CMGameGL::CreateLights(UINT count, CDeviceLights * * out) {
	CDeviceLights * lights = new CDeviceLights;
	if (lights != NULL) {
		HRESULT hr = lights->QueryInterface((IID *)&g_iidDeviceLights, (void * *)out);
		if (hr >= 0) {
			hr = lights->AllocLightTable(count);
			if (hr >= 0) {
				return 0;
			}
		}
		delete lights;
		*out = NULL;
		return hr;
	}
	*out = NULL;
	return 0x8007000E;
}

// Address: 0x00153760
// Status: matching
// Slot 0x0C: selects the pixel shader on the device.
HRESULT __stdcall CPixelShader::SelectPixelShader() {
	D3DDevice_SetPixelShader(this->handle);
	return 0;
}

// Address: 0x00153780
// Status: matching
// Slot 0x10: deselects it.
void __stdcall CPixelShader::DeselectPixelShader() {
	D3DDevice_SetPixelShader(0);
}

// Address: 0x00153790
// Status: matching
// Slot 0x14: sets pixel shader constants.
HRESULT __stdcall CPixelShader::SetPixelShaderConstant(DWORD reg, void * data, DWORD count) {
	D3DDevice_SetPixelShaderConstant(reg, data, count);
	return 0;
}

// Address: 0x001537B0
// Status: matching
ULONG __stdcall CPixelShader::AddRef() {
	return ++this->refCount;
}

// Address: 0x001537C0
// Status: matching
HRESULT __stdcall CPixelShader::QueryInterface(IID * riid, void * * ppvObject) {
	if (memcmp(riid, &g_iidPixelShader, sizeof(IID)) == 0) {
		*ppvObject = this;
		this->AddRef();
		return 0;
	}
	*ppvObject = NULL;
	return 0x80004002;
}

// Address: 0x00153800
// Status: matching
// A result variable in the success branch (no return there) puts the xor of the result before
// the store through out, as in the original. The bad-tag failure returns directly: inlined in
// LoadPixelShader it then leaves through the shared E_FAIL exit (both spellings match here).
// Inline: LoadPixelShader has it inline in mode 1 and calls it in mode 2, which is what the compiler
// does with an inline function here as well.
// Creates the pixel shader from a compiled shader file in memory: the tag 'PSB0', then the
// D3DPIXELSHADERDEF.
inline HRESULT CPixelShader::CreatePixelShader(DWORD * out, DWORD * data) {
	HRESULT hr = 0x80070057;
	if (data != NULL) {
		DWORD handle = 0;
		if (data[0] == 0x30425350) {
			D3DDevice_CreatePixelShader((D3DPIXELSHADERDEF *)(data + 1), &handle);
			hr = 0;
			*out = handle;
		} else {
			return 0x80004005;
		}
	}
	return hr;
}

// Address: 0x00153850
// Status: matching
ULONG __stdcall CPixelShader::Release() {
	if (--this->refCount == 0) {
		D3DDevice_DeletePixelShader(this->handle);
		g_gameGL->RemoveResource(this);
		delete this;
		return 0;
	}
	return this->refCount;
}

// Address: 0x00153890
// Status: matching
// As LoadShader: the file-open failure and the unknown mode are results that flow into the
// join (`hr >= 0`), which puts the join after the mode 1 arm, gives each memory arm its own
// flush/close and lets the bad tag of the inline (E_FAIL) leave through the same direct return
// as the file-open failure. Mode 1 has its handle initialized (= 0, so it stays in a register
// instead of being stored back to its slot).
// Loads the pixel shader: mode 1 from the shader file at the given address, mode 2 from the
// file of that name. The result is registered with the device.
HRESULT CPixelShader::LoadPixelShader(DWORD * data, int mode) {
	HRESULT hr;
	if (mode == 1) {
		DWORD handle = 0;
		hr = this->CreatePixelShader(&handle, data);
		if (hr >= 0) {
			this->handle = handle;
		}
	} else if (mode == 2) {
		HANDLE file = CreateFile((LPCSTR)data, 0x80000000, 0, NULL, 3, 0x80, NULL);
		if (file != INVALID_HANDLE_VALUE) {
			DWORD size = GetFileSize(file, NULL);
			void * mem = GlobalAlloc(0x40, size);
			if (mem != NULL) {
				ReadBytes(file, mem, size);
				DWORD handle = 0;
				hr = this->CreatePixelShader(&handle, (DWORD *)mem);
				if (hr >= 0) {
					this->handle = handle;
				}
				GlobalFree(mem);
			} else {
				hr = 0x8007000E;
			}
			FlushFileBuffers(file);
			CloseHandle(file);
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

// Address: 0x001539B0
// Status: matching
// CMGameGL slot 0xE0: creates a pixel shader object (LoadPixelShader takes the data and the mode),
// when the device has pixel shaders (+0x90). Returns S_FALSE instead of S_OK when +0x90
// was cleared meanwhile.
HRESULT __stdcall CMGameGL::CreatePixelShader(DWORD * data, int mode, CPixelShader * * out) {
	if (this->pixelShadersSupported != 0) {
		CPixelShader * shader = new CPixelShader;
		HRESULT hr;
		if (shader != NULL) {
			hr = shader->QueryInterface((IID *)&g_iidPixelShader, (void * *)&shader);
			if (hr >= 0) {
				hr = shader->LoadPixelShader(data, mode);
				if (hr >= 0) {
					*out = shader;
					return this->pixelShadersSupported == 0;
				}
			}
			if (shader != NULL) {
				delete shader;
			}
			*out = NULL;
			return hr;
		}
		*out = NULL;
		return 0x8007000E;
	}
	return 0x80004001;
}

extern float g_someMin;
extern float g_someMax;
// Address: 0x0022E6B8
D3DMATRIX g_projectionBuffer = {
	1.0f, 0.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 1.0f, 1.0f,
	0.0f, 0.0f, 1.0f, 0.0f
};

// The device state of MGameGL and the view volume are this object's .bss: it holds the static below,
// so it runs to GraphicsInitialize's statics, and it starts on 32 with the shader scratch.
// Address: 0x00264C20
float g_shaderProduct[16] = { 0 };
// Address: 0x00264C60
__declspec(align(32)) float g_shaderConstants[16] = { 0 };
// Address: 0x00264CA0
SceneLighting g_sceneLighting = { { (D3DLIGHTTYPE)0 } };
// Address: 0x00264D48
D3DMATERIAL8 * g_material = 0;
// Address: 0x00264D4C
MaterialSlot * g_materialSlots = 0;
// Address: 0x00264D50
UINT g_materialSlotCount = 0;
// Address: 0x00264D54
D3DVECTOR4 g_diffuseVertexData = { 0 };
// Address: 0x00264D64
BOOL g_reverseCull = 0;
// Address: 0x00264D68
char g_buf[256] = { 0 };
// Address: 0x00264E68
D3DGAMMARAMP * g_gammaRamp = 0;
// Address: 0x00264E6C
LightSlot * * g_pointLightList = 0;
// Address: 0x00264E70
LightSlot * g_lightTable = 0;
// Address: 0x00264E74
UINT g_lightTableCount = 0;
// Address: 0x00264E78
float g_viewVolume[4][2] = { 0 };

// The world matrix pointer of the view volume: a static of this object (setSomeGlobals stores it
// after g_someMin, which the compiler only does when it knows nothing else can alias it).
// Address: 0x00264E98
static float * * g_worldMatrixPtr = {0};

// Address: 0x00264EA0
__declspec(align(32)) D3DVECTOR4 g_viewSphere = { 0 };
// Address: 0x00264EC0
__declspec(align(32)) D3DVECTOR4 g_viewPoint = { 0 };
// Address: 0x00264ED0
D3DVIEWPORT8 g_viewport = { 0 };
// Address: 0x00264EE8
float g_someHomogeneousScalingFactorX = 0;
// Address: 0x00264EEC
float g_viewportCentreX = 0;
// Address: 0x00264EF0
float g_someHomogeneousScalingFactorY = 0;
// Address: 0x00264EF4
float g_viewportCentreY = 0;
// Address: 0x00264EF8
D3DMATRIX g_projectionMatrix = { 0 };
// Address: 0x00264F38
BYTE g_volumeFormatSupported[22] = { 0 };
// Address: 0x00264F50
BYTE g_textureFormatSupported[22] = { 0 };
// Address: 0x00264F68
D3DTexture * * g_someTextureArray = 0;
// Address: 0x00264F6C
D3DSurface * * g_someStencilArray = 0;
// Address: 0x00264F70
UINT g_lenOfSomeTextureArray = 0;
// Address: 0x00264F78
TiledSurface g_tiles[8] = { 0 };

// Address: 0x00153A90
// Status: matching
// Sets up the view volume for the visibility tests (ClassifySphere, IsPointInView): for each side the
// secant of its half angle and its slope, from the field of view (fieldOfView), the tangent and the
// viewport; and the clip distances.
void CMGameGL::setSomeGlobals() {
	int half = this->fieldOfView >> 1;
	g_viewVolume[1][0] = 1.0f / Cos(half);
	g_viewVolume[1][1] = -this->halfFovTangent;
	g_viewVolume[2][0] = 1.0f / Cos(half);
	g_viewVolume[2][1] = this->halfFovTangent;
	float height = (float)(int)(g_viewport.Height >> 1) * this->pixelAspect;
	int angle = ATan(height, this->focalLength);
	g_viewVolume[0][0] = 1.0f / Cos(angle);
	g_viewVolume[0][1] = height * this->halfFovTangent / (int)(g_viewport.Width >> 1);
	g_viewVolume[3][0] = 1.0f / Cos(angle);
	g_viewVolume[3][1] = -g_viewVolume[0][1];
	g_worldMatrixPtr = this->m_lplpMMatrixCurrentMatrix;
	g_someMin = this->nearZ;
	g_someMax = this->farZ;
}

// Address: 0x00153B70
// Status: matching
// Hand written SSE (asm, no frame): is the sphere (x, y, z, radius, in view space) inside the four
// sides of the view volume? 0 outside, else 1, or 2 when it reaches in front of the near plane.
UINT __fastcall ClassifySphere(D3DVECTOR4 * sphere) {
	float x = sphere->x, y = sphere->y, z = sphere->z, r = sphere->w;
	if (x > 0.0f) {
		if (!(x - r * g_viewVolume[2][0] < z * g_viewVolume[2][1])) return 0;
	} else {
		if (!(x + r * g_viewVolume[1][0] > z * g_viewVolume[1][1])) return 0;
	}
	if (y < 0.0f) {
		if (!(y + r * g_viewVolume[3][0] > z * g_viewVolume[3][1])) return 0;
	} else {
		if (!(y - r * g_viewVolume[0][0] < z * g_viewVolume[0][1])) return 0;
	}
	return z - r < g_someMin ? 2 : 1;
}

// Address: 0x00153C50
// Status: matching
// Slot 0x9C: the visibility of a sphere given in view space (0 when it is not between the clip
// distances).
UINT __stdcall CMGameGL::SphereVisibility(D3DVECTOR4 * sphere) {
	if (sphere->z + sphere->w <= g_someMin || sphere->z - sphere->w >= g_someMax) {
		return 0;
	}
	return ClassifySphere(sphere);
}

// Address: 0x00153CA0
// Status: matching
// Slot 0xA4: the same for a sphere in world space (transformed into g_viewSphere first).
UINT __stdcall CMGameGL::WorldSphereVisibility(D3DVECTOR4 * sphere) {
	TransformVertex(&g_viewSphere.x, &sphere->x);
	g_viewSphere.w = sphere->w;
	if (g_viewSphere.z + sphere->w <= g_someMin || g_viewSphere.z - sphere->w >= g_someMax) {
		return 0;
	}
	return ClassifySphere(&g_viewSphere);
}

// Address: 0x00153D00
// Status: matching
// Hand written SSE (asm, no frame): is the point (in view space) inside the four sides of the view
// volume?
UINT __fastcall IsPointInView(D3DVECTOR4 * point) {
	float x = point->x, y = point->y, z = point->z;
	if (x > 0.0f) {
		if (!(x < z * g_viewVolume[2][1])) return 0;
	} else {
		if (!(x > z * g_viewVolume[1][1])) return 0;
	}
	if (y < 0.0f) {
		if (!(y > z * g_viewVolume[3][1])) return 0;
	} else {
		if (!(y < z * g_viewVolume[0][1])) return 0;
	}
	return 1;
}

// Address: 0x00153DB0
// Status: matching
// Slot 0x98: the visibility of a point given in view space.
UINT __stdcall CMGameGL::PointVisibility(D3DVECTOR4 * point) {
	if (point->z <= g_someMin || point->z >= g_someMax) {
		return 0;
	}
	return IsPointInView(point);
}

// Address: 0x00153DF0
// Status: matching
// Slot 0xA0: the same for a point in world space (transformed into g_viewPoint first).
UINT __stdcall CMGameGL::WorldPointVisibility(D3DVECTOR4 * point) {
	TransformVertex(&g_viewPoint.x, &point->x);
	if (g_viewPoint.z <= g_someMin || g_viewPoint.z >= g_someMax) {
		return 0;
	}
	return IsPointInView(&g_viewPoint);
}

// Address: 0x00153E30
// Status: matching
// Slot 0x78: sets the viewport (the whole render target when region is NULL) and recomputes the
// projection through slot 0x7C.
HRESULT __stdcall CMGameGL::setViewport(D3DRECT * region) {
	if (region != NULL) {
		g_viewport.X = region->x1;
		g_viewport.Y = region->y1;
		g_viewport.Width = region->x2 - region->x1;
		g_viewport.Height = region->y2 - region->y1;
	} else {
		g_viewport.X = 0;
		g_viewport.Y = 0;
		g_viewport.Width = this->viewportCorners.right - this->viewportCorners.left;
		g_viewport.Height = this->viewportCorners.bottom - this->viewportCorners.top;
	}
	g_currentShader_MAYBE = 0;
	D3DDevice_SetViewport(&g_viewport);
	return this->SetProjection(this->fieldOfView, this->nearZ, this->farZ);
}

// Address: 0x00153EC0
// Status: matching
// Fills in the projection matrix from the aspect of the viewport, the tangent of the half field of
// view and the depth range, keeps a copy and hands it to the device.
HRESULT CMGameGL::UpdateProjection() {
	float q = this->depthScale * this->halfFovTangent;
	g_projectionBuffer._22 = (float)g_viewport.Width / ((float)g_viewport.Height * this->pixelAspect);
	g_projectionBuffer._33 = q;
	g_projectionBuffer._34 = this->halfFovTangent;
	g_projectionBuffer._43 = this->depthBias - q * this->nearZ;
	mCopy(&g_projectionMatrix, &g_projectionBuffer);
	D3DDevice_SetTransform(D3DTS_PROJECTION, &g_projectionBuffer);
	return 0;
}

// Address: 0x00153FE0
// Status: matching
// Slot 0x7C: sets the field of view (angle) and the depth range and recomputes the scaling of the
// projected coordinates, the view volume and the projection matrix.
HRESULT __stdcall CMGameGL::SetProjection(int angle, float nearZ, float farZ) {
	this->nearZ = nearZ;
	this->fieldOfView = angle;
	this->farZ = farZ;
	float tangent = Tan(angle >> 1);
	this->halfFovTangent = tangent;
	this->depthScale = farZ / (farZ - nearZ);
	this->inverseFarZ = 1.0f / farZ;
	this->focalLength = (float)(g_viewport.Width >> 1) / tangent;
	g_someHomogeneousScalingFactorX = this->focalLength;
	g_viewportCentreX = (float)(int)((g_viewport.Width >> 1) + g_viewport.X);
	g_someHomogeneousScalingFactorY = -(this->pixelAspect * this->focalLength);
	g_viewportCentreY = (float)(int)((g_viewport.Height >> 1) + g_viewport.Y);
	this->setSomeGlobals();
	return this->UpdateProjection();
}

// Address: 0x001540A0
// Status: matching
// Slot 0x80: sets the viewport and the projection in one go.
HRESULT __stdcall CMGameGL::SetViewDesc(ViewDesc * desc) {
	HRESULT hr = this->setViewport(&desc->region);
	if (hr >= 0) {
		hr = this->SetProjection(desc->angle, desc->nearZ, desc->farZ);
	}
	return hr;
}

// Address: 0x001540D0
// Status: matching
// Slot 0x84
HRESULT __stdcall CMGameGL::SetDepthBias(float value) {
	this->depthBias = value;
	return this->UpdateProjection();
}

// Address: 0x001540F0
// Status: matching
// Slot 0x88: the depth of the projection for a view distance.
float __stdcall CMGameGL::ProjectDepth(float z) {
	return (z - this->nearZ) * (this->depthScale / z);
}

// Address: 0x00154110
// Status: matching
// Slot 0x8C
float __stdcall CMGameGL::ProjectRhw(float x) {
	return 1.0f / (x * this->halfFovTangent);
}

// Address: 0x00154130
// Status: matching
// Slot 0x90 (hand written SSE): projects a point in view space to the screen.
void __stdcall CMGameGL::projectHomogeneous(float * out, D3DVECTOR * v) {
	float rz = RcpSS(v->z);
	out[0] = v->x * rz * g_someHomogeneousScalingFactorX + g_viewportCentreX;
	out[1] = v->y * rz * g_someHomogeneousScalingFactorY + g_viewportCentreY;
}

// Address: 0x00154180
// Status: matching
// Slot 0x94 (hand written SSE): the inverse: a screen position and a depth to view space.
void __stdcall CMGameGL::UnprojectHomogeneous(float * out, float * position, float size) {
	float x = (position[0] - g_viewportCentreX) * size * RcpSS(g_someHomogeneousScalingFactorX);
	float y = (position[1] - g_viewportCentreY) * size * RcpSS(g_someHomogeneousScalingFactorY);
	out[0] = x;
	out[1] = y;
	out[2] = size;
}

// Address: 0x001541E0
// Status: matching
// Sets the default viewport (the size given at 0x08 and 0x0C of the creation parameters) and the
// default projection (field of view 0x4000, depth 0.5 to 500).
void CMGameGL::SetDefaultViewport(MGLCLASS * params) {
	g_viewport.X = 0;
	g_viewport.Y = 0;
	g_viewport.Width = params->width;
	g_viewport.Height = params->height;
	g_viewport.MinZ = 0.0f;
	g_viewport.MaxZ = 1.0f;
	this->depthBias = 0.0f;
	this->pixelAspect = 1.0f;
	D3DDevice_SetViewport(&g_viewport);
	this->SetProjection(0x4000, 0.5f, 500.0f);
}

// Address: 0x00154250
// Status: matching
// Transposes the matrix in place. Hand written (asm, no frame) like the SSE helpers around it:
// the compiled swaps (DWORD and float temporaries, both orders) load or store in another order.
void __fastcall transpose(D3DMATRIX * mat) {
	float * m = &mat->_11;
	for (int r = 0; r < 4; r++) {
		for (int c = r + 1; c < 4; c++) {
			float t = m[r * 4 + c];
			m[r * 4 + c] = m[c * 4 + r];
			m[c * 4 + r] = t;
		}
	}
}

// Address: 0x001542A0
// Status: matching
// Slot 0x68: reads a transform of the device (the projection from the copy kept here), transposed
// on request.
UINT __stdcall CMGameGL::getTransform(UINT type, D3DMATRIX * out, BOOL transposed) {
	if (type != 1) {
		D3DDevice_GetTransform((D3DTRANSFORMSTATETYPE)type, out);
	} else {
		mCopy(out, &g_projectionMatrix);
	}
	if (transposed) {
		transpose(out);
	}
	return 0;
}
