/* JSRF Decompilation: JSRF/Mission/CMission.hpp
Declarations for the object at 0x00055590.

Most classes here are only partly known and shared with the neighbouring
mission objects (CMission, CMissionManager, CCharacterSelect and friends). They
are declared as far as this object uses them.
*/

#ifndef CMISSION_HPP
#define CMISSION_HPP

#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp" // eFLAGLIST
#include <xtl.h>
#include "../Files/CResourceManager.hpp"
#include "Progress.hpp"

// Mission bin data
enum CoordinateType : int {
	COORDTYPE_START     = 0,
	COORDTYPE_DEST      = 1,
	COORDTYPE_STARTDEST = 2
};

struct Coordinates {
	CoordinateType type;
	UINT           unused_0x04;
	D3DVECTOR      startPos;
	int            startAngles[3];
	D3DVECTOR      endPos;
};

// Per-player block (0x34 bytes) copied between CMission, the mission manager's
// child 0xB and CCharacterSelect.
struct SomePerPlayerObjMember {
	DWORD     state;
	DWORD     startFlags_MAYBE;
	float     startSpeed; // speed at the start (ResetAtStart)
	D3DVECTOR startPosMaybe;
	DWORD     startAngleX;
	DWORD     startAngleMaybe;
	DWORD     startAngleZ;
	DWORD     movementState;
	DWORD     recordOffset;
	DWORD *   inputRecord;
	void *    path;
};

// Per-player block of the mission manager's child 0xB (0x28 bytes), handed to CPlayer::CPlayer
struct PlayerSetup {
	SomePerPlayerObjMember * member;           // 0x00
	UINT                     charId_MAYBE;     // 0x04, ePLAYERCHARID
	DWORD                    reserved_MAYBE;           // 0x08, always cleared
	int                      controller;       // 0x0C
	UINT                     screenIndex_MAYBE; // 0x10
	DWORD                    willPlayVictoryDance; // 0x14
	eACTID                   cameraActID;      // 0x18
	UINT                     controllerIndex;  // 0x1C
	int                      team;             // 0x20
	int                      hasBackTag;       // 0x24, nonzero puts a tag on the player's back
};

// The mission manager's child 0xB (CFallingStageObjects): sets up the player states
// of the 4 controllers and of the 28 other player slots from the globals
struct CPlayerSlots : CActBase {
	PlayerSetup arr[32];       // 0x44
	SomePerPlayerObjMember           perPlayer[64]; // 0x544, [32..63] are the copies of the players in victory state
	eACTID                           stateIDs[32];  // 0x1244, -1 while the slot has no player state

	CPlayerSlots(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags);
	virtual ~CPlayerSlots();
	virtual void Exec0Default();
	virtual void Exec0Event(); // inline, folded into 0x000AECC0
};

// A mission command. The
// bin stores OffCnt offsets; the runner reads the resolved pointers.
union CmdArg {
	int    i;
	float  f;
	char * s;
};
void showOverlay2(CmdArg * args);

