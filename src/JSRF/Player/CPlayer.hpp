/* JSRF Decompilation: JSRF/Player/CPlayer.hpp
Classes used by the object at 0x000432E0: PickupList spawns collectible pickups from a
mission bin, CMysteryTapeCollectView is a draw-tree view, and two unnamed
action classes (vtables 0x001CA6C8 and 0x001CA748) draw misc-file models the
same way PickupList does.

*/

#ifndef CPLAYER_HPP
#define CPLAYER_HPP

#include "../Event/Action.hpp"
#include "../../MUSASHI/CollisionPlane.hpp"
#include "Motion.hpp"
#include "../Files/SaveData.hpp" // eFLAGLIST
#include "../Effect/CLensFlare.hpp" // CollisionQuery
#include <xtl.h>
#include "../Files/CResourceManager.hpp"
#include "../Event/CSysCameraRegionManager.hpp"
#include "../Stage/CSysDeathWarpManager.hpp"
#include "../Stage/ExitNameRegionManager.hpp"
#include "../Stage/PlaneRegionManager.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "../Stage/CPointRegistry.hpp"
#include "../Mission/RacePathManager.hpp"
struct TeleporterMember;
struct SectionRegion;
struct ChallengeMember;

struct ComboList;
struct GrindPath;
struct ObjectGrindPathNode;

extern ColliderSphere g_colliderSphereTemplatePickup;

// The render target index last given to setRenderTargetFromArray, -1 for the default target
extern int g_texIndex;

// Mission bin records
struct MissionBinPickup {
	D3DVECTOR position;
	DWORD     type; // ePICKUPTYPE: 0, 1 cans, 2, 3 red cans, 4 green cans, 5 vs. item
};

struct GraffitiSoul {
	D3DVECTOR position_MAYBE;
	UINT      soulId_MAYBE;
	D3DVECTOR appearCameraPos1_MAYBE;
	DWORD     unused_0x1C;
	D3DVECTOR appearCameraPos2_MAYBE;
	DWORD     unused_0x2C;
};

// Argument of SpawnMysteryTape and the CCollectible constructor: a position and
// the index of an eFLAGLIST_SPECIAL flag (set once the object is collected).
struct MysteryTapePlacement {
	D3DVECTOR position;
	DWORD     flagIndex;
};

// Model pointers loaded by the PickupList constructor
extern Progress * g_miscFile1Pointers[18];
extern Motion * g_miscFile4Pointers[9];   // the motions of the misc file (kind 4)

// One entry of PickupList's array (0x54
// bytes). Position and type are copied from a MissionBinPickup; the other
// fields are set at spawn time.
struct Pickup {
	D3DVECTOR           position;
	DWORD               type;      // 0x0C, MissionBinPickup::type
	int                 regionHandle;  // handle from CStageRegions::FindRegion
	DWORD               hideFrames;  // frames until the pickup reappears
	BOOL                visible;  // set to TRUE; the pickup is drawn while set
	BOOL                drawn;  // set when the model was drawn (phase 0)
	float               model0Frame;  // frame value for the phase 0 model
	float               model1Frame;  // frame value for the phase 1 model
	float               scale;  // scale, grows from 0.05 to 1
	float               light;  // light value from LightStack::LightValue
	ColliderSphereQuery query;     // 0x30, masks by type
};

// The input of one frame as CPlayerInput records and replays it (8
// bytes; the player state's +0x44 and the recorded runs it points to)
struct InputRecord {
	WORD frames;         // 0x00, frames it lasts; bit 15 marks the last record
	WORD stickMagnitude; // 0x02, stick magnitude * 65535
	WORD buttons;        // 0x04
	WORD stickAngle;     // 0x06
};

// Player state action and player action. The
// player state (0x8E8 bytes) reads the pad, a recording or a computer
// route and hands the input to its CPlayer (PlayerCameraModes).
struct CPlayerInput : CActBase {
	InputRecord   lastInput;      // 0x44, input of the last frame
	BOOL   inputSkipped_MAYBE;    // 0x4C, set by setSomeFieldToOne for one frame; the input is not read from the pad meanwhile
	BOOL   atRecordStart;         // 0x50, set when a recording or replay starts
	UINT   recordFramesLeft;      // 0x54, frames left in the current record
	InputRecord * record;         // 0x58, current record
	D3DVECTOR autoskateTarget;    // 0x5C
	int    freeStickAngle;        // 0x68, stick angle (turned by the view) when the camera was not keeping its yaw
	UINT   keepYawFrames;         // 0x6C, frames the camera keeps its angle
	struct Route * route;         // 0x70, route of a computer player (state 4)
	struct RouteEntry * routeEntry; // 0x74, its active entry
	SectionRegion * sectionRegion; // 0x78, handle of g_routeSectionManager (the sections the route blocks)
	DWORD  willPlayVictoryDance;  // 0x7C, from the player slot, handed to CPlayer::ResetAtStart
	int    pathGraph;             // 0x80, graph of the path searched, -1 for none
	int    pathFirstNode;         // 0x84, first node of the path
	int    followedPlayer;        // 0x88, index of the player followed, -1 for none
	D3DVECTOR pathGoal;           // 0x8C, goal of the path
	UINT   pathNodes[0x200];      // 0x98, nodes of the path
	UINT   pathNodeCount;         // 0x898, their count
	float * remainingLengths; // 0x89C, cost per node during the search
	float  bestPathLength;        // 0x8A0, length of the best path
	UINT   controllerIndex;       // 0x8A4
	DWORD  team;                  // 0x8A8, from the player slot (g_CarriedBall teams)
	int    controller;            // 0x8AC
	DWORD  cutsceneActive_MAYBE;  // 0x8B0, set while a camera animation or global 436 takes the controls
	UINT   state;                 // 0x8B4, PlayerState
	UINT   dialogueAnimation;     // 0x8B8, index into the animations of the dialogue states
	UINT   stickAngle;            // 0x8BC, an angle, see CPlayer::StickAngle
	float  stickMagnitude;        // 0x8C0
	UINT   someButtonOrStateMask; // 0x8C4
	float  rightStickY;           // 0x8C8, right stick after the dead zone, -1 to 1
	float  rightStickX;           // 0x8CC
	struct SomePerPlayerObjMember * playerMember; // 0x8D0
	eACTID childActID;            // 0x8D4
	eACTID cameraActID;           // 0x8D8
	UINT   nodeFlags;             // 0x8DC, flags of the route node the computer player steers to (CPlayer reads bits 4 and 0x10)
	int    latestStickAngle;      // 0x8E0
	DWORD  previousStickAngle;    // 0x8E4, the angle of the frame before, used while the camera keeps its yaw

	// Defined in JSRF/PlayerCameraModes
	virtual ~CPlayerInput();
	virtual void Exec0Default();
	// Slot 4 is folded into 0x000AECC0
	virtual void Exec0Event() { this->Exec0Default(); }
	void ResetState();
	void StartMemberState(struct SomePerPlayerObjMember * member);
	void setWillPlayVictoryDance(BOOL bVal);
	void setSomethingTo1();
	void setSomeFieldToOne();
	BOOL IsConditionMet(struct PathGraph * condition);
	BOOL IsOnPath(struct PathGraph * graph);
	BOOL SearchGraph(struct PathGraph * graph, struct PathNode * node, D3DVECTOR * from, UINT * path, UINT depth, float length, D3DVECTOR * to, float * best, int graphIndex);
	BOOL IsInGoalNode(struct PathGraph * graph);
	BOOL IsSectionBlocked(int * sectionIndices, int sectionCount);
	BOOL IsPathStillValid(struct RouteTarget * target);
	BOOL FindPath(struct RouteTarget * target, D3DVECTOR * from, D3DVECTOR * to);
	BOOL FindPathToTarget(struct RouteTarget * target);
	void FillComputerInput(InputRecord * input);

	// Made and refreshed by CPlayerSlots::Exec0Default (CFallingStageObjects)
	CPlayerInput(CActBase * lpParent, eACTID ActID, eFLAGLIST Flags, struct PlayerSetup * slot);
	void RestartFromSlot(struct PlayerSetup * slot);
	void setAutoskate(D3DVECTOR * target);

	// Called by TalkCharLive (TalkCharLive)
	void TurnTowards(D3DVECTOR * point, int state, int animation);
	void setTwoFields(int State, int animation);
};

// Owned by the player (an array of ten at 0xF5C)
#include "../Effect/CClothGrid_MAYBE.hpp"

