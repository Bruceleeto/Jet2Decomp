/* JSRF Decompilation: JSRF/Event/Action.hpp
CActMan and CActBase classes that form the foundation of the JSRF game code.
*/

#ifndef ACTION_HPP
#define ACTION_HPP

#include <stddef.h>
#include <xtl.h>
#include "../../MUSASHI/SGraphicsPerformanceCounters.hpp"

#define ACTID_CNT 7668
#define GLOBAL_CNT 461

enum eACTFLAG : int {
	eACTFLAG_NONE                 = 0,
	eACTFLAG_CAMERA               = 1 <<  0,
	eACTFLAG_SKIPDRAWINGSOMETHING = 1 <<  1,
	eACTFLAG_NODRAWPHASE2         = 1 << 16,
	eACTFLAG_DRAWTREE2            = 1 << 18,
	eACTFLAG_DRAWFIRST            = 1 << 22,
	eACTFLAG_CAMERACHILD          = 1 << 30,
	eACTFLAG_DELETE               = 1 << 31
};

// Position in g_lpActMan->objects array
// Different indices and ranges are dedicated to different kinds of objects.
enum eACTID : int {
	eACTID_NOTINDEXED                      = (int)0xFFFFFFFF, // Not stored in array
	eACTID_ACTSEQUENCE                     = 0x0000,

	eACTID_STARTUP_MAYBE                   = 0x0001,
	eACTID_DEMOINITIALIZER                 = 0x0002,
	eACTID_DEMOCAMERA                     = 0x0003,
	eACTID_SOUNDMANAGER                    = 0x0004,
	eACTID_ADXSTREAMMANAGER                = 0x0005,
	eACTID_FADEMANAGER                     = 0x0006,

	eACTID_FILEMANAGER                     = 0x0007,
	eACTID_MISSIONMANAGER                  = 0x0008,
	eACTID_MISSION                         = 0x0009,
	eACTID_NEXTMISSION                     = 0x000A,
	eACTID_MISSIONMANAGERCHILD_0xB         = 0x000B,
	eACTID_SOMEPLAYERSTATE_MIN             = 0x000C,
	eACTID_SOMEPLAYERSTATE_MAX             = 0x002B,
	eACTID_PLAYER_MIN                      = 0x002C,
	eACTID_PLAYER_MAX                      = 0x004B,
	eACTID_PLAYERCAMERA_MIN                = 0x004C,
	eACTID_PLAYERCAMERA_MAX                = 0x004F,

	eACTID_BALL                            = 0x0050,
	eACTID_BALLRIBBON_MIN                  = 0x0051,
	eACTID_BALLRIBBON_MAX                  = 0x00D1,
	eACTID_MISSIONCHILD_MIN                = 0x00D2,
	eACTID_MISSIONCHILD_MAX                = 0x00E6,
	eACTID_MISSIONMANAGERCHILD_0xE7        = 0x00E7,
	eACTID_EFFECTMANAGER        = 0x00E8,
	eACTID_MISSIONMANAGERCHILD_0xE9        = 0x00E9,
	eACTID_MISSIONMANAGERCHILD_0xEA        = 0x00EA,

	eACTID_STAGEOBJECTMANAGER              = 0x00EB,
	eACTID_STAGEOBJECT_MIN                 = 0x00EC,
	eACTID_STAGEOBJECT_MAX                 = 0x10EC,
	eACTID_STAGEOBJECTSET_MAYBE_MIN        = 0x10EE,
	eACTID_STAGEOBJECTSET_MAYBE_MAX        = 0x10F8,
	eACTID_CARGROUP_MIN                    = 0x10F9,
	eACTID_CARGROUP_MAX                    = 0x115D,
	eACTID_MISSIONWINDOW_MAYBE_MIN         = 0x115E,
	eACTID_MISSIONWINDOW_MAYBE_MAX         = 0x1162,
	eACTID_MISSIONOVERLAY      = 0x1163,