// Command opcodes (eCMD). The other opcodes are written as numbers. 95 is named SPAWNSTATIONARYCARS_MAYBE but is the
// despawn of the pickups of 94 (96 and 97 spawn and despawn the stationary
// cars), so the source uses the number.
enum eCMD : int {
	CMD_LISTENOFFSCREENTIMER             = 0,
	CMD_LISTENPLAYERPASSEDPLANE          = 1,
	CMD_LISTENPLAYERTAGGED               = 2,
	CMD_LISTENCOMBOSCORE                 = 3,
	CMD_LISTENCOMBOLENGTH                = 6,
	CMD_LISTENNTAGSFINISHED              = 7,
	CMD_LISTENTAGCLEAR                   = 8,
	CMD_LISTENENEMIESTAGGED_MAYBE        = 10,
	CMD_LISTENENEMIESDEFEATED            = 13,
	CMD_LISTENSPECIALCHALLENGE           = 14,
	CMD_LISTENONSCREENTIMERZERO          = 21,
	CMD_LISTENYES                        = 22,
	CMD_LISTENNO                         = 23,
	CMD_LISTENLAPSCOMPLETE               = 28,
	CMD_LISTENSOULCOUNT                  = 29,
	CMD_LISTENENEMIESKNOCKEDOVER_MAYBE   = 30,
	CMD_LISTENMISSIONFLAGS               = 32,
	CMD_LISTENPLAYERACTION               = 34,
	CMD_LISTENNCANSORFEWER               = 35,
	CMD_LISTENFLAGSCLEARED               = 41,
	CMD_LOADCURRENTPLAYER                = 44,
	CMD_LOADCHARACTER                    = 45,
	CMD_LOADENEMY                        = 46,
	CMD_LOADSTAGEOBJ                     = 47,
	CMD_LOADCAROBJ                       = 48,
	CMD_LOADTALKEVENT                    = 49,
	CMD_LOADEVENT                        = 50,
	CMD_LOADSPRNORM                      = 51,
	CMD_LOADMISC                         = 52,
	CMD_LOADPEOPLE                       = 53,
	CMD_LOADCHARICON                     = 54,
	CMD_LOADEFFECT                       = 55,
	CMD_LOADMAP                          = 56,
	CMD_LOADCURRENTCHARICON_MAYBE        = 57,
	CMD_FREECURRENTPLAYER                = 58,
	CMD_FREECHARACTER                    = 59,
	CMD_FREEENEMY                        = 60,
	CMD_FREESTAGEOBJ                     = 61,
	CMD_FREECAROBJ                       = 62,
	CMD_FREETALKEVENT                    = 63,
	CMD_FREEEVENT                        = 64,
	CMD_FREESPRNORM                      = 65,
	CMD_FREEMISC                         = 66,
	CMD_FREEPEOPLE                       = 67,
	CMD_FREECHARICON                     = 68,
	CMD_FREEEFFECT                       = 69,
	CMD_FREEMAP                          = 70,
	CMD_FREECURRENTCHARICON_MAYBE        = 71,
	CMD_SPAWNPLAYER                      = 72,
	CMD_SPAWNCHARACTER                   = 73,
	CMD_MOVEPLAYER                       = 74,
	CMD_SETPLAYERPATH                    = 75,
	CMD_SETPLAYERRECORDING               = 76,
	CMD_GAMEOVER                         = 78,
	CMD_SPAWNPOVPLAYER                   = 79,
	CMD_RESETACTIONCOUNTERS              = 80,
	CMD_SETPLAYERQUANTITIES              = 81,
	CMD_SHOWCHARSELECT_MAYBE             = 82,
	CMD_SETONSCREENTIMER                 = 83,
	CMD_DECREASEONSCREENTIMER            = 84,
	CMD_INCREASEOFFSCREENTIMER           = 85,
	CMD_INCREASEONSCREENTIMER            = 86,
	CMD_WAIT                             = 87,
	CMD_SETOFFSCREENTIMER                = 88,
	CMD_CREATEPLANEREGION                = 92,
	CMD_SPAWNPICKUPS                     = 94,
	CMD_SPAWNSTATIONARYCARS_MAYBE        = 96,
	CMD_SPAWNOBJECTS                     = 98,
	CMD_PLACETALKCHARACTER               = 100,
	CMD_REMOVETALKCHARACTER              = 101,
	CMD_SPAWNPEDESTRIANS                 = 102,
	CMD_CREATECAMERAREGION               = 104,
	CMD_CREATEDEATHWARP                  = 108,
	CMD_CREATEEXITNAMEREGION             = 114,
	CMD_SPAWNFLAGS                       = 120,
	CMD_WAITFORSOMEPLAYERSTATE           = 126,
	CMD_SPAWNTAGS                        = 132,
	CMD_SPAWNGRAFFITISOUL                = 140,
	CMD_SPAWNENEMYGROUP                  = 162,
	CMD_DESPAWNENEMYGROUP                = 164,
	CMD_SHOWTRANSMISSION                 = 191,
	CMD_SHOWTEXT                         = 192,
	CMD_PLAYVOICELINE                    = 196,
	CMD_PLAYMUSIC                        = 197,
	CMD_PLAYGARAGEMUSIC                  = 199,
	CMD_SHOWOVERLAY1                     = 202,
	CMD_SHOWOVERLAY2                     = 203,
	CMD_UNLOCKCHARACTER                  = 214,
	CMD_LOCKCHARACTER                    = 215,
	CMD_PLAYEVENT                        = 227,
	CMD_GAMEOVERIFDEADORLOST             = 228,
	CMD_PLAYVICTORYDANCE                 = 229,
	CMD_EXITMISSION                      = 230,
	CMD_PLAYTALKEVENT                    = 231,
	CMD_SETPAUSEOPTS                     = 239,
	CMD_ENDTESTRUN                       = 247,
};

struct CmdHeader {
	OffCnt conditions;
	OffCnt writes;      // state flags the command sets when it finishes
	int    opcode;      // eCMD
};

struct Cmd {
	CmdHeader header;
	CmdArg    args[16];
};

