/* JSRF Decompilation: JSRF/Actor/CTrailWalker.hpp
Declarations for the object at 0x000D1440 (see CTrailWalker.cpp): the
component CTrailWalker (vtable 0x001CE450, 0x1000 bytes) of a mission object
that walks, falls and bounces on the stage with a trail of points, derived from
the abstract base CMissionComponent_MAYBE.
*/

#ifndef CTRAILWALKER_HPP
#define CTRAILWALKER_HPP

#include "CRouteWalker.hpp" // CMissionComponent_MAYBE, CFlock, CMissionGeometry, vAddProd
#include "CPointWalker.hpp" // WalkPoint
#include "CPathEnemy.hpp" // Progress, PoseTreeAtTime, PoseTreeBlend, g_missionPlayer, g_missionGeometry
#include "../Effect/CMotionTrail.hpp" // EnemyFile, vInverse
#include "../Player/CPlayer.hpp" // CPlayer
#include "../Stage/CFallingStageObjects.hpp" // ColliderResult
#include "../Event/Action.hpp"         // g_lpActMan
#include "../Player/PlayerMethodsTwo.hpp" // ObjectGrindPathNode
#include "../../MUSASHI/MMatrix.hpp"

struct Motion;
Motion * NewAnimation(Motion * anim, UINT frames);
float __fastcall DistanceXZ(float * from, float * to);
void  __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v);

// The callback that the factory hands to the owner (0xE8 of the mission object):
// the sound for an event of the owner
int __cdecl RequestEventSound(int event, D3DVECTOR * position);

// The factory: makes the component of a mission object (0x000D39C0)
struct MissionRecord;
void __cdecl MakeComponent(CFlock * object, MissionRecord * record);

// The states of the component, the index into g_trailStates. A and B are the two
// sides that ReactToBodyHit knocks the component over to (the sign of the cross
// product of the hit direction); WAIT_KNOCKED_DOWN_A and WAIT_THROWN share a function.
enum : int {
	STATE_0, STATE_ADVANCE_STAGE, STATE_WAIT_FOR_TURN, STATE_START_TRAIL, STATE_EXTEND_TRAIL, STATE_5,
	STATE_RETRACT_TRAIL, STATE_RETURN_TO_WALK, STATE_WALK_TRAIL, STATE_FALL, STATE_WAIT_FOR_MOTION_END,
	STATE_TOGGLE_ANIMATION, STATE_WAIT_FOR_FACING, STATE_START_TRAIL_AT_PLAYER, STATE_EXTEND_TRAIL_TO_PLAYER,
	STATE_WAIT_FOR_COUNTER, STATE_RETRACT_TRAIL_SLOWLY, STATE_RETRACT_CLOSED_TRAIL, STATE_RETURN_TO_STAGE,
	STATE_RECOVER_B, STATE_RECOVER_A, STATE_KNOCKED_DOWN_A, STATE_WAIT_KNOCKED_DOWN_A, STATE_KNOCKED_DOWN_B,
	STATE_WAIT_KNOCKED_DOWN_B, STATE_THROWN_UP, STATE_WAIT_THROWN, STATE_FADE_OUT
};

// The animation states (the field at 0xF30), the index into g_motionStates,
// named by the state that sets them.
enum : int {
	MOTION_WALK, MOTION_RESTART_WALK, MOTION_BEFORE_TRAIL, MOTION_EXTEND_TRAIL, MOTION_ON_TRAIL,
	MOTION_TRAIL_END, MOTION_FALL, MOTION_CHOSEN_ONCE, MOTION_CHOSEN_LOOP, MOTION_BEFORE_TRAIL_AT_PLAYER,
	MOTION_EXTEND_TRAIL_TO_PLAYER, MOTION_HOLD_TRAIL, MOTION_RETRACT_TRAIL, MOTION_RETRACTED, MOTION_RECOVER_B,
	MOTION_RECOVER_A, MOTION_KNOCKED_DOWN_A, MOTION_LYING_A, MOTION_KNOCKED_DOWN_B, MOTION_LYING_B,
	MOTION_THROWN_UP, MOTION_LYING_THROWN, MOTION_SPRAYED, MOTION_HOLD_LAST_FRAME
};

