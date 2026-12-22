/* JSRF Decompilation: JSRF/Event/ActSequence.hpp
CActSequence class managing the top-level game logic.
*/

#ifndef ACTSEQUENCE_HPP
#define ACTSEQUENCE_HPP

#include "Action.hpp"
#include <xtl.h>

// Numeric IDs for methods in CActSequence::fSequenceMethods
enum eSEQUENCE : int {
	eSEQUENCE_Init,
	eSEQUENCE_LoadSprNorm,
	eSEQUENCE_WaitLoadSprNorm,
	eSEQUENCE_StartBuildCache,
	eSEQUENCE_WaitDestructAct0x1,
	eSEQUENCE_SwitchOnGlobal0x5,
	eSEQUENCE_LoadLogos,
	eSEQUENCE_StartLogos,
	eSEQUENCE_WaitDestructLogos,
	eSEQUENCE_FreeLogos,
	eSEQUENCE_PrepareTitle,
	eSEQUENCE_SetNextMethod,
	eSEQUENCE_WaitEndTitle,
	eSEQUENCE_SwitchOnGlobal0xd,
	eSEQUENCE_PrepareHandleTitleMenuSelection,
	eSEQUENCE_PrepareLoadGameMenu,
	eSEQUENCE_WaitEndLoadGameMenu,
	eSEQUENCE_LoadTags_MAYBE,
	eSEQUENCE_WaitLoadTags_MAYBE,
	eSEQUENCE_StartHandleTitleMenuSelection,
	eSEQUENCE_LoadFullRoboyMenu,
	eSEQUENCE_StartFullRoboyMenu,
	eSEQUENCE_WaitEndFullRoboyMenu,
	eSEQUENCE_ReturnFromFullRoboyMenu,
	eSEQUENCE_nop0x18, // Guess these were dummied out
	eSEQUENCE_nop0x19,
	eSEQUENCE_nop0x1a,
	eSEQUENCE_nop0x1b,
	eSEQUENCE_PrepareStoryOrVsMission,
	eSEQUENCE_NopStoryOrVsMission,
	eSEQUENCE_WaitEndStoryOrVsMission,
	eSEQUENCE_ReturnFromStoryOrVsMission,
	eSEQUENCE_PrepareTutorial,
	eSEQUENCE_NopTutorial,
	eSEQUENCE_WaitEndTutorial,
	eSEQUENCE_ReturnFromTutorial,
	eSEQUENCE_PrepareTestRun,
	eSEQUENCE_NopTestRun,
	eSEQUENCE_WaitEndTestRun,
	eSEQUENCE_ReturnFromTestRun,
	eSEQUENCE_PrepareUnused,
	eSEQUENCE_NopUnused,
	eSEQUENCE_WaitEndUnused,
	eSEQUENCE_ReturnFromUnused,
	eSEQUENCE_PrepareGraffitiMenu,
	eSEQUENCE_WaitLoadGraffitiMenu,
	eSEQUENCE_WaitEndGraffitiMenu,
	eSEQUENCE_ReturnFromGraffitiMenu,
	eSEQUENCE_NopStinger,
	eSEQUENCE_PrepareStinger,
	eSEQUENCE_WaitEndStinger,
	eSEQUENCE_ReturnFromStinger,
	eSEQUENCE_PrepareEnding,
	eSEQUENCE_WaitLoadEnding,
	eSEQUENCE_WaitEndEnding,
	eSEQUENCE_ReturnFromEnding,
	eSEQUENCE_PrepareVsMenu,
	eSEQUENCE_WaitLoadVsMenu,
	eSEQUENCE_WaitEndVsMenu,
	eSEQUENCE_ReturnFromVsMenu,
	eSEQUENCE_PrepareEndingSaveMenu,
	eSEQUENCE_StartEndingSaveMenu,
	eSEQUENCE_WaitEndEndingSaveMenu,
	eSEQUENCE_ReturnFromEndingSaveMenu
};

struct CActSequence : CActBase {
	DWORD m_dwChapterBackup; // Holds chapter to return to
	eSEQUENCE m_NextMethod;  // Next method to call in state machine

	CActSequence(CActBase *lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CActSequence();

	void Exec0Default();
	void Exec0Event();
	void Exec0CoveredPause();
	void Exec0FreezeCam();
	void Exec0UncoveredPause();

	void nop();

	// Methods forming state machine
	void Init();
	void LoadSprNorm();
	void WaitLoadSprNorm();
	void StartBuildCache();
	void WaitDestructAct0x1();
	void LoadLogos();
	void StartLogos();
	void WaitDestructLogos();
	void FreeLogos();
	void PrepareTitle();
	void SetNextMethod();
	void WaitEndTitle();
	void SwitchOnGlobal();
	void PrepareHandleTitleMenuSelection();
	void PrepareLoadGameMenu();
	void WaitEndLoadGameMenu();
	void LoadTags_MAYBE();
	void WaitLoadTags_MAYBE();
	void StartHandleTitleMenuSelection();
	void LoadFullRoboyMenu();
	void StartFullRoboyMenu();
	void WaitEndFullRoboyMenu();
	void ReturnFromFullRoboyMenu();
	void PrepareStoryOrVsMission();
	void NopStoryOrVsMission();
	void WaitEndStoryOrVsMission();
	void ReturnFromStoryOrVsMission();
	void PrepareTutorial();
	void NopTutorial();
	void WaitEndTutorial();
	void ReturnFromTutorial();
	void PrepareTestRun();
	void NopTestRun();
	void WaitEndTestRun();
	void ReturnFromTestRun();
	void PrepareUnused();
	void NopUnused();
	void WaitEndUnused();
	void ReturnFromUnused();
	void PrepareGraffitiMenu();
	void WaitLoadGraffitiMenu();
	void WaitEndGraffitiMenu();
	void ReturnFromGraffitiMenu();
	void PrepareVsMenu();
	void WaitLoadVsMenu();
	void WaitEndVsMenu();
	void ReturnFromVsMenu();
	void PrepareEndingSaveMenu();
	void StartEndingSaveMenu();
	void WaitEndEndingSaveMenu();
	void ReturnFromEndingSaveMenu();
	void PrepareEnding();
	void WaitLoadEnding();
	void WaitEndEnding();
	void ReturnFromEnding();
	void NopStinger();
	void PrepareStinger();
	void WaitEndStinger();
	void ReturnFromStinger();
};

// Signature of methods in fSequenceMethods array, minus namespace
typedef void ActSequenceMethod();


// Numeric IDs for possible selections in the title menu
enum eTITLEMENUSELECTION : int {
	eTITLEMENUSELECTION_NEWGAME,
	eTITLEMENUSELECTION_LOADGAME,
	eTITLEMENUSELECTION_VSMENU,
};

#endif
