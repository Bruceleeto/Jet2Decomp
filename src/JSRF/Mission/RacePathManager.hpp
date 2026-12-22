/* JSRF Decompilation: JSRF/Mission/RacePathManager.hpp
Types of the object at 0x00066BB0:
CSysRacePathManager (race paths and the members that run them),
the controller rumble player CRumble, CSaveMenu, GraphicsSettings, the
skinned-model Progress CSkinProgress, StageBin, CStageRegions (CStageRegions.hpp)
and CTalkRegistry.

Pointers inside the
stage files are offsets until StageBin::StageBin relocates them, so those
fields are OffPtr (CResourceManager.hpp).
*/

#ifndef RACEPATHMANAGER_HPP
#define RACEPATHMANAGER_HPP

#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"
#include "../Effect/CLensFlare.hpp" // Progress
#include <xtl.h>
#include "../Files/CResourceManager.hpp"
#include "../Stage/CSysBoxRegionManager.hpp"
#include "../Event/CSysCameraRegionManager.hpp"
#include "../Stage/CSysChallengeRegionManager.hpp"
#include "../Stage/CSysRouteSectionManager.hpp"
#include "../Stage/ExitNameRegionManager.hpp"
#include "../Effect/LightStack.hpp"
#include "../../MUSASHI/CDrawFactory.hpp"
#include "../../MUSASHI/CMGameGL.hpp"

// Race paths //////////////////////////////////////////////////////////////////

#include "../../MUSASHI/CollisionPlane.hpp"

// One section of a race path (0x6C bytes): two planes and a position
struct RaceSection {
	TrianglePlane a;        // 0x00
	TrianglePlane b;        // 0x30
	D3DVECTOR     position; // 0x60
};

// A section as read from the mission data (0x40 bytes)
struct RaceSectionSource {
	D3DVECTOR p0;
	D3DVECTOR p1;
	D3DVECTOR p2;
	D3DVECTOR p3;
	D3DVECTOR position; // 0x30
	DWORD     unused_0x3C;
};
struct RacePathSource {
	RaceSectionSource * sections;
	UINT                    count;
};

// 0x14 bytes
struct RacePath {
	RaceSection *               sections;        // 0x00
	UINT                            lapLength_MAYBE; // 0x04, number of sections
	int                             lapCounting;        // nonzero: lap counting path
	RacePath ** prevNext;        // 0x0C
	RacePath *  next;            // 0x10
};

// 0x58 bytes
struct CSysRacePathManagerMember {
	SegmentRecord                 line;      // 0x00
	BOOL                         crossed;   // 0x30, a section was crossed this frame
	D3DVECTOR                    normal;    // 0x34, normal of the crossed plane
	int                          countLaps;  // nonzero: count laps
	int                          section;   // 0x44, current section
	float                        distance;  // 0x48, to the current section
	int                          lap;       // 0x4C
	CSysRacePathManagerMember ** prevNext;  // 0x50
	CSysRacePathManagerMember *  next;      // 0x54
};

// MUSASHI geometry helpers (fastcall: first two arguments in ecx, edx)

struct CSysRacePathManager {
	RacePath *   paths;       // 0x04
	RacePath **  pathsTail;   // 0x08
	CSysRacePathManagerMember *      members;     // 0x0C
	CSysRacePathManagerMember **     membersTail; // 0x10

	CSysRacePathManager() : paths(NULL), pathsTail(&paths), members(NULL), membersTail(&members) { }
	virtual ~CSysRacePathManager();

	RacePath * AddRacePath(RacePathSource * source, int lapCounting);
	void freeRacePath(RacePath * racePath);
	CSysRacePathManagerMember * addMember(int countLaps);
	void RemoveMember(CSysRacePathManagerMember * member);
	void calledDuringExec();
	int  getLapLength_MAYBE();
	// The body is CSysPlaneRegionManager::SetMemberSegment's, folded with it
	void SetMemberSegment(CSysRacePathManagerMember * member, D3DVECTOR * previous, D3DVECTOR * position);
};
extern CSysRacePathManager g_RacePathManager;

// Controller rumble ///////////////////////////////////////////////////////////

