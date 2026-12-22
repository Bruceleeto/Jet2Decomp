/* JSRF Decompilation: MUSASHI/MGameGL.hpp
Declarations for MGameGL.cpp: MUSASHI's graphics object CMGameGL, a COM style interface
over the Direct3D 8 device (QueryInterface/AddRef/Release first, then about 120 slots), and
the helper objects of the same translation unit: the vertex/index buffer classes (vtables
0x001E10E8, 0x001E1150, 0x001E11B8), the vertex shader (0x001E1220), the bitmap font
CMGameGLFont (0x001E1248) and the gamma ramp object GraphicsCOMChild (0x001E1270). The surface
objects (0x001E1290-0x001E12D8) are defined in MGameGL.cpp ahead of their methods, where the
compiler builds their in-class constructors and so puts their vtables out behind GraphicsCOMChild's.

The methods are __stdcall members: the object is the first stack argument, as in COM. Every
class declares its methods virtual in slot order, so the compiler emits its vtable. The slots of CMGameGL and of the buffer classes that live in
the next object (GraphicsInitialize) are members there; CMGameGL.hpp declares the same CMGameGL vtable
as a function pointer table for the callers in JSRF, which do not include this header.
*/

#ifndef MGAMEGL_HPP
#define MGAMEGL_HPP

#include <string.h>
#include <stdlib.h>
#include <xtl.h>
#include <xgraphics.h>
#include <stddef.h>
#include "MMatrix.hpp"
#include "MeshDescription.hpp"
#include "Renderer.hpp"

// What CMGameGL::SetViewDesc (slot 0x80) takes: the viewport and the projection
struct ViewDesc {
	D3DRECT region;     // 0x00
	int     angle;      // 0x10, the field of view
	float   nearZ;      // 0x14
	float   farZ;       // 0x18
};

// The material slots of the device: 0x50 bytes each, the D3DMATERIAL8 and a flag that tells that
// the slot is in use.
struct MaterialSlot {
	D3DMATERIAL8 material;
	DWORD        inUse;
	DWORD        pad_0x48[2];
};

// The explicit colour and alpha operations of a stage, which CMGameGL::setTextureOps takes in
// place of a preset number.
struct TextureOpSetting {
	DWORD colorArg1;
	DWORD colorArg2;
	DWORD colorOp;
	DWORD alphaArg1;
	DWORD alphaArg2;
	DWORD alphaOp;
};

// One entry of the table of depth buffers that are tiled: the surface, its size (width and
// height), its format and how many users it has.
struct TiledSurface {
	D3DSurface * surface;
	UINT         size;
	UINT         format;
	UINT         refCount;
};

// A texture description (the argument of the texture loader, slot 0x38): the pixel data, the
// dimensions, the format (low bits) with flags in the upper bits, and the level count.
struct TextureDesc {
	void * data;      // 0x00 the pixel data to read from (or the file handle)
	union {
		struct {
			WORD width;   // 0x04
			WORD height;  // 0x06, or the depth of a volume texture
		};
		DWORD dimensions; // 0x04, both (the font stores them in one go)
	};
	DWORD  flags;     // 0x08 bits 0-3 the format, 0x400 levels given, 0x8000 volume, 0x800 render target, 0x1000 depth buffer, 0x1000000 and 0x2000000 where the data comes from, 0xF000000 the kind of texture
	UINT   levels;    // 0x0C
};

// The state of a copy into or out of the swizzled layout of a texture (0x0014EA40, UnswizzleTexels): the size, one
// mask per axis with the bits that axis takes in the swizzled address, and the current offset of
// each axis.
struct SwizzleCursor {
	UINT width;    // 0x00
	UINT height;   // 0x04
	UINT depth;    // 0x08
	UINT maskX;    // 0x0C
	UINT maskY;    // 0x10
	UINT maskZ;    // 0x14
	UINT curX;     // 0x18
	UINT curY;     // 0x1C
	UINT curZ;     // 0x20

	SwizzleCursor(UINT width, UINT height, UINT depth);   // 0x0014EA40, the constructor
};

// The light of the scene and the values derived from it, cleared as one block.
struct SceneLighting {
	D3DLIGHT8     light;            // 0x00
	D3DVECTOR4    direction;        // 0x68 the directions of the two lights (each a shader constant)
	D3DVECTOR4    halfVector_MAYBE; // 0x78
	D3DCOLORVALUE diffuse;          // 0x88
	D3DVECTOR4    ambient;          // 0x98
};

