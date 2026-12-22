/* JSRF Decompilation: JSRF/Files/SaveData.hpp
Save data and closely-related runtime data.
*/

#ifndef SAVEDATA_HPP
#define SAVEDATA_HPP

#include <xtl.h>


// Data structure actually saved to disk
// Numeric IDs of playable characters, used in a few places (e.g. SaveData)
enum ePLAYERCHARID : int {
    ePLAYERCHARID_BEAT,
    ePLAYERCHARID_CORN,
    ePLAYERCHARID_GUM,
    ePLAYERCHARID_COMBO,
    ePLAYERCHARID_RHYTH,
    ePLAYERCHARID_SODA,
    ePLAYERCHARID_YOYO,
    ePLAYERCHARID_NT3000,
    ePLAYERCHARID_GARAM,
    ePLAYERCHARID_BOOGIE,
    ePLAYERCHARID_CUBE,
    ePLAYERCHARID_LOVESHOCKERS,
    ePLAYERCHARID_POISONJAM,
    ePLAYERCHARID_NOISETANK,
    ePLAYERCHARID_IMMORTALS,
    ePLAYERCHARID_DOOMRIDERS,
    ePLAYERCHARID_RAPID99,
    ePLAYERCHARID_POTTS,
    ePLAYERCHARID_GOUJI,
    ePLAYERCHARID_ROBOY,
    ePLAYERCHARID_CLUTCH,
    ePLAYERCHARID_JAZZ,
    ePLAYERCHARID_AKUMU,
    ePLAYERCHARID_ZEROBEAT
};

struct sdData {
	DWORD m_dwReturnChapterNo;
	DWORD m_dwReturnMissionNo;
	DWORD m_dwSpawnPosIndex;
	DWORD m_dwPlaytimeFrames;
	DWORD m_dwUnlockedChars;

	// Boolean flags read and written by missions
	DWORD m_dwChapterFlags[16]; // Reset every chapter
	DWORD m_dwGlobalFlags [16]; // Never reset
	DWORD m_dwSpecialFlags[16]; // Never reset; special effects like
	                            // unlocking/completing tutorials,
				    // finishing street challenges

	DWORD m_dwSpawnedSouls  [8]; // Souls that have appeared on streets
	DWORD m_dwCollectedSouls[8]; // Souls that have been acquired
	DWORD m_dwHeldSouls     [8]; // Souls currently usable, i.e. not stolen

	DWORD m_dwUnusedPerStageBitmask[16];

	// Which tags have been sprayed and by who
	// Indexed by stage, tag ID, and player/rival tag; rival tags don't
	// count towards completion and can be painted over.  Each entry is a
	// packed bit array of 3 bits per "G" mark, valued 7 if nothing is
	// painted or 0-3 to indicate player 1-4 painted it (in story mode,
	// rival graffiti is considered painted by players 2-4).
	DWORD m_dwTagState[16][80][2];

	struct sdSettings {
		float    m_fVolumeMusic;
		float    m_fVolumeSfx;
		BOOL     m_bRumbleEnabled;
		unsigned m_dwUnused[29];
	} m_Settings;

	DWORD m_dwGarageMusic;
	DWORD m_dwUnusedBitfield[8];

	// Sewer switches at offset 0 then noise tanks at offset 3
	DWORD m_dwMiscObjectives[32];

	struct sdTestRunScore {
		DWORD         m_dwScore;
		unsigned char m_ucCharacter;
		unsigned char m_ucScoreRank; // Used by Jet Tech
		unsigned char m_ucTimeRank;  // Used by other test runs
		unsigned char padding;
	} m_HighScores[16][4][5];

	DWORD m_dwClutchTimer;
	DWORD m_dwUnusedTimer;

	DWORD m_dwSelectedTags     [5]; // Like CSaveData but for P1 in 1player
	DWORD m_dwCustomTagSelected[5]; // Like CSaveData but for P1 in 1player

	DWORD m_dwEventsSeen[16];
};

// Numeric IDs for selecting different listss of state flags
enum eFLAGLIST : int {
	eFLAGLIST_MISSION,
	eFLAGLIST_CHAPTER,
	eFLAGLIST_GLOBAL,
	eFLAGLIST_SPECIAL
};

