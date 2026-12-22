/* JSRF Decompilation: JSRF/Event/ActSequence.cpp
CActSequence class managing the top-level game logic.
*/


#include "ActSequence.hpp"
#include "../Files/SaveData.hpp"
#include "../Sound/CTrtADXStreamManagerXbox.hpp"
#include "../Menu/CCharacterGrid.hpp"
#include "CFadeManager.hpp"
#include "../Mission/CProgress.hpp"
#include "../Menu/CVersusMenu.hpp"
#include "../Hud/CTextRenderer.hpp"
#include "../Graffiti/CGraffitiMenu.hpp"
#include "../Menu/CFullScreenView.hpp"
#include "../Files/CCacheBuilder.hpp"
#include "../Mission/CMission.hpp"
#include "../Actor/CSysPortalManager.hpp"
#include "../Files/Files.hpp"
#include "../Core/FRNG.hpp"
#include "../Menu/Opening.hpp"
#include "../Menu/RoboyMenuFull.hpp"
#include "../../MUSASHI/MMath.hpp"

// Array of methods forming state machine; m_NextMethod holds the index of
// the method to call in the exec phase
void (CActSequence::*fSequenceMethods[])() = {
	&CActSequence::Init,
	&CActSequence::LoadSprNorm,
	&CActSequence::WaitLoadSprNorm,
	&CActSequence::StartBuildCache,
	&CActSequence::WaitDestructAct0x1,
	&CActSequence::SwitchOnGlobal,
	&CActSequence::LoadLogos,
	&CActSequence::StartLogos,
	&CActSequence::WaitDestructLogos,
	&CActSequence::FreeLogos,
	&CActSequence::PrepareTitle,
	&CActSequence::SetNextMethod,
	&CActSequence::WaitEndTitle,
	&CActSequence::SwitchOnGlobal,
	&CActSequence::PrepareHandleTitleMenuSelection,
	&CActSequence::PrepareLoadGameMenu,
	&CActSequence::WaitEndLoadGameMenu,
	&CActSequence::LoadTags_MAYBE,
	&CActSequence::WaitLoadTags_MAYBE,
	&CActSequence::StartHandleTitleMenuSelection,
	&CActSequence::LoadFullRoboyMenu,
	&CActSequence::StartFullRoboyMenu,
	&CActSequence::WaitEndFullRoboyMenu,
	&CActSequence::ReturnFromFullRoboyMenu,
	&CActSequence::nop, // Guess these were dummied out
	&CActSequence::nop,
	&CActSequence::nop,
	&CActSequence::nop,
	&CActSequence::PrepareStoryOrVsMission,
	&CActSequence::NopStoryOrVsMission,
	&CActSequence::WaitEndStoryOrVsMission,
	&CActSequence::ReturnFromStoryOrVsMission,
	&CActSequence::PrepareTutorial,
	&CActSequence::NopTutorial,
	&CActSequence::WaitEndTutorial,
	&CActSequence::ReturnFromTutorial,
	&CActSequence::PrepareTestRun,
	&CActSequence::NopTestRun,
	&CActSequence::WaitEndTestRun,
	&CActSequence::ReturnFromTestRun,
	&CActSequence::PrepareUnused,
	&CActSequence::NopUnused,
	&CActSequence::WaitEndUnused,
	&CActSequence::ReturnFromUnused,
	&CActSequence::PrepareGraffitiMenu,
	&CActSequence::WaitLoadGraffitiMenu,
	&CActSequence::WaitEndGraffitiMenu,
	&CActSequence::ReturnFromGraffitiMenu,
	&CActSequence::NopStinger,
	&CActSequence::PrepareStinger,
	&CActSequence::WaitEndStinger,
	&CActSequence::ReturnFromStinger,
	&CActSequence::PrepareEnding,
	&CActSequence::WaitLoadEnding,
	&CActSequence::WaitEndEnding,
	&CActSequence::ReturnFromEnding,
	&CActSequence::PrepareVsMenu,
	&CActSequence::WaitLoadVsMenu,
	&CActSequence::WaitEndVsMenu,
	&CActSequence::ReturnFromVsMenu,
	&CActSequence::PrepareEndingSaveMenu,
	&CActSequence::StartEndingSaveMenu,
	&CActSequence::WaitEndEndingSaveMenu,
	&CActSequence::ReturnFromEndingSaveMenu
};