// The mission bin as the runner reads it (0x220 bytes and a body).
struct MissionBin {
	UINT   stageId;                  // 0x00
	UINT   missionFlags[5];          // 0x04
	UINT   global19FValue_MAYBE;               // 0x18
	BOOL   multipleControllers;      // 0x1C
	UINT   professorKMode;           // 0x20
	BYTE   pad_0x24[0x34 - 0x24];
	OffCnt resources;                // 0x34
	OffCnt coordinates;              // 0x3C, Coordinates
	OffCnt tagLists;                 // 0x44
	OffCnt enemies;                  // 0x4C
	OffCnt enemyPaths_MAYBE;         // 0x54
	OffCnt enemyGroupLists_MAYBE;    // 0x5C
	OffCnt planeRegions;             // 0x64
	OffCnt portals_MAYBE;            // 0x6C
	OffCnt teleporters;              // 0x74
	OffCnt boxRegionLists;           // 0x7C
	OffCnt pickupLists;              // 0x84
	OffCnt objectLists;              // 0x8C
	OffCnt stationaryCarsLists;      // 0x94
	OffCnt pedestrianLists;          // 0x9C
	OffCnt talkCharacters;           // 0xA4
	OffCnt graffitiSouls;            // 0xAC
	OffCnt challengeRegionLists;     // 0xB4
	OffCnt unused2;                  // 0xBC
	OffCnt exitNameRegions;          // 0xC4
	OffCnt racePathLists;            // 0xCC
	OffCnt cameraRegions;            // 0xD4
	OffCnt playerPaths;              // 0xDC
	OffCnt recordings;               // 0xE4
	OffCnt mapObjects;               // 0xEC
	OffCnt deathWarps;               // 0xF4
	OffCnt copSpawnCameras;          // 0xFC
	OffCnt flagLists;                // 0x104
	OffCnt mysteryTapes;             // 0x10C
	OffCnt deathBalls;               // 0x114, BinDeathBall
	OffCnt characterPreviewLists;    // 0x11C
	BYTE   pad_0x124[0x174 - 0x124];
	OffCnt immediateCmds;            // 0x174
	OffCnt listenerCmds;             // 0x17C
	OffCnt nonblockingCmds;          // 0x184
	OffCnt blockingCmds;             // 0x18C
	OffCnt missionExits;             // 0x194
	BYTE   playerItemWeights[0x21C - 0x19C];
	UINT   totalTags;                // 0x21C
};

// Records inside the bin's lists, as resolveMissionBinPtrs walks them. Only
// the offsets it rebases are named.
struct BinPtrCount {         // 8 bytes: list of lists, flag lists, ...
	void * items;                // offset in the file, pointer once resolved
	UINT   count;
};

struct BinTagData {
	BYTE   pad_0x00[0x9C];
	void * marksOffset;
	BYTE   pad_0xA0[0x0C];
	void * verticesOffset;
	void * volumeOffset;
	void * matrixOffset;
};

struct BinTagEntry {         // 0x0C bytes
	int              kind;
	DWORD            tagID_MAYBE;
	BinTagData * data;       // only rebased by name when kind is 0
};

struct BinTagList {
	BinTagEntry * entries;
	UINT              count;
};

struct BinEnemy {            // 0x14 bytes
	int    kind;                 // 10 and 0x10 have records with offsets
	DWORD  unused_0x04;
	void * extraOffset_MAYBE;
	UINT   dataCount;
	void * data;
};

struct BinEnemyData10 {      // 0x18 bytes
	BYTE   pad_0x00[0x14];
	void * itemOffset_MAYBE;
};

struct BinEnemyData16 {      // 0x20 bytes
	BYTE   pad_0x00[0x1C];
	void * itemOffset_MAYBE;
};

struct BinEnemyPathPoint {   // 0x2C bytes
	BYTE   pad_0x00[0x28];
	void * linkOffset_MAYBE;
};

struct BinEnemyPath {        // 0x0C bytes
	UINT                    count;
	BinEnemyPathPoint * points;
	void *                  extraOffset_MAYBE;
};

struct BinPedestrian {       // 0x14 bytes
	signed char kind;            // -1 for none
	BYTE        pad_0x01[3];
	void *      dataOffset_MAYBE;
	BYTE        pad_0x08[0x0C];
};

struct BinPedestrianList {
	BinPedestrian * items;
	UINT                count;
};

struct BinTalkCharacter {    // 0x170 bytes
	BYTE   pad_0x00[0x168];
	void * talkOffset_MAYBE;
	BYTE   pad_0x16C[4];
};

struct BinChallenge {        // 0x20 bytes
	BYTE   pad_0x00[0x10];
	OffCnt steps;
	OffCnt conditions_MAYBE;
};

struct BinChallengeList {
	BinChallenge * items;
	UINT               count;
};

struct BinPathPoint {        // 0xD0 bytes
	BYTE   pad_0x00[0xB4];
	OffCnt linksA_MAYBE;
	OffCnt linksB_MAYBE;
	BYTE   pad_0xC4[0x0C];
};

struct BinPathSegment {      // 0x20 bytes
	BYTE   pad_0x00[0x10];
	OffCnt points;               // 0x10, BinPathPoint
	OffCnt extras_MAYBE;
};

struct BinPathSegmentList {
	DWORD  unused_0x00;
	OffCnt segments;             // 0x04, BinPathSegment
};

struct BinPathPart {         // 8 bytes: kind 0 points at a segment, 1 at a segment list
	int    kind;
	void * data;
};

struct BinPlayerPath {       // 0x10 bytes
	OffCnt parts;                // BinPathPart
	OffCnt entries;             // entries of 8 bytes with an offset at +4
};

struct BinDeathBall {        // 0x10 bytes
	D3DVECTOR position;
	DWORD     unused_0x0C;
};

struct BinRecording {
	BYTE   pad_0x00[0x2C];
	void * inputRecord;             // set to the data at 0x34
	BYTE   pad_0x30[4];
};

struct BinDeathWarp {        // 0x30 bytes
	DWORD  unused_0x00;
	void * dataPtr_MAYBE;
	BYTE   pad_0x08[0x28];
};