// Numeric IDs for tag sizes (should maybe put somewhere else?)
enum eTAGTYPE : int {
	eTAGTYPE_SS,
	eTAGTYPE_S,
	eTAGTYPE_M,
	eTAGTYPE_L,
	eTAGTYPE_XL,
	eTAGTYPE_GRAFFITISTOP
};

// Numeric IDs for different test run categories
enum eTESTRUN : int {
	eTESTRUN_GRAFFITI,
	eTESTRUN_TECH,
	eTESTRUN_DASH,
	eTESTRUN_FLAG
};

// Unpacked version of sdTestRunScore
struct STestRunScoreUnpacked {
	DWORD         m_dwScore;
	ePLAYERCHARID m_Character;
	DWORD         m_dwScoreRank; // Used by Jet Tech
	DWORD         m_dwTimeRank;  // Used by other test runs
	DWORD         m_dwYear;      // Here onwards is unused timestamp
	DWORD         m_dwMonth;
	DWORD         m_dwDay;
	DWORD         m_dwHour;
	DWORD         m_dwMinute;
	DWORD         m_dwSecond;
};

// Numeric IDs for different timers
enum eTIMER : int {
	eTIMER_DEATHBALLPRACTICE,
	eTIMER_CLUTCH,
	eTIMER_UNUSED
};

// Info showed in save/load menu
struct SSaveDescription {
	DWORD m_dwChapter;
	DWORD m_dwPlaytimeSeconds;
};

// Shared scratch memory. Save data is staged here while it is decoded, and a
// copy of the active save data is kept here while a tutorial, test run or
// unused mode borrows it.
// Layout: stand-in (a union whose byte member only sizes it to reach the next global, and whose float member has a count that fits nothing)
union ScratchPad {
	sdData saveData;
	float  vector[6896];
	BYTE   whole[0x20000]; // 128 KB: the next global lies that far on
};
// Aligned: a function that uses it and reads a stack parameter keeps a frame pointer for that (Decode, with its
// large frame, a biased one). It is 32 like the other aligned globals; any value over 4 gives the same code.
extern __declspec(align(32)) ScratchPad g_scratchPad;

// Save data-ish data structure used at runtime
struct CSaveData {
	sdData m_SaveData;
	sdData m_SaveBack; // Holds save data during test runs/tutorials

	DWORD  m_dwMissionFlags[16];       // Reset every mission transition
	DWORD  m_dwDeathBallPracticeTimer; // For Jazz sequence in Future Site

	// Indexed like sdData.m_HighScores; true if score is most recent and
	// also made leaderboard
	BOOL m_bMostRecentHighScore[16][4][5];

	// Tags indexed by single or multiplayer, then gang (GGs, Golden
	// Rhinos/Zero Beat, Poison Jam, Immortals) or player, then size
	DWORD m_dwSelectedTags    [2][4][5]; // IDs of tags in use
	BOOL  m_bCustomTagSelected[2][4][5]; // True means tag ID is for custom
	                                     // graffiti list, not ingame list