// A rumble key: motor speed at a frame
struct RumbleKey {
	USHORT time;
	USHORT value;
};
struct RumblePattern {
	UINT            length; // frames
	RumbleKey * left;
	RumbleKey * right;
};
// Built-in patterns at 0x001FB93C, indexed by the pattern number Start takes
extern RumblePattern * g_rumblePatterns[];

// Request handed to the controller device (its slot 20 sets it as a property)
struct RumbleRequest {
	DWORD size;
	DWORD headerSize;
	DWORD object;
	DWORD how;
	DWORD left;     // 0x10
	DWORD right;    // 0x14
};
// The controller device
#include "../../MUSASHI/ControllerCOM_MAYBEInterface.hpp"
// The property the rumble request sets (the device's slot 20)
extern const IID g_rumbleProperty;

extern UINT g_activeController_MAYBE;

// The rumble player at 0x00251F2C, one pattern per controller
struct CRumble {
	RumblePattern * pattern[4]; // 0x00
	float               time[4];    // 0x10, frames since the start
	UINT                last[4];    // 0x20, last motor speeds sent

	void Start(UINT controller, int pattern, RumblePattern * custom);
	UINT GetSpeeds(int controller);
	void Advance(int controllerIndex);
	void Update(int controllerIndex, DWORD deviceIndex, IInputDevice * device);
};
extern CRumble g_rumble;

// Save menu ///////////////////////////////////////////////////////////////////

// One of the three menus of CSaveMenu (0x10 bytes; CSaveMenu::menus)
struct SaveMenuList {
	DWORD id;       // 0, 1, 2
	int   count;    // 0x04, number of items
	int   cursor;   // 0x08
	int   parentMenu_MAYBE; // 0x0C, the menu this one returns to, -1 for the first
};
// An item of a menu (0x20 bytes)
struct SaveMenuItem {
	int   index;    // 0x00
	int   next;     // 0x04, menu to go to
	BOOL  enabled;  // 0x08
	DWORD slotUsed_MAYBE; // 0x0C, set for the items of menu 1
	int   link[4];  // 0x10, neighbouring items of menu 0 (cursor moves)
};
#include "../Hud/RepeatTimer.hpp"
// Items of menu 0 (nine), copied by the constructor
extern SaveMenuItem g_saveMenuItemTemplate[9];
// Header index of each item of menu 0
extern int g_saveMenuHeaderIndices[];

// Start of the save file buffer; three encoded saves follow at 0x4C
struct SaveFile {
	BYTE         magic[4];  // "JSRF"
	DWORD        pad_0x04[6];
	SaveSlot slots[3];  // 0x1C
};

// Messages by language (char **[5])
extern char ** ioMessages[5];
void ShowMessage(char * msg, int timeout, DWORD flags, int controllerThatCanDismiss);
int  getSomeUnknownAllocated_0x6Field();
BOOL IsMessageBoxAbsent();
extern char g_saveFileName[]; // "JSRFDATA.SAV"
void showReconnectNMessage(UINT controllerId);
void showReconnectControllerMessage();

// Child actions of the save menu, created by ShowMenu
#include "../Menu/CSaveFileMenu.hpp"
#include "../Menu/CSaveSlots.hpp"
#include "../Menu/CSaveConfirmMenu.hpp"

#include "../Menu/CSaveMenu.hpp"

// Graphics settings ///////////////////////////////////////////////////////////