// Address: 0x0007BC10
// Status: matching
CActSequence::CActSequence(CActBase *lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {

	// seed the RNGs (also done in CActMan?)
	SeedRandom(0x416c);
	g_fRng.seed(0x416c);

	// start initialization sequence
	m_NextMethod = eSEQUENCE_Init;
}

// Address: 0x0007BC90
// Status: matching
CActSequence::~CActSequence() {
	g_ResourceManager.FreeAllResources();

	// free any loaded files
	if (FileCheck(eFILETYPE_PROGRESS, 0)) FileFree(eFILETYPE_PROGRESS, 0);
	if (FileCheck(eFILETYPE_MARKFONTORDEFAULT, 0)) FileFree(eFILETYPE_MARKFONTORDEFAULT, 0);
	if (FileCheck(eFILETYPE_SPRNORM, 0)) FileFree(eFILETYPE_SPRNORM, 0);
	if (FileCheck(eFILETYPE_LOGO, 0)) FileFree(eFILETYPE_LOGO, 0);
	if (FileCheck(eFILETYPE_GARAGE, 0)) FileFree(eFILETYPE_GARAGE, 0);
	if (FileCheck(eFILETYPE_GARAGE, 1)) FileFree(eFILETYPE_GARAGE, 1);
	if (FileCheck(eFILETYPE_MARK, 0)) FileFree(eFILETYPE_MARK, 0);
	if (FileCheck(eFILETYPE_ENDING, 0)) FileFree(eFILETYPE_ENDING, 0);
}

// Address: 0x0007BDD0
// Status: matching
void CActSequence::Exec0Default() {
	// Call queued state machine method
	if (this->m_NextMethod < sizeof fSequenceMethods / sizeof *fSequenceMethods)
		(this->*fSequenceMethods[this->m_NextMethod])();

	// Increment save time for certain states
	switch (this->m_NextMethod) {
		case eSEQUENCE_LoadFullRoboyMenu:
		case eSEQUENCE_StartFullRoboyMenu:
		case eSEQUENCE_WaitEndFullRoboyMenu:
		case eSEQUENCE_ReturnFromFullRoboyMenu:
		case eSEQUENCE_nop0x18:
		case eSEQUENCE_nop0x19:
		case eSEQUENCE_nop0x1a:
		case eSEQUENCE_nop0x1b:
		case eSEQUENCE_PrepareStoryOrVsMission:
		case eSEQUENCE_NopStoryOrVsMission:
		case eSEQUENCE_WaitEndStoryOrVsMission:
		case eSEQUENCE_ReturnFromStoryOrVsMission:
		case eSEQUENCE_PrepareTutorial:
		case eSEQUENCE_NopTutorial:
		case eSEQUENCE_WaitEndTutorial:
		case eSEQUENCE_ReturnFromTutorial:
		case eSEQUENCE_PrepareTestRun:
		case eSEQUENCE_NopTestRun:
		case eSEQUENCE_WaitEndTestRun:
		case eSEQUENCE_ReturnFromTestRun:
		case eSEQUENCE_PrepareGraffitiMenu:
		case eSEQUENCE_WaitLoadGraffitiMenu:
		case eSEQUENCE_WaitEndGraffitiMenu:
		case eSEQUENCE_ReturnFromGraffitiMenu:
			g_SaveData.IncreasePlaytime();
	}
}

// Eliminated by link time code generation (aliased with 0x0007BDD0)
void CActSequence::Exec0Event() {
	this->Exec0Default();
}

// Address: 0x0007BE30
// Status: matching
void CActSequence::Init() {
	// create CFullScreenView as our child if it doesn't exist yet
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_FULLSCREENVIEW);
	if (!lpAct) {
		new CFullScreenView(this, eACTID_FULLSCREENVIEW,
			(eACTFLAG)(eACTFLAG_NODRAWPHASE2 | eACTFLAG_SKIPDRAWINGSOMETHING | eACTFLAG_CAMERA));
	}

	// load progress files if it isn't loaded yet
	if (!FileCheck(eFILETYPE_PROGRESS, 0) && !IsReadPending()) {
		FileQueue(eFILETYPE_PROGRESS, 0);
	}

	// create CProgress as our child if it doesn't exist yet
	if (FileCheck(eFILETYPE_PROGRESS, 0) && !g_lpProgress) {
		g_lpProgress = new CProgress(this, eACTID_LOADINGSCREEN,
			(eACTFLAG)(eACTFLAG_NODRAWPHASE2 | eACTFLAG_SKIPDRAWINGSOMETHING | eACTFLAG_CAMERA));
	}

	// load fonts if they aren't loaded yet
	if (!FileCheck(eFILETYPE_MARKFONTORDEFAULT, 0) && !IsReadPending()) {
		FileQueue(eFILETYPE_MARKFONTORDEFAULT, 0);
	}

	// when fonts are loaded, create CTextRenderer as a child of CFullScreenView, and check save integrity.
	if (FileCheck(eFILETYPE_MARKFONTORDEFAULT, 0)) {
		// create the text renderer
		if (!g_lpActMan->GetAction(eACTID_TEXTRENDERER)) {
			new CTextRenderer(g_lpActMan->GetAction(eACTID_FULLSCREENVIEW), eACTID_TEXTRENDERER, (eACTFLAG)0x100);
		}

		// check save integrity
		// if there is a save error, go to LoadSprNorm which will check for and show a save error message
		// if there isn't a save error, start the cache builder.
		m_NextMethod = CheckSaveIntegrity() ? eSEQUENCE_StartBuildCache : eSEQUENCE_LoadSprNorm;
	}
}