// Enums of CPlayer. The CPlayer
// members that hold them are declared UINT or int: the code compares
// movementState unsigned.
enum MovementState : int {
	MOVESTATE_UNDEF     = 0,
	MOVESTATE_SKATE     = 1,
	MOVESTATE_AIR       = 2,
	MOVESTATE_GRIND     = 3,
	MOVESTATE_WALLRIDE  = 4,
	MOVESTATE_PIPESKATE = 5,
	MOVESTATE_PIPEAIR   = 6,
	MOVESTATE_HANDPLANT = 7,
	MOVESTATE_DMGLIGHT  = 9,
	MOVESTATE_DMGHEAVY  = 10,
	MOVESTATE_DROWN     = 11,
	MOVESTATE_CLIMB     = 12,
	MOVESTATE_PIT       = 15,
	MOVESTATE_RESPAWN   = 16,
	MOVESTATE_DROP      = 17,
	MOVESTATE_CRAWL     = 18,
	MOVESTATE_RISE      = 19,
	MOVESTATE_VICTORY   = 20,
	MOVESTATE_DEAD      = 21,
	MOVESTATE_LOSE      = 22,
	MOVESTATE_TALK      = 23,
	MOVESTATE_UNKNOWN   = 26,
	MOVESTATE_EVENT     = 27
};

enum CameraMode : int {
	CAMMODE_VICTORY            = 1,
	CAMMODE_GAMEOVER           = 2,
	CAMMODE_DEFAULT            = 3,
	CAMMODE_WALLRIDE           = 4,
	CAMMODE_GRIND              = 5,
	CAMMODE_HALFPIPEAIR        = 6,
	CAMMODE_HANDPLANT          = 7,
	CAMMODE_LOCKON             = 9,
	CAMMODE_CAMERAREGION_MAYBE = 10,
	CAMMODE_DROWN              = 11,
	CAMMODE_TALK               = 12,
	CAMMODE_GRAFFITI           = 13,
	CAMMODE_FIRSTPERSON        = 14,
	CAMMODE_TRANSPARENT        = 16
};

enum ItemId : int {
	ITEM_NONE         = -1,
	ITEM_BOOSTDASH    = 0,
	ITEM_CROSSHAIR    = 1,
	ITEM_INVINCIBILITY = 2,
	ITEM_MINE         = 3,
	ITEM_BOMB1        = 4,
	ITEM_BOMB2        = 5,
	ITEM_BOMB3        = 6,
	ITEM_INVISIBLE    = 7,
	ITEM_CAN1         = 8,
	ITEM_CAN20        = 9,
	ITEM_BALL         = 10,
	ITEM_EMPTY        = 11
};

// One of the two movement parameter blocks of PlayerStats (0x98 bytes at
// 0xA8 and 0x140); CPlayer::invincible selects the block.
struct PlayerMoveStats {
	float trickJumpThresh; // 0x00 (PlayerStats 0xA8)
	float boostSpeed;      // 0x04
	float flatSkateSpeed;  // 0x08
	float skateAccel;      // 0x0C
	float maxSkateSpeed;   // 0x10
	BYTE  pad_0x14[0x18 - 0x14];
	int   uphillMaxSlope;        // slope above which the speed is cut (ApproachTargetSpeed)
	float uphillSpeedLoss;
	int   uphillStartSlope;      // slope above which the speed starts to be cut
	int   downhillMaxSlope;
	float downhillSpeedGain;
	int   downhillStartSlope;
	int   steerAngle;      // angle of the pipe beyond which the player turns
	float steerMinSpeed;
	int   steerRate;
	BYTE  pad_0x3C[0x40 - 0x3C];
	int   sharpAngle;      // angle of the pipe beyond which the turn is sharp
	float sharpMinSpeed;
	int   sharpTurnRate;
	BYTE  pad_0x4C[0x58 - 0x4C];
	int   angleLimit;        // angle limit (PlayerStats 0x100)
	float turnBase;
	float turnSpread;
	float boostTurnBase;
	float boostTurnSpread;
	float pipeTurnBase;    // turn step of the halfpipe skating
	float pipeTurnSpread;
	float pipeBoostTurnBase;
	float pipeBoostTurnSpread;
	int   turnDeadZone;    // angle limit in the air
	int   cornering;       // turn per frame in the air
	int   brakeAngle;      // angle beyond which the player brakes in the air
	float stepDistance;    // step distance and contact radius (PlayerStats 0x130)
	float wallProbe[2]; // two floats: the sideways probe (PlayerStats 0x134) and the wall offset (0x138)
	float railSearchRadius; // radius of the rail and wall search (PlayerStats 0x13C)
};

// Character parameters (0x32C bytes), from
// FileGet(eFILETYPE_CURRENT_PLAYER, charID, 6, 0)
struct PlayerStats {
	int                 maxStamina;    // 0x00
	int                 grindHitRadius_MAYBE; // 0x04, radius of the rail and point hits (AddHit, AddPoint)
	float               voiceSeconds_MAYBE;
	int                 maxCans;       // 0x0C
	float               sprayDelay;    // 0x10
	float               dropTime;      // 0x14, drop time of EnterDrop
	float               dropRate;      // 0x18, crawl drop rate
	float               dropRateHeld;  // 0x1C, crawl drop rate with the button held
	int                 tiredStamina;  // 0x20
	int                 damageRam;     // 0x24
	int                 damageCopHold; // 0x28
	int                 damageMisc;    // 0x2C
	int                 damageFence;   // 0x30
	int                 damageFire;    // 0x34
	int                 damageGun;     // 0x38
	int                 damageExplosion; // 0x3C
	int                 damageFall;    // 0x40, also the damage of DamageThrowsBall
	int                 damageHardLanding; // 0x44, damage of the harder landings
	int                 damageStageFall; // 0x48, damage of the stage fall
	int                 cansToBoost;   // 0x4C
	BYTE                pad_0x50[0x54 - 0x50];
	float               fastTopSpeed_MAYBE;      // 0x54, top speed while CountSetEntries is nonzero
	BYTE                pad_0x58[0x5C - 0x58];
	float               jumpDistance;  // 0x5C, distance of the jump
	UINT                jumpFrames;    // 0x60
	float               grindWallrideStartSpeedMultiplier; // 0x64
	BYTE                pad_0x68[0x6C - 0x68];
	float               fallLimit;     // 0x6C, largest fall speed of ApplyFallStep
	BYTE                pad_0x70[0x78 - 0x70];
	float               riseShare;     // 0x78
	int                 minRiseFrames; // 0x7C, frames before the rise may stop
	float               maxFallSpeed;  // 0x80, largest fall speed
	float               airAccel;      // 0x84, speed gained in the air
	float               airBrake;      // 0x88, speed lost in the air
	int                 airCutFrames_MAYBE; // 0x8C
	float               landDistance;  // 0x90
	UINT                landFrames;    // 0x94
	float               airTrickSpeed; // 0x98
	BYTE                pad_0x9C[0xA8 - 0x9C];
	PlayerMoveStats move[2];       // 0xA8
	BYTE                pad_0x1D8[0x1DC - 0x1D8];
	float               gStamina;      // 0x1DC
};

// Default parameters (0x002158B0), see CPlayer::restoreStats
extern PlayerStats defaultStats_MAYBE;

// The tuning of the player's movement, timers and speeds (g_playerParams)
struct PlayerParams {
	int   invulnerableTime; // 0x00, frames of invulnerability after a hit
	int   copHoldTime; // 0x04, frames a cop holds the player
	int   flashTime_MAYBE; // 0x08
	float slideSpeed_MAYBE; // 0x0C
	float slideTime_MAYBE; // 0x10
	float slideMinSpeed; // 0x14, forward speed above which the action button starts a slide
	float slideDecelDivisor; // 0x18, divisor of the speed kept as the deceleration of a slide
	float slideSpeedLoss; // 0x1C, forward speed lost when a slide starts
	int   boostTime; // 0x20, frames of a boost
	float brakeDecelDivisor; // 0x24, divisor of the speed kept as the deceleration of the braking from full speed
	float brakeFastSpeed; // 0x28, below it the braking is from a fast speed
	float brakeFastDecelDivisor; // 0x2C
	float brakeMidSpeed; // 0x30
	float brakeMidDecelDivisor; // 0x34
	float brakeSlowSpeed; // 0x38
	float brakeSlowDecelDivisor; // 0x3C
	float brakeReverseDecelDivisor; // 0x40, the same when braking from a backward speed
	float idleSpeed_MAYBE; // 0x44
	float idleSlowSpeed_MAYBE; // 0x48
	int   idleTime; // 0x4C, frames before the first idle animation
	int   longIdleTime; // 0x50, frames before the second
	int   groundTurnStep_MAYBE; // 0x54
	int   groundTurnLimit_MAYBE; // 0x58
	float groundTurnScale_MAYBE; // 0x5C
	int   turnStep; // 0x60, the turn toward the stick of TurnToStick
	int   turnLimit; // 0x64
	float turnScale; // 0x68
	int   grindTurnStep_MAYBE; // 0x6C
	int   grindTurnLimit_MAYBE; // 0x70
	float grindTurnScale_MAYBE; // 0x74
	float slideUpSpeedLimit; // 0x78, speed limit on a slide surface sloping up
	float slideDownSpeedLimit; // 0x7C, the same sloping down
	float speedLimit; // 0x80, speed limit; the forward speed set by ResetBoost
	float downSpeedLimit; // 0x84, speed limit on the downhill side (contact below -slopeLimit)
	int   slopeLimit; // 0x88
	float brakeStep; // 0x8C
	float slowSpeed; // 0x90
	float slowStep; // 0x94
	int   downFullSlope; // 0x98
	float downAccel; // 0x9C
	int   upFullSlope; // 0xA0
	float upBrake; // 0xA4
	float turnBrakeSpeed_MAYBE; // 0xA8
	int   turnBrakeAngle; // 0xAC
	float turnBrakeStep; // 0xB0
	int   wallrideTime; // 0xB4, frames of a wallride
	float wallrideHeight_MAYBE; // 0xB8
	float wallrideGravity_MAYBE; // 0xBC
	float wallrideSpeed_MAYBE; // 0xC0
	int   wallrideTurnStep_MAYBE; // 0xC4
	int   wallrideTurnLimit_MAYBE; // 0xC8
	float wallrideTurnScale_MAYBE; // 0xCC
	float hopSpeed_MAYBE; // 0xD0
	float hopMinSpeed_MAYBE; // 0xD4
	float airSpeed_MAYBE; // 0xD8
	int   airTurnStep_MAYBE; // 0xDC
	int   airTurnLimit_MAYBE; // 0xE0
	float airTurnScale_MAYBE; // 0xE4
	float airBrake_MAYBE; // 0xE8
	float airMaxSpeed_MAYBE; // 0xEC
	float decelDivisor; // 0xF0, divisor of the speed kept as deceleration
	float reverseDecelDivisor_MAYBE; // 0xF4, divisor of the reverse and hit stops
	int   railHeadingLimit; // 0xF8, largest angle between the heading and a rail met on the ground
	int   railTurnStep_MAYBE; // 0xFC
	int   railTurnLimit_MAYBE; // 0x100
	int   dashTime; // 0x104, frames of a dash and of its cooldown
	float dashAccelScale; // 0x108, factor of the acceleration during a dash
	float railSpeedBase; // 0x10C
	float boostRailSpeedScale; // 0x110
	float boostRailSpeedBase; // 0x114
	float railSpeedScale; // 0x118
	int   canStamina; // 0x11C, stamina a red can gives
};

