/* JSRF Decompilation: JSRF/Core/KeyframeAnimation.hpp
Declarations for the keyframe animation object at 0x0005D3B0 (see
KeyframeAnimation.cpp): blending of 16-bit angle triples, of the pose of a bone
tree from two cursors into the keys of an animation, and the evaluation of a
camera path.
*/

#ifndef KEYFRAMEANIMATION_HPP
#define KEYFRAMEANIMATION_HPP

#include "../Player/CPlayer.hpp" // CameraBlock
#include "../../MUSASHI/MMath.hpp"
#include "../../MUSASHI/MMatrix.hpp"

// Channels of an BoneKeys record
enum eANIMCHANNEL : int {
	eANIMCHANNEL_TRANSLATION = 0x01,
	eANIMCHANNEL_SCALE       = 0x04,
	eANIMCHANNEL_ROTATION    = 0x10,
};

#include "../Player/Motion.hpp"

// A position between two frames of the keys of a bone (0x14 bytes, every
// caller reserves five words); kind is set only by DrawAnimated, for the
// function of g_meshDrawFuncs the meshes of DrawMeshTreeAtKeys call
struct AnimCursor {
	BoneKeys * keys;  // 0x00
	int            from;  // 0x04, frame
	int            to;    // 0x08, frame
	float          t;     // 0x0C, 0 at from, 1 at to
	int            kind;  // 0x10
};

// What SampleBonePose yields for a bone at a frame (0x24 bytes)
struct AnimPose {
	D3DVECTOR translation; // 0x00
	int       rotation[3]; // 0x0C, angles (0x10000 is a turn)
	D3DVECTOR scale;       // 0x18
};

// A bone of a collision tree (0x30 bytes): TransformCollisionBones moves the matrix
// stack along one for an animation
struct CollisionBone {
	D3DVECTOR            position;    // 0x00
	int                  angles[3];   // 0x0C
	D3DVECTOR            scale;       // 0x18
	struct ObjectCollisionModel * model; // 0x24, handed to g_collisionManager
	CollisionBone *  child;       // 0x28
	CollisionBone *  next;        // 0x2C
};

extern void (__cdecl * g_meshDrawFuncs[])(Progress * drawer, ProgressMesh * mesh);


// A key of a camera path with a vector (0x10 bytes) or a value (8 bytes);
// time is in frames since the first key
struct CameraKeyVector {
	UINT      time;
	D3DVECTOR value;
};
struct CameraKeyValue {
	UINT time;
	int  value;
};

// The keys of a camera path: position, direction, then the values for
// CameraBlock::roll and fov, with their key counts
struct CameraPath {
	CameraKeyVector * position;      // 0x00
	CameraKeyVector * direction;     // 0x04
	CameraKeyValue  * angleA_MAYBE;      // 0x08
	CameraKeyValue  * angleB_MAYBE;      // 0x0C
	UINT                  positionCount; // 0x10
	UINT                  directionCount; // 0x14
	UINT                  angleACount_MAYBE; // 0x18
	UINT                  angleBCount_MAYBE; // 0x1C
};

// A camera animation (a miscellaneous file of the stage)
struct CameraAnim {
	CameraPath * path;   // 0x00
	UINT             frames; // 0x04, length
};

// Camera of an animation at a frame: in is copied to out, then the keyed
// values are set
void SampleCameraAnim(const CameraBlock * in, CameraAnim * anim, float frame, CameraBlock * out);
// Advances a frame by step and wraps it (clamp 0) or stops at the last
// frame or at 0 (clamp 1, returns TRUE then)
BOOL AdvanceFrame(CameraAnim * anim, float * frame, float step, BOOL clamp);

// Pose of one bone at a frame (FALSE when the frame or the bone is out of range)
BOOL SampleBonePose(Motion * anim, float frame, UINT bone, AnimPose * out);
// Poses the bone tree root into frame frame of dst from an animation at a time
BOOL PoseTreeAtTime(ProgressMesh * root, Motion * dst, int frame, Motion * src, float time);
// ... from two animations at their times (the first adds the second on top
// for PoseTreeAdded; PoseTreeBlend blends them by a weight)
void PoseTree(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB);
BOOL PoseTreeBlend(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB, float blend);
void PoseTreeAdded(ProgressMesh * root, Motion * dst, int frame, Motion * a, float timeA, Motion * b, float timeB);
// Moves the matrix stack along a collision bone tree for an animation
void MoveCollisionTree(CollisionBone * root, Motion * anim, float time);
// Draws a mesh tree with an animation (kind selects the mesh function)
void DrawAnimated(Progress * drawer, ProgressMesh * root, Motion * anim, float time, int kind);

void operator_delete_wrapper(void * ptr);

// Called by the action classes of CPlayer
BOOL addModOrClamp(struct Motion * anim, float * out, float increment, BOOL clamp);

#endif