// Address: 0x0007BFD0
// Status: matching
void CActSequence::LoadSprNorm() {
	if (FileCheck(eFILETYPE_SPRNORM, 0) == 0) {
		if (IsReadPending() == 0) {
			FileQueue(eFILETYPE_SPRNORM, 0);
		}
	}

	if (FileCheck(eFILETYPE_SPRNORM, 0) != 0) {
		ShowSaveLoadErr();
		m_NextMethod = eSEQUENCE_WaitLoadSprNorm;
	}
}

// Address: 0x0007C020
// Status: matching
void CActSequence::WaitLoadSprNorm() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MESSAGEBOX);
	if (!lpAct) {
		FileFree(eFILETYPE_SPRNORM, 0);
		m_NextMethod = eSEQUENCE_StartBuildCache;
	}
}

// Address: 0x0007C050
// Status: matching
void CActSequence::StartBuildCache() {
	StartBuildCacheIfNeeded(this);
	m_NextMethod = eSEQUENCE_LoadLogos;
}

// Address: 0x0007C070
// Status: matching
void CActSequence::WaitDestructAct0x1() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_STARTUP_MAYBE);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_SwitchOnGlobal0x5;
	}
}

// Address: 0x0007C090
// Status: matching
void CActSequence::LoadLogos() {
	g_lpActMan->SetLogosStarted(FALSE);
	if (FileCheck(eFILETYPE_LOGO, 0) == 0) {
		if (IsReadPending()) {
			return;
		}

		FileQueue(eFILETYPE_LOGO, 0);
	}

	m_NextMethod = eSEQUENCE_StartLogos;
}

// Address: 0x0007C0D0
// Status: matching
void CActSequence::StartLogos() {
	if (FileCheck(eFILETYPE_LOGO, 0)) {
		::StartLogos(this);
		g_lpActMan->SetLogosStarted(TRUE);
		m_NextMethod = eSEQUENCE_WaitDestructLogos;
	}
}

// Address: 0x0007C110
// Status: matching
void CActSequence::WaitDestructLogos() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_LOGOS);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_FreeLogos;
		g_lpProgress->Show(FALSE, FALSE);
	}
}

// Address: 0x0007C140
// Status: matching
void CActSequence::FreeLogos() {
	FileFree(eFILETYPE_LOGO, 1);
	m_NextMethod = eSEQUENCE_PrepareTitle;
}

// Address: 0x0007C160
// Status: matching
void CActSequence::PrepareTitle() {
	g_lpActMan->SetGlobal((eGLOBAL)8, 0);
	g_lpActMan->SetGlobal((eGLOBAL)0xb, 1);
	g_lpActMan->SetGlobal((eGLOBAL)9, 0);
	g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);
	resetSomeGlobals();

	// add new CMissionManager object as our child
	new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	m_NextMethod = eSEQUENCE_SetNextMethod;

	g_SaveData.Reset();
	g_SaveData.ResetSelectedTags();
	FadeOutMusic(0x3c);
}

// Address: 0x0007C230
// Status: matching
void CActSequence::SetNextMethod() {
	m_NextMethod = eSEQUENCE_WaitEndTitle;
	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_LoadLogos);
}

// Address: 0x0007C250
// Status: matching
void CActSequence::WaitEndTitle() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_SwitchOnGlobal0xd;
	}
}

// Address: 0x0007C270
// Status: matching
void CActSequence::SwitchOnGlobal() {
	m_NextMethod = (eSEQUENCE)g_lpActMan->GetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD);
}