// A mission exit (the entries of MissionBin::missionExits, 0x44 bytes)
struct MissionExit {
	int    opcode;
	CmdArg args[16];
};

// Node of the list of actions the mission keeps for later removal
// (CMission::actNodes).
struct MissionActNode {
	eACTID                 actID;
	int                    key;
	MissionActNode *   next;
	MissionActNode * * ptrToNextOfPrev;
};

// A list the mission allocated for one of its bin lists: the ids of the actions
// it made (items) and their number
struct ActIdList {
	eACTID * items;
	UINT     count;
};

// Summary of the mission handed to the pause screen (CMission::FillMissionStats)
#include "MissionStats.hpp"

// The mission script runner (0x1070 bytes). The state
// machine calls one member per frame through nextSwitcherFunction; the
// members are declared in address order.
struct CMission : CActBase {
	BOOL   someCtorArg;                        // 0x44
	UINT   setupProgress;                      // 0x48, ranges from 0 to 3
	UINT   chapter;                            // 0x4C
	UINT   idDigits34;                         // 0x50
	UINT   nextIdDigits34;                     // 0x54
	UINT   missionId;                          // 0x58, chapter << 16 | idDigits34
	UINT   nextSwitcherFunction;               // 0x5C
	DWORD  unused_0x60;
	struct Resource * resources;               // 0x64
	UINT   resourceCnt;                        // 0x68
	UINT   resourcePendingIndex;               // 0x6C
	BOOL   resourceLoading;                    // 0x70, a resource of the list is being read
	DWORD * portalsAllocated;                  // 0x74
	DWORD * planeRegionsAllocated;             // 0x78
	DWORD * boxRegionListsAllocated;           // 0x7C
	DWORD * exitNameRegionsAllocated;          // 0x80
	DWORD * racePathListsAllocated;            // 0x84
	DWORD * cameraRegionsAllocated;            // 0x88
	DWORD * deathWarpsAllocated;               // 0x8C
	DWORD * teleportersAllocated;              // 0x90
	DWORD * challengeRegionListsAllocated;     // 0x94
	D3DVECTOR endPositions[4];                 // 0x98
	BYTE   pad_0xC8[0x218 - 0xC8];
	ActIdList * enemyGroupListsAllocated; // 0x218, only the items are used
	ActIdList * objectListsAllocated;      // 0x21C
	ActIdList * stationaryCarsListsAllocated; // 0x220
	DWORD * pickupListsAllocated;              // 0x224
	DWORD * graffitiSoulsAllocated;            // 0x228
	eACTID * tagListActIDs;                    // 0x22C
	DWORD * pedestrianListsAllocated;          // 0x230
	DWORD * mysteryTapesAllocated;             // 0x234
	BOOL   hasPendingLoaderCmd;                // 0x238
	UINT   pendingNonblockingCmdIndex;         // 0x23C
	MissionActNode *  actNodes;            // 0x240, list head
	MissionActNode ** actNodesTail;        // 0x244, points at the last next field
	DWORD  showText1Active; // 0x248, show text 1: a text is showing
	DWORD  showText1Ended; // 0x24C, it has ended and its sequencing step is due
	UINT   showText1PageFrames; // 0x250, frames a page stays; counts down on the last page
	UINT   showText1PageCountdown; // 0x254, frames left of the page; reloaded from showText1PageFrames
	Cmd *  currentShowText1; // 0x258
	UINT   showText1Sequencing; // 0x25C, sequencing mode of the command
	UINT   showText1Delay; // 0x260, delay before the step
	DWORD  transmissionActive; // 0x264, show text 0 (transmission): a text is showing
	DWORD  transmissionEnded; // 0x268, it has ended and its sequencing step is due
	UINT   transmissionPageFrames; // 0x26C, frames a page stays; counts down on the last page
	UINT   transmissionPageCountdown; // 0x270, frames left of the page; reloaded from transmissionPageFrames
	Cmd *  currentShowTransmission; // 0x274
	UINT   transmissionSequencing; // 0x278, sequencing mode of the command
	UINT   transmissionDelay; // 0x27C, delay before the step
	DWORD  showTextActive; // 0x280, show text 2: a text is showing
	DWORD  showTextEnded; // 0x284, it has ended and its sequencing step is due
	UINT   showTextPageFrames; // 0x288, frames a page stays; counts down on the last page
	UINT   showTextPageCountdown; // 0x28C, frames left of the page; reloaded from showTextPageFrames
	Cmd *  currentShowText; // 0x290
	UINT   sequencingMode;                     // 0x294
	DWORD  showTextSequencingDelay; // 0x298
	int    choiceMade; // 0x29C, set when a menu choice was made
	int    yesNoResponses[4];                  // 0x2A0
	UINT   nextImmediateCmdIndex;              // 0x2B0
	UINT   returnSwitcherFunction;             // 0x2B4
	SomePerPlayerObjMember perPlayer[4];       // 0x2B8
	BYTE   pad_0x388[0x938 - 0x388];
	SomePerPlayerObjMember includesPosAndAngles; // 0x938
	BYTE   pad_0x96C[0xFB8 - 0x96C];
	Cmd *  currentBlockingCmd;                 // 0xFB8
	UINT   frameCountdown;                       // 0xFBC
	DWORD  playerFieldsFrames;                  // 0xFC0, frames left in which every player is held each frame
	int    copSpawnViewActID;                  // 0xFC4, the cop spawn view made by createCopSpawnView
	eACTID childActID;                         // 0xFC8
	UINT   charIdsInPlay[4];                       // 0xFCC, distinct values of CPlayer::+0xCA0 in play
	UINT   charIdsInPlayCnt;                     // 0xFDC
	int    pendingWaitFrames;                  // 0xFE0
	Cmd *  pendingWaitCmd;                      // 0xFE4, the wait command whose flags are written when pendingWaitFrames runs out
	DWORD  selectButtonPressed;                // 0xFE8, a button was pressed in the character select
	DWORD  selectFadeStarted;                  // 0xFEC, the character select is fading out
	DWORD  keepStage;                           // 0xFF0, set when leaving for the tutorial: the stage resource is not freed
	UINT   profKModeSettings[4];               // 0xFF4
	DWORD  profKClipsPlayed[4];                // 0x1004, the bits of profKModeSettings whose clip was played
	int    lastFlagTeam;                       // 0x1014, the team that was ahead on flags at the last pass
	int    lastBallTeam;                       // 0x1018, the team that carried the ball at the last pass
	DWORD  ballState_MAYBE;
	DWORD  seatedCount;                        // 0x1020, players that have taken a seat
	UINT   seatedPlayers[4];                   // 0x1024, their slots in the order they did
	BOOL   musicIs10;                           // 0x1034, the command's music is id 10
	DWORD  playerFieldsSet;                    // 0x1038, setManyPlayerStateFieldsToOne ran this frame
	UINT   activeController;                   // 0x103C
	MissionBin *  layout;            // 0x1040
	eACTID *  talkCharactersAllocated;         // 0x1044, TalkCharLive per talk character (PlayerHelpers)
	DWORD  m_dwOnscreenTimerFrames;            // 0x1048
	UINT   stageId;                            // 0x104C
	void * stageFile;                          // 0x1050
	PauseOptions pauseOptions;             // 0x1054

