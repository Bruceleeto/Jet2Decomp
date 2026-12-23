/* MUSASHI/Renderer.hpp: what MUSASHI asks of whatever draws. Not of the original, which called Direct3D here.
MUSASHI keeps the states and hands over vertices; a renderer (platform/null, platform/gl, platform/pvr) reads the states when something is
drawn. Values keep Direct3D's names and numbers (xtl.h), as the game passes them itself. */

#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <xtl.h>

// ---- states: MUSASHI writes them, a renderer reads them at each draw ----

extern DWORD g_renderStates[D3DRS_MAX];
extern DWORD g_stageStates[4][32];

inline void RenderState(DWORD state, DWORD value) { g_renderStates[state] = value; }
inline void StageState(DWORD stage, DWORD state, DWORD value) { g_stageStates[stage][state] = value; }

void RenderDefaultStates();   // as Direct3D left them: MUSASHI does not set all of them

// ---- the frame ----

void RenderStart(UINT width, UINT height);
void RenderSwap(DWORD flags);                                        // 0 a whole swap; 2 shows the picture and 4 ends the frame, one after the other
void RenderClear(DWORD flags, D3DCOLOR colour, float z, DWORD stencil);
void RenderSetTarget(D3DTexture * texture);                          // NULL: the screen
void RenderSetViewport(const D3DVIEWPORT8 * viewport);

// ---- what the next draw uses ----

void RenderSetTexture(DWORD stage, D3DTexture * texture);
D3DTexture * RenderGetTexture(DWORD stage);
void RenderTextureChanged(D3DTexture * texture);                     // its memory is written; on any thread
void RenderTextureFreed(D3DTexture * texture);

// A texture that tools/convert.py made for the PowerVR (its description, then its data); NULL from the other renderers, whose
// files have none
struct TextureDesc;
enum { TEXTURE_CONVERTED = 0x200000 };                               // in the description's flags
D3DTexture * RenderConverted(const TextureDesc * desc);

void RenderSetTransform(DWORD type, const D3DMATRIX * matrix);
void RenderGetTransform(DWORD type, D3DMATRIX * matrix);
void RenderSetMaterial(const D3DMATERIAL8 * material);
HRESULT RenderSetLight(DWORD index, const D3DLIGHT8 * light);
HRESULT RenderEnableLight(DWORD index, BOOL enable);

// A vertex format, or a program made here (its handle is odd, a format even)
void RenderSetVertexShader(DWORD formatOrProgram);
DWORD RenderCreateVertexProgram(const DWORD * declaration, const DWORD * code);
void RenderDeleteVertexProgram(DWORD program);
void RenderSetVertexConstants(int first, const void * data, UINT count);   // from -96

// A pixel program, 0 for the stage states
void RenderSetPixelProgram(DWORD program);
DWORD RenderCreatePixelProgram(const D3DPIXELSHADERDEF * definition);
void RenderDeletePixelProgram(DWORD program);
void RenderSetPixelConstants(DWORD first, const void * data, UINT count);

// Smaller vertices for a mesh that is only drawn (platform/draw/pack.cpp). The size of a vertex format's packed, 0 to keep
// them as they are; those written to memory of that size; and back again, which returns a vertex's bytes (NULL: does only that)
UINT RenderPackedSize(const void * vertices, UINT count, DWORD format);
void RenderPack(const void * vertices, UINT count, DWORD format, void * out);
UINT RenderUnpack(const void * packed, UINT first, UINT count, void * vertices);
// The same for the indices of packed vertices: the size (out NULL: only that), 0 to keep them; and back again
UINT RenderPackIndices(const WORD * indices, UINT count, bool strip, const void * packed, void * out);
void RenderUnpackIndices(const void * packed, UINT first, UINT count, WORD * out);

// What can be seen of a stage from where (platform/draw/sight.cpp). A stage is told by its visuals: its list is opened with it
// and closed; each of its models is named before its meshes are made (stage NULL: no longer); and where the camera is
void RenderSightOpen(const void * stage, const char * path);
void RenderSightClose(const void * stage);
void RenderSightModel(const void * stage, UINT model);
void RenderSightFrom(const void * stage, const float * camera);

// ---- drawing ----

// count vertices, or as many indices (NULL: the vertices in order)
void RenderDraw(D3DPRIMITIVETYPE type, UINT count, const void * vertices, UINT stride, const WORD * indices);
void RenderSetStream(UINT stream, const void * vertices, UINT stride);   // stride 0: packed ones
void RenderDrawStream(D3DPRIMITIVETYPE type, UINT count, const WORD * indices);
void RenderDrawPacked(D3DPRIMITIVETYPE type, UINT count, const void * indices, UINT first);

#endif