struct SGraphicsSetting {
	unsigned    countedIfZero;
	char      * name;
	float       unknown[3];
	float       value;
	unsigned    index;
};
enum eGRAPHICSSETTINGTYPE : int {
	eGRAPHICSSETTINGTYPE_WARP,
	eGRAPHICSSETTINGTYPE_WARP_X,
	eGRAPHICSSETTINGTYPE_WARP_Y,
	eGRAPHICSSETTINGTYPE_WARP_Z,
	eGRAPHICSSETTINGTYPE_GO,
	eGRAPHICSSETTINGTYPE_MEMORY,
	eGRAPHICSSETTINGTYPE_DRAW,
	eGRAPHICSSETTINGTYPE_COLOR,
	eGRAPHICSSETTINGTYPE_COLOR_R,
	eGRAPHICSSETTINGTYPE_COLOR_G,
	eGRAPHICSSETTINGTYPE_COLOR_B,
	eGRAPHICSSETTINGTYPE_AMBIENT,
	eGRAPHICSSETTINGTYPE_AMBIENT_R,
	eGRAPHICSSETTINGTYPE_AMBIENT_G,
	eGRAPHICSSETTINGTYPE_AMBIENT_B,
	eGRAPHICSSETTINGTYPE_SHADOWCOLOR,
	eGRAPHICSSETTINGTYPE_SHADOWCOLOR_A, // 0x10
	eGRAPHICSSETTINGTYPE_SHADOWCOLOR_R,
	eGRAPHICSSETTINGTYPE_SHADOWCOLOR_G,
	eGRAPHICSSETTINGTYPE_SHADOWCOLOR_B,
	eGRAPHICSSETTINGTYPE_BGCOLOR,
	eGRAPHICSSETTINGTYPE_BGCOLOR_R,
	eGRAPHICSSETTINGTYPE_BGCOLOR_G,
	eGRAPHICSSETTINGTYPE_BGCOLOR_B,
	eGRAPHICSSETTINGTYPE_MIPMAPLOD,
	eGRAPHICSSETTINGTYPE_MIPMAPLOD_BIAS,
	eGRAPHICSSETTINGTYPE_G_CONTRAST,
	eGRAPHICSSETTINGTYPE_G_CONTRAST_R,
	eGRAPHICSSETTINGTYPE_G_CONTRAST_G,
	eGRAPHICSSETTINGTYPE_G_CONTRAST_B,
	eGRAPHICSSETTINGTYPE_G_LUMINANCE,
	eGRAPHICSSETTINGTYPE_G_LUMINANCE_R,
	eGRAPHICSSETTINGTYPE_G_LUMINANCE_G, // 0x20
	eGRAPHICSSETTINGTYPE_G_LUMINANCE_B,
	eGRAPHICSSETTINGTYPE_GRIND,
	eGRAPHICSSETTINGTYPE_GRIND_NS,
	eGRAPHICSSETTINGTYPE_GRIND_XS,
	eGRAPHICSSETTINGTYPE_GRIND_NR,
	eGRAPHICSSETTINGTYPE_GRIND_XR,
	eGRAPHICSSETTINGTYPE_GIZA_NO,
	eGRAPHICSSETTINGTYPE_GIZA_NO_T,
	eGRAPHICSSETTINGTYPE_GIZA_SPEED,
	eGRAPHICSSETTINGTYPE_GIZA_SPEED_R,
	eGRAPHICSSETTINGTYPE_GIZA_SPEED_T,
	eGRAPHICSSETTINGTYPE_GIZA_SPEED_S,
	eGRAPHICSSETTINGTYPE_GIZA_GRIND,
	eGRAPHICSSETTINGTYPE_GIZA_GRIND_R,
	eGRAPHICSSETTINGTYPE_GIZA_GRIND_T,
	eGRAPHICSSETTINGTYPE_GIZA_GRIND_S, // 0x30
	eGRAPHICSSETTINGTYPE_GIZA_NORMAL,
	eGRAPHICSSETTINGTYPE_GIZA_NORMAL_R,
	eGRAPHICSSETTINGTYPE_GIZA_NORMAL_T,
	eGRAPHICSSETTINGTYPE_GIZA_NORMAL_S,
	eGRAPHICSSETTINGTYPE_GIZA_SDASH,
	eGRAPHICSSETTINGTYPE_GIZA_SDASH_R,
	eGRAPHICSSETTINGTYPE_GIZA_SDASH_T,
	eGRAPHICSSETTINGTYPE_GIZA_SDASH_S,
	eGRAPHICSSETTINGTYPE_GIZA_CAMZ,
	eGRAPHICSSETTINGTYPE_GIZA_CAMZ_ND,
	eGRAPHICSSETTINGTYPE_GIZA_CAMZ_XD,
	eGRAPHICSSETTINGTYPE_GIZA_CAMZ_NR,
	eGRAPHICSSETTINGTYPE_GIZA_CAMZ_XR,
	eGRAPHICSSETTINGTYPE_GIZA_CAMTRT,
	eGRAPHICSSETTINGTYPE_GIZA_CAMTRT_ND,
	eGRAPHICSSETTINGTYPE_GIZA_CAMTRT_XD, // 0x40
	eGRAPHICSSETTINGTYPE_GIZA_CAMTRT_NR,
	eGRAPHICSSETTINGTYPE_GIZA_CAMTRT_XR,
	eGRAPHICSSETTINGTYPE_GIZA_CAMANG_NA,
	eGRAPHICSSETTINGTYPE_GIZA_CAMANG_XA,
	eGRAPHICSSETTINGTYPE_GIZA_CAMANG_NR,
	eGRAPHICSSETTINGTYPE_GIZA_CAMANG_XR,
	eGRAPHICSSETTINGTYPE_GIZA_MESH,
	eGRAPHICSSETTINGTYPE_GIZA_MESH_IP,
	eGRAPHICSSETTINGTYPE_GIZA_MESH_AP,
	eGRAPHICSSETTINGTYPE_GIZA_MESH_BA,
	eGRAPHICSSETTINGTYPE_GIZA_CAMALPHA,
	eGRAPHICSSETTINGTYPE_GIZA_CAMALPHA_ENABLE,
	eGRAPHICSSETTINGTYPE_DIST,
	eGRAPHICSSETTINGTYPE_FOG,
	eGRAPHICSSETTINGTYPE_FOG_ENABLE,
	eGRAPHICSSETTINGTYPE_FOG_R, // 0x50
	eGRAPHICSSETTINGTYPE_FOG_G,
	eGRAPHICSSETTINGTYPE_FOG_B,
	eGRAPHICSSETTINGTYPE_FOG_RANGE,
	eGRAPHICSSETTINGTYPE_FOG_RANGE_NEAR,
	eGRAPHICSSETTINGTYPE_FOG_RANGE_FAR,
	eGRAPHICSSETTINGTYPE_POWER,
	eGRAPHICSSETTINGTYPE_WIRE_FRAME,
	eGRAPHICSSETTINGTYPE_WIRE_FRAME_ENABLE,
	eGRAPHICSSETTINGTYPE_TEXTURE,
	eGRAPHICSSETTINGTYPE_TEXTURE_NO,
	eGRAPHICSSETTINGTYPE_SCREENGAUGE,
	eGRAPHICSSETTINGTYPE_SCREENGAUGE_ENABLE,
	eGRAPHICSSETTINGTYPE_OWARI,
	eGRAPHICSSETTINGTYPE_COUNT
};