struct ColliderCylinder;
struct CSysRacePathManagerMember;

struct AnimationPartRecord {
	BYTE models[3];
	BYTE flags;
};

// Sets of animation flag bytes of the frames: the four bytes of a frame give the three models
// of partModels and flags for animationFlags
struct PlayerFlagList {
	int    animation;
	BYTE * flags;
	UINT   count;
	int    unused_0x0C;
};

struct FrameFlagLists {
	PlayerFlagList lists[31];
	UINT           count;
};

// A point of the character file on a mesh of the model
struct AttachPoint {
	D3DVECTOR position;
	UINT      mesh;
};

struct ComboPathRow {
	float values[12];
};

struct CPlayer : CPlayerBase {
	struct AttachPoint * attachPoints; // 0x4C, current player file 6 + 0x1328
	struct AnimationPartRecord * animationParts; // 0x50, current player file 6 + 0xB58
	struct PlayerPart * parts; // 0x54, current player file 6 + 0x1648, ten parts
	int *     somePlayerFile2; // 0x58, combo starts of the player file 7
	void *    popupTable;
	D3DVECTOR * backTagCorners; // 0x60, current player file 7 + 0x240
	ComboPathRow * comboPathRows_MAYBE; // 0x64, current player file 7 + 0x300
	struct FrameFlagLists * frameFlagLists; // 0x68, current player file 7 + 0x900
	int       randomSeed; // 0x6C
	struct ICurve * jumpCurve; // 0x70, made by CreateObjectSets with 13 entries, released by ReleaseObjectSets
	int       jumpCurveCount; // 0x74
	struct ICurve * spareBlendCurve_MAYBE; // 0x78, 11 entries
	int       spareBlendCurveCount_MAYBE; // 0x7C
	struct ICurve * blendCurve; // 0x80, 11 entries
	int       blendCurveCount; // 0x84
	float     stickMagnitudeHistory[18]; // 0x88, history, [0] is the current value
	int       stickAngleHistory[18]; // 0xD0, history, [0] is the current value
	int       animationLocked; // 0x118
	int       requestedAnimation; // 0x11C
	int       braking; // 0x120
	int       brakeAnimationActive_MAYBE; // 0x124
	int       turningAround_MAYBE; // 0x128
	float     deceleration; // 0x12C
	float     skateLean; // 0x130
	int       stickReleased; // 0x134
	int       introStarted_MAYBE; // 0x138
	D3DVECTOR bodyPoints[5]; // 0x13C
	D3DVECTOR bodyPoint5; // 0x178
	D3DVECTOR bodyPoint6; // 0x184
	D3DVECTOR triangleMove; // 0x190
	int       triangleTurn; // 0x19C
	D3DVECTOR triangleOffset; // 0x1A0
	float     stagePushX; // 0x1AC, push out of the stage (TakeStageContact)
	float     stagePushY; // 0x1B0
	float     stagePushZ; // 0x1B4
	BOOL      hasPointRailBonus; // 0x1B8
	float     stageQueryRadius; // 0x1BC
	CollisionQuery stageQuery; // 0x1C0, the stage around the player (radius stageQueryRadius)
	CollisionQuery wallQuery; // 0x204, around wallPoint
	ColliderSphere * colliderSphere1; // 0x248
	ColliderSphereQuery sphereQuery; // 0x24C
	ColliderCylinder * colliderCylinder1; // 0x270
	ColliderCylinderQuery cylinderQuery; // 0x274
	int       contactController; // 0x298
	int       contactTeam; // 0x29C
	PlayerParams * params; // 0x2A0
	PlayerStats * statsBack_MAYBE; // 0x2A4
	D3DVECTOR * somePlayerFile1; // 0x2A8, current player file 6 + 0x1E0
	ColliderSphere * colliderSphereTemplate; // 0x2AC
	ColliderCylinder * colliderCylinderTemplate; // 0x2B0
	TagQuery  tagQuery; // 0x2B4
	struct PortalMember * portalMember; // 0x2D0
	struct PlaneRegionMember * planeRegionMember; // 0x2D4
	struct BoxAreaMember * boxRegionMember; // 0x2D8
	int       talking; // 0x2DC
	int       talkCharacter; // 0x2E0
	int       talkPrompt; // 0x2E4
	TalkTrigger talkTrigger; // 0x2E8
	void *    routeSectionMember; // 0x320
	int       ownLockOnPoint; // 0x324
	PointQuery lockOnQuery; // 0x328
	struct ExitNameMember * exitNameRegionMember; // 0x394
	int       exitNameShown; // 0x398
	int       exitNameFrames_MAYBE; // 0x39C
	BYTE      pad_0x3A0[0x3AC - 0x3A0];
	int       racePlaneCrossed; // 0x3AC
	int       wrongWayShown; // 0x3B0
	UINT      wrongWayFrames; // 0x3B4
	D3DVECTOR racePlaneNormal; // 0x3B8, normal of the race plane crossed
	struct CameraRegionMember * cameraRegionMember; // 0x3C4
	struct DeathWarpMember * deathWarpMember; // 0x3C8
	int       deathWarpId; // 0x3CC
	D3DVECTOR deathWarpHit; // 0x3D0, copied from the death warp member
	D3DVECTOR deathWarpPosition; // 0x3DC
	float     respawnStepX; // 0x3E8
	float     respawnStepY; // 0x3EC
	float     respawnStepZ; // 0x3F0
	int       deathWarpAngleX; // 0x3F4
	int       deathWarpAngleY; // 0x3F8
	int       deathWarpAngleZ; // 0x3FC
	int       deathWarpSection; // 0x400
	D3DVECTOR startPosition; // 0x404, position saved by SaveStart
	int       startAngles[3]; // 0x410, angles saved by SaveStart
	int       startSection; // 0x41C, race section saved by SaveStart
	ChallengeMember * challengeRegionMember; // 0x420
	int       ballRibbonOn; // 0x424
	eACTID    ballRibbon; // 0x428
	int       ribbonsOn; // 0x42C
	eACTID    ribbonA; // 0x430
	eACTID    ribbonB; // 0x434
	int       hasSprayCan; // 0x438
	UINT      sprayCanFrames; // 0x43C, frames before a held spray empties a can
	D3DVECTOR sprayTarget; // 0x440, position of the chosen tag mark
	UINT      sprayDelay; // 0x44C, frames before the next spray
	int       sprayTagId; // 0x450
	int       tagOverlayShown; // 0x454
	int       tagMenuShown; // 0x458
	int       markOverlayShown; // 0x45C
	int       markOverlayId; // 0x460
	struct TagPointBlock * tagOutline; // 0x464, outline of the tag being sprayed (its transformed points)
	int       outlineTagId; // 0x468
	struct TagData * backTag; // 0x46C, the tag on the player's back
	int       bumped; // 0x470
	int       bumpAnimation; // 0x474
	int       copHoldTimer; // 0x478
	Motion *  animationFiles[329]; // 0x47C
	Motion * currentPose; // 0x9A0, a pose (NewAnimation)
	Motion * previousPose; // 0x9A4, a pose (NewAnimation)
	Motion * scratchPoseA; // 0x9A8, a pose (NewAnimation)
	Motion * scratchPoseB; // 0x9AC, a pose (NewAnimation)
	Motion * slowSkatePose; // 0x9B0, a pose (NewAnimation)
	Motion * fastSkatePose; // 0x9B4, a pose (NewAnimation)
	Motion * scratchPoseC_MAYBE; // 0x9B8, a pose (NewAnimation)
	Motion *  scratchPoseD_MAYBE; // 0x9BC
	float     blendWeight; // 0x9C0
	int       blendPhase; // 0x9C4
	float       blendFromFrame; // 0x9C8
	float       blendProgress; // 0x9CC
	float     fastSkateBlend; // 0x9D0
	float     slopeBlend; // 0x9D4
	int       animationDone; // 0x9D8
	float     boostPoseWeight; // 0x9DC
	float     animationSpeed; // 0x9E0
	int       poseAnimation; // 0x9E4
	float       animationProgress; // 0x9E8
	float     pathStep; // 0x9EC
	float     pathLookahead; // 0x9F0
	D3DVECTOR drawOffset; // 0x9F4, draw offset set by PlaceOnPath
	float     sprayWeight; // 0xA00
	float      sprayFrame; // 0xA04
	int       sprayAnimation; // 0xA08
	int       layersDisabled; // 0xA0C
	int       layerAnimation; // 0xA10
	int       layerFramesLeft; // 0xA14
	float      layerFrame; // 0xA18
	float     layerWeight; // 0xA1C
	float     holdLayerWeight; // 0xA20
	float      holdLayerFrame; // 0xA24
	int       actionAnimation; // 0xA28
	int       actionFramesLeft; // 0xA2C
	float      actionFrame; // 0xA30
	float     actionWeight; // 0xA34
	int       carryAnimation; // 0xA38
	// Layout: stand-in (a float frame declared as an int and read through casts)
	int       carryFrame; // 0xA3C
	UINT      region; // 0xA40
	DWORD     modelColour; // 0xA44, model colour
	UINT      autoBoostDelay; // 0xA48
	int       lockOnFrames; // 0xA4C
	UINT      sprayHoldFrames; // 0xA50
	int       sprayHeldLong; // 0xA54
	int       autoskateSpraying_MAYBE; // 0xA58
	int       autoskateNoTag_MAYBE; // 0xA5C
	UINT      itemDelay; // 0xA60
	int       autoskateSprayHeld_MAYBE; // 0xA64
	ComboList * comboList; // 0xA68
	int       comboIndex; // 0xA6C
	float     stickLean; // 0xA70
	UINT      dashCooldown; // 0xA74
	UINT      surfaceFlags; // 0xA78, bit 7 tested
	int       slideSlopeAngle; // 0xA7C
	UINT      idleTimer; // 0xA80
	int       angleFromUp; // 0xA84
	int       stickFlicked; // 0xA88
	int       groundObjectId; // 0xA8C
	int       groundObjectHeld_MAYBE; // 0xA90
	int       hitRecoverFrames; // 0xA94
	float     airTop; // 0xA98
	int       jumpHeld; // 0xA9C
	int       airPhase; // 0xAA0
	int       airState; // 0xAA4
	float     airStartY; // 0xAA8
	int       airFrames; // 0xAAC
	int       airAnim; // 0xAB0
	float     railSearchY_MAYBE; // 0xAB4
	float      riseStep; // 0xAB8
	float      fallStep; // 0xABC
	int       pitch; // 0xAC0
	int       airTrickFlag_MAYBE; // 0xAC4
	int       trickIndex; // 0xAC8
	int       airTrickCount_MAYBE; // 0xACC
	int       airTrickQueued_MAYBE; // 0xAD0
	UINT      riseFrames; // 0xAD4
	UINT      phaseFrame; // 0xAD8
	int       consecutiveAirTricks_MAYBE; // 0xADC
	UINT      airComboTimer; // 0xAE0
	UINT      minAirComboTime_MAYBE; // 0xAE4
	UINT      maxAirComboTime_MAYBE; // 0xAE8
	int       railFound; // 0xAEC
	int       railObjectId; // 0xAF0
	int       railSegment; // 0xAF4
	float      railT; // 0xAF8
	int       railForward; // 0xAFC
	int       grindTrickFrames_MAYBE; // 0xB00
	int       skipRailSearch_MAYBE; // 0xB04
	int       railSearchFrames_MAYBE; // 0xB08
	float     steerFactor; // 0xB0C
	int       grindComboSide; // 0xB10
	int       grindComboStep; // 0xB14
	int       railMirrored_MAYBE; // 0xB18
	D3DVECTOR railPoint; // 0xB1C
	D3DVECTOR railDirection; // 0xB28, direction of the rail ground on
	int       grindMaskFlag_MAYBE; // 0xB34
	int       stageMaskFlag_MAYBE; // 0xB38
	int       trickWindowOpen_MAYBE; // 0xB3C
	UINT      grindComboTimer; // 0xB40
	UINT      trickWindowStart; // 0xB44
	UINT      trickWindowEnd; // 0xB48
	UINT      trickWindowTimeout; // 0xB4C
	UINT      trickBoostFrames; // 0xB50
	float     trickBoostStep; // 0xB54
	int       railFlags; // 0xB58
	GrindPath *             railPath; // 0xB5C, the rail ground on (stage)
	ObjectGrindPathNode *   railObjectPath; // 0xB60, the rail ground on (object)
	UINT      wallrideTimer; // 0xB64
	int       savedPitch; // 0xB68
	CollisionPlane * lastWallPlane; // 0xB6C
	CollisionPlane wallPlane_MAYBE; // 0xB70
	float     contactRatio; // 0xB90
	int       handplantHeld; // 0xB94
	int       halfpipeSkating_MAYBE; // 0xB98
	int       handplantPhase; // 0xB9C
	UINT      handplantFrames; // 0xBA0
	int       handplantAngleY; // 0xBA4
	int       lastAngleFromUp; // 0xBA8
	int       pipeBackHeading; // 0xBAC
	int       pipeTurnSide_MAYBE; // 0xBB0, 1 or 2
	float     railSpeed_MAYBE; // 0xBB4
	float     railBaseSpeed_MAYBE; // 0xBB8
	int       halfpipeFrame_MAYBE; // 0xBBC
	float     halfpipeMinSpeed_MAYBE; // 0xBC0
	D3DVECTOR halfpipeTurn_MAYBE; // 0xBC4
	int       wallHeading; // 0xBD0
	float     airTurnBlend; // 0xBD4
	int       wallQueryOn; // 0xBD8
	int       wallFound; // 0xBDC
	int       wallObjectId; // 0xBE0
	int       wallSegment; // 0xBE4
	float      wallT; // 0xBE8
	int       wallForward; // 0xBEC
	D3DVECTOR wallPoint; // 0xBF0
	GrindPath * wallPath; // 0xBFC
	ObjectGrindPathNode * wallObjectPath; // 0xC00
	int       vsItemPicture; // 0xC04
	int       powerupTimer; // 0xC08
	int       throwCooldown; // 0xC0C
	int       throwPending; // 0xC10
	int       projectileType; // 0xC14
	int       ballMode; // 0xC18
	int       projectileTarget; // 0xC1C
	int       ballTarget; // 0xC20
	int       throwsBall; // 0xC24
	D3DVECTOR throwDirection; // 0xC28
	int       throwWaitsForAnimation; // 0xC34
	int       throwAnimation; // 0xC38
	UINT      throwTimer; // 0xC3C
	float     opacity; // 0xC40
	BOOL      dead; // 0xC44
	int       ballHoldFrames; // 0xC48
	UINT      comboLevel; // 0xC4C
	int       trickType_MAYBE; // 0xC50
	int       contactAngle; // 0xC54
	int       respawnTimer; // 0xC58
	int       contactFlag_MAYBE; // 0xC5C
	int       contactTimer_MAYBE; // 0xC60
	float     ramSpeed; // 0xC64
	float     dropFrames; // 0xC68
	float     dropFade_MAYBE; // 0xC6C
	void *    commonSfxFileID; // 0xC70
	void *    playerSfxFileID; // 0xC74
	UINT      moveLoopKind; // 0xC78
	int       moveLoopSound; // 0xC7C
	int       boostLoopSound; // 0xC80
	int       tiredLoopSound; // 0xC84
	int       loopSound; // 0xC88
	int       animationLoopSound; // 0xC8C
	PlayerStats * stats; // 0xC90
	UINT      frameCounter; // 0xC94
	eACTID    cameraActID; // 0xC98
	UINT      controllerIndex; // 0xC9C
	int       team; // 0xCA0
	D3DVECTOR position; // 0xCA4
	D3DVECTOR lastPosition; // 0xCB0
	int       angleX; // 0xCBC
	UINT      angleY; // 0xCC0
	int       angleZ; // 0xCC4
	int       someAngleYZ; // 0xCC8
	int       someAngleXZ; // 0xCCC
	int       someAngleXY; // 0xCD0
	float     speedForwards; // 0xCD4
	float     maxSkateSpeed; // 0xCD8
	float     someSpeed; // 0xCDC
	D3DVECTOR attachPointsWorld[21]; // 0xCE0, moved with the player through portals
	D3DVECTOR upDirection; // 0xDDC, the up axis of attach point 11
	D3DVECTOR moveVector; // 0xDE8
	float     moveLength; // 0xDF4
	float     streakIntensity_MAYBE; // 0xDF8
	float     groundY; // 0xDFC
	int       wallOnNegativeX; // 0xE00
	int       verticalGrind; // 0xE04
	int       grindYaw; // 0xE08
	UINT      otherAngle; // 0xE0C
	float     backTagFade_MAYBE; // 0xE10
	float     modelShaderB_MAYBE; // 0xE14
	float     backTagTeam_MAYBE; // 0xE18
	float     modelShaderD_MAYBE; // 0xE1C
	int       invulnerableTimer; // 0xE20
	int       flashTimer; // 0xE24
	void *    alsoCurrentPlayerFiles[4]; // 0xE28
	int       sprayPlaying; // 0xE38
	int       sprayingBigTag_MAYBE; // 0xE3C
	D3DVECTOR graffitiCamPos; // 0xE40
	int       startFlags_MAYBE; // 0xE4C
	UINT      movementState; // 0xE50, MovementState
	UINT      animationFlags; // 0xE54
	UINT      cameraMode; // 0xE58, CameraMode
	int       cameraBehind_MAYBE; // 0xE5C
	UINT      boostTimer; // 0xE60
	int       boostTargetPoint; // 0xE64
	int       boostEnded; // 0xE68
	int       currentAnimation; // 0xE6C
	int       mirrored; // 0xE70
	int       sliding; // 0xE74
	int       modelVisible; // 0xE78
	Motion * pose; // 0xE7C, a pose (NewAnimation)
	float     animationFrame; // 0xE80
	CollisionPlane groundPlane; // 0xE84, the plane the player stands on
	CollisionPlane surfacePlane; // 0xEA4
	int       airTrickPlaying_MAYBE; // 0xEC4
	int       cameraRegionActive; // 0xEC8
	int       cameraRegionMode; // 0xECC
	D3DVECTOR cameraRegionPosition; // 0xED0
	int       cameraRegionSettings[8]; // 0xEDC
	float     cameraRegionDuration; // 0xEFC
	TeleporterMember * teleporterMember; // 0xF00
	int       teleported; // 0xF04
	D3DVECTOR teleportCameraPosition; // 0xF08
	BOOL      willPlayVictoryDance; // 0xF14
	int       rightStickHeld_MAYBE; // 0xF18
	int       standingIdle_MAYBE; // 0xF1C
	struct PlayerModel * currentPlayerFiles[13]; // 0xF20
	struct PlayerModel * shadowModel; // 0xF54
	struct PlayerModel * overlayModel_MAYBE; // 0xF58
	CClothGrid_MAYBE * partObjects[10]; // 0xF5C
	float     regionValue; // 0xF84
	int       modelIndex; // 0xF88
	UINT      partModels[3]; // 0xF8C, models of the three parts
	int       stamina; // 0xF98
	int       staminaMax; // 0xF9C
	int       cans; // 0xFA0
	int       cansMax; // 0xFA4
	int       score; // 0xFA8
	int       lockOnTimer_MAYBE; // 0xFAC
	int       lockOnHoldFrames_MAYBE; // 0xFB0
	int       heldItem; // 0xFB4, ItemId
	int       lockOnTurn_MAYBE; // 0xFB8
	UINT      charID; // 0xFBC, ePLAYERCHARID
	int       lockOnTagValue_MAYBE; // 0xFC0
	int       rank; // 0xFC4
	int       lap; // 0xFC8
	int       finished; // 0xFCC
	int       m_dwSomeOnscreenTimerTimestamp_MAYBE; // 0xFD0
	int       lockedOn_MAYBE; // 0xFD4
	int       lockOnPointId; // 0xFD8
	D3DVECTOR lockonCamPos; // 0xFDC
	int       targeted; // 0xFE8
	int       holdSlots[3]; // 0xFEC
	D3DVECTOR holdPositions[3]; // 0xFF8, positions of three bones of the model
	CSysRacePathManagerMember * racePathMember; // 0x101C
	int       onExcludedTag; // 0x1020
	D3DVECTOR excludedTagPoint; // 0x1024
	int       lastTagD0_MAYBE; // 0x1030
	float      lastTagStamina_MAYBE; // 0x1034
	float      lastTagStaminaMax_MAYBE; // 0x1038
	int       hasBackTag; // 0x103C
	UINT      backTagId; // 0x1040
	float     gStamina; // 0x1044
	int       gStaminaMax_MAYBE; // 0x1048
	UINT      comboScore; // 0x104C
	UINT      comboCount; // 0x1050
	UINT      jumpCountDelay; // 0x1054
	int       jumpCount; // 0x1058
	int       grindRun; // 0x105C
	int       grindLongest; // 0x1060
	int       framesGrinded; // 0x1064
	int       boosted; // 0x1068
	UINT      boostDashCount_MAYBE; // 0x106C
	int       turnCount_MAYBE; // 0x1070
	UINT      wallrideCount; // 0x1074
	int       verticalGrindRun; // 0x1078
	int       verticalGrindLongest; // 0x107C
	int       framesVerticalGrinded; // 0x1080
	float     distanceTravelledWhileLockedOn; // 0x1084
	int       lockDashed; // 0x1088
	int       lockDashCount_MAYBE; // 0x108C
	int       wasSliding_MAYBE; // 0x1090
	int       shuffleCount_MAYBE; // 0x1094
	int       grindBraked; // 0x1098
	int       grindBrakeCount_MAYBE; // 0x109C
	int       consecutiveGrindXTricks; // 0x10A0
	int       consecutiveGrindYTricks; // 0x10A4
	int       halfpipeAirCount; // 0x10A8
	float     maxAirSpeed; // 0x10AC
	int       handplantCount_MAYBE; // 0x10B0
	int       backflipCount_MAYBE; // 0x10B4
	int       airXTricks; // 0x10B8
	int       airComboXTrickCount; // 0x10BC
	int       airYTricks; // 0x10C0
	int       airComboYTrickCount; // 0x10C4
	BOOL      passedBall; // 0x10C8
	UINT      grindComboCount; // 0x10CC
	int       airTricks; // 0x10D0
	UINT      airComboCount; // 0x10D4
	int       introRequested_MAYBE; // 0x10D8
	D3DVECTOR respawnPosition; // 0x10DC, saved when the player drowns or falls, where the respawn puts him
	int       respawnAngles[3]; // 0x10E8, saved when the player drowns or falls
	int       eventAnimation; // 0x10F4
	Motion * eventPose; // 0x10F8
	float     eventFrame; // 0x10FC, the frame of eventPose
	float     transitionSeconds; // 0x1100
	float     transitionWeight; // 0x1104
	int       eventModel0; // 0x1108
	int       eventModel1; // 0x110C
	int       eventModel2; // 0x1110
	struct PlayerModel * replacementModels[3]; // 0x1114, replace the models of partModels
	int      slopeAngle; // 0x1120
	UINT      dashTimer; // 0x1124
	int       downHeading; // 0x1128
	int       stageAttribute; // 0x112C
	int       onGround; // 0x1130
	int       groundAttribute; // 0x1134
	D3DVECTOR groundPoint; // 0x1138
	int       grindBraking; // 0x1144
	int       railSide; // 0x1148
	int       surfaceAttribute; // 0x114C
	int       handplantAngleX; // 0x1150
	int       handplantAngleZ; // 0x1154
	int       handplantHeading_MAYBE; // 0x1158
	UINT      handplantFacing; // 0x115C, the yaw the player turns to for a handplant (downHeading + 0x8000)
	int       halfpipeAirYaws[2]; // 0x1160, two angles: the yaw of the halfpipe air jump when it started and the one to turn to
	BOOL      invincible; // 0x1168
	BOOL      invisible; // 0x116C
	int       ramTimer; // 0x1170
	int       tiredTimer; // 0x1174