// Address: 0x0007C290
// Status: matching
void CActSequence::PrepareHandleTitleMenuSelection() {
	eTITLEMENUSELECTION sel = (eTITLEMENUSELECTION)g_lpActMan->GetGlobal(eGLOBAL_TITLEMENUSELECTION);
	if (g_lpActMan->GetGlobal(eGLOBAL_FREEMARK)) {
		g_ResourceManager.FreeAllResources();
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
	}

	for (UINT i = 0; i < 4; i++) {
		g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_P1 + i), 0xffffffff);
	}

	resetSomeGlobals();
	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareStoryOrVsMission);
	g_lpActMan->SetGlobal(eGLOBAL_SOMECHARID, 0xffffffff);
	g_lpActMan->SetGlobal((eGLOBAL)0xb, 0); // TODO: add to eGLOBAL

	switch (sel) {
		case eTITLEMENUSELECTION_NEWGAME:
			// clear save data
			g_SaveData.Reset();
			g_SaveData.IncreaseChapter();

			g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, 1);
			g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 1);

			for (UINT i = 0; i < 4; i++) {
				g_lpActMan->SetGlobal((eGLOBAL)(eGLOBAL_CHARID_P1 + i), 0xffffffff);
			}

			g_lpActMan->SetGlobal(eGLOBAL_CHARID_P1, 6);
			m_NextMethod = eSEQUENCE_LoadTags_MAYBE;
			break;

		case eTITLEMENUSELECTION_VSMENU:
			if (!g_XboxSaveManager.SaveDataExists(NULL)) {
				m_NextMethod = eSEQUENCE_LoadTags_MAYBE;
				break;
			}

		case eTITLEMENUSELECTION_LOADGAME:
			if (FileCheck(eFILETYPE_SPRNORM, 0)) {
				m_NextMethod = eSEQUENCE_PrepareLoadGameMenu;
				return;
			}

			if (!IsReadPending()) {
				FileQueue(eFILETYPE_SPRNORM, 0);
				m_NextMethod = eSEQUENCE_PrepareLoadGameMenu;
				g_lpProgress->Show(TRUE, FALSE);
			}

			break;
	}
}

// Address: 0x0007C410
// Status: matching
void CActSequence::PrepareLoadGameMenu() {
	if (FileCheck(eFILETYPE_SPRNORM, 0)) {
		CreateSaveMenu(1, NULL);
		m_NextMethod = eSEQUENCE_WaitEndLoadGameMenu;
		g_lpProgress->Hide();
	}
}

// Address: 0x0007C450
// Status: matching
void CActSequence::WaitEndLoadGameMenu() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (!lpAct) {
		if (!g_lpActMan->GetGlobal((eGLOBAL)0x1b1)) {
			if (g_lpActMan->GetGlobal(eGLOBAL_TITLEMENUSELECTION) == eTITLEMENUSELECTION_LOADGAME) {
				m_NextMethod = eSEQUENCE_PrepareTitle;
				g_lpProgress->Show(FALSE, TRUE);
				return;
			}
		}

		m_NextMethod = eSEQUENCE_LoadTags_MAYBE;
	}
}

// Address: 0x0007C4B0
// Status: matching
void CActSequence::LoadTags_MAYBE() {
	eTITLEMENUSELECTION sel = (eTITLEMENUSELECTION)g_lpActMan->GetGlobal(eGLOBAL_TITLEMENUSELECTION);
	UINT ids[3] = { 0, 1, 3 };

	if (FileQueue(eFILETYPE_MARKPRESSORTEX, ids[sel])) {
		m_NextMethod = eSEQUENCE_WaitLoadTags_MAYBE;
		g_lpProgress->Show(FALSE, TRUE);
	}
}

// Address: 0x0007C510
// Status: matching
void CActSequence::WaitLoadTags_MAYBE() {
	eTITLEMENUSELECTION sel = (eTITLEMENUSELECTION)g_lpActMan->GetGlobal(eGLOBAL_TITLEMENUSELECTION);
	UINT ids[3] = { 0, 1, 3 };

	if (FileCheck(eFILETYPE_MARKPRESSORTEX, ids[sel])) {
		m_NextMethod = eSEQUENCE_StartHandleTitleMenuSelection;
	}
}

// Address: 0x0007C560
// Status: matching
void CActSequence::StartHandleTitleMenuSelection() {
	eTITLEMENUSELECTION sel = (eTITLEMENUSELECTION)g_lpActMan->GetGlobal(eGLOBAL_TITLEMENUSELECTION);
	switch (sel) {
		case eTITLEMENUSELECTION_NEWGAME:
			resetSomeGlobals();
			m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
			break;

		case eTITLEMENUSELECTION_LOADGAME:
			resetSomeGlobals();
			g_lpActMan->SetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34, g_SaveData.GetReturnMissionNo());
			g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_SaveData.GetReturnChapterNo());
			g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 97); // Character select after loading game
			g_lpActMan->SetGlobal(eGLOBAL_SPAWNPOSINDEX_BASE, g_SaveData.GetSpawnPosIndex());
			m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
			break;

		case eTITLEMENUSELECTION_VSMENU:
			m_NextMethod = eSEQUENCE_PrepareVsMenu;
			break;
	}
}