	UINT  GetReturnChapterNo();
	UINT  GetReturnMissionNo();
	BOOL  CheckFlagCondition  (DWORD dwCond);
	void  WriteStateFlag      (DWORD dwFlagVal);
	void  IncreaseChapter     ();
	void  SetReturnMissionNo  (DWORD dwVal);
	void  SetSpawnPosIndex    (DWORD dwVal);
	DWORD GetSpawnPosIndex    ();
	void  UnlockCharacter     (ePLAYERCHARID CharId);
	void    LockCharacter     (ePLAYERCHARID CharId);
	BOOL  IsCharacterUnlocked (ePLAYERCHARID CharId);
	BOOL  CheckFlagConditions (DWORD * lpdwConds , DWORD dwCount);
	void  WriteStateFlags     (DWORD * lpdwWrites, DWORD dwCount);
	BOOL  CheckFlagConditionUnpacked(eFLAGLIST FlagList, DWORD dwIndex);
	void  WriteStateFlagUnpacked    (eFLAGLIST FlagList, DWORD dwIndex, DWORD dwVal);
	void  SetSoulSpawned      (DWORD dwSoulId);
	BOOL  GetSoulSpawned      (DWORD dwSoulId);
	void  SetSoulCollected    (DWORD dwSoulId);
	BOOL  GetSoulHeld         (DWORD dwSoulId);
	BOOL  IsSoulSpawnedUncollected(DWORD dwSoulId);
	void  ClearHeldSouls      ();
	void  RestoreHeldSouls    ();
	DWORD GetSoulCount        ();
	DWORD GetTotalSoulsInStage(DWORD dwStageId);
	DWORD GetHeldSoulsInStage (DWORD dwStageId);
	BOOL  GetSoulCollectedByType(eTAGTYPE Type, DWORD dwIndex);
	void  SetUnusedPerStageBitmask(DWORD dwStageId, DWORD dwIndex);
	int   GetTagState         (DWORD dwStageId, DWORD dwIndex, BOOL bRivalTag);
	void  SetTagState         (DWORD dwStageId, DWORD dwIndex, BOOL bRivalTag, DWORD dwVal);
	void  SetTagCovered       (DWORD dwStageId, DWORD dwIndex, BOOL bRivalTag, DWORD dwGangOrPlayer);
	void         SetVolumeSettings   (float   fVolMusic  , float   fVolSfx);
	void  GetVolumeSettings   (float * lpfOutMusic, float * lpfOutSfx);
	void  SetRumbleEnabled    (BOOL bVal);
	BOOL  GetRumbleEnabled    ();
	void  SetGarageMusic      (DWORD dwSongId);
	DWORD GetGarageMusic      ();
	void  SetUnusedBitfield   (DWORD dwIndex);
	void  SetMiscObjective    (DWORD dwIndex);
	BOOL  GetMiscObjective    (DWORD dwIndex);
	DWORD CountMiscObjectives ();
	BOOL  GetHighScore        (DWORD dwStageId, eTESTRUN Type, DWORD dwRank, STestRunScoreUnpacked * lpOut);
	void  IncreaseTimer       (eTIMER Timer);
	DWORD GetTimer            (eTIMER Timer);
	void  SetTimer            (eTIMER Timer, DWORD frames);
	void  SetSelectedTag      (DWORD dwGangOrPlayer, eTAGTYPE Type, DWORD dwTagId, BOOL bMultiplayer);
	DWORD GetSelectedTag      (DWORD dwGangOrPlayer, eTAGTYPE Type,                BOOL bMultiplayer);
	void  SetCustomTagSelected(DWORD dwGangOrPlayer, eTAGTYPE Type, BOOL  bActive, BOOL bMultiplayer);
	BOOL  GetCustomTagSelected(DWORD dwGangOrPlayer, eTAGTYPE Type,                BOOL bMultiplayer);
	void  SetEventSeen        (DWORD dwEventId);
	BOOL  GetEventSeen        (DWORD dwEventId);
	void  IncreasePlaytime    ();
	DWORD GetSaveDataSize     ();
	BOOL  Decode              (void *    lpvSaveData);
	void  Encode              (void * lpvOutSaveData);
	void  GetSaveDescription  (SSaveDescription * lpOutDesc);
	void  ClearStateFlags     (DWORD Flags);
	void  ResetTimer          (eTIMER Timer);
	void  Reset();
	void  ResetSelectedTags   ();

	void  SaveDataResetTutorial  ();
	void  SaveDataResetTestRun   ();
	void  SaveDataResetUnused    ();
	void  SaveDataBackup         ();
	void  SaveDataRestoreTutorial();
	void  SaveDataRestoreTestRun ();
	void  SaveDataRestoreUnused  ();

	CSaveData();
	virtual ~CSaveData();
	void    AddHighScore(DWORD dwStageId, eTESTRUN Type, STestRunScoreUnpacked * lpScore);
};
extern CSaveData g_SaveData;

// A save slot as kept in the save file buffer
struct SaveSlot {
	BOOL  used;      // 0x00
	DWORD chapter;   // 0x04
	DWORD playtime;  // 0x08, seconds
	DWORD unused_0x0C;
};

// Mapping from graffiti soul to which stage it's found in (-1 for no stage),
// used by SaveData but appears to be stored with other data related to
// graffiti souls
extern int g_soullIdToStageIndex[286];

#endif
