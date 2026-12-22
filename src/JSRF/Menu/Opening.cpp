/* JSRF Decompilation: JSRF/Menu/Opening.cpp
Object 0x0007E2F0-0x0007E824: Opening, the screen that shows
the start logos, and StartLogos, which makes it. Functions are in original
address order; the scalar deleting destructor 0x0007E7B0 is generated with the
vtable by the constructor.
*/

#include "Opening.hpp"
#include "../Event/ActSequence.hpp"
#include "CharacterGridMenu.hpp"   // MenuVertex
#include "../Event/CFadeManager.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
#include "../Input/PadHost.hpp"

int getSomeUnknownAllocated_0x6Field();
void activateCacheBuilder(UINT cacheCounter);
void deactivateCacheBuilder();
extern D3DCOLOR g_logoBgColours[6];
extern MenuVertex segaLogoBuf_ja[];
extern MenuVertex segaLogoBuf_en[];
extern MenuVertex smilebitLogoBuf[][4];
extern MenuVertex dolbyLogoBuf[][4];
extern MenuVertex * adxLogoBufs[];
extern MenuVertex * legalLogoBufs[];
extern BOOL g_lighting;
extern int g_texIndexPerStage[4];

// Address: 0x0007E6A0
// Status: matching
Opening::Opening(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CDrawBase(lpParent, ActID, ActFlag) {
	this->logoDisplayState = 0;
	this->logoSustainedFramecount = 0;
	this->skipAttempted = 0;
	this->cacheCounterSet = 0;
	this->language = g_Language.Get();
	this->adxLogoBufIndex = g_Language.GetId_MAYBE();
	this->creditsTexKey = (int)FileGet(eFILETYPE_LOGO, 0, 0, 0);
	this->legalTexKey = (int)FileGet(eFILETYPE_LOGO, 1, 0, 0);
	((CDrawFactory *)g_drawFactory)->createChild(1, 0, &this->quads);
	SetFadeStartColour(0xFF000000);
	SetFadeEndColour(0, 0.008333334f);
	g_pMGameGLInterface->setClearColour(g_logoBgColours[this->logoDisplayState / 3]);
	AllocFileLoader(NULL);
}

// Address: 0x0007E2F0
// Status: matching
Opening::~Opening() {
	CancelFileLoader();
	deactivateCacheBuilder();
	if (this->quads != NULL) {
		this->quads->Release();
	}
}

// Address: 0x0007E360
// Status: matching
void Opening::Exec0Default() {
	g_lpActMan->DrawChildren();
	if ((g_inputs[0].pressedButtonMask & 5) || (g_inputs[1].pressedButtonMask & 5) ||
		(g_inputs[2].pressedButtonMask & 5) || (g_inputs[3].pressedButtonMask & 5)) {
		this->skipAttempted = 1;
	}
	UINT logoDisplayState = this->logoDisplayState;
	switch (logoDisplayState) {
	case 0:
	case 3:
	case 6:
	case 9:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->logoSustainedFramecount = 0;
			this->logoDisplayState = this->logoDisplayState + 1;
		} else if (this->skipAttempted != 0) {
			this->skipAttempted = 0;
			this->logoSustainedFramecount = 0;
			this->logoDisplayState = this->logoDisplayState + 2;
			SetFadeEndColour(0xFF000000, 0.008333334f);
		}
		break;
	case 1:
	case 4:
	case 7:
	case 10:
		this->logoSustainedFramecount++;
		if (this->logoSustainedFramecount > 120) {
			this->logoDisplayState = logoDisplayState + 1;
			SetFadeEndColour(0xFF000000, 0.008333334f);
		} else if (this->skipAttempted != 0) {
			this->skipAttempted = 0;
			this->logoDisplayState = logoDisplayState + 1;
			SetFadeEndColour(0xFF000000, 0.008333334f);
		}
		break;
	case 2:
	case 5:
	case 8:
	case 11:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->logoDisplayState = this->logoDisplayState + 1;
			SetFadeEndColour(0, 0.008333334f);
		} else if (this->skipAttempted != 0) {
			this->skipAttempted = 0;
		}
		break;
	case 12:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->logoSustainedFramecount = 0;
			this->logoDisplayState = this->logoDisplayState + 1;
		}
		break;
	case 13:
		this->logoSustainedFramecount++;
		if (this->logoSustainedFramecount > 720) {
			this->logoDisplayState = 14;
			SetFadeEndColour(0xFF000000, 0.008333334f);
		} else if (this->logoSustainedFramecount > 420 && this->skipAttempted != 0) {
			this->logoDisplayState = 14;
			SetFadeEndColour(0xFF000000, 0.008333334f);
		}
		break;
	case 14:
		if (getSomeUnknownAllocated_0x6Field()) {
			this->logoDisplayState = 15;
		}
		break;
	case 15:
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
	}
	if (this->cacheCounterSet == 0 && IsFileLoaderNotAllocated()) {
		this->cacheCounterSet = 1;
		activateCacheBuilder(-1);
	}
}