// Address: 0x0007C600
// Status: matching
void CActSequence::LoadFullRoboyMenu() {
	DWORD idx = g_lpActMan->GetGlobal(eGLOBAL_GARAGEINDEX_MAYBE) - 1;
	if (idx != 0) {
		if (g_lpActMan->GetGlobal((eGLOBAL)0x1a7) == 0) {
			if (!FileCheck(eFILETYPE_GARAGE, 0) && !IsReadPending()) {
				FileQueue(eFILETYPE_GARAGE, 0);
				SetFadeEndColour(0, 1/60.f);
				g_lpProgress->Show(FALSE, TRUE);
			}

			if (FileCheck(eFILETYPE_GARAGE, 0)) {
				FileQueue(eFILETYPE_SPRNORM, 0);
				m_NextMethod = eSEQUENCE_StartFullRoboyMenu;
				SetFadeEndColour(0, 1/60.f);
			}

			return;
		}

		else {
			m_NextMethod = eSEQUENCE_PrepareGraffitiMenu;

			g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_LoadFullRoboyMenu);
			g_lpActMan->SetGlobal((eGLOBAL)0x1a7, 0);
			return;
		}
	}

	if (!FileCheck(eFILETYPE_GARAGE, 1) && !IsReadPending()) {
		FileQueue(eFILETYPE_GARAGE, 1);
		m_NextMethod = eSEQUENCE_StartFullRoboyMenu;

		SetFadeEndColour(0, 1/60.f);
		g_lpProgress->Show(FALSE, TRUE);
	}
}

// Address: 0x0007C720
// Status: matching
void CActSequence::StartFullRoboyMenu() {
	if (g_lpActMan->GetGlobal(eGLOBAL_GARAGEINDEX_MAYBE) - 1) {
		if (!FileCheck(eFILETYPE_SPRNORM, 0)) return;
		CreateFullRoboyMenu(this, 1);
	}

	else {
		if (!FileCheck(eFILETYPE_GARAGE, 1)) return;
		new CCharacterGrid(this, eACTID_ROBOYMENUFULL, eACTFLAG_CAMERA, 1);
	}

	m_NextMethod = eSEQUENCE_WaitEndFullRoboyMenu;
	g_lpProgress->Hide();
}

// Address: 0x0007C7E0
// Status: matching
void CActSequence::WaitEndFullRoboyMenu() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_ROBOYMENUFULL);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromFullRoboyMenu;
	}
}

// Address: 0x0007C800
// Status: matching
void CActSequence::ReturnFromFullRoboyMenu() {
	FileFree(eFILETYPE_GARAGE, g_lpActMan->GetGlobal(eGLOBAL_GARAGEINDEX_MAYBE));
	switch (g_lpActMan->GetGlobal(eGLOBAL_GARAGEINDEX_MAYBE)) {
		case 0:
			FileFree(eFILETYPE_SPRNORM, 0);
			g_lpActMan->setCoveredPauseNextFrame(FALSE);

			switch (g_lpActMan->GetGlobal((eGLOBAL)0x1a3)) {
				case 0:
					switch (g_lpActMan->GetGlobal((eGLOBAL)0x1a4)) {
						case 1:
							// Character select
							resetSomeGlobals();
							g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareStoryOrVsMission);
							g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 95);
							g_lpActMan->SetGlobal((eGLOBAL)0x1a4, 0);

							m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
							return;

						case 3:
							// Graffiti menu
							m_NextMethod = eSEQUENCE_PrepareGraffitiMenu;
							g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_LoadFullRoboyMenu);
							g_lpProgress->Show(FALSE, TRUE);
							return;

						default:
							break;
					}

					resetSomeGlobals();
					g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareStoryOrVsMission);
					g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 0);
					m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
					break;

				case 3:
					// Tutorial
					g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareTutorial);
					m_NextMethod = eSEQUENCE_PrepareTutorial;
					return;

				case 8:
				case 9:
				case 10:
				case 11:
					// The four test run types?
					g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareTestRun);
					m_NextMethod = eSEQUENCE_PrepareTestRun;
					return;

				case 2:
					// Also character select?  Unsure how to trigger this path
					resetSomeGlobals();
					g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareStoryOrVsMission);
					g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 95);
					m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
					return;

				default:
					m_NextMethod = eSEQUENCE_Init;
					return;
			}

			break;

		case 1:
			if (g_lpActMan->GetGlobal((eGLOBAL)0x1ab) == 1) {
				g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareTitle);
				g_lpProgress->Show(FALSE, TRUE);
				m_NextMethod = eSEQUENCE_PrepareTitle;
				return;
			}

			resetSomeGlobals();
			g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareStoryOrVsMission);
			m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
			return;

		default:
			return;
	}
}

// Address: 0x0007C9E0
// Status: matching
void CActSequence::PrepareStoryOrVsMission() {
	g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);
	g_lpActMan->SetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2, eSEQUENCE_Init);

	// add new CMissionManager object as our child
	new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	m_NextMethod = eSEQUENCE_NopStoryOrVsMission;
}