// The component (0x1000 bytes). The state functions are the virtual and the
// non-virtual methods that g_trailStates lists by state number.
struct CTrailWalker : CMissionComponent_MAYBE {
	CFlock *        owner;         // 0x04
	int                   state;         // 0x08
	BYTE                  pad_0x0C[4];
	int                   counter;       // 0x10
	D3DVECTOR             position;      // 0x14
	BYTE                  pad_0x20[0x0C];
	float                 light;                // 0x2C, light value
	DWORD                 waypointCount;        // 0x30, the places of the mission record the walk goes through
	WalkPoint *           waypoints;            // 0x34, the places
	int                   waypointIndex;        // 0x38, the place the walk is heading to
	int                   waypointStep;         // 0x3C, +1 or -1: the way through the places
	D3DVECTOR             hitDirection;         // 0x40, the direction away from what the body hit
	int                   angle;         // 0x4C
	D3DVECTOR             normal;        // 0x50
	D3DVECTOR4            boundSphere;          // 0x5C, centre and radius of the model that visibility is measured by
	int                   pickupsSpawned;       // 0x6C, set once the pickups were spawned
	int                   visibility;           // 0x70, how visible the model is (GetVisibility)
	UINT                  blinkCount;           // 0x74, steps of the blinking before the owner is deleted (FadeOut)
	float                 blink;                // 0x78, scale of the model while it blinks
	float                 fade;                 // 0x7C, the scale that blinking falls to
	int                   trailBone;            // 0x80, the bone that the trail comes out of (0xE or 0x12)
	UINT                  stage;                // 0x84, 0 to 3: the turns of the trail since the walker came out
	int                   surface;              // 0x88, what the trail stopped on: 0 floor, 1 wall, 2 ceiling
	int                   facingTime;           // 0x8C, the frames the trail stays out before it is drawn back
	D3DVECTOR             points[300];          // 0x90, the points of the trail; count of them are in use
	D3DVECTOR             endDirection;         // 0xEA0, direction of the end of the trail
	D3DVECTOR             startDirection;       // 0xEAC, direction of the start of the trail
	int                   count;         // 0xEB8
	int                   walkIndex;            // 0xEBC, the point of the trail that the walker stands at
	int                   walkEnd;              // 0xEC0, the point the walk along the trail ends at
	MGLROTATE             rotation;      // 0xEC4
	D3DVECTOR             hitPoint;             // 0xED4, where the end of the trail hit the stage
	float                 extendSpeed_MAYBE; // 0xEE0, ramps up while the trail is extended
	int                   handles[4];    // 0xEE4
	Progress * *          models;        // 0xEF4
	Progress *            extraModel;    // 0xEF8, a model (FileGet type 0xB, 0x12)
	int                   layerIndex_MAYBE; // 0xEFC, index of the model drawn with the model
	Motion * *             animations;    // 0xF00
	Motion *               animation;     // 0xF04
	Motion *               blend;         // 0xF08
	Motion *               overlay;       // 0xF0C
	Motion *                pose1;         // 0xF10
	Motion *                pose2;         // 0xF14
	void *                pose3;         // 0xF18
	float                 frame;         // 0xF1C
	float                 blendFrame;    // 0xF20
	float                 overlayFrame;  // 0xF24
	float                 blendWeight;   // 0xF28
	BYTE                  pad_0xF2C[4];
	int                   motion;        // 0xF30, the animation state (g_motionStates)
	int                   previous;      // 0xF34
	int                   phase;         // 0xF38, 0 starts the state, 1 plays it, 2 is done
	int                   second;        // 0xF3C
	CollisionQuery        query;         // 0xF40
	ColliderSphereQuery   body;          // 0xF84
	ColliderSphereQuery   feet;          // 0xFA8
	D3DVECTOR             bounds[2];     // 0xFCC
	int                   rail;                 // 0xFE4, the collision object made by MakeRail
	UINT                  tag;           // 0xFE8
	float                 tagFraction;   // 0xFEC, how far the tag is sprayed (UpdateTag)
	float                 tagFrame_MAYBE; // 0xFF0, frame of the tag (UpdateTag)
	int                   pointId;              // 0xFF4, the point registered with g_pointRegistry
	int                   pointReleasePending;  // 0xFF8, 1 asks the draw to release the point
	int                   handle;        // 0xFFC

	CTrailWalker(CFlock * owner);                         // 0x000D27F0
	virtual ~CTrailWalker();                                    // 0x000D2AA0, scalar deleting destructor 0x000D3A40
	virtual void Update();                                    // 0x000D2B90
	virtual void LateUpdate_MAYBE();                                    // 0x000D2C50
	virtual void Draw(unsigned phase);                    // 0x000D2D80
	virtual void DrawEvent_MAYBE(unsigned phase);                    // 0x000D3040

	void State0();
	void Fall();
	void WaitForMotionEnd();
	void ToggleAnimation();
	void FadeOut();
	void QueryCollisions();
	void ResolveCollisions();
	BOOL TurnTo(D3DVECTOR * target, int step);
	BOOL TurnToward(D3DVECTOR * target, int step, int limit);
	BOOL IsTrailClosed();
	void DrawTrail();
	void CreateEffects();
	void DeleteEffects();
	void State5();
	void ReactToBodyHit();
	int  AddTrailPoint(D3DVECTOR * target, int unused);
	void ShortenTrail(UINT count);

	// The states that g_trailStates lists after the scalar deleting destructor
	// (0x000D3A60 ... 0x000D4440, this object) and the
	// animation 0x000D5170 (the next object)
	void AdvanceStage();
	void WaitForTurn();
	void StartTrail();
	void ExtendTrail();
	void RetractTrail();
	void ReturnToWalk();
	void WalkTrail();
	void WaitForFacing();
	void StartTrailAtPlayer();
	void ExtendTrailToPlayer();
	void WaitForCounter();
	void RetractTrailSlowly();
	void RetractClosedTrail();
	void ReturnToStage();
	void RecoverB();
	void RecoverA();
	void KnockedDownA();
	void KnockedDownB();
	void WaitKnockedDownB();
	void ThrownUp();
	void WaitKnockedDown();
	void UpdateAnimation();
	void UpdateFacingBlend();
	void LoopWithBlend();
	void StartLoop();
	void PlayLooping();
	void LoopOnTrail();
	void PlayOnce();
	void PlayFall();
	void PlayChosenOnce();
	void StartChosenLoop();
	void PlayOnceWithOverlay();
	void ContinueLooping();
	void PlayAfterRetract();
	void PlayRecoverB();
	void PlayRecoverA();
	void PlayKnockedDownA();
	void PlayLyingA();
	void PlayKnockedDownB();
	void PlayLyingB();
	void LoopAnimation();
	void PlayLyingThrown();
	void PlayCounterpart();
	void HoldLastFrame();
};

#endif