// The graphics settings
struct GraphicsSettings {
	float *             settings;               // 0x00, one per eGRAPHICSSETTINGTYPE
	UINT                settingsArrSizeInBytes; // 0x04
	DWORD               unknown1;
	DWORD               unknown2;
	UINT                srcArrZeroCnt;          // 0x10
	SGraphicsSetting ** srcItemsMarked0;        // 0x14
	UINT *              offsetsFromPrevSrcItemMarked0; // 0x18

	GraphicsSettings();
	~GraphicsSettings() {
		VirtualFree(this->settings, 0, 0x8000);
	}
	float getGraphicsSetting(eGRAPHICSSETTINGTYPE setting);
};
extern GraphicsSettings g_graphicsSettings;
extern SGraphicsSetting g_graphicsSettingsSource[19][5];

// Skinned models //////////////////////////////////////////////////////////////

// Vertex of the models as read (0x18 bytes) and as built (0x24 bytes, with
// the index of the node's matrix)
struct SkinSourceVertex {
	D3DVECTOR position;
	D3DVECTOR normal;
};
struct SkinVertex {
	D3DVECTOR position; // 0x00
	DWORD     matrix;   // 0x0C
	D3DVECTOR normal;   // 0x10
	DWORD     pad_0x1C[2];
};

// The list objects of MUSASHI: a CSkinProgress without flag 2 draws through one (from slot 0x20 of the source)
#include "../../MUSASHI/CMeshList.hpp"

// A Progress that draws a skinned model (vtable 0x001CC12C, 0x84 bytes)
struct CSkinProgress : Progress {
	float shaderX_MAYBE;
	DWORD flags_MAYBE;
	float shaderZ_MAYBE;
	BOOL  scaledPassNext; // which pass DrawAt draws next

