/* JSRF Decompilation: JSRF/Player/PlayerStateTables.hpp
Declarations for the CPlayer methods at 0x000A0120-0x000A1C46: the movement
state table, the animation table, the next animation of the combo and air
sequences, and the skate state step (UpdateSkateState to RumbleHit).

*/

#ifndef PLAYERSTATETABLES_HPP
#define PLAYERSTATETABLES_HPP

#include "PlayerCombo.hpp"
#include "PlayerLandState.hpp" // PlayerContactMethod, PlayerAngleMethod
#include "../Mission/RacePathManager.hpp" // CRumble (rumble player)
#include "PlayerGrindView.hpp" // GRIND

// One variant (0x30 bytes) of an entry of the table of the player's movement
// states that GetStateEntry gives; the numbers are the offsets in the variant
struct PlayerStateEntry {
	int   poseKind;  // which update function runs the state (UpdatePose switch)
	float firstStep;  // frames per step of the first animation
	float followStep;  // frames per step of the following animation
	int   firstAnimation;  // first animation
	int   followAnimation;  // following animation
	UINT  blendKind;  // how the blend into the state is made: 2 reads the curve at blendCurve
	float blendStep;  // step of the blend into the state
	UINT  followBlendKind;  // how the blend of the following animation is made, 2 reads the curve at blendCurve
	float followBlendStep;  // step of the blend
	int   trailKind;  // which set of graphics settings (GST_GIZA_*) shapes the trail
	int   popupRow;   // row of popupTable shown for the state (ShowPopup), -1 for none
	UINT  flags;     // 0x2C: 1, 2, 0x40 turn bookkeeping; 4, 8 mirror the state; 0x10, 0x20 unmirror; 0x100
};

// The movement block the player is using (PlayerStats::move[invincible])
#define MOVEROW(p) (&(p)->stats->move[(p)->invincible])

// Each state has the normal variant and the one for the mirrored player (mirrored)
struct PlayerStatePair {
	PlayerStateEntry normal;
	PlayerStateEntry mirrored;
};

// An entry of the table of animations (0x18 bytes): the animation of the
// current player file set and its alternates (EntryAnimation, EntryAnimationVariant)
struct PlayerAnimEntry {
	int  fileIndex;  // index into animationFiles
	int  tiredFileIndex;  // the one used while tired (below tiredStamina), or -1
	int  leanRightFileIndex;  // leaning right (kind 1), or -1
	int  leanLeftFileIndex;  // leaning left (kind 2), or -1
	int  playsOnce;  // nonzero when the animation is played once and then stops
	UINT moveFlags;  // movement flags it sets (PoseTableAnimation)
};

extern PlayerStatePair g_playerStateEntries[];
extern PlayerAnimEntry g_playerAnimEntries[];
extern BYTE g_skateSoundFramesA_MAYBE[0x1C];
extern BYTE g_skateSoundFramesB_MAYBE[0x1C];
extern BYTE g_turnSoundFramesA_MAYBE[0x1C];
extern BYTE g_turnSoundFramesB_MAYBE[0x1C];
extern BYTE g_handplantSoundFrames_MAYBE[0x1C];
extern UINT g_partModel0Variants_MAYBE[4];
extern UINT g_partModel1Variants_MAYBE[4];
extern UINT g_partModel2Variants_MAYBE[4];
extern UINT g_comboStartAnimations_MAYBE[6];
extern UINT g_comboSideAnimations_MAYBE[12];
extern UINT g_mirroredComboAnimations_MAYBE[6];
extern UINT g_comboFollowAnimations_MAYBE[6];
extern UINT g_jumpTrickAnimations[4];
extern UINT g_yTrickAnimations[4];
extern UINT g_xTrickAnimations[4];
extern UINT g_comboPathAnimations_MAYBE[0x20];

extern PlayerContactMethod g_skateContactHandlers[12];
extern PlayerAngleMethod g_skateMoveResultHandlers[4];
extern PlayerMethod g_preSkateByDirection[8];
extern PlayerMethod g_skateMoveResult1ByDirection[8];
extern PlayerMethod g_skateMoveResult2ByDirection[8];
extern PlayerMethod g_skateMoveResult3ByDirection[8];
extern PlayerMethod g_wallrideMoveResult0ByDirection[8];
extern PlayerMethod g_wallrideMoveResult1ByDirection[8];
extern PlayerMethod g_wallrideMoveResult2ByDirection[8];
extern PlayerMethod g_wallrideMoveResult3ByDirection[15];
extern float g_boostAccelScale_MAYBE;
extern PlayerContactMethod g_wallrideContactHandlers[12];
extern PlayerAngleMethod g_wallrideMoveResultHandlers[4];

#endif
