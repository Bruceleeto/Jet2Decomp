/* MUSASHI/Renderer.cpp: the states that MUSASHI keeps for the renderer (Renderer.hpp). Not of the original. */
#include "Renderer.hpp"

DWORD g_renderStates[D3DRS_MAX];
DWORD g_stageStates[4][32];

void RenderDefaultStates() {
	RenderState(D3DRS_COLORWRITEENABLE, 0x01010101);
	RenderState(D3DRS_COLORVERTEX, TRUE);
	RenderState(D3DRS_LIGHTING, TRUE);
	RenderState(D3DRS_DIFFUSEMATERIALSOURCE, 1);
	RenderState(D3DRS_SPECULARMATERIALSOURCE, 2);
	RenderState(D3DRS_STENCILMASK, 0xFFFFFFFF);
	RenderState(D3DRS_STENCILWRITEMASK, 0xFFFFFFFF);
	for (DWORD stage = 0; stage < 4; stage++) {
		StageState(stage, D3DTSS_COLOROP, stage ? D3DTOP_DISABLE : D3DTOP_MODULATE);
		StageState(stage, D3DTSS_COLORARG0, D3DTA_CURRENT);
		StageState(stage, D3DTSS_COLORARG1, D3DTA_TEXTURE);
		StageState(stage, D3DTSS_COLORARG2, D3DTA_CURRENT);
		StageState(stage, D3DTSS_ALPHAOP, stage ? D3DTOP_DISABLE : D3DTOP_SELECTARG1);
		StageState(stage, D3DTSS_ALPHAARG0, D3DTA_CURRENT);
		StageState(stage, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
		StageState(stage, D3DTSS_ALPHAARG2, D3DTA_CURRENT);
		StageState(stage, D3DTSS_RESULTARG, D3DTA_CURRENT);
		StageState(stage, D3DTSS_TEXCOORDINDEX, stage);
	}
}