	CSkinProgress();
	virtual ~CSkinProgress();
	virtual void Create(CMGameGL * gl, CDrawFactory * source, ProgressNode * nodes);
	virtual void DrawAt(Progress * other);
	virtual int  Free();
	virtual void FreeMesh(ProgressMesh * mesh);

	void CreateSingleBuffer(CMGameGL * gl, ProgressNode * nodes, ProgressMesh * mesh);
	void DrawScaledMeshes(CMGameGL * gl, Progress * other);
	void DrawMeshes(CMGameGL * gl, Progress * other);
	void DrawSingleBuffer(CMGameGL * gl, ProgressMatrix * matrices);
};

// Shader tables of CMusashi::CreateShaders (declarations and functions)
extern DWORD g_progressLayouts[4];
extern DWORD g_bigLayouts[2];
extern DWORD g_secondTextureLayouts[4];
extern DWORD g_weightedLayouts[4];
extern void * g_plainPrograms_MAYBE[9];
extern void * g_bigPrograms[2][9];
extern void * g_skinPrograms[4];
extern void * g_scaledPrograms[4];
extern void * g_progressScaledPrograms[4];
extern void * g_weightedPrograms[4][9];
extern void * g_secondTexturePrograms[4][9];
extern void * g_progressPrograms[4][9];
extern DWORD g_batchProgram[];
extern DWORD g_listProgram_MAYBE[];
extern BYTE g_pixelProgram0[];
extern BYTE g_pixelProgram1[];
extern BYTE g_pixelProgram2[];
extern BYTE g_pixelProgram3[];
extern BYTE g_pixelProgram4[];
extern BYTE g_pixelProgram5[];
extern BYTE g_pixelProgram6[];
extern BYTE g_pixelProgram7[];
extern BYTE g_pixelProgram8[];
extern BYTE g_pixelProgram9[];
extern BYTE g_pixelProgram10[];
// Vertex shader constant of DrawSingleBuffer
extern float g_shaderConstants_MAYBE[4];

// Stage data //////////////////////////////////////////////////////////////////

// Pointers in the stage files are stored as offsets and relocated in place
// by StageBin::StageBin (OffPtr: CResourceManager.hpp).

// Collision data (StageBin::collisions)
struct CollisionGroup {
	BYTE   pad_0x00[0x58];
	OffPtr vertices; // 0x58
	DWORD  unused_0x5C;
	OffPtr edges;    // 0x60
	BYTE   pad_0x64[0x0C];
};
struct CollisionSet {
	BYTE   pad_0x00[0x18];
	OffPtr groups;     // 0x18, CollisionGroup[]
	UINT   groupCount; // 0x1C
};
struct StageCollisions {
	OffPtr sets;  // CollisionSet[]
	UINT   count;
};

// Rails (StageBin::fileRails): 0x400 lists of offsets to items
struct RailList {
	OffPtr items; // OffPtr[]
	UINT   count;
};
struct StageRails {
	OffPtr lists; // RailList[0x400]
};