	CPlayer(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, struct PlayerSetup * slot);
	virtual ~CPlayer();
	virtual void Exec0Default();                    // 0x00080340
	virtual void Exec1Default();                    // 0x00080BD0
	virtual void DrawListDefault(unsigned);         // 0x00082770
	virtual void Exec1Event();                      // 0x0007EA00
	virtual void DrawListEvent(unsigned);           // 0x00082790
	virtual void DrawListFreezeCam(unsigned);       // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned);  // inline, folded into 0x000B3DE0

	// Defined in JSRF/PlayerHelpers
	void  SetModelColour(struct ModelNode * node, DWORD colour);
	// Helpers that do not use this (callers pass it in ecx)
	int   Pitch(D3DVECTOR * v);
	int   Roll(D3DVECTOR * v);
	int   SlopeAngle(int angle, D3DVECTOR * normal);
	int   AngleFromUp(D3DVECTOR * v);
	int   DownHeading(int * angles);
	void  PathPointIndex(D3DVECTOR * out, GrindPathNode * points, int index, int count);
	void  PathNormalIndex(D3DVECTOR * out, GrindPathNode * points, int index, int count);
	int   Yaw(D3DVECTOR * v);
	int   Elevation(D3DVECTOR * v);
	BOOL  IsSamePlane(CollisionPlane * a, CollisionPlane * b, D3DVECTOR * points);
	BOOL  AllBehindPlane(CollisionPlane * plane, D3DVECTOR * points, UINT count);
	void  ContactPush(D3DVECTOR * out, struct CollisionContact * contact);
	void  PushOut2(D3DVECTOR * out, struct CollisionContact * contacts);
	void  SumPushes(D3DVECTOR * out, struct CollisionContact * contacts, UINT count);
	void  PushOut3(D3DVECTOR * out, struct CollisionContact * contacts);
	BOOL  FaceAlong(D3DVECTOR * dir, D3DVECTOR * alt, BOOL flipped, BOOL altWhenVertical);
	void  CreateUpEffect();
	void  SetCameraFade_MAYBE(UINT colour, float step);
	UINT  ParentNodeFlags();
	int   HeadingOnPlane(CollisionPlane * plane);
	BOOL  MoveStateInSomeRange();
	BOOL  movementStateInSomeRange();
	BOOL  StateInSomeRange();
	BOOL  HasControllerInRange();
	BOOL  parentStateIsFour();
	BOOL  ParentStateIsThree();
	int   DirectionClass(D3DVECTOR * from, D3DVECTOR * target);
	int   TargetDirectionClass(D3DVECTOR * from, D3DVECTOR * target, int angleX);
	float StickMagnitude();
	UINT  StickAngle();
	UINT  getInputMask_MAYBE();
	void  SmoothStick(int stick, float limit);
	UINT  playerRNG(UINT maxNonInclusive);
	BOOL  IsTurnOverLimit();
	void  setTwoArrayMembers();
	BOOL  IsActionButtonHeld_MAYBE();
	void  UpdateStickReleased();
	BOOL  IsStickRealigned_MAYBE();
	BOOL  LeanToStick();
	void  subtractCans(UINT count);
	BOOL  cansGreaterOrEqual(int n);
	int   CountSetEntries();
	void  restoreStats(BOOL defaultStats);
	void  ClearOverlayState();
	void  resetActionCounters();
	void  setQuantities(int cans, int staminaPercent, int item);
	void  SaveStart();
	void  EnterEvent();
	void  SetEventPose(Motion * pose, float blendSeconds, float frame);
	int   HasAnimationFinished();
	void  DrawPlayer(unsigned phase);
	struct PlayerModel * model(UINT index) { return this->currentPlayerFiles[index]; }
	BOOL  IsOnHalfpipe();
	void  ResetAtStart(struct SomePerPlayerObjMember * member, BOOL victoryDance);
	void  PlaceAt(D3DVECTOR * position, int * angles, float speed, float stickLean);
	void  PlaceOnPath(D3DVECTOR * base, D3DVECTOR * dir, GrindPathNode * points, int count, int index, float t, BOOL backwards);
	void  MoveOnPath(D3DVECTOR * out, GrindPathNode * points, int count, int * indexPtr, float * tPtr, BOOL backwards, float distance);
	void  PathPointAt(D3DVECTOR * out, D3DVECTOR * from, GrindPathNode * points, int count, int index, float t, BOOL backwards, float distance);