// [.bss] device state of the graphics object (0x0014CDB0 clears it)
extern BYTE           g_textureFormatSupported[22];       // which texture formats the device supports (16 used)
extern int            g_swizzleFormatPairs[7][2];     // [.data] format conversion pairs
extern D3DTexture * * g_someTextureArray;     // 0x00264F68
extern D3DSurface * * g_someStencilArray;     // 0x00264F6C
extern UINT           g_lenOfSomeTextureArray; // 0x00264F70
extern TiledSurface   g_tiles[8];        // 0x00264F78
extern MaterialSlot * g_materialSlots;           // the material slots; g_material points into them
extern UINT           g_materialSlotCount;           // their number
extern D3DCAPS8       g_caps;
extern DWORD          g_device;
extern IDirect3D8 *      g_direct3D;
extern D3DCOLOR       g_clearColour;          // 0x00264C14
extern DWORD          g_selectedShader_MAYBE;           // the vertex shader handle set last (cleared by the shader calls)
extern DWORD          g_currentShader_MAYBE;           // its copy
extern SceneLighting  g_sceneLighting;             // 0x00264CA0
extern D3DMATERIAL8 * g_material;             // 0x00264D48
extern D3DVECTOR4     g_diffuseVertexData;    // 0x00264D54
extern BOOL           g_reverseCull;          // 0x00264D64
extern char           g_buf[256];             // 0x00264D68, the text of the font
extern D3DGAMMARAMP * g_gammaRamp;            // 0x00264E68
extern D3DVIEWPORT8   g_viewport;             // 0x00264ED0
extern float          g_someHomogeneousScalingFactorX;   // 0x00264EE8
extern float          g_viewportCentreX;                 // 0x00264EEC
extern float          g_someHomogeneousScalingFactorY;   // 0x00264EF0
extern float          g_viewportCentreY;                 // 0x00264EF4
extern D3DMATRIX      g_projectionMatrix;                // 0x00264EF8
extern float          g_someMin;              // 0x0022E6AC, [.data] of this object
extern float          g_someMax;              // 0x0022E6B0
extern D3DMATRIX      g_projectionBuffer;           // the projection matrix before it is copied out
// The view volume of setSomeGlobals: four (secant, slope) pairs at 0x00264E78 (one per side of the
// view, read by ClassifySphere and IsPointInView); the current world matrix pointer after them
// (g_worldMatrixPtr) is a static of DeviceLights.cpp
extern float          g_viewVolume[4][2];
extern __declspec(align(32)) D3DVECTOR4 g_viewSphere; // the sphere of WorldSphereVisibility in view space
extern __declspec(align(32)) D3DVECTOR4 g_viewPoint; // the point of WorldPointVisibility in view space

struct CMGameGL;
struct MGLCLASS;
struct MGLCaps;
struct CMGameGLFont;
struct TextureDesc;

#include "SGraphicsPerformanceCounters.hpp"

struct GraphicsCOMChild;
struct CVertexShader;
struct CSurface;
struct CDeviceLights;

#include "CMGameGL.hpp"

extern CMGameGL * g_gameGL;                            // the one instance

HRESULT __stdcall MGameGLCreate(CMGameGL * * out);

// Called through the ecx register by the code above
void __fastcall unsetTexture(CMGameGL * self);

// Vector helpers of the library
float      __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v);                       // 0x0014C800
void       __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);              // 0x0014C410
D3DVECTOR * __fastcall elementMul(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);   // 0x00186950
void       __fastcall ElementMulAdd(float * out, float * a, float * b, float * c);   // 0x00186990
void       __fastcall unpack3Scaled(D3DVECTOR * out, DWORD packed);         // 0x00156120
void       __fastcall unpack3(D3DVECTOR * out, UINT packed);                // 0x001869E0
void       __fastcall unpack4(D3DVECTOR4 * out, UINT packed);               // 0x00186A30
float      __cdecl FSat(float x, float min, float max);                   // 0x0014CCA0
int        __cdecl tint(float x);                                           // 0x0014C6A0
int        __fastcall clamp(int x, int min, int max);                       // 0x0014CC60

// Library functions
DWORD ReadBytes(HANDLE hFile, void * lpBuffer, DWORD nNumberOfBytesToRead);   // 0x00024340, reads from the file

#include "CVertexBuffer.hpp"

// Vtable 0x001E11B8: QueryInterface 0x0014D450, Release 0x0014D7A0. Wraps buffers in memory.
struct CWrappedBuffer : CBufferBase {
	CWrappedBuffer(CMGameGL * graphics) {
		if (graphics != NULL) {
			g_perfCounters = &graphics->perfCounters;
		}
	}
	~CWrappedBuffer() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x0014D450
	virtual ULONG   __stdcall Release();                                        // 0x0014D7A0
	HRESULT WrapBuffers(WrapDescription * desc);                                  // 0x0014D640
};