// An object of the stage (0x50 bytes)
struct StageObject {
	float matrix[16];
	int   model;      // 0x40, index into StageBin::models
	int   type;       // 0x44: 0 drawn as is, 1 sorted, 2 with its matrix, 3 transparent
	DWORD unused_0x48;
	float modelValue_MAYBE;   // given to the model as Progress::+0x5C
};
struct StageObjectGroup {
	OffPtr objects; // StageObject[]
	UINT   count;
};
// Zones of a visual region: values near a point, blended out to a radius
struct ColourZone {   // 0x40 bytes
	D3DVECTOR position;
	float     inner;      // 0x0C
	float     outer;      // 0x10
	float     inside[4];  // 0x14
	float     outside[4]; // 0x24
	DWORD     pad_0x34[3];
};
struct DirectionZone { // 0x30 bytes
	D3DVECTOR position;
	float     inner;       // 0x0C
	float     outer;       // 0x10
	D3DVECTOR inside;      // 0x14
	D3DVECTOR outside;     // 0x20
	DWORD     unused_0x2C;
};
struct LightZone {     // 0x80 bytes
	D3DVECTOR position;
	float     inner;       // 0x0C
	float     outer;       // 0x10
	D3DVECTOR direction;   // 0x14, inside
	D3DVECTOR direction2;  // 0x20, outside
	float     value;       // 0x2C, inside
	float     value2;      // 0x30, outside
	float     colour[4];   // 0x34
	float     colour2[4];  // 0x44
	float     ambient[4];  // 0x54
	float     ambient2[4]; // 0x64
	float     scale;       // 0x74, 1 / (outer - inner)
	DWORD     pad_0x78[2];
};
// A sub-region of a visual region (0x90 bytes), tested like the region
struct StageSubRegion {
	D3DVECTOR bounds[12];
};
// A visual region of the stage (0x154 bytes)
struct StageVisual {
	D3DVECTOR bounds[12];     // 0x00, tested with someVecsDirectionCheck
	OffPtr    subs;           // 0x90, 0x90 bytes each
	UINT      subCount;       // 0x94
	OffPtr    visible;        // 0x98, UINT[]: regions visible from here
	UINT      visibleCount;   // 0x9C
	D3DVECTOR direction;      // 0xA0
	D3DCOLOR  colour;         // 0xAC
	DWORD     specular1_MAYBE;
	D3DCOLOR  colour2;        // 0xB4
	DWORD     specular2_MAYBE;
	D3DVECTOR direction2;     // 0xBC
	D3DCOLOR  lightColour;    // 0xC8
	D3DCOLOR  ambient;        // 0xCC
	float     value;          // 0xD0
	BOOL      fogEnable;      // 0xD4
	DWORD     fog[3];         // 0xD8
	float     fogDensity;     // 0xE4
	DWORD     key100Index;
	DWORD     key101Index;
	OffPtr    directionZones; // 0xF0, DirectionZone[]
	UINT      directionZoneCount;
	OffPtr    colourZones;    // 0xF8, ColourZone[]
	UINT      colourZoneCount;
	OffPtr    colourZones2;   // 0x100, ColourZone[]
	UINT      colourZoneCount2;
	OffPtr    lightZones;     // 0x108, LightZone[]
	UINT      lightZoneCount;
	DWORD     missionValue_MAYBE;
	BYTE      pad_0x114[0x40];
};
struct StageVisuals {
	OffPtr groups;  // StageObjectGroup[count]
	OffPtr regions; // StageVisual[count]
	UINT   count;
};

// Header of the stage file
struct StageBinFile {
	DWORD collisions; // 0x00, offsets from the header
	DWORD unused_0x04;
	DWORD rails;      // 0x08
	DWORD railOffsetLimit;   // rail items below this are offsets
	DWORD visuals;    // 0x10
	DWORD unused_0x14;
	UINT  modelCount; // 0x18
	UINT  groupModelSets[33]; // 0x1C: first model set of each group; [2] is also the model set count
};

// A model of the stage (0x14 bytes)
struct StageModel {
	DWORD      kind;
	void *     textures; // 0x04
	BOOL       lighting; // 0x08
	Progress * progress; // 0x0C
	int        refs;     // 0x10
};
struct StageModelList {
	UINT count;
	UINT models[1];
};
struct StageModelSet {
	StageModelList * list;
	DWORD                handle;
};
// A sorted object (StageBin::draws, 0x10 bytes)
struct StageDraw {
	StageObject * object;
	float             depth;
	DWORD             key;    // 0x08, radix sort key
	StageDraw *   next;   // 0x0C
};

// A chunk of the stage texture file: a list of sub chunks
struct BinEntry {
	DWORD offset; // from the chunk
	DWORD next;   // offset of the next entry from the chunk
	DWORD size;
	DWORD unused_0x0C;
};
struct BinChunk {
	DWORD        unused_0x00;
	UINT         count;     // 0x04
	DWORD        pad_0x08[2];
	BinEntry first;     // 0x10
};

void __stdcall RelocateEntries(void * file);
void __stdcall RelocateModels(void * table, void * models);
BOOL someVecsDirectionCheck(D3DVECTOR * ref, D3DVECTOR * volume);
float       __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);
float __cdecl fmin(float x, float y);
float __cdecl fmax(float x, float y);
int rint(float x);
extern BOOL g_lighting;
extern BOOL g_alphaBlendEnabled;
extern BOOL g_fogEnable;
extern DWORD g_specularEnable;
extern int g_texIndexPerStage[4];
// Speeds handed to addModOrClamp by StageBin::AddTextureAnimations
extern float g_textureAnimIncrements[5];
// Light settings used outside every region
extern LightSettings g_defaultLightSettings;