	// Defined in JSRF/PlayerMethodsTwo
	void  FindGround(D3DVECTOR * position, int * angles);
	void  AddStageQuery();
	BOOL  HitStage(D3DVECTOR * position, int * angles, D3DVECTOR * from);
	void  AddGroundStageQuery_MAYBE();
	void  TakeRailSide();
	void  TakeObjectRailSide();
	void  AddStageQueries();
	BOOL  FindRail(D3DVECTOR * point, D3DVECTOR * from, BOOL railMode_MAYBE);
	BOOL  FindWall(D3DVECTOR * point, D3DVECTOR * from);
	BOOL  FindSideWall(D3DVECTOR * from, D3DVECTOR * point, int * angles);
	BOOL  HitStageDefault(D3DVECTOR * position, int * angles, D3DVECTOR * from);
	void  MapBetweenTriangles(D3DVECTOR * out, D3DVECTOR * a, D3DVECTOR * b, D3DVECTOR * p);
	int   TriangleTurn(D3DVECTOR * a, D3DVECTOR * b, int * angles);
	UINT  DropSteepContacts(struct CollisionContact * contacts, UINT count);
	void  PushOut(D3DVECTOR * out, struct CollisionContact * contacts, UINT count, CollisionPlane * plane);
	void  QueueCylinder();
	UINT  SphereContactKind();
	BOOL  CylinderHitsStage();
	UINT  SphereContactKind0();
	void  QueueTagLookup();
	int   TagUnderPlayer(struct CSysTagManagerChild * tag);
	void  PlaceBackTag();
	void  FollowTagStamina();
	void  PlayReactionVoice1(); // defined in another object
	int   SprayAnimation(D3DVECTOR * target);
	void  ReportPaint(D3DVECTOR * position);
	int   FollowTagOutline(int yaw);
	void  UpdateTalkTrigger(int talkFlag_MAYBE);
	void  SetupSphereQuery();
	int   ContactAnimation(ColliderResult * contact);
	int   FlyingContactAnimation(ColliderResult * contact);
	int   rollVsItem();
	void  PlayLockOn(); // defined in another object
	void  Bump();
	void  BumpType0();
	void  PlayShoutVoice_MAYBE(); // defined in another object
	void  PlayBump(); // defined in another object
	void  spray_MAYBE();
	// Defined in other objects
	void  playShortOrLongVoice();
	void  playLongVoice3();
	void  PlayProfKGoodJob();
	void  playSpraySound();
	void  PlayTagFinished();
	int   TakeStageContact(int * animation, float * speed, float scale);
	UINT  SweepSphere(D3DVECTOR * from, D3DVECTOR * to, D3DVECTOR * ref, struct CollisionContact * contacts, UINT count, UINT mask, float radius);
	UINT  SweepBody(D3DVECTOR * from, D3DVECTOR * to, struct CollisionContact * contacts, UINT count, UINT mask, float radius);
	int   FindRailOrWallAhead(D3DVECTOR * position, int * angles, D3DVECTOR * from, struct CollisionPlane * plane);
	void  FindFreePlace(D3DVECTOR * position, int * angles);
	BOOL  FindRailAhead(D3DVECTOR * point, int * angles, D3DVECTOR * from);
	BOOL  FindSideRail(D3DVECTOR * from, D3DVECTOR * point, int * angles);
	BOOL  LandOnGrindSurface();
	int   MoveAlongWall(D3DVECTOR * out);
	// Defined in JSRF/PlayerMovement (contacts of the sphere query by kind)
	int   FindDeepestContactType1(int * side, float * depth);
	int   FindDeepestContactType4(int * side, float * depth);
	int   FindDeepestContactType5(int * side, float * depth);
	int   FindDeepestContactType9(int * side, float * depth);
	int   FindDeepestContactType6(int * side, float * depth);
	int   FindDeepestContactType7(int * side, float * depth);
	int   FindDeepestContactType8(int * side, float * depth);
	void  TakePickups();
	int   MoveStep(int * angle, D3DVECTOR * from);
	int   MoveAirborne(int * angle, D3DVECTOR * from);
	int   AdvanceGrind(int * angle);
	// Defined in other objects (called by TakePickups)
	void  PlayCanPickup();
	void  PlayStaminaPickup();
	void  PlayVsItemPickup();
	void  PlayProfKGotGraffitiSoul();
	void  PlayFlagGet();
	BOOL  IsMirrored();
	// (end of the PlayerMethodsTwo declarations)

