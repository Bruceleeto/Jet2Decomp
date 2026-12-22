/* JSRF Decompilation: JSRF/Files/CResourceManager.hpp
The resources a mission loads and frees (g_ResourceManager, CMission).
*/

#ifndef CRESOURCEMANAGER_HPP
#define CRESOURCEMANAGER_HPP

#include <xtl.h>

enum eRESTYPE : int {
	eRESTYPE_CURRENTPLAYER      = 0x1,
	eRESTYPE_CHARACTER          = 0x2,
	eRESTYPE_ENEMY_MAYBE        = 0x5,
	eRESTYPE_STAGEOBJECT        = 0x6,
	eRESTYPE_TALKEVENT          = 0x8,
	eRESTYPE_EVENT              = 0x9,
	eRESTYPE_DISPSPRNORM1       = 0xa,
	eRESTYPE_MISC               = 0xb,
	eRESTYPE_PEOPLE             = 0xc,
	eRESTYPE_CHARICON           = 0xd,
	eRESTYPE_PARTICLEANDSOUNDFX = 0xe,
	eRESTYPE_MAP                = 0xf,
};

union OffPtr {
	void * p;
	UINT   o;
};

struct OffCnt {
	OffPtr offset;
	UINT   count;
};

struct Resource {
	eRESTYPE resType;
	DWORD    dwResId;
	OffCnt   conditions;
	OffCnt   writes;
	UINT     unknown[2];
};

struct ResourceNode {
	eRESTYPE       resType;
	DWORD          dwResId;
	ResourceNode * lpNext;
	ResourceNode ** lpPrevious;
};

struct CResourceManager {
	ResourceNode* m_lpFront;
	ResourceNode** m_lpBack;

	CResourceManager();
	virtual ~CResourceManager();

	void CreateResource(eRESTYPE resType, DWORD dwResId);
	void FreeResource(eRESTYPE resType, DWORD dwResId);
	void FreeUnusedResources(Resource* lpResources, UINT count);
	void FreeAllResources();
	void FreeCharacter_MAYBE(UINT * keepIds, UINT idCount);
};

extern CResourceManager g_ResourceManager;

#endif