	eACTID_SCREENBARS                      = 0x1164,
	eACTID_MISSIONMANAGERCHILD_0x1165      = 0x1165,
	eACTID_TEXTRENDERER                    = 0x1166,

	eACTID_PAUSESCREEN                     = 0x1167,
	eACTID_PAUSEWINDOW                     = 0x1168,
	eACTID_MISSIONWINDOWPART21_MIN         = 0x116A,
	eACTID_MISSIONWINDOWPART21_MAX         = 0x117A,
	eACTID_MISSIONWINDOWPART23_MIN         = 0x117B,
	eACTID_MISSIONWINDOWPART23_MAX         = 0x118B,
	eACTID_MISSIONWINDOWPART20_MIN         = 0x118C,
	eACTID_MISSIONWINDOWPART20_MAX         = 0x119C,
	eACTID_MISSIONWINDOWPART22_MIN         = 0x119D,
	eACTID_MISSIONWINDOWPART22_MAX         = 0x11AD,
	eACTID_MISSIONWINDOWSPRITE_MIN         = 0x11AE,
	eACTID_MISSIONWINDOWSPRITE_MAX         = 0x11BE,
	eACTID_MISSIONWINDOWPART17_MIN         = 0x11BF,
	eACTID_MISSIONWINDOWPART17_MAX         = 0x11CF,
	eACTID_MISSIONWINDOWPART12_MIN         = 0x11D0,
	eACTID_MISSIONWINDOWPART12_MAX         = 0x11E0,
	eACTID_MISSIONWINDOWPART16_MIN         = 0x11E1,
	eACTID_MISSIONWINDOWPART16_MAX         = 0x11E5,
	eACTID_MISSIONWINDOWITEM_MAYBE_MIN     = 0x11E6,
	eACTID_MISSIONWINDOWITEM_MAYBE_MAX     = 0x11F6,
	eACTID_UNKNOWN_0x11F7_MIN              = 0x11F7,

	eACTID_UNKNOWN_0x11F7_MAX              = 0x1207,
	eACTID_MISSIONOVERLAYCHILD_MIN     = 0x1208,
	eACTID_MISSIONOVERLAYCHILD_MAX     = 0x1288,

	eACTID_FULLSCREENVIEW                  = 0x1289,
	eACTID_ROBOYMENUFULL                   = 0x128A,

	eACTID_MENUCHILD_MAYBE_MIN             = 0x128B,
	eACTID_MENUCHILD_MAYBE_MAX             = 0x12AB,
	eACTID_CHARACTERSELECT                 = 0x12AC,

	eACTID_CHARPREVIEWTEXTURE              = 0x12AD,
	eACTID_CHARPREVIEWVIEW                 = 0x12AE,
	eACTID_SAVEMENU                        = 0x12AF,

	eACTID_MESSAGEBOX                      = 0x12B0,
	eACTID_MISSIONOBJECTMANAGER      = 0x12B1,

	eACTID_MISSIONOBJECT_MIN               = 0x12B2,
	eACTID_MISSIONOBJECT_MAX               = 0x13B2,
	eACTID_EFFECT_MIN                      = 0x13B3,
	eACTID_EFFECT_MAX                      = 0x15B3,
	eACTID_PLAYERCHILD_MAYBE_MIN           = 0x15B4,
	eACTID_PLAYERCHILD_MAYBE_MAX           = 0x19B4,
	eACTID_FLAGLIST                        = 0x19B5,
	eACTID_GENERICMISSIONSTORAGE_MAYBE_MIN = 0x19B6,
	eACTID_GENERICMISSIONSTORAGE_MAYBE_MAX = 0x1DB6,

	eACTID_TALKCHAR_MIN                    = 0x1DB7,
	eACTID_TALKCHAR_MAX                    = 0x1DD7,
	eACTID_TITLESCREENHOST                 = 0x1DD8,
	eACTID_TITLESCREEN                     = 0x1DD9,
	eACTID_LOGOS                           = 0x1DDA,
	eACTID_EVENT                           = 0x1DDB,
	eACTID_EVENTCHILD1                     = 0x1DDC,
	eACTID_EVENTCHILD2                     = 0x1DDD,