	// Defined in other objects
	// Called by CPlayerInput (PlayerCameraModes)
	void NextState(int previousState);
	void UpdateSkateMove();
	void PreSkate(int angle);
	void SkateMoveResult1(int angle);
	void SkateMoveResult2(int angle);
	void SkateMoveResult3(int angle);
	int  UpdateSkateState(int variant_MAYBE);
	int  Accelerate();
	int  SkateStep();
	int  SkateStepAfterContact_MAYBE();
	void ApproachTargetSpeed();
	void StartBraking();
	void UpdateSkate();
	void UpdateSkateFrame();
	void PlayLanding();
	void PlayHeavyLanding();
	void PlaySlideSound_MAYBE();
	void ResetMovementState();
	void victory();
	void die(int animation);
	void lose();
	void talk();
	void EnterTalkWait_MAYBE(int unused);
	void EnterTalkTurn_MAYBE();
	void attachCurrentPlayerFiles_MAYBE(UINT charId);
	void CreateObjectSets();
	void LoadStateValues();
	int  StartBoostLoop();
	int  Drown();
	int  EnterPitRespawn();
	int  PitFall();
	void QueueLockOn();
	void TakeLockOn();
	int  StartAnimationLoop();
	void PlayThrowVoice();
	void dealDamage_MAYBE(UINT damage, int reaction, UINT idOfSomethingToCreate, int dropsBall);
	void FreePoses();
	void Blink();
	void UpdatePose();
	void StopLoopSounds();
	void ReleaseObjectSets();
	// 0x00090640-0x00092A79 (PlayerLandState)
	int  MoveWallRide(int * out);
	int  MovePipeAir(int * heading, int railMode_MAYBE);
	int  FindPriorityContact(int * animation, int * speed);
	void UpdateLightHit();
	void GroundTurn0(int direction);
	void GroundTurn1(int direction);
	void GroundTurn2(int direction);
	void GroundTurn3(int direction);
	void GroundCoast();
	void GroundStop();
	void UpdateQueryFrame();
	void UpdateAirborne();
	void AirTurn0(int direction);
	void AirTurn1(int direction);
	void AirTurn2(int direction);
	void AirTurn3(int direction);
	void ApplyFallStep();
	void EnterLightHit();
	void SetJumpSteps(float distance, UINT riseFrames, UINT fallFrames);
	void SetFallStep(float distance, UINT fallFrames);
	void SetPitchFromSlope();
	void UpdateTagFrame();
	void UpdateDrown();
	void WaitForNextState();
	void UpdatePitRespawn();
	void UpdatePit();
	int  ReverseLightHit();
	int  ReverseHitDamaged();
	int  ReverseHeavyHit();
	void PlayProfKDrown();
	void PlayProfKPit();
	void playDrownSound_MAYBE();
	int  ReverseHalfHeavyHit();
	int  StartBackwardJump();
	int  ReverseLightHitAnim95();
	int  ReverseLightHitAnim91();
	int  StartForwardJump();
	int  LightHitBrakeAnim94();
	int  LightHitBrakeAnim92();
	int  StartBackwardJumpPlain_MAYBE();
	int  FallSlowedAnim95();
	int  StartForwardJumpPlain_MAYBE();
	int  FallSlowedAnim99();
	void dropBall();
	void ThrowHeldBall();
	void PassBall(int controllerIndex, int team);
	void EnterHeavyHit();
	int  DamageThrowsBall();
	void ApplyDeceleration();
	void StopLoopSound();
	int  HasStateFlag100_MAYBE();
	// 0x00099AA0-0x0009B4C5 (PlayerAirState) and its callees
	int ResolveLanding();
	void UpdateHalfpipeSkateFrame();
	void UpdateHalfpipeSkateState();
	void UpdateAirborneState();
	void DispatchAir0(int index);
	void DispatchAir1(int index);
	void DispatchAir2(int index);
	void DispatchAir3(int index);
	int UseItemWithoutButton();
	int StartWallride();
	void SetJumpCurve(float distance, UINT riseFrames, UINT fallFrames);
	void SetFallCurve(float distance, int riseFrames, UINT fallFrames);
	void SetCurveSpeed();
	void StartLanding();
	void SetAirTurn();
	void AccelerateWhileHeld();
	void TurnToStick();
	int ResolveJumpLanding();
	void UpdateAir();
	void jumpSub_MAYBE(UINT flags);
	void jump_MAYBE(int jumpKind);
	void UpdateAirFrame();
	void ResetParentState_MAYBE();
	void NextStateIfVictoryDance();
	void SetStateAnimation();
	void UpdateTalkWaitFrame_MAYBE();
	void UpdateTalkWaitState_MAYBE();
	void UpdateTalkTurnFrame_MAYBE();
	void UpdateTalkTurnState_MAYBE();
	void StartHalfpipeSkate(int fromLanding, int createEffect, int playLanding, float speed);
	void ChooseHalfpipeAction();
	void ContinueHalfpipeSkate();
	void halfpipeAir();
	void handplant();
	void grind(int startKind_MAYBE);
	void UpdateGrindFrame();
	int  useItem(int fromButton);
	void wallride(int entryKind_MAYBE);
	int NextYTrickAnimation();
	int NextXTrickAnimation();
	void ShowAnimationPopup(int animation);
	void airScore(int trickType);
	void playLongVoice();
	void playShortVoice();
	void PlayTrickFail();
	void StartLoopSound();
	int NextJumpTrickAnimation();
	struct PlayerStateEntry * GetStateEntry(int animationId);
	int EntryAnimationIndex(int animationId);
	int StartTiredLoop();
	void FollowLoopSound();
	void PlayAnimationVoice();
	int PlayMoveLoop(UINT kind);
	void TrickSound(int kind);
	float EntryAnimationFrames(int animationId);
	void PlayPlayerCue(UINT cue);
	// 0x0009B4D0-0x0009C3B1 (PlayerCombo) and its callees
	void UpdateClearOverlay();
	int ThrowBomb(int isBall, int targetId);
	int PlaceMine();
	void resetCombo_MAYBE();
	void ResetComboCount();
	void incrementCombo();
	void IncrementGrindCombo();
	void PlayProfKLongIdle();
	void PlayProfKLowStaminaClip();
	void PlayProfKDamageClip();
	void ShowPopup(int animation, int position_MAYBE);
	void IncrementGrindScore(UINT trickType_MAYBE);
	void ShowWallridePopup();
	void wallrideHandlplantScore();
	void ShowFlagPopup();
	void EndCombo();
	// 0x0009C3C0 object (PlayerPartSettings)
	Motion * EntryAnimation(int animationId, int ignoreTired);
	UINT GetAnimationFlags(int animationId); // field at 0x14 of the 24-byte entry of the animation table at 0x0020E910
	void PlaySelectVoice();
	void PlayDefeatVoice();
	void PlayInvisibleEnable();
	void PlayInvincibleEnable();
	void PoseTableAnimation();
	void PoseSlopeBlend();
	void PoseSkating();
	void PoseSkatingFast();
	void PoseFirstFrame();
	void PoseBySlope();
	void PoseTurnBlend();
	void PoseHandplantHold();
	void PlayOneShotAnimation();
	void AnimateMovement();
	void AnimateMovementLean();
	void AnimateMovementNoLoop();
	int IsAnimationOnce(int animationId); // field at 0x00 of the 24-byte entry of the animation table at 0x0020E920
	Motion * EntryAnimationVariant(int animationId, int variant);
	// 0x00092A80-0x00094AAF (PlayerLandState)
	void DispatchDamage(int kind, float hitSpeed);
	void DispatchContact(int kind, float hitSpeed);
	int DispatchContactResult(int kind, float hitSpeed);
	int ResetBoost(int animation, int hitSpeed);
	void GrindTimedContact_MAYBE(int animation, int hitSpeed);
	void GunContact(int animation, int hitSpeed);
	void AirGunContact(int animation, int hitSpeed);
	void EnterDrop();
	int ResetBoostToFlatSkate(int animation, int hitSpeed);
	void GroundTimedContact_MAYBE(int animation, int hitSpeed);
	void AirTimedContact_MAYBE(int animation, int hitSpeed);
	void UpdateDrop();
	void SteerCrawl();
	void UpdateHitFrame_MAYBE();
	void UpdateRise();
	int ReverseRamHit91();
	int ReverseRamLayerA4();
	int ReverseRamLayerA5();
	int ReverseLightContact();
	int LayerHitA4();
	int LayerHitA5();
	int ShoutBump();
	int PassBallBackJump();
	int PassBallForwardJump();
	int PassBallReverseHit();
	int PassBallReverseLight();
	int DropBallReverseHalfHeavy();
	int DropBallLayerA4();
	int DropBallLayerA5();
	int DealRamDamage();
	int RamReverseHeavy();
	int RamLayerA4();
	int RamLayerA5();
	int BumpRam();
	int PassBallReverseHeavy();
	int ReverseDropBall();
	int PassBallBackJumpPlain();
	int PassBallForwardJumpPlain();
	int ReverseHitDamagedDrop();
	int ReverseLightDrop();
	int HalfSpeedHitA3();
	int HalfSpeedHitA4();
	int StopHitAir();
	int HitA1Drop();
	int HitA2Drop();
	BOOL methodReturn0();
	int TurnTiredBackJump();
	int TurnTiredBackJumpPlain();
	int TiredBackJumpPlain();
	int GunHitRandomA4A5();
	int GunHitA4();
	int GunHitA5();
	int GunHitRandomA1A2();
	int GunHitA1();
	int GunHitA2();
	void MiscContact(int kind, int unused);
	void damageMisc1(int kind, int unused);
	void ExplosionContact(int kind, int unused);
	void damageExplosion(int kind, int unused);
	int SlowCopContact(int kind, float hitSpeed);
	void LoseSpeed();
	int damageCop_MAYBE(int kind, float hitSpeed);
	void FenceContact(int kind, int unused);
	void damageMisc2(int kind, int unused);
	int damageFire(int kind, int unused);
	int RamHitA3();
	int RamLayerA4Slow();
	int RamLayerA5Slow();
	int RamHitA94();
	int RamLayerA4Pass();
	int RamLayerA5Pass();
	int SlowRamHit91();
	int RamStart();
	int LoseSpeedDamage();
	int TiredRamHitA3();
	int TiredRamHitA94();
	int ResetRamTired();
	// callees defined in other objects
	void SetLayerAnimation(int clip, int frameCount);
	void PlayReactionVoice0();
	void PlayReactionVoice2();
	void PlayReactionVoice3();
	void PlayReactionVoice4();
	void RumbleHit();
	void UpdateWallrideState();
	void WallrideMoveResult0(int angle);
	void WallrideMoveResult1(int angle);
	void WallrideMoveResult2(int angle);
	void WallrideMoveResult3(int angle);
	int  LandOnGround();
	int  LeaveWallride();
	int  StartGrind();
	void ClampSpeed();
	void UpdateWallrideFrame();
	int  UpdateWallride();
	int  TickWallride();
	// 0x00097CB0-0x000980FF (PlayerGrindView)
	void  UpdateGrindState();
	void  DispatchGrind0(int index);
	void  DispatchGrind1(int index);
	void  DispatchGrind2(int index);
	void  DispatchGrind3(int index);
	int   FallOffRail();
	int   BumpOffRail();
	void  ChangeSpeed();
	float SteerFactor();
	// 0x00098100-0x00099A9F (PlayerGrindView)
	int   UpdateGrind();
	void  SteerTowardsPipe(int turnRate);
	void  ApproachContactRatio();
	void  UpdateRailSpeed();
	void  SaveHandplantAngles();
	void  SetPipeTurnLimit();
	void  HalfpipeAirTricks();
	void  UpdateHandplantFrame();
	void  UpdateHalfpipeAirState();
	void  DispatchHalfpipeAir0(int index);
	void  DispatchHalfpipeAir1(int index);
	void  DispatchHalfpipeAir2(int index);
	void  DispatchHalfpipeAir3(int index);
	int   StartGrindAtVerticalSpeed();
	void  UpdateAirTricks();
	void  UpdateHandplant();
	void  UpdateHalfpipeAirFrame();
	int   PickComboAnimation();
	int   ToggleMirrorAnimation();
	int   AdvanceComboAnimation();
	void  PlayGrindTrick();
	void Nop0Arg() { }   // what the state tables hold for a state with nothing to do
	BOOL methodReturn1();   // what the tables hold for a state that always passes
};