	CMission(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, UINT chapter, UINT idDigits34, BOOL alwaysFalse);
	virtual ~CMission();
	virtual void Exec0Default();
	virtual void Exec0Event();
	virtual void Exec0CoveredPause();
	virtual void Exec0UncoveredPause();

	// The state tables the four Exec0 members index with nextSwitcherFunction
	// (119 entries each; 0 for a state that does nothing in that mode).
	typedef void (CMission::*SwitcherMethod)();
	void Nop0Arg() { }   // what the tables hold for a state with nothing to do
	static SwitcherMethod fMissionDefaultMethods[119];
	static SwitcherMethod fMissionUncoveredPauseMethods[119];
	static SwitcherMethod fMissionCoveredPauseMethods[119];
	static SwitcherMethod fMissionEventMethods[119];

	// 0x51780-0x5263F
	UINT setupFromBin(BOOL loadBin); // returns setupProgress
	void WaitMssnBin();
	void WaitMssnDat();
	void ReadResourceList();
	void LoadResources();
	void WaitStage1();
	void playEvent_1();
	void playEvent_2();
	void gameOverIfDeadOrLost_3();
	void victoryDance_5();
	void playTalkEvent_1();
	void playTalkEvent_2();
	void ResultsStep1();
	void WaitForAction();
	void setPauseOpts_1();
	void ResultsStep2();
	void WaitForOverlayAnswer();
	void SendPlayersAlongPath();
	void PlaceResultPlayers();

	// 0x5346F-0x5474F: results, the exits and the mission switch-over
	void ResultsStep3();
	void ResultsStep4();
	void exitInstant_1();
	void exitInstant_2();
	void exitFadeToLoad_1();
	void exitCutToLoad_1();
	void exitCutToLoad_2();
	void exitNoNewMission_1();
	void exitNoNewMission_2();
	void exitNextChapter();
	void exitToMenuSelectedMission_1();
	void exitFadeToLoad_2();
	void CreateNextMission();
	void WaitNextMission();
	void MakeSpawnChild();
	void WaitDestructChild1();
	void RegisterPlayerFile();
	void CreateEventCoveredPause();
	void DeleteWhenNextMssnReady();
	void handleMssnExit(UINT exitIndex);
	void SetListEntry(int key, DWORD carCount, DWORD carKind, DWORD spacingX_MAYBE, DWORD spacingZ_MAYBE);
	BOOL charInPlay(UINT charId);
	BOOL CheckLapsComplete(int lapCount, DWORD dwPathIndex);