// Address: 0x0007CA60
// Status: matching
void CActSequence::NopStoryOrVsMission() {
	m_NextMethod = eSEQUENCE_WaitEndStoryOrVsMission;
}

// Address: 0x0007CA70
// Status: matching
void CActSequence::WaitEndStoryOrVsMission() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromStoryOrVsMission;
	}
}

// Address: 0x0007CA90
// Status: matching
void CActSequence::ReturnFromStoryOrVsMission() {
	if (g_lpActMan->GetGlobal(eGLOBAL_FREEMARK)) {
		g_ResourceManager.FreeAllResources();
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
	}

	m_NextMethod = (eSEQUENCE)g_lpActMan->GetGlobal(eGLOBAL_NEXTDIRECTORSWITCHERFUNC2);
}

// Address: 0x0007CAE0
// Status: matching
void CActSequence::PrepareTutorial() {
	g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);

	// back up our current state
	g_SaveData.SaveDataBackup();
	m_dwChapterBackup = g_lpActMan->GetGlobal(eGLOBAL_CHAPTER);

	// set chapter/mission for tutorial
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDCHAPTER));
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34));

	// prepare to start tutorial
	g_SaveData.SaveDataResetTutorial();
	resetSomeGlobals();

	// add new CMissionManager object as our child
	new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	m_NextMethod = eSEQUENCE_NopTutorial;
}

// Address: 0x0007CBB0
// Status: matching
void CActSequence::NopTutorial() {
	m_NextMethod = eSEQUENCE_WaitEndTutorial;
}

// Address: 0x0007CBC0
// Status: matching
void CActSequence::WaitEndTutorial() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromTutorial;
	}
}

// Address: 0x0007CBE0
// Status: matching
void CActSequence::ReturnFromTutorial() {
	if (g_lpActMan->GetGlobal(eGLOBAL_FREEMARK)) {
		g_ResourceManager.FreeAllResources();
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
	}

	g_SaveData.SaveDataRestoreTutorial();
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, m_dwChapterBackup);
	m_NextMethod = eSEQUENCE_LoadFullRoboyMenu;
}

// Address: 0x0007CC40
// Status: matching
void CActSequence::PrepareTestRun() {
	g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);

	// back up our current state
	m_dwChapterBackup = g_lpActMan->GetGlobal(eGLOBAL_CHAPTER);
	g_SaveData.SaveDataBackup();

	// set chapter/mission for test run
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDCHAPTER));
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34));

	// prepare to start test run
	g_SaveData.SaveDataResetTestRun();
	resetSomeGlobals();

	// add new CMissionManager object as our child
	new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	m_NextMethod = eSEQUENCE_NopTestRun;
}

// Address: 0x0007CD10
// Status: matching
void CActSequence::NopTestRun() {
	m_NextMethod = eSEQUENCE_WaitEndTestRun;
}

// Address: 0x0007CD20
// Status: matching
void CActSequence::WaitEndTestRun() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromTestRun;
	}
}

// Address: 0x0007CD40
// Status: matching
void CActSequence::ReturnFromTestRun() {
	if (g_lpActMan->GetGlobal(eGLOBAL_FREEMARK)) {
		g_ResourceManager.FreeAllResources();
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
	}

	g_SaveData.SaveDataRestoreTestRun();
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, m_dwChapterBackup);
	m_NextMethod = eSEQUENCE_LoadFullRoboyMenu;
}

// Address: 0x0007CDA0
// Status: matching
void CActSequence::PrepareUnused() {
	g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);

	// back up our current state
	m_dwChapterBackup = g_lpActMan->GetGlobal(eGLOBAL_CHAPTER);
	g_SaveData.SaveDataBackup();

	// set chapter/mission for whatever this was
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDCHAPTER));
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, g_lpActMan->GetGlobal(eGLOBAL_MENUSELECTEDMISSIONDIGITS34));

	// prepare to start whatever this was
	g_SaveData.SaveDataResetUnused();
	resetSomeGlobals();

	// add new CMissionManager object as our child
	new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	m_NextMethod = eSEQUENCE_NopUnused;
}

// Address: 0x0007CE70
// Status: matching
void CActSequence::NopUnused() {
	m_NextMethod = eSEQUENCE_WaitEndUnused;
}

// Address: 0x0007CE80
// Status: matching
void CActSequence::WaitEndUnused() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromUnused;
	}
}

// Address: 0x0007CEA0
// Status: matching
void CActSequence::ReturnFromUnused() {
	if (g_lpActMan->GetGlobal(eGLOBAL_FREEMARK)) {
		g_ResourceManager.FreeAllResources();
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
	}

	g_SaveData.SaveDataRestoreUnused();
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, m_dwChapterBackup);
	m_NextMethod = eSEQUENCE_LoadFullRoboyMenu;
}

