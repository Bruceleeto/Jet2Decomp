/* JSRF Decompilation: JSRF/Files/CCacheBuilder.hpp
Types of the object at 0x00024C90-0x000252DF: CCacheBuilder, the action that builds
the file cache in the background (it copies the files named by the cache tables
Cache00.tbl to Cache08.tbl to the Z: drive, one file per step, and leaves a marker
file for each table it finished), and the global functions that start and control it.
SCacheTable, the format of a cache table file, is read by FileManager
(FileTypeReaders, declared in FileManager.hpp), which this header is included from.
*/

#ifndef CCACHEBUILDER_HPP
#define CCACHEBUILDER_HPP

#include "../Event/Action.hpp"
#include <xtl.h>

// A cache table file: a count and the offset of
// the list of path offsets, both relocated by FileManager::readCacheTable
struct SCacheTable {
	UINT     count;
	char * * paths;
};

enum eCACHESTATE : int {
	eCACHESTATE_UNKNOWN         = 0,
	eCACHESTATE_QUEUEFILE       = 2,
	eCACHESTATE_PREPFILEMANAGER = 6,
	eCACHESTATE_READCACHEFILE   = 7
};

// The cache builder (id 0x1DF1, vtable 0x001C4D58, 0x180 bytes). It works on one
// cache table at a time (cacheCounter2, -1 for none; 9 is the last, the one
// whose marker file has no number): for each path of the table whose bit in
// the done bitmap is clear it queues the file, which makes the file manager
// copy it, and when all bits are set it writes the marker file.
struct CCacheBuilder : CActBase {
	BOOL         active;         // 0x44, set by activateCacheBuilder
	int          cacheCounter2;  // 0x48, the table being worked on
	UINT         cacheCounter1;  // 0x4C, the table to start with
	UINT         cacheTableIndex; // 0x50, the path being worked on
	UINT         state;          // 0x54, eCACHESTATE and the numbers between
	DWORD        done[9 * 8];    // 0x58, one bit per path, eight words per table
	char * *     cacheTablePaths; // 0x178
	UINT         cacheTableCnt;  // 0x17C

	CCacheBuilder(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CCacheBuilder();
	virtual void Exec0Default();
	virtual void Exec0Event()          { this->Exec0Default(); } // folded into 0x000AECC0
	virtual void Exec0CoveredPause()   { this->Exec0Default(); }
	virtual void Exec0FreezeCam()      { this->Exec0Default(); }
	virtual void Exec0UncoveredPause() { this->Exec0Default(); }

	void SetDoneBit(UINT cacheTableIndex, int value);
	BOOL IsTableDone();
	BOOL cacheTablePathExists(UINT index);
	BOOL writeCacheCheckpoint();
	BOOL checkCacheCheckpoint(UINT checkpointId);  // does not use this
};

void StartBuildCacheIfNeeded(struct CActSequence * lpSeq);
void activateCacheBuilder(UINT cacheCounter);
void deactivateCacheBuilder();

#endif