	eACTID_TALKEVENT                       = 0x1DDE,
	eACTID_COPSPAWNVIEW                    = 0x1DDF,

	eACTID_GRAFFITIMENU                    = 0x1DE2,

	eACTID_GRAFFITIEDITOR                  = 0x1DE3,
	eACTID_GRAFFITITAGSELECT               = 0x1DE4,
	eACTID_GRAFFITITAGBOARD                = 0x1DE5,
	eACTID_GRAFFITICAMERA                  = 0x1DE6,
	eACTID_VERSUSTAGSELECT                 = 0x1DE7,
	eACTID_VERSUSMODESELECT                = 0x1DE9,
	eACTID_VSMENU_MAYBE                    = 0x1DEB,

	eACTID_VERSUSCAMERA                    = 0x1DEC,
	eACTID_ENDINGPICTURESPARENT            = 0x1DED,
	eACTID_ENDINGPICTURES                  = 0x1DEE,
	eACTID_LOADINGSCREEN                   = 0x1DEF,

	eACTID_CACHEBUILDER                    = 0x1DF1,

	eACTID_UNKNOWN_0x1DF3                  = 0x1DF3,

	eACTID_CNT                             = 0x1DF4
};

// Base class of most objects (and everything in g_lpActMan->objects)
struct CActBase {
	eACTFLAG m_ActFlag;
	eACTID   m_ActID;

	DWORD    m_dwDrawChildMask;
	float    m_fZ;
	DWORD    m_dwZSort; // Four-level key, one byte each
	float    m_vSomeTranslation[3];

	// Links forming a tree of objects for exec phase
	CActBase * m_lpParent;
	CActBase * m_lpChild;
	CActBase * m_lpSiblingBefore;
	CActBase * m_lpSiblingNext;

	// Some data structures used for draw phrase
	CActBase *     m_lpDrawNext;
	CActBase * *   m_lplpDrawBeforePtr;
	CActBase * * * m_lplplpDrawLastPtr;

	CActBase * m_lpZSort;

	virtual ~CActBase();

	void recursiveExec0Default();
	void drawManyDefault(
		eACTFLAG flagFilterAny1,
		int      drawArg1,
		int      drawArg2,
		eACTFLAG flagFilterAll,
		unsigned otherBitfieldFilterAny,
		eACTFLAG flagFilterNone,
		eACTFLAG flagFilterAny2
	);
	void drawTreeDefault1();
	void drawTreeDefault2();

	int GetFadeInView(float * out); // defined in CPlayer

	void recursiveExec0Event();
	void drawManyEvent(
		eACTFLAG flagFilterAny1,
		int      drawArg1,
		int      drawArg2,
		eACTFLAG flagFilterAll,
		unsigned otherBitfieldFilterAny,
		eACTFLAG flagFilterNone,
		eACTFLAG flagFilterAny2
	);
	void drawTreeEvent1();
	void drawTreeEvent2();

	void recursiveExec0CoveredPause();
	void drawManyCoveredPause(
		eACTFLAG flagFilterAny1,
		int      drawArg1,
		int      drawArg2,
		eACTFLAG flagFilterAll,
		unsigned otherBitfieldFilterAny,
		eACTFLAG flagFilterNone,
		eACTFLAG flagFilterAny2
	);
	void drawTreeCoveredPause1();
	void drawTreeCoveredPause2();

	void recursiveExec0FreezeCam();
	void drawManyFreezeCam(
		eACTFLAG flagFilterAny1,
		int      drawArg1,
		int      drawArg2,
		eACTFLAG flagFilterAll,
		unsigned otherBitfieldFilterAny,
		eACTFLAG flagFilterNone,
		eACTFLAG flagFilterAny2
	);
	void drawTreeFreezeCam1();
	void drawTreeFreezeCam2();