// StageBin (vtable 0x001CC154, 0xC4C bytes)
struct StageBin {
	UINT                  modelCnt;     // 0x04
	StageCollisions * collisions;   // 0x08
	StageRails *      fileRails;    // 0x0C
	StageVisuals *    fileVisuals;  // 0x10
	StageModel *      models;       // 0x14
	StageModelSet *   modelSets;    // 0x18
	StageDraw *       draws;        // 0x1C
	UINT                  drawCount;    // 0x20
	StageDraw *       drawList;     // 0x24
	StageDraw * *     drawTail;     // 0x28
	StageDraw *       buckets[256]; // 0x2C
	StageDraw * *     bucketTails[256]; // 0x42C
	Progress *            progresses[10][5]; // 0x82C
	void *                textures[10][5];   // 0x8F4
	short *               textureAnims[10][5];
	float                 animFrames[10][5];
	void *                stageTBinBuf;      // 0xB4C
	DWORD                 extraTextures[40];
	UINT                  extraTextureCount;
	DWORD                 key100Handles[10];
	DWORD                 key101Handles[10];
	int                   animGroup;
	StageBinFile *    fileBuf;           // 0xC48

	StageCollisions * GetCollisions();   // the body is CCarriedBall::GetSecondDWORDMember's, folded with it
	StageRails * GetRails();             // the body is CSaveData::GetSpawnPosIndex's, folded with it

	StageBin(void * stgBinBuf);
	virtual ~StageBin();

	BOOL IsGroupLoaded(int group);
	void ReleaseGroup(int group);
	void KeepTextureAnimations(void * stageTBinBuf);
	void LoadExtraModels(void * stageTBinBuf);
	void SetAnimGroup(int group);
	StageVisuals * GetVisuals();
	void SetExtraTextures();
	void AddTextureAnimations();
	void DrawSorted();
	void RadixPass(UINT shift);
	void LoadModelSet(UINT modelSet, UINT * record);
	void DrawStatic();
	void DrawTransparent();
	void DrawOwnMatrix();
	float ListSorted();
};

// CTalkRegistry (0x14 bytes, no vtable) at 0x0020C750: talk
// characters and the trigger regions tested against them
struct TalkTrigger {
	D3DVECTOR         position;
	int               index;
	int               character;   // 0x10
	int               characterIndex;
	BOOL              touched_MAYBE;
	BOOL              entered_MAYBE;
	BOOL              noEvent_MAYBE;
	int               characterId;    // character id to match
	BOOL              exclusive_MAYBE;
	BOOL              entering_MAYBE;
	BOOL              matchId_MAYBE;
	TalkTrigger * next;        // 0x34
};
// An entry of a talk character (0x48 bytes): an actor id and its placement
struct TalkEntry {
	int   id;        // character id, -1 for none
	DWORD stateArgs_MAYBE;  // the low word + 6 and the high word + 1 go to the player state
	float matrix[16]; // 0x08
};
// A talk character of the mission data (0x170 bytes)
struct TalkCharacter {
	BOOL  boundsOnly_MAYBE;
	int   event;        // -1: no event
	BYTE  matrix[0x40];
	D3DVECTOR bounds[12];  // 0x48
	D3DVECTOR bounds2[12]; // 0xD8
	TalkEntry * entries;
	UINT   entryCount;
};
// A talk character in the list of CTalkRegistry (0x190 bytes)
struct TalkCharacterNode {
	TalkEntry *           entries;      // 0x00, copy of character.entries
	UINT                  entryCount;   // 0x04
	TalkCharacter         character;    // 0x08
	int                   id;           // 0x178
	int                   index;        // 0x17C
	UINT                  enteredTrigger;
	int                   event;        // 0x184
	TalkCharacterNode * * prevNext;     // 0x188
	TalkCharacterNode *   next;         // 0x18C
};
#include "CTalkRegistry.hpp"

#endif
