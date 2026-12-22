/* JSRF Decompilation: JSRF/Mission/CMissionWindow.hpp
Declarations for the object at 0x001074B0-0x001098FF (see CMissionWindow.cpp): the class
CMissionWindow (vtable 0x001D2020, 0x1708 bytes), the window of the mission manager that one
player (the actions 0x115E-0x1161) or all of them (0x1162) see: it makes and deletes the
parts of the HUD (the gauges, the counters, the menus, the clear screens), keeps a list of
sprites that follow points and a list of models that its owner draws, and answers the
questions of the parts about the camera and the player. Its first method is at 0x001077C0.

The parts the window makes are declared where their constructors are (the headers
of the units at 0x000FBFD0-0x0010D820).
*/

#ifndef CMISSIONWINDOW_HPP
#define CMISSIONWINDOW_HPP

#include "../Effect/EffectModel.hpp"   // Progress, Progress, FileGet

// The kind of a clear screen; the window shows one of them
enum eCLEARTYPE : int {
	eCLEARTYPE_CLEARED             = 0,
	eCLEARTYPE_GRAFFITICLEARED     = 1,
	eCLEARTYPE_CLEAREDWITHTIME     = 2,
	eCLEARTYPE_YOUWIN1             = 3,
	eCLEARTYPE_YOUWIN2             = 4,
	eCLEARTYPE_YOUWINWITHPLACE     = 5,
	eCLEARTYPE_YOUWIN3             = 6,
	eCLEARTYPE_TESTRUNWITHTIME1    = 7,
	eCLEARTYPE_TESTRUNWITHSCORE    = 8,
	eCLERATYPE_TESTRUNWITHTIME2    = 9,
	eCLEARTYPE_YOUWINWITHBIGTIME   = 10,
};

// One of the sixteen sprites that follow a point (16 bytes at 0xA4): a CPopupSprite
struct SpriteSlot {
	int    kind;       // 0x00, -1 when free
	eACTID id;         // 0x04, the action of the sprite, -1 when none
	int    param;      // 0x08, the key that AddSprite looked it up by
	DWORD  unused_0x0C;
};

// A 4x4 matrix of floats, copied as a block
struct Matrix4 {
	float m[16];
};

// One of the models the owner draws (0x54 bytes at 0x1A4, 0x40 of them; AddModel adds one,
// the draw slot shows them all and empties the list)
struct QueuedModel {
	int      layer;       // 0x00, 0 is drawn
	Progress * model;     // 0x04
	Matrix4 matrix;  // 0x08
	float    scale;       // 0x48
	DWORD    colour;      // 0x4C
	DWORD    unused_0x50;
};

struct CMissionWindow : CActBase {
	// The ids of the parts it made, -1 when absent (set and cleared by SetParts, the others
	// by the MakeFlaggedPart and SetEffectPart/MakeCounter families):
	// 0 0x44 CFillBar                   1 0x48 gauge CTickGauge   2 0x4C CTargetSprite
	// 3 0x50 CEntryPictures             4 0x54 CCanCounter         5 0x58 CPlayerSprite type 0
	// 6 0x5C CScoreCounter              7 0x60 and 8 0x64 CEffectModel types 8 and 9
	// 9 0x68 and 15 0x80 CFlagMarker     10 0x6C CSlotGlyphs_MAYBE       11 0x70 CSummaryGlyphs_MAYBE
	// 12 0x74 CNumberPair               13 0x78, 14 0x7C CPlayerSprite types 1 and 2
	// 16 0x84 CEffectModel               17 0x88 CCountdown         18 0x8C clear screen
	// 19 0x90 menu CMissionMenu          20 0x94 CTrickName       21 0x98 CDigitCounter
	// 22 0x9C CCounterWindow               23 0xA0 CNumberCounter
	eACTID           parts[24];     // 0x44
	SpriteSlot sprites[16];   // 0xA4
	QueuedModel  models[0x40];  // 0x1A4
	UINT   modelCount;      // 0x16A4
	int    effectEntry;      // -1, the 'type' the last SetEffectPart made
	DWORD  partFlags;      // the parts that are on (the bits of SetParts)
	DWORD  playerSpriteFlags;      // 0x80000000, 0x40000000, 0x20000000: the three CPlayerSprite are on
	DWORD  spareWord_MAYBE;
	eACTID cameraId;      // id of the camera object (PlayerCamera) of the player
	DWORD  controller;      // the controller of the player
	int    pad;      // a word of the camera's parent
	int    counterValue_MAYBE;
	int    numberValue_MAYBE;
	int    counterValue0_MAYBE;
	int    counterValue1_MAYBE;
	int    counterValue2_MAYBE;
	BYTE   pad_0x16D8[4];
	int    counterValue3_MAYBE;
	int    counterValue4_MAYBE;
	BYTE   pad_0x16E4[0x16F0 - 0x16E4];
	int    shownKind;      // the eCLEARTYPE or menu type shown
	int    lastClearType_MAYBE;
	DWORD  spareWordA_MAYBE;
	DWORD  spareWordB_MAYBE;
	DWORD  windowFlags;      // flag bits
	DWORD  menuEntry;      // set by CMissionMenu::CloseMenu

	CMissionWindow(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, eACTID cameraId);   // 0x001074B0
	virtual ~CMissionWindow();                                       // 0x00107620, scalar deleting destructor 0x00108820
	virtual void Exec0Default();                                   // 0x00108840
	virtual void DrawListDefault(unsigned phase);                // 0x00107680

	// Inline slots (the Exec0 passes of the other states call Exec0Default)
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause();

	void ForgetPart(int index);
	void MakeFlaggedPart(UINT kind);
	int  PlayerCursor();
	void SetCameraScreenViewport();
	void SetCameraViewport(D3DRECT * viewport);
	int  IsClearScreenGone();
	int  MenuClosedEntry();
	void CloseClearAndMenu();
	void AddSprite(UINT key, D3DVECTOR * point, BOOL kind);
	void RemoveSprites(UINT key, BOOL kind);
	void SetSpriteSpeed(UINT key, BOOL pace, BOOL kind);
	int  IsSpriteOn(UINT id);
	void StartCanAnimation();
	void UseCanPowerUp_overlay_MAYBE(int count);
	void MakeThrowOrFall(int kind, int modelKind, float throwAngle);
	void AddModel(Progress * model, float * matrix, int layer, float scale, DWORD colour);
	void FadePictures(int direction);
	BOOL IsPictureFadeDone();
	void CloseHudPart(int index, int state);
	void SetHudPartMask(UINT partIndex, UINT maskBits, BOOL enabled);
	void SetEffectPart(int kind, UINT entry, D3DVECTOR * point, int enabled);
	void MakeCounter(int kind, int count, int total, int extra_MAYBE);
	int  GetPlayerWord(int selector);
	void SetPlayerWord(UINT field, int val);
	void SetParts(UINT mask, int enabled);
	void CloseWindow();
	void ShowClearScreen(eCLEARTYPE ClearType);
	void ShowMenu(int kind);
	void SetSprayCans(UINT cans);
	void SetPartFlags(UINT mask, int enabled);
};

#endif