	void recursiveExec0UncoveredPause();
	void drawManyUncoveredPause(
		eACTFLAG flagFilterAny1,
		int      drawArg1,
		int      drawArg2,
		eACTFLAG flagFilterAll,
		unsigned otherBitfieldFilterAny,
		eACTFLAG flagFilterNone,
		eACTFLAG flagFilterAny2
	);
	void drawTreeUncoveredPause1();
	void drawTreeUncoveredPause2();

	void       insertActionTreeSub(CActBase * lpSibling, CActBase * lpParent);
	void       deleteActionChild(CActBase * lpChild);
	CActBase * getParentAction();

	void SetDelete(CActBase * lpAct);
	void SetDeleteChild(CActBase * lpChild);

	// Each frame, one of these trios of methods is called depending on
	// which state the game is in
	// Default implementation of each does nothing; inheriting objects
	// override these methods to run some code during each phase of each
	// frame.
	virtual void Exec0Default();
	virtual void Exec1Default();
	virtual void DrawListDefault(unsigned);

	virtual void Exec0Event();
	virtual void Exec1Event();
	virtual void DrawListEvent(unsigned);

	virtual void Exec0CoveredPause();
	virtual void Exec1CoveredPause();
	virtual void DrawListCoveredPause(unsigned);

	virtual void Exec0FreezeCam();
	virtual void Exec1FreezeCam();
	virtual void DrawListFreezeCam(unsigned);

	virtual void Exec0UncoveredPause();
	virtual void Exec1UncoveredPause();
	virtual void DrawListUncoveredPause(unsigned);

	void recursiveExec1Default();
	void recursiveExec1Event();
	void recursiveExec1CoveredPause();
	void recursiveExec1FreezeCam();
	void recursiveExec1UncoveredPause();

	void insertActionTree(CActBase * lpParent);