// Address: 0x0007CF00
// Status: matching
void CActSequence::PrepareGraffitiMenu() {
	if (!FileCheck(eFILETYPE_MARK, 0) && !IsReadPending()) {
		new CGraffitiMenu(this, eACTID_GRAFFITIMENU, (eACTFLAG)0x300);

		FileQueue(eFILETYPE_MARK, 0);
		m_NextMethod = eSEQUENCE_WaitLoadGraffitiMenu;
		
		SetFadeEndColour(0, 1/60.f);
		g_lpProgress->Show(FALSE, TRUE);
	}
}

// Address: 0x0007CFB0
// Status: matching
void CActSequence::WaitLoadGraffitiMenu() {
	if (FileCheck(eFILETYPE_MARK, 0)) {
		m_NextMethod = eSEQUENCE_WaitEndGraffitiMenu;
		g_lpProgress->Hide();
	}
}

// Address: 0x0007CFE0
// Status: matching
void CActSequence::WaitEndGraffitiMenu() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromGraffitiMenu;
	}
}

// Address: 0x0007D000
// Status: matching
void CActSequence::ReturnFromGraffitiMenu() {
	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_LoadFullRoboyMenu);
	g_lpActMan->SetGlobal((eGLOBAL)0x1a7, 0); // TODO: add to eGLOBAL
	m_NextMethod = eSEQUENCE_LoadFullRoboyMenu;
}

// Eliminated by link time code generation (aliased with 0x0007BDD0)
void CActSequence::Exec0CoveredPause() {
	this->Exec0Default();
}

// Address: 0x0007D030
// Status: matching
void CActSequence::PrepareVsMenu() {
	if (!FileCheck(eFILETYPE_GARAGE, 0) && !IsReadPending()) {
		FileQueue(eFILETYPE_GARAGE, 1);
		m_NextMethod = eSEQUENCE_WaitLoadVsMenu;

		SetFadeEndColour(0, 1/60.f);
		g_lpProgress->Show(FALSE, TRUE);
	}
}

// Address: 0x0007D080
// Status: matching
void CActSequence::WaitLoadVsMenu() {
	if (FileCheck(eFILETYPE_GARAGE, 1)) {
		m_NextMethod = eSEQUENCE_WaitEndVsMenu;

		new CVersusMenu(this, eACTID_VSMENU_MAYBE, (eACTFLAG)0x200);
		g_lpProgress->Hide();
	}
}

// Address: 0x0007D100
// Status: matching
void CActSequence::WaitEndVsMenu() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_VSMENU_MAYBE);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromVsMenu;
	}
}

// Eliminated by link time code generation (aliased with 0x0007BDD0)
void CActSequence::Exec0FreezeCam() {
	this->Exec0Default();
}

// Address: 0x0007D120
// Status: matching
void CActSequence::ReturnFromVsMenu() {
	FileFree(eFILETYPE_GARAGE, 1);
	FileFree(eFILETYPE_SPRNORM, 0);
	if (g_lpActMan->GetGlobal((eGLOBAL)0x1bb) == 0) {
		resetSomeGlobals();
		g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareStoryOrVsMission);
		m_NextMethod = eSEQUENCE_PrepareStoryOrVsMission;
		return;
	}

	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareTitle);
	m_NextMethod = eSEQUENCE_PrepareTitle;

	SetFadeEndColour(0, 1/60.f);
	g_lpProgress->Show(FALSE, TRUE);
}

// Address: 0x0007D1A0
// Status: matching
void CActSequence::PrepareEndingSaveMenu() {
	if (FileCheck(eFILETYPE_SPRNORM, 0)) {
		m_NextMethod = eSEQUENCE_StartEndingSaveMenu;
		SetFadeEndColour(0, 1/60.f);
		return;
	}

	if (!IsReadPending())  {
		FileQueue(eFILETYPE_SPRNORM, 0);
		m_NextMethod = eSEQUENCE_StartEndingSaveMenu;

		SetFadeEndColour(0, 1/60.f);
		g_lpProgress->Show(FALSE, TRUE);
	}
}

// Address: 0x0007D210
// Status: matching
void CActSequence::StartEndingSaveMenu() {
	if (FileCheck(eFILETYPE_SPRNORM, 0)) {
		m_NextMethod = eSEQUENCE_WaitEndEndingSaveMenu;

		// Set current location for save to Garage
		g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 0);
		g_SaveData.SetReturnMissionNo(0);
		g_SaveData.SetSpawnPosIndex(0);

		CreateSaveMenu(0, NULL);
		g_lpProgress->Hide();
	}
}

// Address: 0x0007D270
// Status: matching
void CActSequence::WaitEndEndingSaveMenu() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_SAVEMENU);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromEndingSaveMenu;
	}
}

