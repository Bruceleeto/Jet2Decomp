// JSRF_START="chapter,mission,character": past the logos and the title straight into that mission, the way New Game goes
// into chapter 1, mission 1 with Yoyo. Missions are Media\Mission\mssnCCMM.bin (1,0 the Garage, 1,10 Dogenzaka Hill,
// 1,20 Shibuya Terminal); characters 0 Beat, 1 Corn, 2 Gum, 3 Combo, 4 Rhyth, 5 Soda, 6 Yoyo.
#include <stdio.h>
#include <stdlib.h>
#include <xtl.h>
#include "../platform.h"

struct CActBase;
enum eGLOBAL : int {};
enum eACTID : int {};
struct CActMan {
	void SetGlobal(eGLOBAL id, DWORD value);
	CActBase * GetAction(eACTID id);
};
extern CActMan * g_lpActMan;
extern "C" int * SequenceStep(CActBase * sequence);   // src/JSRF/Event/ActSequence.cpp
extern "C" void NewGameSave();

enum {
	GLOBAL_CHAPTER = 2, GLOBAL_MISSION = 3, GLOBAL_CHARACTER = 13, GLOBAL_TITLECHOICE = 460,
	STEP_LOADLOGOS = 6, STEP_TITLECHOICE = 14, STEP_STORYMISSION = 28,
};

void PlatformStart() {
	static const char * value = getenv("JSRF_START");
	static int stage, chapter = 1, mission, character = 6;
	if (!value || stage == 2 || !g_lpActMan) return;
	CActBase * sequence = g_lpActMan->GetAction((eACTID)0);
	if (!sequence) return;
	int & step = *SequenceStep(sequence);
	if (stage == 0 && step == STEP_LOADLOGOS) {
		sscanf(value, "%d,%d,%d", &chapter, &mission, &character);
		NewGameSave();
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_TITLECHOICE, 0);
		step = STEP_TITLECHOICE;
		stage = 1;
	} else if (stage == 1 && step == STEP_STORYMISSION) {
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHAPTER, chapter);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_MISSION, mission);
		g_lpActMan->SetGlobal((eGLOBAL)GLOBAL_CHARACTER, character);
		PlatformLog("starting chapter %d mission %d with character %d", chapter, mission, character);
		stage = 2;
	}
}