	CActBase(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

// There's a big array of possible arguments for draw methods with these
struct SDrawFuncArgs {
	eACTFLAG flagFilterAny;
	int      arg1;
	int      arg2;
};
extern SDrawFuncArgs drawFuncArgs[14]; // the draw passes CActMan::drawMany runs per camera

// Base class of objects serving as the head of a tree of objects to draw
// recursively
struct CDrawBase : CActBase {
	float    cameraPosition[3];
	float    savedCameraPosition_MAYBE[3];
	float    cameraTarget[3];
	float    savedCameraTarget_MAYBE[3];
	unsigned cameraFov;
	unsigned savedCameraFov_MAYBE;
	unsigned cameraRoll;
	unsigned savedCameraRoll_MAYBE;
	D3DRECT  m_Viewport;
	eACTID   m_SomeActID;

	void copySomeVectors();
	CDrawBase(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

// Seems to only be used as a parent class of CPlayer
struct CPlayerBase : CActBase {
	unsigned unknown0x44;
	unsigned unknown0x48;

	CPlayerBase(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
};

// Top-level globally-accessible "god object" that runs the main loop and
// provides global access to most other objects and many variables
enum eDRAWMODE : int {
	eDRAWMODE_YES,
	eDRAWMODE_WAITVBLANK,
	eDRAWMODE_NO
};

enum eGLOBAL : int {
	eGLOBAL_NEXTSEQUENCEMETHOD             =   0,

	eGLOBAL_CHAPTER                        =   2,
	eGLOBAL_MISSIONDIGITS34                =   3,
	eGLOBAL_NEXTMISSIONDIGITS34            =   4,
	eGLOBAL_MENUSELECTEDCHAPTER            =   5,
	eGLOBAL_MENUSELECTEDMISSIONDIGITS34    =   6,

	eGLOBAL_NUMBEROFPLAYERCAMERASALLOCATED =  12,
	eGLOBAL_CHARID_P1                      =  13,
	eGLOBAL_CHARID_P2                      =  14,
	eGLOBAL_CHARID_P3                      =  15,
	eGLOBAL_CHARID_P4                      =  16,

	eGLOBAL_CHARID_ALSO_MAYBE              =  45,

	eGLOBAL_SPAWNPOSINDEX_BASE             =  77,

	eGLOBAL_SPAWNPOSINDEX_MAX              = 108,
	eGLOBAL_SOMEPERPLAYERALLOCATEDMEMBER   = 109,

	eGLOBAL_ENDPOS                         = 141,

	eGLOBAL_CONTROLLER_BASE                = 173,

	eGLOBAL_CONTROLLER_MAX                 = 204,

	eGLOBAL_SETBYMSSNMGR_BASE              = 333,

	eGLOBAL_SETBYMSSNMGR_MAX               = 336,
	eGLOBAL_SOMESTAMINA_BASE               = 337,
	eGLOBAL_SOMESTAMINA_MAX                = 368,

	eGLOBAL_SAVEDCANCOUNT                  = 370,
	eGLOBAL_SOMETHINGPERCONTROLLER_BASE    = 371,

	eGLOBAL_SPAWNPOSINDEXALSO_MAYBE        = 408,
	eGLOBAL_NEXTDIRECTORSWITCHERFUNC2      = 409,
	eGLOBAL_FREEMARK                       = 410,
	eGLOBAL_EXITMISSION_MAYBE              = 411,

	eGLOBAL_MISSIONFLAGS1                  = 414,

	eGLOBAL_GARAGEINDEX_MAYBE              = 424,

	eGLOBAL_ROBOYEXITTYPE                  = 426,

	eGLOBAL_SOMECHARID                     = 428,

	eGLOBAL_SAVELOADERR                    = 434,
	eGLOBAL_MARKDEFAULTLOADED_MAYBE        = 453,

	eGLOBAL_ISENDING                       = 459,
	eGLOBAL_TITLEMENUSELECTION             = 460,
	eGLOBAL_CNT                            = 461
};

struct CActMan {
	char         unknown0x4[4];
	unsigned     m_musashiWindow;
	unsigned *   m_musashiInstance;
	HRESULT      m_InitState;
	unsigned     unknown0x14;
	BOOL         m_bDrawProfilingInfo;
	int          m_bRunExtraDrawListCodeNoDemo_MAYBE;
	BOOL         m_bLogosStarted;
	BOOL         m_bFatal;

	D3DCOLOR     m_Color;
	D3DCOLOR     m_AmbientColor;
	D3DCOLOR     m_ShadowColor;
	D3DCOLOR     m_BgColor;
	D3DCOLOR     m_BgColorFallback;
	BOOL         m_bUseFallbackBgColor;

	// Game state used to select CActBase methods to call in main loop
	// If multiple states are activated, the precedence is
	//     coveredPause > Event > FreezeCam > UncoveredPause > Default
	BOOL         m_bCoveredPause;   // Game paused with world not visible
	BOOL         m_bEvent;          // Events/Cutscenes
	BOOL         m_bFreezeCam;      // Time-frozen camera shots
	BOOL         m_bUncoveredPause; // Game paused with world visible, or
	                                // automatic pause at start of mission

	BOOL         m_bCoveredPauseNextFrame;
	BOOL         m_bNoCoveredPauseNextFrame;
	BOOL         m_bEventNextFrame;
	BOOL         m_bNoEventNextFrame;
	BOOL         m_bFreezeCamNextFrame;
	BOOL         m_bNoFreezeCamNextFrame;
	BOOL         m_bUncoveredPauseNextFrame;
	BOOL         m_bNoUncoveredPauseNextFrame;

	BOOL         m_bDrawChildren;
	BOOL         m_bSkipDraw;
	BOOL         m_bRunSomeExtraDrawListCode;
	SGraphicsPerformanceCounters m_PerfCounters;

	eDRAWMODE m_DrawMode;

	// Globally accessible objects and variables
	CActBase  *   m_lpActTbl[ACTID_CNT];
	DWORD         m_Globals[GLOBAL_CNT]; // Items may be any 32-bit type, e.g. ptr

	CDrawBase *   m_lpCamRoot;
	CDrawBase * * m_lplpCamPtr;

	CActBase  *   m_lpDrawRoot;
	CActBase  * * m_lplpDrawPtr;

	CActBase  *   m_lpDrawSortRoot;
	CActBase  * * m_lplpDrawSortPtr;

	CActBase  *   m_lpDrawSortBinRoots[256];
	CActBase  * * m_lplpDrawSortBinPtrs[256];

	unsigned unknown0x87B4;

	LARGE_INTEGER m_ExecPerfCount;
	LARGE_INTEGER m_DrawPerfCount;

	unsigned     unknown0x87C8;
	unsigned     unknown0x87CC;
	DWORD        m_dwFrameCount_MAYBE;
	unsigned     unknown0x87D4;
	unsigned     unknown0x87D8;
	CActBase  *  m_lpActExecRoot;
	DWORD        m_dwAnimCount_MAYBE;
	DWORD        m_dwAnimStep_MAYBE;
	DWORD        m_dwActCount;
	CDrawBase *  m_pCurrentDraw;
	eACTID       m_CurrentDrawActID;
	eACTID       m_CurrentDrawSomeActID;
	float        m_mParentMatrix[16];
	unsigned     m_depthBufferKey0_MAYBE;
	unsigned     m_depthBufferKey1_MAYBE;

	CActMan(unsigned *, unsigned);
	virtual ~CActMan();
	void ActionExec();
	void drawOne(CActBase * lpAct, unsigned);
	void drawListSub(
		eACTFLAG flagFilterAny1,
		int      drawArg1,
		int      drawArg2,
		eACTFLAG flagFilterAll,
		unsigned otherBitfieldFilterAny,
		eACTFLAG flagFilterNone,
		eACTFLAG flagFilterAny2
	);
	void drawTree1(CActBase * lpAct);

	void setCoveredPauseNextFrame  (BOOL bVal);
	void setEventNextFrame         (BOOL bVal);
	void setFreezeCamNextFrame     (BOOL bVal);
	void setUncoveredPauseNextFrame(BOOL bVal);

	void DrawChildren();
	void DrawSkip();
	void Fatal();
	void SetDrawMode(eDRAWMODE Mode);

	void  SetGlobal(eGLOBAL Index, DWORD dwVal);
	DWORD GetGlobal(eGLOBAL Index);

	void InsertDrawList(CActBase * lpAct);
	void DeleteDrawList(CActBase * lpAct);

	void       InsertActionExecList(eACTID ActID , CActBase * lpAct);
	void       FreeActID           (eACTID ActID);
	CActBase * GetAction           (eACTID ActID);
	int        GetFreeActionID     (eACTID Min   , eACTID Max);
	BOOL       ActionIDAvail       (eACTID ActID);
	void       SwapActID           (eACTID ActID1, eACTID ActID2);

	void ClearScreen();
	void EnableSomeExtraDrawListCode();
	void SetLogosStarted(BOOL bVal);

	void       initSortDrawList();
	CActBase * getSortList();
	void       InsertDrawSortList(CActBase * lpAct);
	void       SortListSub(DWORD dwSortKeyBitOffset);

	void SetFallbackBgColor(D3DCOLOR Color, BOOL bUseFallback);
	void Init();
	void drawMany(eACTFLAG flagFilterAll, BOOL);
	void sortDrawList();
	void drawSub();
	void draw();
	void IdleSub();
	int  Idle();
};
extern CActMan * g_lpActMan;

// Root of the exec GameObj tree
struct CActRoot : CActBase {
	CActRoot(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CActRoot();
};

void SetActionDelete(eACTID ActID);


#endif