extern const IID g_iidVertexShader;      // the IID of CVertexShader
extern const IID g_iidWrappedBuffer;      // the IID of CWrappedBuffer
extern const IID g_iidVertexBuffer;      // the IID of CVertexBuffer

#include "CVertexShader.hpp"

#include "CMGameGLFont.hpp"

#include "GraphicsCOMChild.hpp"

void __cdecl setGammaRamp();                    // 0x001521B0

extern const IID g_iidBackBuffer;                 // the IIDs CSurface answers to
extern const IID g_iidTextureSurface;
extern const IID g_iidImageSurface;

// The light table of the device (0x00264E70, g_lightTableCount entries, allocated by the light
// object): the device light number of an entry is its position + 1.
struct LightSlot {
	BOOL      enabled;  // 0x00
	UINT      index;    // 0x04
	D3DLIGHT8 light;    // 0x08, Type 0 when the entry is free
};
extern LightSlot * * g_pointLightList;   // the enabled point lights (NULL terminated, after the table)
extern LightSlot *   g_lightTable;   // the table
extern UINT              g_lightTableCount;   // its length

// What SetLightFromDesc sets a light from (SetLightProperty takes the same layout without the flags)
struct LightDesc {
	DWORD     diffuse;    // 0x00, packed colours
	DWORD     specular;   // 0x04
	D3DVECTOR position;   // 0x08, or the direction
	float     range;      // 0x14
	float     attenuation; // Attenuation2 is ReciprocalEstimate(range * range * attenuation)
	DWORD     flags;      // 0x1C, 0x100 a directional light
};

// The light object: vtable 0x001E12F8, created by CMGameGL::CreateLights. Its methods work on
// the light table. The virtual methods are declared in slot order (the compiler emits the vtable).
struct CDeviceLights : CColourPacker {
	ULONG         refCount;     // 0x04

	CDeviceLights() : refCount(0) {}
	~CDeviceLights() {}
	// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
	void Delete_MAYBE() { delete this; } // never called; places the deleting destructor

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x00153300
	virtual ULONG   __stdcall AddRef();                                         // 0x001532F0
	virtual ULONG   __stdcall Release();                                        // 0x00153670
	virtual HRESULT __stdcall SetLightFromDesc(UINT index, LightDesc * desc, BOOL enable);   // 0x001533D0
	virtual HRESULT __stdcall FreeLights(int index);                          // 0x00152E30
	virtual HRESULT __stdcall SetLightProperty(UINT index, UINT what, DWORD data);  // 0x00153520
	virtual HRESULT __stdcall GetLightProperty(UINT index, UINT what, DWORD * out); // 0x00152E90
	virtual HRESULT __stdcall SetLightsEnabled(int index, BOOL enable);             // 0x001530F0
	virtual HRESULT __stdcall TransformLights(int index);                          // 0x00152FE0
	virtual int     __stdcall ListEnabledPointLights();                                   // 0x001531E0
	virtual int     __stdcall UpdateLightsForSphere(D3DVECTOR4 * sphere);                // 0x00153240
	virtual int     __stdcall EnableListedLights();                                   // 0x001532A0
	HRESULT __stdcall FreeLight(UINT index);                                 // 0x00152DE0
	void    __stdcall SetLightEnabled(UINT index, BOOL enable);                    // 0x00153080
	HRESULT __stdcall AllocLightTable(UINT count);                                 // 0x00153340
};

#include "CPixelShader.hpp"
#include "MMath.hpp"

extern const IID g_iidPixelShader;      // the IID of CPixelShader
extern const IID g_iidDeviceLights;      // the IID of CDeviceLights

float __cdecl ReciprocalEstimate(float x);                                    // 0x00186A90
void __fastcall TransformVertex(float * out, float * v);                // 0x001BAB20
float __fastcall Cos(int x);                                            // 0x0014C640
float __fastcall Tan(int x);                                            // 0x0014C660
int   __cdecl ATan(float x, float y);                                   // 0x0014C7D0
UINT  __fastcall ClassifySphere(D3DVECTOR4 * sphere);                     // 0x00153B70
UINT  __fastcall IsPointInView(D3DVECTOR4 * point);                      // 0x00153D00
void  __fastcall transpose(D3DMATRIX * mat);                            // 0x00154250

void * __cdecl AllocZeroedMemory(UINT size);                                                   // 0x00150EA0
HRESULT __stdcall UnswizzleTexels(SwizzleCursor * swizzler, BYTE * dest, BYTE * src, int bpp);   // 0x00152470

#endif
