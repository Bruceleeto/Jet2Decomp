// Functions whose bodies the Xbox's linker merged with another's (src/JSRF/aliases.asm names each pair). Here they have
// bodies of their own: calling the other's would only do when both take their arguments off the stack alike and have
// what they read at the same place. The few that are the same function on a different class are in merged.ld.
#include "../src/JSRF/Mission/CTalkRegistry.hpp"
#include "../src/JSRF/Mission/RacePathManager.hpp"
#include "../src/JSRF/Mission/CMissionGeometry.hpp"
#include "../src/JSRF/Mission/MissionPlayerState.hpp"
#include "../src/JSRF/Core/CBatchBuffer.hpp"
#include "../src/JSRF/Files/Language.hpp"
#include "../src/JSRF/Files/CXboxSaveManager.hpp"
#include "../src/JSRF/Graffiti/CGraffitiMenu.hpp"
#include "../src/JSRF/Player/CPlayer.hpp"
#include "../src/JSRF/Actor/CFlock.hpp"
#include "../src/JSRF/Actor/CPathEnemy.hpp"
#include "../src/JSRF/Stage/CStageObjectManager.hpp"
#include "../src/MUSASHI/CDrawBuffer.hpp"
#include "../src/MUSASHI/CMGameGL.hpp"

TalkCharacterNode * CTalkRegistry::GetCharacters() { return this->characters; }
StageCollisions * StageBin::GetCollisions() { return this->collisions; }
StageRails * StageBin::GetRails() { return this->fileRails; }
GraffitiSoulNode * GraffitiSoulList::GetHead() { return *(GraffitiSoulNode * *)this; }
UINT Language::GetId_MAYBE() { return ((UINT *)this)[1]; }

BOOL CMissionGeometry::IsSphereInView_MAYBE(D3DVECTOR4 *, float) { return FALSE; }
BOOL CPathEnemy::CanStand_MAYBE() { return FALSE; }
BOOL CFlock::IsInRange_MAYBE(float) { return TRUE; }
void CPathEnemy::AnimateIdle_MAYBE() {}
void MissionPlayerState::Exec1_MAYBE() {}
void CXboxSaveManager::Nop3Arg(int, int, char *) {}
void CGraffitiMenu::Nop0Arg() {}
BatchDrawRecord::~BatchDrawRecord() {}
void DrawDebugExtras_MAYBE() {}
void StageObjectManagerCreated_MAYBE(CStageObjectManager *) {}
void MakeStageLight_MAYBE(UINT, D3DVECTOR *) {}
extern "C" void NoOp() {}

void CMGameGL::ReleaseStateBlocks_MAYBE() {}
HRESULT CMGameGL::resetDiffuseVertexData(MGLCLASS *) { return this->resetDiffuseVertexData(); }

HRESULT __stdcall InitDrawPart2_MAYBE(CDrawFactory *) { return S_OK; }
HRESULT __stdcall InitDrawPart4_MAYBE(CDrawFactory *) { return S_OK; }
HRESULT __stdcall InitDrawPart5_MAYBE(CDrawFactory *) { return S_OK; }
HRESULT __stdcall InitDrawPart6_MAYBE(CDrawFactory *) { return S_OK; }
HRESULT __stdcall InitDrawPart7_MAYBE(CDrawFactory *) { return S_OK; }
HRESULT __stdcall InitDrawPart8_MAYBE(CDrawFactory *) { return S_OK; }
void __stdcall ReleaseDrawPart2_MAYBE(CDrawFactory *) {}
void __stdcall ReleaseDrawPart4_MAYBE(CDrawFactory *) {}
void __stdcall ReleaseDrawPart5_MAYBE(CDrawFactory *) {}
void __stdcall ReleaseDrawPart6_MAYBE(CDrawFactory *) {}
void __stdcall ReleaseDrawPart7_MAYBE(CDrawFactory *) {}
void __stdcall ReleaseDrawPart8_MAYBE(CDrawFactory *) {}