// Address: 0x0007D290
// Status: matching
void CActSequence::ReturnFromEndingSaveMenu() {
	FileFree(eFILETYPE_SPRNORM, 0);
	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_LoadLogos);

	m_NextMethod = eSEQUENCE_LoadLogos;
	SetFadeEndColour(0, 1/60.f);
}

// Address: 0x0007D2D0
// Status: matching
void CActSequence::PrepareEnding() {
	if (!FileCheck(eFILETYPE_ENDING, 0) && !IsReadPending()) {
		FileQueue(eFILETYPE_ENDING, 0);
		m_NextMethod = eSEQUENCE_WaitLoadEnding;

		SetFadeEndColour(0, 1/60.f);
		g_lpProgress->Show(FALSE, TRUE);
	}
}

// Address: 0x0007D320
// Status: matching
void CActSequence::WaitLoadEnding() {
	if (FileCheck(eFILETYPE_ENDING, 1)) {
		m_NextMethod = eSEQUENCE_WaitEndEnding;
		g_lpActMan->SetGlobal(eGLOBAL_ISENDING, 1);
		g_lpActMan->SetGlobal((eGLOBAL)8, 0);
		g_lpActMan->SetGlobal((eGLOBAL)0xb, 1);
		g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);

		resetSomeGlobals();
		new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	}
}

// Eliminated by link time code generation (aliased with 0x0007BDD0)
void CActSequence::Exec0UncoveredPause() {
	this->Exec0Default();
}

// Address: 0x0007D3D0
// Status: matching
void CActSequence::WaitEndEnding() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromEnding;
	}
}

// Address: 0x0007D3F0
// Status: matching
void CActSequence::ReturnFromEnding() {
	FileFree(eFILETYPE_ENDING, 0);
	if (g_lpActMan->GetGlobal(eGLOBAL_FREEMARK)) {
		g_ResourceManager.FreeAllResources();
		FileFree(eFILETYPE_MARKPRESSORTEX, 0);
		FileFree(eFILETYPE_MARKDEFAULT, 0);
	}

	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_NopStinger);
	m_NextMethod = eSEQUENCE_NopStinger;
}

// Address: 0x0007D450
// Status: matching
void CActSequence::NopStinger() {
	m_NextMethod = eSEQUENCE_PrepareStinger;
}

// Address: 0x0007D460
// Status: matching
void CActSequence::PrepareStinger() {
	m_NextMethod = eSEQUENCE_WaitEndStinger;
	g_lpActMan->SetGlobal(eGLOBAL_CHAPTER, 9);
	g_lpActMan->SetGlobal(eGLOBAL_MISSIONDIGITS34, 96);
	g_lpActMan->SetGlobal((eGLOBAL)0xb, 0);
	g_lpActMan->SetGlobal(eGLOBAL_FREEMARK, 1);

	resetSomeGlobals();
	new CMissionManager(this, eACTID_MISSIONMANAGER, eACTFLAG_NONE);
	SetFadeEndColour(0, 1/60.f);
}

// Address: 0x0007D520
// Status: matching
void CActSequence::WaitEndStinger() {
	CActBase* lpAct = g_lpActMan->GetAction(eACTID_MISSIONMANAGER);
	if (!lpAct) {
		m_NextMethod = eSEQUENCE_ReturnFromStinger;
	}
}

// Address: 0x0007D540
// Status: matching
void CActSequence::ReturnFromStinger() {
	g_lpActMan->SetGlobal(eGLOBAL_ISENDING, 0);

	// only proceed if the headers are signed properly
	if (g_XboxSaveManager.CheckHeadersSigned(NULL)) {
		g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_PrepareEndingSaveMenu);
		m_NextMethod = eSEQUENCE_PrepareEndingSaveMenu;
		SetFadeEndColour(0, 1/60.f);
		return;
	}

	g_lpActMan->SetGlobal(eGLOBAL_NEXTSEQUENCEMETHOD, eSEQUENCE_LoadLogos);
	m_NextMethod = eSEQUENCE_LoadLogos;
	SetFadeEndColour(0, 1/60.f);
}

// Eliminated by link time code generation (aliased with 0x00011C90)
void CActSequence::nop() {
}

// Address: 0x0007D5B0
// Status: matching
// CActSequence::`scalar_deleting_destructor', generated with the vtable.

// For JSRF_START (platform/linux/start.cpp): the step the sequence is at, and the save data as PrepareTitle leaves it
extern "C" int * SequenceStep(CActBase * sequence) {
	return (int *)&((CActSequence *)sequence)->m_NextMethod;
}
extern "C" void NewGameSave() {
	g_SaveData.Reset();
	g_SaveData.ResetSelectedTags();
}
