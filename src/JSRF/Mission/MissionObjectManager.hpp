/* JSRF Decompilation: JSRF/Mission/MissionObjectManager.hpp
Declarations for the object at 0x000C0470 (see MissionObjectManager.cpp): the action
CMissionObjectManager (vtable 0x001CDC18), which owns the singletons of
the mission objects, the free functions that reach a mission object by its
action ID, and the functions that make one from a record.
*/

#ifndef MISSIONOBJECTMANAGER_HPP
#define MISSIONOBJECTMANAGER_HPP

#include "../Stage/GraphSearch.hpp" // GraphSearch
#include "../Player/PlayerSnapshot.hpp" // CPlayerSnapshot
#include "../Effect/CEffectList.hpp" // CEffectList
#include "MissionPlayerState.hpp" // MissionPlayerState
#include "CMissionGeometry.hpp" // CMissionGeometry
#include "../Actor/CFlock.hpp" // CFlock, CPathNode
#include "../Player/PlayerHelpers.hpp" // vDiff
#include "../../MUSASHI/MMatrix.hpp"

// The part of a record's data that SetupRoute and its siblings read
struct MissionRecordData {
	D3DVECTOR position;   // 0x00
	union {
		D3DVECTOR target;        // 0x0C
		Angles    targetAngles;  // the heading, for the kinds that start with one
	};
	UINT      nodeCount;   // 0x18
};

// A record that SpawnMissionObject turns into a mission object
struct MissionRecord {
	UINT                    kind;      // 0x00
	int                     testIndex;
	MissionRegion *         region;
	int                     count;
	MissionRecordData * data;      // 0x10
};

typedef void (__cdecl * MissionSpawnFunc)(CFlock * object, MissionRecord * record);

// Functions called when an object of the kind is made, indexed by kind (0 for none)
extern MissionSpawnFunc g_missionSpawnFuncs[0x1d];

// The singletons the action makes (g_stageObjectRng + 0x60 ...)
extern GraphSearch *  g_graphSearch;
extern MissionPlayerState *  g_missionPlayer;
extern CMissionGeometry *  g_missionGeometry;
extern CPlayerSnapshot *  g_playerSnapshot;

// Free functions on a mission object that is reached by its action ID (IsTagged_MAYBE and its three siblings are members of CMissionObjectManager, below)

struct CMissionObjectManager : CActBase {
	int defeatedCount;  // 0x44, the objects taken out of the mission so far (AddToCount)
	int totalCount;  // 0x48, the sum of the counts of the objects made
	int spare_MAYBE;  // 0x4C

	CMissionObjectManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CMissionObjectManager();                  // 0x000C0D90
	virtual void Exec0Default();                            // 0x000C0470
	virtual void Exec1Default();                            // 0x000C0490
	virtual void DrawListDefault(unsigned phase);         // 0x000C04A0
	virtual void Exec0FreezeCam();                          // folded into 0x000AECC0
	virtual void Exec1FreezeCam();                          // folded into 0x000AEE80
	virtual void DrawListFreezeCam(unsigned phase);       // inline, folded into 0x000B3DE0
	virtual void DrawListUncoveredPause(unsigned phase);  // inline, folded into 0x000B3DE0

	void InitSingletons();
	void GetCounts(int * outDefeated, int * outTotal);
	void AddToCount(int amount);
	BOOL IsTagged_MAYBE(eACTID ActID); // these four ignore this: they are called on the 0x12B1 object but look the object they test up by ID
	BOOL IsDefeated(eACTID ActID);
	BOOL IsKnockedOver_MAYBE(eACTID ActID);
	BOOL IsKnockedOverOrGone_MAYBE(eACTID ActID);
	void SetGraph(BoxGraph * graph); // the four below ignore this as well (CMission::runNonblockingCmd calls them on the object)
	void ForcePlayerInRegion(eACTID ActID);
	void StopRoute_MAYBE(eACTID ActID);
	int  CreateEffectList(CActBase * lpParent, BYTE * table);
	void SetupRoute(CFlock * object, MissionRecord * record);
	void SetupStill(CFlock * object, MissionRecord * record);
	void SetupRouteLift_MAYBE(CFlock * object, MissionRecord * record);
	void SetupFacing(CFlock * object, MissionRecord * record);
	void SetCountFromRecord(CFlock * object, MissionRecord * record);
	void SetEmpty(CFlock * object, MissionRecord * record);
	void FreeSingletons();
	int  SpawnMissionObject(CActBase * lpParent, MissionRecord * record, BOOL flagged_MAYBE);
};

#endif