	// 0x4A9xx-0x4C3xx: the state machine's early members
	void InitMssnBin();
	void InitMssnDat();
	void InitMark();
	void WaitMark();
	void InitStage1();
	void InitStage2();
	void WaitStage2();
	void blockingCmd0xE2_1();
	void blockingCmd0xE2_2();
	void gameOverIfDeadOrLost_1();
	void gameOverIfDeadOrLost_2();
	void gameOverIfDeadOrLost_4();
	void victoryDance_1();
	void victoryDance_2();
	void victoryDance_3();
	void victoryDance_4();
	void PauseForReconnect();
	void EndReconnectPause();
	void ShowCommandText();
	void UpdateCommandText();
	void StartYesNoChoice1();
	void FinishYesNoChoice1();
	void ShowTextWindow0();
	void WaitTextWindow0();
	void StartYesNoChoice0();
	void FinishYesNoChoice0();
	void ShowTextWindow2();
	void WaitTextWindow2();
	void StartYesNoChoice2();
	void FinishYesNoChoice2();
	void GoToState2F();
	void GoToState30();
	void EndEffects();
	void StartCountdown();
	void WaitCountdown();
	void StartMusic();
	void WaitForMusic();
	void MakeCopSpawnView();
	void FadeToBlack();
	void setPauseOpts_2();
	void ShowRoboyMenu();
	void RankByFlags();
	void WaitCountdown2();
	void StartMusic2();
	void WaitForMusic2();
	void WaitCountdown3();
	void StartMusic3();
	void WaitForMusic3();
	void StartMusic4();
	void WaitForMusic4();
	void RankByTags();
	void WaitCountdown4();
	void StartMusic5();
	void WaitForMusic5();
	void endTestRun_1();
	void endTestRun_2();
	void endTestRun_3();
	void waitForSomePlayerState();
	void exitNextChapter_chap9();
	void OpenUncoveredPause();
	void WaitUncoveredPauseClosed();
	void WaitDestructChild3();
	void TearDown();
	void RemoveListEntry(eACTID key);

	// 0x4C350-0x4DB2F
	void ClearList();
	void DrawTextForFrame();
	void SetGameFlags();
	void setPauseOptions(Cmd * args);
	void SetOverlay0Flag(Cmd * cmd);   // the four ignore this
	void ClearOverlay0Flag(Cmd * cmd);
	void ScriptFadeOn(Cmd * cmd);
	void ScriptFadeOff(Cmd * cmd);
	void RankRace(); // RankRace, CountCharacters and PlayVictoryDances ignore this
	UINT EveryoneLostOrDead_MAYBE();
	UINT CountCharacters();
	void CollectCharacters();
	void PlayVictoryDances();
	void FreeBinData();
	void FillMissionStats(MissionStats * out);
	int  IsPlayerSettingOn(int index, UINT mask);
	void playProfKClipForPlayer_MAYBE(UINT clipID, UINT playerID, UINT flags_MAYBE);        // do not use this
	void playProfKClipForMatchingPlayer(UINT clipID, int matchOn, UINT flags_MAYBE);
	void setManyPlayerStateFieldsToOne();
	UINT populateSomeCharIdArray(ePLAYERCHARID * buf); // does not use this
	void setDeleteSomePlayerStates();                 // nor this

	// 0x54150-0x5552B
	void UpdateProfKCommentary();

	// 0x564A0-0x5BCDF: the last members (the command runners)
	void victoryDance_6();
	void LeaveAfterFade();
	void EndCharacterSelect();
	void WaitCharacterSelect();
	void LeaveByRoboyExit();
	void endTestRun_4();
	void SpawnWhenLoaded();
	void SpawnPlayer();
	void runListenerCmds(Cmd * cmds, UINT count);              // 0x56990
	int  startBlockingCall();                                  // returns the opcode, or -1
	void setNextSwitchFuncFromCmdID(int opcode);
	void runNonblockingCmd(Cmd * cmds, UINT index);            // 0x585E0
	int  RunImmediateCmdsSub();                                // returns the opcode, or -1
	void runNonblockingCmds(Cmd * calls, UINT count);
	void RunImmediateCmds();
	void runNonblockingCmdsWithWait();
	void RunCmds();
	void RunCmdsNoBlocking();
	void RunTransition();
};

// The mission manager (0xB0 bytes)
struct CMissionManager : CActBase {
	UINT   execSwitchValue;       // 0x44
	BOOL   titleFileLoaded;       // 0x48, the title file FileFree'd by the destructor
	BOOL   needsToResetSomeGlobals; // 0x4C
	DWORD  missionActID;          // 0x50
	UINT   highlightedPlayer;     // 0x54
	UINT   decrementHeldFrames;   // 0x58, frames the left/right key has been held
	UINT   incrementHeldFrames;   // 0x5C
	UINT   keyStringIndices[4];   // 0x60
	UINT   keyIntIndices[4];      // 0x70 (the code compares them unsigned)
	DWORD  keyEditable[4];        // 0x80
	void * playerBlocks[4];       // 0x90, per-player allocations
	float * keyDataEnd_MAYBE[4];  // 0xA0

	virtual ~CMissionManager();
	void Exec0Default();
	void DrawListDefault(unsigned);

