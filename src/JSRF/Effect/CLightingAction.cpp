/* JSRF Decompilation: JSRF/Effect/CLightingAction.cpp
Object 0x0003E420-0x0003E68F: the lighting action
CLightingAction (vtable 0x001CA4C8).

The constants 0x001F8B9C and 0x001F8BAC, used by SetLightVectors, follow the data
of CTextRenderer, and the vtable 0x001CA4C8 follows 0x001CA490 and its
constants (0x001CA4B4-0x001CA4C3: 0.6, 0.4, 1/256 and 1/16, used by
CGizaProgress_MAYBE::DrawPartsByMaterial).
*/

#include "../Mission/CGizaProgress_MAYBE.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../CMusashi.hpp"
#include "../../MUSASHI/MMath.hpp"

void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a);
void * __stdcall AllocAligned16(UINT size);
extern const DWORD g_materialTextureOps[];
extern const DWORD g_materialBlendFactors[][2];
extern const DWORD g_materialAnimPeriods[];
extern DWORD g_bigLayouts[2];
extern BOOL g_fogEnable;
extern UINT g_objectCount;
extern DWORD g_textureOps[4];

extern D3DVECTOR4 g_lightAxisX;

extern D3DVECTOR4 g_lightAxisDown;

// Address: 0x0003E5F0
// Status: matching
CLightingAction::CLightingAction(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	this->lightDirectionRaw.x = -0.4163f;
	this->lightDirectionRaw.y = -0.7199f;
	this->lightDirectionRaw.z = -0.6334f;
	this->setColour(0xFFFFFF);
}

// Address: 0x0003E640
// Status: matching
// CLightingAction::`scalar_deleting_destructor', generated with the
// vtable of the constructor 0x0003E5F0; the destructor body is at 0x0003E420.

// Address: 0x0003E420
// Status: matching
CLightingAction::~CLightingAction() {
}

// Address: 0x0003E660
// Status: matching
// Draw pass 0: turns the light direction into the camera's frame, hands it
// to the device and rebuilds the MUSASHI light vectors.
void CLightingAction::DrawListDefault(unsigned phase) {
	TransformNormal(&this->lightDirectionTransformed.x, &this->lightDirectionRaw.x);
	g_pMGameGLInterface->setLightDirection(&this->lightDirectionTransformed);
	this->SetLightVectors();
}

// Address: 0x0003E430
// Status: matching
// Symbol: ?setColour@CLightingAction@@QAEXK@Z
// The link folds the menu cursor's state setter (CGridCursor, the same store at 0x44) into this body.
void CLightingAction::setColour(D3DCOLOR col) {
	this->colour = col;
}

// Address: 0x0003E440
// Status: matching
void CLightingAction::setAmbientColour(D3DCOLOR col) {
	this->ambientColour = col;
}

// Address: 0x0003E450
// Status: matching
// Builds the rotation that turns the light direction (0x4C) onto the axes,
// and applies it to the two MUSASHI light vectors (the same steps as
// LightStack::RotateLightVectors at 0x00046770, with the direction of this
// action).
void CLightingAction::SetLightVectors() {
	int angleXY;
	int angleXZ;
	int angleYZ;
	D3DVECTOR4 lightDirectionTransformed;
	D3DVECTOR * lightDirectionRaw;
	PushIdentityMatrix();
	lightDirectionRaw = &this->lightDirectionRaw;
	if (this->lightDirectionRaw.y != 0.0f) {
		angleXY = -ATan(lightDirectionRaw->x, this->lightDirectionRaw.y);
	} else if (lightDirectionRaw->x > 0.0f) {
		angleXY = -0x4000;
	} else if (lightDirectionRaw->x < 0.0f) {
		angleXY = 0x4000;
	} else {
		angleXY = 0;
	}
	RotateZ(-angleXY);
	TransformNormal(&lightDirectionTransformed.x, &lightDirectionRaw->x);
	if (lightDirectionTransformed.z != 0.0f) {
		angleXZ = ATan(lightDirectionTransformed.x, lightDirectionTransformed.z);
	} else if (lightDirectionTransformed.x > 0.0f) {
		angleXZ = 0x4000;
	} else if (lightDirectionTransformed.x < 0.0f) {
		angleXZ = -0x4000;
	} else {
		angleXZ = 0;
	}
	RotateY(-angleXZ);
	TransformNormal(&lightDirectionTransformed.x, &lightDirectionTransformed.x);
	if (lightDirectionTransformed.z != 0.0f) {
		angleYZ = ATan(lightDirectionTransformed.y, FAbs(lightDirectionTransformed.z));
	} else if (lightDirectionTransformed.y > 0.0f) {
		angleYZ = 0x4000;
	} else if (lightDirectionTransformed.y < 0.0f) {
		angleYZ = -0x4000;
	} else {
		angleYZ = 0;
	}
	PopMatrix();
	PushMatrix();
	RotateZ(angleXY);
	RotateY(angleXZ);
	RotateX(angleYZ);
	TransformNormal(&g_lpMusashi->billboardAxisA_MAYBE.x, &g_lightAxisX.x);
	TransformNormal(&g_lpMusashi->billboardAxisB_MAYBE.x, &g_lightAxisDown.x);
	PopMatrix();
}

// Address: 0x001F8B9C
// Light directions turned onto the MUSASHI light vectors by
// CLightingAction::SetLightVectors
D3DVECTOR4 g_lightAxisX = { 1.0f, 0.0f, 0.0f, 0.0f };

// Address: 0x001F8BAC
D3DVECTOR4 g_lightAxisDown = { 0.0f, -1.0f, 0.0f, 0.0f };

extern DWORD g_bigLayouts[2];

