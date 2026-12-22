/* The character grid menu CCharacterGrid (0x520 bytes; helpers in CharacterGridMenu, constructor and
the rest in CCharacterGridTypes and CCharacterGridSearch): 24 selectable cells, up to four players moving a cursor over
them, and five quad objects that draw the frame, the cursor lines and the labels. */
#ifndef CCHARACTERGRID_HPP
#define CCHARACTERGRID_HPP

#include "../Event/Action.hpp"
#include "../../MUSASHI/CQuadBatch.hpp"


// One of the 24 cells of the menu, 0x28 bytes at menu + 0xE8
struct MenuCell {
	UINT id;               // 0x00, also the position in the grid (11 per row)
	int  charId;           // 0x04, ePLAYERCHARID handed to IsCharacterUnlocked
	BOOL unlocked;         // 0x08
	int  selectedBy;       // 0x0C, player holding the cursor here, or -1
	int  neighbour[4];     // 0x10, cell reached by moving the cursor in each direction
	DWORD picked;          // 0x20, a player has picked this cell
	DWORD sound;           // 0x24, sound index played in SE_GRG when it is picked
};

struct CCharacterGrid : CDrawBase {
	enum : int {
		STATE_START = 0,      // goes to STATE_WAIT_MENU
		STATE_PICK = 2,       // the players move their cursors and pick cells
		STATE_CONFIRM = 3,    // everyone picked: the confirm menu (choice)
		STATE_FINISH = 4,     // leaves for the next menu
		STATE_WAIT_MENU = 6,  // until the versus menu is in its state 2
		STATE_INIT = 7,       // InitMenu, then STATE_PICK
		STATE_BACK = 9,       // leaves for the previous menu
		STATE_PAD_WAIT = 10   // a pad is missing (EnterPadWait)
	};

	DWORD          state;         // 0x98, one of the STATE_ values
	DWORD          unlockLimit_MAYBE;
	DWORD          ready[4];      // 0xA0, per player: has picked a cell (SetCellPicked, IsEveryPlayerReady)
	DWORD          cursorCellId[4];   // 0xB0, cell id under each player's cursor
	DWORD          cursorCharId[4];   // 0xC0, character id under each player's cursor
	DWORD          cursorCell[4]; // 0xD0, cell of each player's cursor (-1: none yet)
	DWORD          unused_0xE0;
	int            sharedPadOwner; // 0xE4, first player with a pad when a player waits for one to be handed over, or -1
	MenuCell   cells[24];     // 0xE8
	void *         positionFiles[3]; // 0x4A8, files from FileGet(eFILETYPE_GARAGE, 1, 4, 1..3)
	CQuadBatch * quads[5];      // 0x4B4
	DWORD          quadsCreated;  // 0x4C8, quads[] holds objects
	int            padWaitPlayer; // 0x4CC, player whose pad was removed
	DWORD          stateBeforePadWait; // 0x4D0
	float          pulseSpeed;    // 0x4D4, speed of the highlight pulse
	float          pulse;         // 0x4D8, pulse position, 0..1
	BYTE           colourA_MAYBE;
	BYTE           colourR;       // 0x4DD
	BYTE           colourG;       // 0x4DE
	BYTE           colourB;       // 0x4DF
	UINT           choice;        // 0x4E0, selected entry of the confirm menu (0-2)
	eACTID         cursorIds[4];  // 0x4E4, action ids of the CGridCursor of each player
	DWORD          unlockedCount; // 0x4F4, cells with a character unlocked
	DWORD          pad_0x4F8[2];
	DWORD          hasPad[4];     // 0x500, per player: the player's pad is connected
	DWORD          sharesPad[4];  // 0x510, per player: plays on a pad handed over by sharedPadOwner

	void ReleaseQuads();
	UINT ReadMenuButtons();
	void EnterPadWait(int player);
	void SetCharIdGlobals();
	BOOL FindUnreadyPlayer(UINT * out);
	void DrawPadPrompt(float depth);
	void DrawChoiceMenu(float depth);
	void AdvancePulse();
	void UpdateCellUnlocks();
	void GetCellTexMatrix(int cell, float * out);
	void GetCellVTexMatrix(int cell, float * out);
	void SetPlayerPick(int player, int cell, DWORD picked);
	void SetState(DWORD state);   // the body is CRoboyMenuFull's, folded with it
	int MoveCursor(int player, int cell, int direction);
	int MoveCursorDir0(int player, int cell, UINT flags);
	int MoveCursorDir1(int player, int cell, UINT flags);
	int MoveCursorDir2(int player, int cell, UINT flags);
	int MoveCursorDir3(int player, int cell, UINT flags);
	DWORD GetCellId(int cell);
	DWORD GetCellSound(int cell);
	BOOL IsCellUnavailable(int cell);
	BOOL IsEveryPlayerReady();
	DWORD IsSharingPad(int index);
	// Cell to its row and to its column in the hexagon of cells (0-6, -1 outside
	// the grid): rows of 1, 3, 5, 6, 5, 3, 1 cells, the same counts by column. Thiscall
	// with an unused this: the callers pass the menu in ecx.
	int GetCellRow(UINT cell);
	int GetCellColumn(UINT cell);
	// Plays sound soundId (kind 8) on the sound manager (thiscall, this unused)
	void PlayMenuSound(UINT soundId);

	// In the next objects (0x00070BD0, 0x00071360)
	CCharacterGrid(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT unused);
	virtual ~CCharacterGrid();
	virtual void Exec0Default();
	virtual void DrawListDefault(unsigned);
	BOOL ArePadsConnected();
	int SearchCellDir3(int player, int cell, UINT flags);
	int SearchNextColumn(int player, int group, BOOL forward);
	int SearchCellDir0(int player, int cell, UINT flags);
	int SearchCellDir1(int player, int cell, UINT flags);
	int SearchNextRow(int player, int group, BOOL forward);
	int ClaimStartCell(int player, int index);
	int SearchCellDir2(int player, int cell, UINT flags);
	void InitMenu();
};

#endif
