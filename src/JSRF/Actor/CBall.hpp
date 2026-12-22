/* The action with id 0x50 that moves the carried object (Ball): a state machine over four tables of state functions. */
#ifndef CBALL_HPP
#define CBALL_HPP

#include "../Event/Action.hpp"
#include "../Stage/CSysColiManager.hpp" // CollisionQuery, ColliderSphereQuery

struct CPlayer;
struct Progress;
struct BallParams;

struct CBall : CActBase {
	// Values of state: the index into the four tables of state functions
	enum : int {
		STATE_REST,        // lies where it is, nothing moves it
		STATE_HOMING,      // thrown at a team mate (receiver) and turning towards the player in flight
		STATE_LAUNCH,
		STATE_RISE,
		STATE_HIGH_LAUNCH
	};
	// Bits of flags
	enum : int {
		FLAG_VISIBLE       = 0x01, // drawn; the movement queries run
		FLAG_NO_HEADING    = 0x02, // the throw gave no horizontal direction
		FLAG_HOMING        = 0x04, // follows the receiver (FollowPlayer); the carried-ball object is told when it ends
		FLAG_RISING        = 0x08, // the flight is still rising: it turns flat and falls under gravity
		FLAG_POSITION_SET  = 0x20, // position was just set: this frame runs the placed table, not the movement
		FLAG_MOVE_SKIPPED  = 0x40  // the movement was skipped; Exec1Default clears it and FLAG_POSITION_SET
	};

	int            state;         // 0x44, index into the four tables of state functions
	D3DVECTOR      prevPosition;  // 0x48
	D3DVECTOR      position;      // 0x54
	int            pitch;         // 0x60, advanced by the distance moved
	int            yaw;           // 0x64, from heading
	int            unused_0x68;
	D3DVECTOR      heading;       // 0x6C, horizontal (unit length, or zero)
	D3DVECTOR      moveDirection; // 0x78, of the last movement
	float          speed;         // 0x84, horizontal
	float          speedY;        // 0x88, vertical
	float          moveDistance;  // 0x8C, of the last movement
	UINT           stateFrames;   // 0x90, frames in the state, counted up to queryDelay
	UINT           queryDelay;    // 0x94, frames in the state before the sphere collider query starts
	eACTID         receiver;      // 0x98, action followed in state 1 (eACTID_NOTINDEXED: none)
	UINT           flags;         // 0x9C
	int            ribbonId;      // 0xA0, id of the ribbon action the constructor makes
	BallParams *   params;        // 0xA4, movement parameters
	BYTE           pad_0xA8[0x50];
	int            hitCount_MAYBE;
	int            lastPlayerId_MAYBE;
	Progress *     model;         // 0x100, FileGet(0x0B, 0, 1, 0xF)
	Progress *     shadowModel_MAYBE;     // FileGet(0x0B, 0, 3, 0)
	CollisionQuery      movementQuery; // 0x108, the box of the move
	ColliderSphereQuery sphereQuery;   // 0x14C

	CBall(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CBall();

	void Throw(int stateIndex, D3DVECTOR * position, D3DVECTOR * direction, D3DVECTOR * previousPosition, eACTID receiver);
	void SetRestPosition(D3DVECTOR * position);
	void PlaceAt(int unused, D3DVECTOR * position);
	void AddMovementQuery();
	void UpdateColliderQuery();
	void Bounce(void * hitInfo, BOOL isStageHit);
	void FollowPlayer(CPlayer * player);
	void EnterRest();
	void RelaxPitch();
	void Spin();
	void EnterLaunchAtPlayer();
	void MoveLaunched();
	void EnterLaunch();
	void MoveAirborne();
	void UpdateQueries();
	void EnterRise();
	void EnterHighLaunch();
	void ResolveCollision();
	void ResolveMovement();

	virtual void Exec0Default();            // 0x00085480
	virtual void Exec1Default();            // 0x000854B0
	virtual void DrawListDefault(unsigned); // 0x000854E0
	void Nop0Arg() { }   // what the table holds for a state with nothing to do
};

#endif