	// execute in Event/CoveredPause/FreezeCam states as normal
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }

	CMissionManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

// Mission character selection screen
struct CCharacterSelect_child : CDrawBase {
	DWORD cameraActive;
	float cameraFrame;

	CCharacterSelect_child(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CCharacterSelect_child();
	void Exec0Default();
	void DrawListDefault(unsigned phase);
};

// One selectable character (0x20 bytes) of CCharacterSelect::charPreviews.
struct CharPreview {
	DWORD charId;       // 0x00
	int   kind;         // 0x04, 0 places a talk character, 1 gives a player slot (CMission::runNonblockingCmd)
	DWORD talkCharIndex; // 0x08, kind 0
	DWORD pathIndex;    // 0x0C, kind 1: index into the mission bin player paths
	int   coordIndex;   // 0x10, index into the mission bin coordinates, or negative
	DWORD talkEvent;    // 0x14, kind 0
	DWORD pad_0x18[2];
};

struct CCharacterSelect : CActBase {
	OffCnt *                 charPreviews;  // 0x44, offset.p points at CharPreview[count]
	Coordinates *            coords;        // 0x48
	void *                   playerPaths[3]; // 0x4C, indexed by initializedToAllNegOne1 of the selection slot
	SomePerPlayerObjMember   perPlayer[32]; // 0x58, indexed by player slot
	D3DVECTOR                endPos[32];    // 0x6D8
	UINT                     loadStep;     // step of Exec0Default
	UINT                     someCounter;   // 0x85C
	UINT                     pendingIndex;
	UINT                     pendingChars[9]; // 0x864, character resources still to load
	UINT                     pendingCount;  // 0x888

	UINT *                   someIndices;   // 0x88C
	UINT                     charCount;     // 0x890
	int *                    initializedToAllNegOne2; // 0x894
	int *                    initializedToAllNegOne3; // 0x898
	int *                    initializedToAllNegOne1; // 0x89C

	CCharacterSelect(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, OffCnt * charPreviewList, Coordinates * coords, void * playerPaths1, void * playerPaths2, void * playerPaths3);
	virtual ~CCharacterSelect();
	virtual void Exec0Default(); // 0x00058480
	UINT FindSelectedSlot();
	int  AssignFreeSlot(int preview);
	BOOL IsCharResourcesLoaded(int slot);
	UINT CollectPendingChars(int slot);
	void FreeCharsOutsideWindow(int slot);
	int  IsSelectedAnimationDone();
	void RebuildSlotTables(int slot);
	void PlaceSelectedPlayer(int entry);
};

// Partial view of the player a player state's childActID names.
// Layout: stand-in (a padded view cast over the player to reach its members)
struct CMissionChild1Subject : CActBase {
	BYTE      pad_0x44[0xCA4 - 0x44];
	float     origin[3];
	BYTE      pad_0xCB0[0xCC8 - 0xCB0];
	int       angles[3];  // 0xCC8, rotation about X, Y, Z
	BYTE      pad_0xCD4[0xD04 - 0xCD4];
	D3DVECTOR position;   // 0xD04
	BYTE      pad_0xD10[0xE28 - 0xD10];
	void *    cameraPath; // 0xE28, read by SampleCameraAnim (the character select preview)
	BYTE      pad_0xE2C[0xEC8 - 0xE2C];
	void *    pose_MAYBE;  // non-null when the pose below is valid
	UINT      poseMode;  // how poseOffset relates to the position: 0 offset, 1 plane, 2 added
	D3DVECTOR poseOffset;
	BYTE      posePlane[0x30]; // a TrianglePlane (RacePathManager.hpp)
};

struct CharPreviewTexture : CDrawBase {
	DWORD    cameraActive;
	void *   lpMiscFile; // 0x9C
	float    cameraFrame;
	unsigned fromActMan; // 0xA4

	CharPreviewTexture(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CharPreviewTexture();
	void Exec0Default();
	void DrawListDefault(unsigned phase);
};

// The preview child of the character select (constructor 0x50270, built by
// CMission::runNonblockingCmd).
struct CharPreviewView : CDrawBase {
	DWORD    cameraActive;
	void *   lpMiscFile; // 0x9C
	float    cameraFrame;

	CharPreviewView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CharPreviewView();
	void Exec0Default();
	void Exec1Default();
	void DrawListDefault(unsigned phase);
};

// A projectile of the mission child: moves by direction each frame and spins.
struct CMissionChild1Child1 : CActBase {
	float                    direction[3]; // 0x44, added to the position each frame
	int                      spin[3];      // 0x50, RotateCoord angles
	int                      angles[3];    // 0x5C, rotation about X, Y, Z
	Progress * effect;      // 0x68
	D3DVECTOR                position;     // 0x6C
	CMissionChild1Child1(CActBase * lpParent, eACTID ActID, eACTFLAG Flags,
	                     D3DVECTOR * startPos, float * startDir, int * startAngles);
	virtual ~CMissionChild1Child1();
	void Exec0Event();
	void DrawListEvent(unsigned phase);
};

struct CMissionChild1Child2 : CDrawBase {
	DWORD cameraActive;