// Spawned as an action object. Holds a copy of the pickups from the mission bin.
struct PickupList : CActBase {
	Pickup * allocatedPickups; // 0x44
	UINT     count;            // 0x48

	PickupList(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, OffCnt * pickupList);
	void GetModels();
	virtual ~PickupList();

	virtual void Exec0Default();                        // 0x00043370
	virtual void Exec1Default();                        // 0x000433C0
	virtual void DrawListDefault(unsigned phase);       // 0x00043EC0
	virtual void DrawListFreezeCam(unsigned phase)      { DrawListDefault(phase); }
	virtual void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }
};

// Draw-tree view for the mystery tape collection screen
struct CMysteryTapeCollectView : CDrawBase {
	void * m_lpvMiscFile; // 0x98, FileGet(eFILETYPE_MISC, 0, 5, 1)
	float  animFrame;      // frame value advanced by AdvanceFrame
	BOOL   soundPlayed;      // set once the collect sound has played
	DWORD  m_dwTapeID;    // 0xA4

	CMysteryTapeCollectView(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, DWORD dwTapeID);
	virtual ~CMysteryTapeCollectView();

	virtual void Exec0FreezeCam(); // 0x000439F0
	virtual void DrawListFreezeCam(unsigned phase); // folded into 0x0001E1A0
};