// Address: 0x0007E550
// Status: matching
void Opening::DrawListDefault(unsigned phase) {
	int texKey = this->creditsTexKey;
	UINT logoIndex = this->logoDisplayState / 3;
	const void * logoBuf = legalLogoBufs[this->language];
	switch (logoIndex) {
	case 0:
		if (this->language == eLANGUAGE_JA) {
			logoBuf = segaLogoBuf_ja;
		} else {
			logoBuf = segaLogoBuf_en;
		}
		break;
	case 1:
		logoBuf = smilebitLogoBuf;
		break;
	case 2:
		logoBuf = adxLogoBufs[this->adxLogoBufIndex];
		break;
	case 3:
		logoBuf = dolbyLogoBuf;
		break;
	case 4:
		logoBuf = legalLogoBufs[this->language];
		texKey = this->legalTexKey;
	}
	g_pMGameGLInterface->setClearColour(g_logoBgColours[logoIndex]);
	g_pMGameGLInterface->clear(0xF0);
	this->quads->SetScale(2.0f, 1.0f);
	this->quads->AppendQuads(logoBuf, 1, 0);
	if (g_lighting) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_texIndexPerStage[0] != g_textureSlots.getTexIndex(texKey)) {
		g_texIndexPerStage[0] = g_textureSlots.getTexIndex(texKey);
		g_pMGameGLInterface->setTextureByIndex(0, g_textureSlots.getTexIndex(texKey));
	}
	this->quads->DrawQuads(1);
}

// Address: 0x0007E7B0
// Status: matching
// Opening::`scalar_deleting_destructor', generated here with the vtable by
// the constructor 0x0007E6A0.

// Slot 12: not in this object's code; folded into the identical body at
// 0x00011C80 (CActBase::DrawListFreezeCam)
inline void Opening::DrawListFreezeCam(unsigned) {
}

// Address: 0x0007E7D0
// Status: matching
void StartLogos(CActSequence * director) {
	new Opening(director, eACTID_LOGOS, (eACTFLAG)9);
}

// Address: 0x0020D498
D3DCOLOR g_logoBgColours[6] = {
	0xff000000, 0xffffffff, 0xff000000, 0x231f20, 0xff000000, 0
};

// Address: 0x0020D4B0
MenuVertex segaLogoBuf_ja[4] = {
	{ 160.0f, 163.0f, 0xFFFFFFFF, 0, 0.007827789f, 0.30332682f },
	{ 476.0f, 163.0f, 0xFFFFFFFF, 0, 0.62035227f, 0.30332682f },
	{ 160.0f, 318.0f, 0xFFFFFFFF, 0, 0.007827789f, 0.60665363f },
	{ 476.0f, 318.0f, 0xFFFFFFFF, 0, 0.62035227f, 0.60665363f }
};

// Address: 0x0020D510
MenuVertex segaLogoBuf_en[4] = {
	{ 160.0f, 165.0f, 0xFFFFFFFF, 0, 0.007827789f, 0.0058708414f },
	{ 478.0f, 165.0f, 0xFFFFFFFF, 0, 0.63013697f, 0.0058708414f },
	{ 160.0f, 311.0f, 0xFFFFFFFF, 0, 0.007827789f, 0.2935421f },
	{ 478.0f, 311.0f, 0xFFFFFFFF, 0, 0.63013697f, 0.2935421f }
};