	CMissionChild1Child2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CMissionChild1Child2();
	void DrawListEvent(unsigned phase);
};

struct CPlayerHolder;

struct CMissionChild1 : CActBase {
	UINT              state;  // state
	CPlayerHolder *    standIn;  // the player standing in for the child
	eACTID            childActID;  // the CMissionChild1Child1 it spawned
	D3DVECTOR *       pos;       // 0x50
	int *             rotation;  // 0x54

	CMissionChild1(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, D3DVECTOR * pos, int * rotation);
	virtual ~CMissionChild1();
	void Exec0Event();
};

// A falling effect: rises by height, which grows by speed, and spins.
struct CMissionChild2 : CActBase {
	float                     speed;     // 0x44, vertical speed, falls each frame
	Progress * effect;    // 0x48
	D3DVECTOR                 position;  // 0x4C
	int                       angles[3]; // 0x58
	int                       spin[3];   // 0x64
	float                     height;    // 0x70

	CMissionChild2(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, D3DVECTOR * pos, int * angles);
	virtual ~CMissionChild2();
	void Exec0Event();
	void DrawListEvent(unsigned phase);
};

// The camera that follows CMissionChild2's effect.
struct CMissionChild2Child : CDrawBase {
	void * miscFile; // 0x98, the camera path, FileGet(eFILETYPE_MISC, 0, 5, 4)
	float  frame;    // 0x9C, advanced by AdvanceFrame

	CMissionChild2Child(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CMissionChild2Child();
	void Exec1Event();
	void DrawListEvent(unsigned phase);
};

struct CMissionChild3 : CActBase {
	DWORD          state;
	CPlayerHolder * standIn;  // the player standing in for the child
	eACTID         childActID;  // the CMissionChild3Child1 it spawned
	D3DVECTOR *    pos;       // 0x50
	int *          rotation;  // 0x54

	CMissionChild3(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, D3DVECTOR * pos, int * rotation);
	virtual ~CMissionChild3();
	void Exec0Event();
};

// An effect flying from start to a goal near the linked object in duration frames.
struct CMissionChild3Child1 : CActBase {
	D3DVECTOR                 start;       // 0x44
	D3DVECTOR                 target;      // 0x50, the goal until the linked object is found
	float                     t;           // 0x5C, frames flown
	float                     duration;    // 0x60
	int                       spin[3];     // 0x64
	int                       angles[3];   // 0x70
	Progress * effect;      // 0x7C
	D3DVECTOR                 position;    // 0x80

	CMissionChild3Child1(CActBase * lpParent, eACTID ActID, eACTFLAG Flags,
	                     D3DVECTOR * startPos, D3DVECTOR * parentPos, int * rotation);
	virtual ~CMissionChild3Child1();
	void Exec0Event();
	void DrawListEvent(unsigned phase);
};

struct CMissionChild3Child2 : CDrawBase {
	DWORD cameraActive;

	CMissionChild3Child2(CActBase * lpParent, eACTID ActID, eACTFLAG Flags);
	virtual ~CMissionChild3Child2();
	void Exec1Event();
	void DrawListEvent(unsigned phase);
};


namespace missionSteps {
	void __fastcall loadFirstMission(CMissionManager * manager);
	void __fastcall finishMissionLoad(CMissionManager * manager);
	void __fastcall loadNextMission(CMissionManager * manager);
	void __fastcall waitOldMissionGone(CMissionManager * manager);
	void __fastcall waitNextMissionLoad(CMissionManager * manager);
	void __fastcall swapInNextMission(CMissionManager * manager);
	void __fastcall runMission(CMissionManager * manager);
	void __fastcall queuePressorTexture(CMissionManager * manager);
	void __fastcall waitPressorTexture(CMissionManager * manager);
	void __fastcall startDebugKeyEditor_MAYBE(CMissionManager * manager);
	void __fastcall runDebugKeyEditor_MAYBE(CMissionManager * manager);
	void __fastcall createKeyEditorMission_MAYBE(CMissionManager * manager);
	void __fastcall finishKeyEditorMission_MAYBE(CMissionManager * manager);
	void __fastcall startKeyEditorMission_MAYBE(CMissionManager * manager);
	void __fastcall waitKeyEditorMissionEnd_MAYBE(CMissionManager * manager);
	void __fastcall prepareKeySave_MAYBE(CMissionManager * manager);
	void __fastcall runKeySave_MAYBE(CMissionManager * manager);
	void __fastcall queueTitleFile(CMissionManager * manager);
	void __fastcall startTitleDemo(CMissionManager * manager);
	void __fastcall endTitleDemo(CMissionManager * manager);
}

#include "../../MUSASHI/CQuadBatch.hpp"

// The manager action 0xEB that RemoveListEntry asks to drop an entry.
struct MissionManagerChildEB : CActBase {
	void AddCarToGroup(eACTID actID, DWORD carCount, DWORD carKind, DWORD spacingX_MAYBE, DWORD spacingZ_MAYBE);
};

void resetSomeGlobals();

#endif