// Camera block filled by SampleCameraAnim in CMysteryTapeCollectView's
// Exec0FreezeCam; only the first eight values are set or read there.
struct CameraBlock {
	D3DVECTOR position;  // copied to CDrawBase::cameraPosition
	D3DVECTOR direction; // copied to CDrawBase::cameraTarget
	DWORD     roll;  // 0x3555 on input, copied to CDrawBase::cameraRoll
	DWORD     fov;  // copied to CDrawBase::cameraFov
	float     nearZ; // 0x20, SetProjection's near plane
	float     farZ;  // 0x24, SetProjection's far plane
	DWORD     pad_0x28[6];
};

// List of graffiti souls spawned by CSpawnedGraffitiSoul, at 0x001F9138: nodes are
// appended at the tail and get increasing ids.
struct GraffitiSoulNode {
	GraffitiSoul             soul;
	UINT                     id;       // 0x30
	GraffitiSoulNode     * * prevLink; // 0x34, the pointer that points to this node
	GraffitiSoulNode       * next;     // 0x38
};

struct GraffitiSoulList {
	GraffitiSoulNode   * head;
	GraffitiSoulNode * * tail; // &head when empty, else &last->next
	UINT                 counter;

	~GraffitiSoulList() { }
	GraffitiSoulNode * FindNode(UINT id);
	void RemoveNode(UINT id);
	UINT Add(GraffitiSoul * soul);
	void Erase(GraffitiSoulNode * node);
	GraffitiSoulNode * GetHead(); // the body is Language::Get's, folded with it
};

// Action class with vtable 0x001CA6C8: an object at a position that stays
// until its eFLAGLIST_SPECIAL flag is set, with a collider and one model
struct CCollectible : CActBase {
	D3DVECTOR           position;
	DWORD               flagIndex; // MysteryTapePlacement::flagIndex
	Progress    * model; // FileGet(eFILETYPE_MISC, 0, 1, 0x11)
	void              * animation; // FileGet(eFILETYPE_MISC, 0, 4, 8)
	float               animFrame; // frame value, advanced by Exec1Default
	BOOL                notCollected; // flag not set yet
	BOOL                inView; // result of GetFadeInView
	int                 regionHandle; // handle for CStageRegions::IsRegionMarked
	float               light; // light value from LightStack::LightValue
	float               fade; // fade from GetFadeInView
	ColliderSphereQuery query;

	CCollectible(CActBase * lpParent, eACTID ActID, eACTFLAG Flags, MysteryTapePlacement * param);
	virtual ~CCollectible();

	virtual void Exec0Default();                  // 0x000438C0
	virtual void Exec1Default();                  // 0x00043910
	virtual void DrawListDefault(unsigned phase); // 0x000445A0
	virtual void Exec0FreezeCam()                       { Exec0Default(); }
	virtual void Exec1FreezeCam()                       { Exec1Default(); }
	virtual void DrawListFreezeCam(unsigned phase)      { DrawListDefault(phase); }
	virtual void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }
};

// Action class with vtable 0x001CA748: a spawned graffiti soul with a
// collider and two misc-file models
struct CSpawnedGraffitiSoul : CActBase {
	GraffitiSoul        soul;     // 0x44
	int                 regionHandle; // handle from CStageRegions::FindRegion
	float               animFrame; // frame value, advanced by Exec0Default
	BOOL                inView; // result of GetFadeInView
	float               light; // light value from LightStack::LightValue
	UINT                nodeId; // id of this soul's node in g_graffitiSoulList
	DWORD               soulId; // soul.soulId_MAYBE
	Progress    * model; // FileGet(eFILETYPE_MISC, 0, 1, 4)
	Progress    * secondModel; // FileGet(eFILETYPE_MISC, 0, 1, 5)
	void              * animation; // FileGet(eFILETYPE_MISC, 0, 4, 3)
	DWORD               unused_0x98;
	BOOL                uncollected; // CSaveData::IsSoulSpawnedUncollected
	ColliderSphereQuery query;
	float               fade; // fade from GetFadeInView

	CSpawnedGraffitiSoul(CActBase * parent, eACTID index, eACTFLAG bitfieldValue, GraffitiSoul * soul);
	virtual ~CSpawnedGraffitiSoul();

	virtual void Exec0Default();                  // 0x00043660
	virtual void Exec1Default();                  // 0x000436C0
	virtual void DrawListDefault(unsigned phase); // 0x00044400
	virtual void Exec0FreezeCam()                       { Exec0Default(); }
	virtual void Exec1FreezeCam()                       { Exec1Default(); }
	virtual void DrawListFreezeCam(unsigned phase)      { DrawListDefault(phase); }
	virtual void DrawListUncoveredPause(unsigned phase) { DrawListDefault(phase); }
};

#endif