// Address: 0x0020D570
MenuVertex smilebitLogoBuf[4][4] = {
	{
		{ 211.0f, 187.0f, 0xFFFFFFFF, 0, 0.8375734f, 0.0039138943f },
		{ 434.0f, 187.0f, 0xFFFFFFFF, 0, 0.8375734f, 0.43639922f },
		{ 211.0f, 290.0f, 0xFFFFFFFF, 0, 0.6379648f, 0.0039138943f },
		{ 434.0f, 290.0f, 0xFFFFFFFF, 0, 0.6379648f, 0.43639922f }
	},
	{
		{ 232.0f, 141.0f, 0xFFFFFFFF, 0, 0.0039138943f, 0.6144814f },
		{ 408.0f, 141.0f, 0xFFFFFFFF, 0, 0.3483366f, 0.6144814f },
		{ 232.0f, 337.0f, 0xFFFFFFFF, 0, 0.0039138943f, 0.99804306f },
		{ 408.0f, 337.0f, 0xFFFFFFFF, 0, 0.3483366f, 0.99804306f }
	},
	{
		{ 239.0f, 141.0f, 0xFFFFFFFF, 0, 0.35420743f, 0.6164383f },
		{ 401.0f, 141.0f, 0xFFFFFFFF, 0, 0.6712329f, 0.6164383f },
		{ 239.0f, 336.0f, 0xFFFFFFFF, 0, 0.35420743f, 0.99804306f },
		{ 401.0f, 336.0f, 0xFFFFFFFF, 0, 0.6712329f, 0.99804306f }
	},
	{
		{ 239.0f, 133.0f, 0xFFFFFFFF, 0, 0.67906064f, 0.58317024f },
		{ 401.0f, 133.0f, 0xFFFFFFFF, 0, 0.9960861f, 0.58317024f },
		{ 239.0f, 344.0f, 0xFFFFFFFF, 0, 0.67906064f, 0.9960861f },
		{ 401.0f, 344.0f, 0xFFFFFFFF, 0, 0.9960861f, 0.9960861f }
	}
};

// Address: 0x0020D6F0
MenuVertex dolbyLogoBuf[3][4] = {
	{
		{ 213.0f, 201.0f, 0xFFFFFFFF, 0, 0.99804306f, 0.0039138943f },
		{ 425.0f, 201.0f, 0xFFFFFFFF, 0, 0.99804306f, 0.4187867f },
		{ 213.0f, 277.0f, 0xFFFFFFFF, 0, 0.84931505f, 0.0039138943f },
		{ 425.0f, 277.0f, 0xFFFFFFFF, 0, 0.84931505f, 0.4187867f }
	},
	{
		{ 113.0f, 74.0f, 0xFFFFFFFF, 0, 0.0039138943f, 0.0039138943f },
		{ 545.0f, 74.0f, 0xFFFFFFFF, 0, 0.84931505f, 0.0039138943f },
		{ 113.0f, 404.0f, 0xFFFFFFFF, 0, 0.0039138943f, 0.6497065f },
		{ 545.0f, 404.0f, 0xFFFFFFFF, 0, 0.84931505f, 0.6497065f }
	},
	{
		{ 94.0f, 52.0f, 0xFFFFFFFF, 0, 0.0039138943f, 0.0039138943f },
		{ 537.0f, 52.0f, 0xFFFFFFFF, 0, 0.8708415f, 0.0039138943f },
		{ 94.0f, 411.0f, 0xFFFFFFFF, 0, 0.0039138943f, 0.7064579f },
		{ 537.0f, 411.0f, 0xFFFFFFFF, 0, 0.8708415f, 0.7064579f }
	}
};



extern MenuVertex smilebitLogoBuf[4][4];
// Address: 0x0020D810
MenuVertex * adxLogoBufs[3] = {
	smilebitLogoBuf[1],
	smilebitLogoBuf[2],
	smilebitLogoBuf[3]
};

extern MenuVertex dolbyLogoBuf[3][4];
// Address: 0x0020D81C
MenuVertex * legalLogoBufs[7] = {
	dolbyLogoBuf[1],
	dolbyLogoBuf[2],
	dolbyLogoBuf[2],
	dolbyLogoBuf[2],
	dolbyLogoBuf[2],
	dolbyLogoBuf[2],
	0
};
