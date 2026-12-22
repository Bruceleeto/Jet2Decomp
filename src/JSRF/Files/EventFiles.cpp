/* JSRF Decompilation: JSRF/Files/EventFiles.cpp
FileManager's enemy free function and the event file readers.
*/

#include <string.h>
#include "FileTypeReaders.hpp"
#include "../Event/ActSequence.hpp"
#include "../Player/PlayerPartSettings.hpp"   // PlayerPart
#include "../Core/CTextureSlots.hpp"
#include "../../../platform/platform.h"

void freeCurrentFile();
void RelocateSection(FileSection * file);

// Address: 0x00028860
// Status: matching
// Frees the files and the tables of an enemy (the models are deleted through their
// destructors, the textures released).
void FileManager::freeEnemy(UINT id) {
	PeopleRecord * record = &this->enemyRecords[id];
	UINT i;
	record->present = FALSE;
	if (record->extras_MAYBE != NULL) {
		operator delete(record->extras_MAYBE);
		record->extras_MAYBE = NULL;
	}
	if (record->animations != NULL) {
		operator delete(record->animations);
		record->animations = NULL;
	}
	if (record->modelData != NULL) {
		operator delete(record->modelData);
		record->modelData = NULL;
	}
	if (record->models != NULL) {
		for (i = 0; i < record->modelCount; i++) {
			if (record->models[i] != NULL) {
				delete record->models[i];
			}
		}
		operator delete(record->models);
		record->models = NULL;
	}
	if (record->textureKeys != NULL) {
		for (i = 0; i < record->textureCount; i++) {
			g_textureSlots.ReleaseTexture(record->textureKeys[i]);
		}
		operator delete(record->textureKeys);
		record->textureKeys = NULL;
	}
	if (record->file != NULL) {
		VirtualFree(record->file, 0, MEM_RELEASE);
		record->file = NULL;
	}
	ReleaseEffects(g_enemyEffectFiles[id]);
	ReleaseWavInfo(g_EnemySoundFileMap[id]);
}

// The flags of the models of each enemy: initializers[enemy id] (the table at 0x001EC370)
// points modelFlags at the table of its enemy. The tables have the flags of ReadEnemyModels.
extern UINT g_akumuModelFlags[16];
extern UINT g_armModelFlags[10];
extern UINT g_armedModelFlags[3];
extern UINT g_barricadModelFlags[4];
extern UINT g_benzModelFlags[4];
extern UINT g_effectModelFlags[4];
extern UINT g_fireModelFlags[5];
extern UINT g_harrierModelFlags[7];
extern UINT g_hayashiModelFlags[13];
extern UINT g_heliModelFlags[5];
extern UINT g_keikanModelFlags[2];
extern UINT g_kigurumiModelFlags[5];
extern UINT g_lastStageModelFlags[4];
extern UINT g_lightModelFlags[5];
extern UINT g_manikinModelFlags[1];
extern UINT g_noiseModelFlags[2];
extern UINT g_patcarModelFlags[5];
extern UINT g_roboModelFlags[8];
extern UINT g_switchModelFlags[6];
extern UINT g_tankModelFlags[4];
extern UINT g_towerModelFlags[6];
extern UINT g_trainModelFlags[6];
extern UINT g_zakoModelFlags[3];

// Address: 0x00028960
// Status: matching
void FileManager::SetAkumuModelFlags() {
	this->enemyReader.modelFlags = g_akumuModelFlags;
}

// Address: 0x00028970
// Status: matching
void FileManager::SetArmModelFlags() {
	this->enemyReader.modelFlags = g_armModelFlags;
}

// Address: 0x00028980
// Status: matching
void FileManager::SetArmedModelFlags() {
	this->enemyReader.modelFlags = g_armedModelFlags;
}

// Address: 0x00028990
// Status: matching
void FileManager::SetBarricadModelFlags() {
	this->enemyReader.modelFlags = g_barricadModelFlags;
}

// Address: 0x000289a0
// Status: matching
void FileManager::SetBenzModelFlags() {
	this->enemyReader.modelFlags = g_benzModelFlags;
}

// Address: 0x000289b0
// Status: matching
void FileManager::SetEffectModelFlags() {
	this->enemyReader.modelFlags = g_effectModelFlags;
}

// Address: 0x000289c0
// Status: matching
void FileManager::SetFireModelFlags() {
	this->enemyReader.modelFlags = g_fireModelFlags;
}

// Address: 0x000289d0
// Status: matching
void FileManager::SetHarrierModelFlags() {
	this->enemyReader.modelFlags = g_harrierModelFlags;
}

// Address: 0x000289e0
// Status: matching
void FileManager::SetHayashiModelFlags() {
	this->enemyReader.modelFlags = g_hayashiModelFlags;
}

// Address: 0x000289f0
// Status: matching
void FileManager::SetHeliModelFlags() {
	this->enemyReader.modelFlags = g_heliModelFlags;
}

// Address: 0x00028a00
// Status: matching
void FileManager::SetKeikanModelFlags() {
	this->enemyReader.modelFlags = g_keikanModelFlags;
}

// Address: 0x00028a10
// Status: matching
void FileManager::SetKigurumiModelFlags() {
	this->enemyReader.modelFlags = g_kigurumiModelFlags;
}

// Address: 0x00028a20
// Status: matching
void FileManager::SetLastStageModelFlags() {
	this->enemyReader.modelFlags = g_lastStageModelFlags;
}

// Address: 0x00028a30
// Status: matching
void FileManager::SetLightModelFlags() {
	this->enemyReader.modelFlags = g_lightModelFlags;
}

// Address: 0x00028a40
// Status: matching
void FileManager::SetManikinModelFlags() {
	this->enemyReader.modelFlags = g_manikinModelFlags;
}

// Address: 0x00028a50
// Status: matching
void FileManager::SetNoiseModelFlags() {
	this->enemyReader.modelFlags = g_noiseModelFlags;
}

// Address: 0x00028a60
// Status: matching
void FileManager::SetPatcarModelFlags() {
	this->enemyReader.modelFlags = g_patcarModelFlags;
}

// Address: 0x00028a70
// Status: matching
void FileManager::SetRoboModelFlags() {
	this->enemyReader.modelFlags = g_roboModelFlags;
}

// A vertex of the model the enemy 12 draws with (0x20 bytes): the direction of the light
// is stored as the normal
struct EnemyVertex {
	D3DVECTOR position;
	D3DVECTOR normal;
	float     u;
	float     v;
};

// Address: 0x00028A80
// Status: matching
// Replaces the normal of every vertex of the sixth model of the enemy 12 by the
// normalized horizontal direction of its position.
void FileManager::SetHorizontalNormals() {
	Progress * model = this->enemyRecords[12].models[5];
	EnemyVertex * vertices;
	UINT count;
	model->entryList->LockVertices(model->meshes->entry, (BYTE * *)&vertices, &count, 0);
	for (UINT i = 0; i < count; ) {
		D3DVECTOR direction;
		direction.x = vertices->position.x;
		direction.y = 0.0f;
		direction.z = vertices->position.z;
		vNormalized(&direction, &direction);
		vCopy(&vertices->normal, &direction);
		i++;
		vertices++;
	}
	model->entryList->UnlockVertices(model->meshes->entry);
}

// Address: 0x00028b30
// Status: matching
void FileManager::SetSwitchModelFlags() {
	this->enemyReader.modelFlags = g_switchModelFlags;
}

// Address: 0x00028b40
// Status: matching
void FileManager::SetTankModelFlags() {
	this->enemyReader.modelFlags = g_tankModelFlags;
}

// Address: 0x00028b50
// Status: matching
void FileManager::SetTowerModelFlags() {
	this->enemyReader.modelFlags = g_towerModelFlags;
}

// Address: 0x00028b60
// Status: matching
void FileManager::SetTrainModelFlags() {
	this->enemyReader.modelFlags = g_trainModelFlags;
}

// Address: 0x00028b70
// Status: matching
void FileManager::SetZakoModelFlags() {
	this->enemyReader.modelFlags = g_zakoModelFlags;
}

#define EVENTS ((EventInfo **)this->events)

// Address: 0x00028B80
// Status: matching
// Starts the read of an event: makes its scene (EventInfo), unless it is loaded.
BOOL FileManager::initEvent(UINT id) {
	this->eventReader.eventId = id;
	if (EVENTS[id] != NULL) {
		this->eventState.progress = 4;
		return TRUE;
	}
	EventInfo * info = (EventInfo *)operator new(sizeof(EventInfo));
	BOOL ok = FALSE;
	EVENTS[id] = info;
	if (info != NULL) {
		memset(info, 0, sizeof(EventInfo));
		EVENTS[id]->id = id;
		this->eventReader.reading_MAYBE = TRUE;
		this->eventState.language = g_Language.Get();
		this->eventState.progress = 0;
		ok = TRUE;
	}
	return ok;
}

// Address: 0x00028C10
// Status: matching
BOOL FileManager::checkEvent(UINT id) {
	return this->eventLoaded[id];
}

// Address: 0x00028C20
// Status: matching
// y selects what is returned: the scene (0), an entry of the array at +0x9C of
// the scene (1: indexed by the id of the event, as the original does, and z) or
// an entry of the array at +0x60 (2, entry z).
void * FileManager::getEvent(UINT id, UINT y, UINT z) {
	EventInfo * info = EVENTS[id];
	switch (y) {
	case 0:
		return info;
	case 1:
		return &info->parts[id][z];
	case 2:
		return info->resources[z];
	}
	return NULL;
}

// Address: 0x00028C60
// Status: matching
// Quality: stand-in (three of the count tests go through BOOL locals, for the operand order of one strcpy)
// Builds the scene of an event (EventInfo) from the contents of its .dat file: a header
// (duration, the actors), then for each actor the tables of paths, animations, follows
// and other tracks, and after the actors the tables of the scene itself and the names
// of the files it uses (the part of a name up to "jet2\" is cut off). Every table is a
// count followed by that many entries of the file, and every list is read through
// filePos. The text language (lang) is not used.
// The file comes in eax (a static function that readEvent, in the same object, calls).
// Stack slots: one function-scope counter i for the actor loop and the scene loops and one
// function-scope length for the three name loops give the original's three temporaries
// (block-scope counters swap the actor index and the strength-reduced actor offset, and the
// scene counters with length); i declared before name and the three BOOL tests (has94,
// hasF8, has44) give the [esi + eax] operand order of the strcpy after
// the 0x18 byte block. The name after the block is copied from filePos + 6 before filePos
// advances, which puts add ebx, 0x18 after the rep movsd.
static void parseEventDatScene_LTCG(UINT * fileBuf, EventInfo * eventInfo, eLANGUAGE lang) {
	UINT i;
	char name[260];
	UINT length;
	UINT * filePos = (UINT *)((BYTE *)fileBuf + 0x30);
	eventInfo->duration = *filePos++;
	eventInfo->useFrom = *filePos++;
	eventInfo->unusedA_MAYBE = *filePos++;
	eventInfo->keepOtherUseFrom_MAYBE = *filePos++;
	eventInfo->actorCnt = *filePos++;
	eventInfo->actors = (Actor *)operator new(eventInfo->actorCnt * sizeof(Actor));
	memset(eventInfo->actors, 0, eventInfo->actorCnt * sizeof(Actor));
	for (i = 0; i < eventInfo->actorCnt; i++) {
		Actor * actor = &eventInfo->actors[i];
		actor->type_MAYBE = *filePos++;
		actor->kind = *filePos++;
		actor->hasPlayerModel = *filePos++;
		actor->unusedA_MAYBE = *filePos++;
		actor->unusedB_MAYBE = *filePos++;
		actor->pathCnt = *filePos++;
		if (actor->pathCnt != 0) {
			actor->pathIndices = (UINT *)operator new(actor->pathCnt * 4);
			actor->pathStartFrames = (UINT *)operator new(actor->pathCnt * 4);
			actor->pathEndFrames = (UINT *)operator new(actor->pathCnt * 4);
		}
		for (UINT j = 0; j < actor->pathCnt; j++) {
			actor->pathIndices[j] = *filePos++;
			actor->pathStartFrames[j] = *filePos++;
			actor->pathEndFrames[j] = *filePos++;
		}
		actor->spanCnt_MAYBE = *filePos++;
		if (actor->spanCnt_MAYBE != 0) {
			actor->spanIds_MAYBE = (UINT *)operator new(actor->spanCnt_MAYBE * 4);
			actor->spanStartFrames_MAYBE = (UINT *)operator new(actor->spanCnt_MAYBE * 4);
			actor->spanEndFrames_MAYBE = (UINT *)operator new(actor->spanCnt_MAYBE * 4);
		}
		for (UINT j = 0; j < actor->spanCnt_MAYBE; j++) {
			actor->spanIds_MAYBE[j] = *filePos++;
			actor->spanStartFrames_MAYBE[j] = *filePos++;
			actor->spanEndFrames_MAYBE[j] = *filePos++;
		}
		actor->animationCnt = *filePos++;
		if (actor->animationCnt != 0) {
			actor->animationIds = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationStartFrames = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationEndFrames = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationLoops = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationLengths = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationRandomStarts = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationUnused_MAYBE = (UINT *)operator new(actor->animationCnt * 4);
			actor->animationSpeeds = (float *)operator new(actor->animationCnt * 4);
		}
		for (UINT j = 0; j < actor->animationCnt; j++) {
			actor->animationIds[j] = *filePos++;
			actor->animationStartFrames[j] = *filePos++;
			actor->animationEndFrames[j] = *filePos++;
			actor->animationLoops[j] = *filePos++;
			actor->animationLengths[j] = *filePos++;
			actor->animationRandomStarts[j] = *filePos++;
			actor->animationUnused_MAYBE[j] = *filePos++;
			actor->animationSpeeds[j] = *(float *)filePos++;
		}
		actor->sceneCnt = *filePos++;
		if (actor->sceneCnt != 0) {
			actor->sceneIds_MAYBE = (UINT *)operator new(actor->sceneCnt * 4);
			actor->sceneStartFrames = (UINT *)operator new(actor->sceneCnt * 4);
			actor->sceneEndFrames = (UINT *)operator new(actor->sceneCnt * 4);
			actor->sceneFlags = (UINT *)operator new(actor->sceneCnt * 4);
			actor->sceneFrames = (UINT *)operator new(actor->sceneCnt * 4);
			actor->sceneParents = (UINT *)operator new(actor->sceneCnt * 4);
			actor->scenePositions = (D3DVECTOR *)operator new(actor->sceneCnt * 12);
			actor->sceneAngles = (D3DVECTOR *)operator new(actor->sceneCnt * 12);
			actor->sceneSpeeds = (UINT *)operator new(actor->sceneCnt * 4);
		}
		for (UINT j = 0; j < actor->sceneCnt; j++) {
			actor->sceneIds_MAYBE[j] = *filePos++;
			actor->sceneStartFrames[j] = *filePos++;
			actor->sceneEndFrames[j] = *filePos++;
			actor->sceneSpeeds[j] = *filePos++;
			actor->sceneFlags[j] = *filePos++;
			actor->sceneFrames[j] = *filePos++;
			actor->sceneParents[j] = *filePos++;
			actor->scenePositions[j] = *(D3DVECTOR *)filePos;
			filePos += 3;
			actor->sceneAngles[j] = *(D3DVECTOR *)filePos;
			filePos += 3;
		}
		actor->followCnt = *filePos++;
		if (actor->followCnt != 0) {
			actor->followStartFrames = (UINT *)operator new(actor->followCnt * 4);
			actor->followEndFrames = (UINT *)operator new(actor->followCnt * 4);
			actor->followActorIndices = (UINT *)operator new(actor->followCnt * 4);
			actor->followOffsets = (D3DVECTOR *)operator new(actor->followCnt * 12);
		}
		for (UINT j = 0; j < actor->followCnt; j++) {
			actor->followStartFrames[j] = *filePos++;
			actor->followEndFrames[j] = *filePos++;
			actor->followActorIndices[j] = *filePos++;
			actor->followOffsets[j] = *(D3DVECTOR *)filePos;
			filePos += 3;
		}
		actor->turnCnt = *filePos++;
		BOOL has94 = actor->turnCnt != 0;
		if (has94) {
			actor->turnValues = (UINT *)operator new(actor->turnCnt * 4);
			actor->turnKeys = (UINT *)operator new(actor->turnCnt * 4);
			actor->turnEased = (UINT *)operator new(actor->turnCnt * 4);
		}
		for (UINT j = 0; j < actor->turnCnt; j++) {
			actor->turnValues[j] = *filePos++;
			actor->turnKeys[j] = *filePos++;
			actor->turnEased[j] = *filePos++;
		}
		actor->angleCnt = *filePos++;
		if (actor->angleCnt != 0) {
			actor->angleValues = (UINT *)operator new(actor->angleCnt * 4);
			actor->angleKeys = (UINT *)operator new(actor->angleCnt * 4);
			actor->angleEased = (UINT *)operator new(actor->angleCnt * 4);
		}
		for (UINT j = 0; j < actor->angleCnt; j++) {
			actor->angleValues[j] = *filePos++;
			actor->angleKeys[j] = *filePos++;
			actor->angleEased[j] = *filePos++;
		}
		actor->fovCnt = *filePos++;
		if (actor->fovCnt != 0) {
			actor->fovValues = (UINT *)operator new(actor->fovCnt * 4);
			actor->fovKeys = (UINT *)operator new(actor->fovCnt * 4);
			actor->fovEased = (UINT *)operator new(actor->fovCnt * 4);
		}
		for (UINT j = 0; j < actor->fovCnt; j++) {
			actor->fovValues[j] = *filePos++;
			actor->fovKeys[j] = *filePos++;
			actor->fovEased[j] = *filePos++;
		}
		actor->cueCnt = *filePos++;
		if (actor->cueCnt != 0) {
			actor->cueStartFrames = (UINT *)operator new(actor->cueCnt * 4);
			actor->cueStopFrames = (UINT *)operator new(actor->cueCnt * 4);
			actor->cueSounds = (UINT *)operator new(actor->cueCnt * 4);
			actor->cueVolumes = (UINT *)operator new(actor->cueCnt * 4);
			actor->cueUnused_MAYBE = (UINT *)operator new(actor->cueCnt * 4);
			actor->cuePositions = (D3DVECTOR *)operator new(actor->cueCnt * 12);
			actor->cueModels = (UINT *)operator new(actor->cueCnt * 4);
			actor->cueParts = (UINT *)operator new(actor->cueCnt * 4);
		}
		for (UINT j = 0; j < actor->cueCnt; j++) {
			actor->cueStartFrames[j] = *filePos++;
			actor->cueStopFrames[j] = *filePos++;
			actor->cueSounds[j] = *filePos++;
			actor->cueVolumes[j] = *filePos++;
			actor->cueUnused_MAYBE[j] = *filePos++;
			actor->cuePositions[j] = *(D3DVECTOR *)filePos;
			filePos += 3;
			actor->cueModels[j] = *filePos++;
			actor->cueParts[j] = *filePos++;
		}
		actor->lookCnt = *filePos++;
		if (actor->lookCnt != 0) {
			actor->lookFrames = (UINT *)operator new(actor->lookCnt * 4);
			actor->lookSlots = (UINT *)operator new(actor->lookCnt * 4);
			actor->lookValues = (UINT *)operator new(actor->lookCnt * 4);
		}
		for (UINT j = 0; j < actor->lookCnt; j++) {
			actor->lookFrames[j] = *filePos++;
			actor->lookSlots[j] = *filePos++;
			actor->lookValues[j] = *filePos++;
		}
		actor->effectCnt = *filePos++;
		BOOL hasF8 = actor->effectCnt != 0;
		if (hasF8) {
			actor->effectStartFrames = (UINT *)operator new(actor->effectCnt * 4);
			actor->effectStopFrames = (UINT *)operator new(actor->effectCnt * 4);
			actor->effectKinds = (UINT *)operator new(actor->effectCnt * 4);
			actor->effectModels = (UINT *)operator new(actor->effectCnt * 4);
			actor->effectParts = (UINT *)operator new(actor->effectCnt * 4);
			actor->effectPositions = (D3DVECTOR *)operator new(actor->effectCnt * 12);
			actor->effectDirections = (D3DVECTOR *)operator new(actor->effectCnt * 12);
			actor->effectUnused_MAYBE = (UINT *)operator new(actor->effectCnt * 4);
		}
		for (UINT j = 0; j < actor->effectCnt; j++) {
			actor->effectStartFrames[j] = *filePos++;
			actor->effectStopFrames[j] = *filePos++;
			actor->effectKinds[j] = *filePos++;
			actor->effectModels[j] = *filePos++;
			actor->effectParts[j] = *filePos++;
			actor->effectPositions[j] = *(D3DVECTOR *)filePos;
			filePos += 3;
			actor->effectDirections[j] = *(D3DVECTOR *)filePos;
			filePos += 3;
		}
		actor->voiceCnt = *filePos++;
		if (actor->voiceCnt != 0) {
			actor->voiceStartFrames = (UINT *)operator new(actor->voiceCnt * 4);
			actor->voiceStopFrames = (UINT *)operator new(actor->voiceCnt * 4);
			actor->voiceAnimations = (UINT *)operator new(actor->voiceCnt * 4);
		}
		for (UINT j = 0; j < actor->voiceCnt; j++) {
			actor->voiceStartFrames[j] = *filePos++;
			actor->voiceStopFrames[j] = *filePos++;
			actor->voiceAnimations[j] = *filePos++;
			filePos += 2;
		}
	}
	// the lists of the scene
	eventInfo->fadeCnt = *filePos++;
	if (eventInfo->fadeCnt != 0) {
		eventInfo->fadeFrames = (UINT *)operator new(eventInfo->fadeCnt * 4);
		eventInfo->fadeDurations = (UINT *)operator new(eventInfo->fadeCnt * 4);
		eventInfo->fadeToBlack = (UINT *)operator new(eventInfo->fadeCnt * 4);
		eventInfo->fadeWhite = (UINT *)operator new(eventInfo->fadeCnt * 4);
	}
	for (i = 0; i < eventInfo->fadeCnt; i++) {
		eventInfo->fadeFrames[i] = *filePos++;
		eventInfo->fadeDurations[i] = *filePos++;
		eventInfo->fadeToBlack[i] = *filePos++;
		eventInfo->fadeWhite[i] = *filePos++;
	}
	eventInfo->soundCnt = *filePos++;
	if (eventInfo->soundCnt != 0) {
		eventInfo->soundFrames = (UINT *)operator new(eventInfo->soundCnt * 4);
		eventInfo->soundList = (UINT *)operator new(eventInfo->soundCnt * 4);
	}
	for (i = 0; i < eventInfo->soundCnt; i++) {
		eventInfo->soundFrames[i] = *filePos++;
		eventInfo->soundList[i] = *filePos++;
	}
	eventInfo->pathCnt = *filePos++;
	if (eventInfo->pathCnt != 0) {
		eventInfo->pathPointCounts = (UINT *)operator new(eventInfo->pathCnt * 4);
		eventInfo->pathEased = (UINT *)operator new(eventInfo->pathCnt * 4);
		eventInfo->pathTilts = (UINT *)operator new(eventInfo->pathCnt * 4);
		eventInfo->pathPoints = (void **)operator new(eventInfo->pathCnt * 4);
		eventInfo->pathValues = (void **)operator new(eventInfo->pathCnt * 4);
	}
	for (i = 0; i < eventInfo->pathCnt; i++) {
		eventInfo->pathEased[i] = *filePos++;
		eventInfo->pathTilts[i] = *filePos++;
		eventInfo->pathPointCounts[i] = *filePos++;
		eventInfo->pathPoints[i] = operator new(eventInfo->pathPointCounts[i] * 12);
		memcpy(eventInfo->pathPoints[i], filePos, eventInfo->pathPointCounts[i] * 12);
		filePos += eventInfo->pathPointCounts[i] * 3;
		eventInfo->pathValues[i] = operator new(eventInfo->pathPointCounts[i] * 4);
		memcpy(eventInfo->pathValues[i], filePos, eventInfo->pathPointCounts[i] * 4);
		filePos += eventInfo->pathPointCounts[i];
	}
	if (eventInfo->pathCnt != 0) {
		eventInfo->curves = (void **)operator new(eventInfo->pathCnt * 4);
		memset(eventInfo->curves, 0, eventInfo->pathCnt * 4);
	}
	for (i = 0; i < eventInfo->pathCnt; i++) {
		if (eventInfo->pathEased[i] != 0) {
			eventInfo->curves[i] = operator new(0x4B0);
			memcpy(eventInfo->curves[i], filePos, 0x4B0);
			filePos += 300;
		}
	}
	eventInfo->idCnt_MAYBE = *filePos++;
	if (eventInfo->idCnt_MAYBE != 0) {
		eventInfo->ids_MAYBE = (UINT *)operator new(eventInfo->idCnt_MAYBE * 4);
		memcpy(eventInfo->ids_MAYBE, filePos, eventInfo->idCnt_MAYBE * 4);
		filePos += eventInfo->idCnt_MAYBE;
	}
	eventInfo->resourceFileCnt = *filePos++;
	eventInfo->extraResourceCnt_MAYBE = *filePos++;
	BOOL has44 = eventInfo->resourceFileCnt != 0;
	if (has44) {
		eventInfo->resourceNames = (char **)operator new(eventInfo->resourceFileCnt * 4);
		eventInfo->resourceFetched_MAYBE = (UINT *)operator new(eventInfo->resourceFileCnt * 4);
		eventInfo->resourceUnusedA_MAYBE = (UINT *)operator new(eventInfo->resourceFileCnt * 4);
		eventInfo->resourceUnusedB_MAYBE = (UINT *)operator new(eventInfo->resourceFileCnt * 4);
		eventInfo->resourceHeaders = (void **)operator new(eventInfo->resourceFileCnt * 4);
	}
	for (i = 0; i < eventInfo->resourceFileCnt; i++) {
		eventInfo->resourceFetched_MAYBE[i] = *filePos++;
		eventInfo->resourceUnusedA_MAYBE[i] = *filePos++;
		eventInfo->resourceUnusedB_MAYBE[i] = *filePos++;
		eventInfo->resourceHeaders[i] = operator new(0x18);
		memcpy(eventInfo->resourceHeaders[i], filePos, 0x18);
		strcpy(name, (char *)(filePos + 6));
		filePos += 6;
		length = strlen(name) + 1;
		char * found = strstr(name, "jet2\\");
		if (found != NULL) {
			*found = '\0';
			strcat(name, found + 5);
		}
		eventInfo->resourceNames[i] = (char *)operator new(length);
		strcpy(eventInfo->resourceNames[i], name);
		filePos = (UINT *)((BYTE *)filePos + length);
		UINT rest = (UINT)filePos & 3;
		UINT padding;
		if (rest != 0) {
			padding = 4 - rest;
		} else {
			padding = 0;
		}
		filePos = (UINT *)((BYTE *)filePos + padding);
	}
	eventInfo->kindCnt = *filePos++;
	if (eventInfo->kindCnt != 0) {
		eventInfo->kindNames = (char **)operator new(eventInfo->kindCnt * 4);
		eventInfo->hidesOtherParts = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->drawMode_MAYBE = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->textureKeyKind = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->shaderMode_MAYBE = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->playerSlot = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->hasExtraPart = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->kindUnusedA_MAYBE = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->updateFlags = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->characterIds = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->kindUnusedB_MAYBE = (UINT *)operator new(eventInfo->kindCnt * 4);
		eventInfo->moverFlags = operator new(eventInfo->kindCnt * 4);
	}
	for (i = 0; i < eventInfo->kindCnt; i++) {
		eventInfo->hidesOtherParts[i] = *filePos++;
		eventInfo->drawMode_MAYBE[i] = *filePos++;
		eventInfo->textureKeyKind[i] = *filePos++;
		eventInfo->shaderMode_MAYBE[i] = *filePos++;
		eventInfo->playerSlot[i] = *filePos++;
		eventInfo->hasExtraPart[i] = *filePos++;
		eventInfo->kindUnusedA_MAYBE[i] = *filePos++;
		eventInfo->updateFlags[i] = *filePos++;
		eventInfo->characterIds[i] = *filePos++;
		eventInfo->kindUnusedB_MAYBE[i] = *filePos++;
		strcpy(name, (char *)filePos);
		length = strlen(name) + 1;
		char * found = strstr(name, "jet2\\");
		if (found != NULL) {
			*found = '\0';
			strcat(name, found + 5);
		} else {
			found = strstr(name, "Jet2\\");
			if (found != NULL) {
				*found = '\0';
				strcat(name, found + 5);
			}
		}
		eventInfo->kindNames[i] = (char *)operator new(length);
		strcpy(eventInfo->kindNames[i], name);
		filePos = (UINT *)((BYTE *)filePos + length);
		UINT rest = (UINT)filePos & 3;
		UINT padding;
		if (rest != 0) {
			padding = 4 - rest;
		} else {
			padding = 0;
		}
		filePos = (UINT *)((BYTE *)filePos + padding);
	}
	eventInfo->sceneAnimationCnt = *filePos++;
	if (eventInfo->sceneAnimationCnt != 0) {
		eventInfo->sceneAnimationNames = (char **)operator new(eventInfo->sceneAnimationCnt * 4);
	}
	for (i = 0; i < eventInfo->sceneAnimationCnt; i++) {
		strcpy(name, (char *)filePos);
		length = strlen(name) + 1;
		char * found = strstr(name, "jet2\\");
		if (found != NULL) {
			*found = '\0';
			strcat(name, found + 5);
		}
		eventInfo->sceneAnimationNames[i] = (char *)operator new(length);
		strcpy(eventInfo->sceneAnimationNames[i], name);
		filePos = (UINT *)((BYTE *)filePos + length);
	}
}

// Address: 0x00029F50
// Status: matching
// Each of the five languages has six parallel dialogue tables. The final strings
// are delimited by "$r" markers and copied only for the requested language.
// Written like its sibling parseTalkEvent_LTCG (0x38530): the 1-or-3 value is an
// if/else after the first store of the header word, and the counters are declared once
// at function scope. The file is the second parameter (the caller evaluates it between
// its two pushes) but arrives in eax.
static void parseEventDatDialogue_LTCG(EventInfo * info, UINT * file, eLANGUAGE lang) {
	UINT i;
	UINT j;
	UINT k;
	info->language = lang;
	info->subtitleUnusedA_MAYBE = *file++;
	info->subtitleUnusedB_MAYBE = *file++;
	info->charDelay = *file++;
	if (lang == eLANGUAGE_JA) {
		info->charDelay = 3;
	} else {
		info->charDelay = 1;
	}
	info->showBars = *file++;
	for (i = 0; i < 5; i++) {
		info->lineCounts[i] = *file++;
	}
	for (i = 0; i < 5; i++) {
		if (info->lineCounts[i] > 0) {
			info->pageCounts[i] = (UINT *)operator new(info->lineCounts[i] * 4);
			for (j = 0; j < info->lineCounts[i]; j++) {
				info->pageCounts[i][j] = *file++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (info->lineCounts[i] > 0) {
			info->textIds[i] = (UINT *)operator new(info->lineCounts[i] * 4);
			for (j = 0; j < info->lineCounts[i]; j++) {
				info->textIds[i][j] = *file++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (info->lineCounts[i] > 0) {
			info->lineStyles[i] = (UINT *)operator new(info->lineCounts[i] * 4);
			for (j = 0; j < info->lineCounts[i]; j++) {
				info->lineStyles[i][j] = *file++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (info->lineCounts[i] > 0) {
			info->secondBoxFlags[i] = (UINT *)operator new(info->lineCounts[i] * 4);
			for (j = 0; j < info->lineCounts[i]; j++) {
				info->secondBoxFlags[i][j] = *file++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (info->lineCounts[i] > 0) {
			info->lineWaits[i] = (UINT *)operator new(info->lineCounts[i] * 4);
			for (j = 0; j < info->lineCounts[i]; j++) {
				info->lineWaits[i][j] = *file++;
			}
		}
	}
	for (i = 0; i < 5; i++) {
		if (info->lineCounts[i] > 0) {
			info->pageFrames[i] = (UINT **)operator new(info->lineCounts[i] * 4);
			for (j = 0; j < info->lineCounts[i]; j++) {
				info->pageFrames[i][j] = (UINT *)operator new(info->pageCounts[i][j] * 4);
				for (k = 0; k < info->pageCounts[i][j]; k++) {
					info->pageFrames[i][j][k] = *file++;
				}
			}
		}
	}
	char * text = (char *)file;
	for (i = 0; i < (UINT)lang; i++) {
		for (j = 0; j < info->lineCounts[i]; j++) {
			for (k = 0; k < info->pageCounts[i][j]; k++) {
				while (!(text[0] == '$' && text[1] == 'r')) text++;
				text += 2;
			}
		}
	}
	char * end = text;
	info->texts = (char **)operator new(info->lineCounts[lang] * 4);
	for (i = 0; i < info->lineCounts[lang]; i++) {
		k = 0;
		for (;;) {
			if (end[0] == '$' && end[1] == 'r') {
				end += 2;
				k++;
				if (k >= info->pageCounts[lang][i]) break;
			}
			end++;
		}
		UINT size = end - text + 1;
		info->texts[i] = (char *)operator new(size);
		memcpy(info->texts[i], text, size);
		info->texts[i][size - 1] = '\0';
		text = end;
	}
}

// Address: 0x0002A2B0
// Status: matching
// Only model kind 1 consumes a record from this section. Each model reserves 30
// Progress slots; the first slot is populated here and animated copies come later.
static void parseEventDatModels(EventInfo * info, void * file) {
	if (info->kindCnt != 0) {
		info->partCount = (UINT *)operator new(info->kindCnt * 4);
		memset(info->partCount, 0, info->kindCnt * 4);
		info->parts = (Progress ***)operator new(info->kindCnt * 4);
		memset(info->parts, 0, info->kindCnt * 4);
		for (int i = 0; i < (int)info->kindCnt; i++) {
			info->parts[i] = (Progress **)operator new(30 * sizeof(Progress *));
			memset(info->parts[i], 0, 30 * sizeof(Progress *));
		}
		file = (BYTE *)file + 0x10;
		FileSectionEntry * entry = &((FileSection *)file)->first;
		for (int i = 0; i < (int)info->kindCnt; i++) {
			((UINT *)info->moverFlags)[i] = 1;
			if (info->updateFlags[i] == 1) {
				FileSectionEntry * cur = entry;
			entry += 2;
				RelocateModels((BYTE *)(entry - 1), entry);
				info->partCount[i]++;
				if (info->shaderMode_MAYBE[i] == 0) {
					info->parts[i][0] = new Progress;
				} else {
					info->parts[i][0] = new CLayeredProgress_MAYBE;
					((CLayeredProgress_MAYBE *)info->parts[i][0])->stage23Key = 0x102;
				}
				Progress * model = info->parts[i][0];
				model->flags &= ~2;
				model->flags |= 2;
				model->flags &= ~8;
				model->flags &= ~4;
				if (info->hidesOtherParts[i] != 0) {
					model->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
				} else {
					model->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
				}
				if (info->textureKeyKind[i] == 0) model->stage1Key = TextureKeyForKind(0);
				else model->stage1Key = TextureKeyForKind(1);
				if (model->secondMesh != 0) model->drawMode = g_drawIndexWithMesh_MAYBE[info->drawMode_MAYBE[i]];
				else model->drawMode = g_drawIndexWithoutMesh_MAYBE[info->drawMode_MAYBE[i]];
				model->shaderIndex = 1;
				entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			}
		}
	}
}

// Address: 0x0002A500
// Status: matching
// Based on the matched Progress section readers at 0x2E350 and 0x2E630.
static void parseEventDatSection09(EventInfo * info, void * file) {
	if (info->kindCnt != 0) {
		info->extraParts = (CSkinProgress **)operator new(info->kindCnt * 4);
		memset(info->extraParts, 0, info->kindCnt * 4);
		file = (BYTE *)file + 0x10;
		FileSectionEntry * entry = &((FileSection *)file)->first;
		for (int i = 0; i < (int)info->kindCnt; i++) {
			if (info->hasExtraPart[i] != 0 && info->updateFlags[i] == 1) {
				FileSectionEntry * cur = entry;
			entry += 2;
				RelocateModels((BYTE *)(entry - 1), entry);
				info->extraParts[i] = new CSkinProgress;
				info->extraParts[i]->flags &= ~2;
				info->extraParts[i]->flags |= 2;
				info->extraParts[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
				entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			}
		}
	}
}

// Address: 0x0002A640
// Status: matching
// The original mistakenly clears the section-08 table, using its count, after
// allocating any of the three tables here. Preserve that store and its order.
// The switch has no default: for another kind models is left uninitialized (an
// original defect, C4701); VC7 homes it in the dead slot of file, which is what
// the original loads on that path. The cases are in the original's block order.
static void parseEventDatSection050607(EventInfo * info, void * file, int kind) {
	file = (BYTE *)file + 0x10;
	FileSection * section = (FileSection *)file;
	info->lookModelCnts[kind] = section->count;
	if (info->lookModelCnts[kind] > 0) {
		Progress ** models;
		switch (kind) {
		case 2: models = info->lookModels[2] = (Progress **)operator new(info->lookModelCnts[kind] * 4); memset(info->clothModels, 0, info->clothCnt * 4); break;
		case 1: models = info->lookModels[1] = (Progress **)operator new(info->lookModelCnts[kind] * 4); memset(info->clothModels, 0, info->clothCnt * 4); break;
		case 0: models = info->lookModels[0] = (Progress **)operator new(info->lookModelCnts[kind] * 4); memset(info->clothModels, 0, info->clothCnt * 4); break;
		}
		FileSectionEntry * entry = &((FileSection *)file)->first;
		for (UINT i = 0; i < info->lookModelCnts[kind]; i++) {
			FileSectionEntry * cur = entry;
			entry += 2;
			RelocateModels((BYTE *)(entry - 1), entry);
			models[i] = new Progress;
			models[i]->flags &= ~2;
			models[i]->flags |= 2;
			models[i]->flags &= ~8;
			models[i]->flags &= ~4;
			models[i]->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
			models[i]->stage1Key = TextureKeyForKind(0);
			models[i]->drawMode = models[i]->secondMesh != 0 ? 5 : 2;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
		}
	}
}

// Address: 0x0002A7D0
// Status: matching
// The second memset targets +0xA8 again in the original, leaving +0xAC uncleared.
static void parseEventDatSection08(EventInfo * info, void * file) {
	file = (BYTE *)file + 0x10;
	info->clothCnt = ((FileSection *)file)->count;
	if (info->clothCnt > 0) {
		info->clothModels = (Progress **)operator new(info->clothCnt * 4);
		memset(info->clothModels, 0, info->clothCnt * 4);
		info->clothGrids = (CClothGrid_MAYBE **)operator new(info->clothCnt * 4);
		memset(info->clothModels, 0, info->clothCnt * 4);
		FileSectionEntry * entry = &((FileSection *)file)->first;
		for (UINT i = 0; i < info->clothCnt; i++) {
			FileSectionEntry * cur = entry;
			entry += 2;
			RelocateModels((BYTE *)(entry - 1), entry);
			info->clothModels[i] = new Progress;
			Progress * model = info->clothModels[i];
			model->flags &= ~2;
			model->flags |= 2;
			model->flags &= ~8;
			model->flags &= ~4;
			model->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)entry);
			model->stage1Key = TextureKeyForKind(0);
			model->drawMode = model->secondMesh != 0 ? 5 : 2;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
		}
	}
}

// Address: 0x0002A940
// Status: matching
static void parseEventDatTextures(EventInfo * info, void * file) {
	file = (BYTE *)file + 0x10;
	FileSectionEntry * entry = &((FileSection *)file)->first;
	info->textureCnt = ((FileSection *)file)->count;
	if (info->textureCnt > 0) {
		info->textures = (DWORD *)operator new(info->textureCnt * 4);
		for (UINT i = 0; i < info->textureCnt; i++) {
			info->textures[i] = g_textureSlots.ParseTexture((BYTE *)(entry + 1));
			entry = (FileSectionEntry *)((BYTE *)file + entry->next);
		}
	}
}

// Address: 0x0002A9B0
// Status: matching
static void BindPartModelData(EventInfo * info, void * file) {
	file = (BYTE *)file + 0x10;
	FileSectionEntry * entry = &((FileSection *)file)->first;
	for (UINT i = 0; i < info->kindCnt; i++) {
		if (info->updateFlags[i] == 1) {
			info->modelData[i] = (UINT *)((BYTE *)(entry + 1));
			info->parts[i][0]->partTextures = info->modelData[i];
			entry = (FileSectionEntry *)((BYTE *)file + entry->next);
		}
	}
}

// Address: 0x0002AA10
// Status: matching
static void BindClothModelData(void * file, EventInfo * info) {
	file = (BYTE *)file + 0x10;
	FileSection * section = (FileSection *)file;
	FileSectionEntry * entry = &section->first;
	for (UINT i = 0; i < section->count; i++) {
		info->clothModels[i]->partTextures = (UINT *)((BYTE *)(entry + 1));
		entry = (FileSectionEntry *)((BYTE *)file + entry->next);
	}
}

// Address: 0x0002AA40
// Status: matching
static void BindSectionSlots(EventInfo * info, void * file) {
	file = (BYTE *)file + 0x10;
	FileSectionEntry * entry = &((FileSection *)file)->first;
	for (UINT i = 0; i < info->resourceFileCnt + info->extraResourceCnt_MAYBE; i++) {
		if (info->resourceFetched_MAYBE[i] == 0) {
			info->resources[i] = (BYTE *)(entry + 1);
			RelocateEntries(info->resources[i]);
			entry = (FileSectionEntry *)((BYTE *)file + entry->next);
		}
	}
}

// Address: 0x0002AAA0
// Status: matching
// Quality: stand-in (the winds copied through (&x)[j])
// The wind vectors are copied by a three-step loop that VC7 unrolls (the
// interleaved order of the copies and the zero stores after the last one come
// from it; written-out stores schedule the zeros earlier).
// The .bin's 0x250-byte records configure the secondary cloth/hair models.
static void ConfigureSecondaryModels(EventInfo * info) {
	if (info->clothCnt > 0) {
		for (UINT i = 0; i < info->clothCnt; i++) {
			CClothGrid_MAYBE * owned = new CClothGrid_MAYBE((Progress *)info->clothModels[i]);
			info->clothGrids[i] = owned;
			owned->MakeGrid();
			PlayerPart * record = (PlayerPart *)((BYTE *)info->binData + 0x1648 + i * sizeof(PlayerPart));
			if (record->shown != 0) {
				owned->gravity = record->gravity;
				owned->velocityScale = record->velocityScale;
				owned->anchorPull = record->anchorPull;
				owned->windStrength = record->windStrength;
				// The two wind vectors, w cleared.
				for (int j = 0; j < 3; j++) {
					(&owned->winds[0].x)[j] = (&record->firstWindX)[j];
					(&owned->winds[1].x)[j] = (&record->lastWindX)[j];
				}
				owned->winds[0].w = 0.0f;
				owned->winds[1].w = 0.0f;
				owned->wobbleStrength = record->wobbleStrength;
				info->clothModels[i]->height = record->modelHeight;
				owned->PlaceNodesOnMeshes();
			}
		}
	}
}

// Address: 0x0002ABC0
// Status: matching
UINT findInEventMappingArray(UINT targetId) {
	UINT index = 0;
	while (g_eventMappings[index].id != -1) {
		if (targetId == (UINT)g_eventMappings[index].id) return index;
		index++;
	}
	return 0;
}

// Address: 0x0002ABF0
// Status: matching
static void parseEventDatEffects(EventInfo * info, void * file) {
	file = (BYTE *)file + 0x10;
	info->effectFileCnt = ((FileSection *)file)->count;
	if (info->effectFileCnt > 0) {
		info->effectFiles = (EventEffectList *)operator new(info->effectFileCnt * 8);
		memset(info->effectFiles, 0, info->effectFileCnt * 8);
		FileSectionEntry * entry = &((FileSection *)file)->first;
		for (UINT i = 0; i < info->effectFileCnt; i++) {
			FileSectionEntry * cur = entry;
			entry++;
			info->effectFiles[i].head = (EventEffect *)operator new(sizeof(EventEffect));
			EventEffect * effect = info->effectFiles[i].head;
			memset(effect, 0, sizeof(EventEffect));
			CopyEffectRecords((FileSection *)(entry + 4), (EffectRecord *)effect);
			FileSectionEntry * sub = (FileSectionEntry *)((BYTE *)entry + entry[1].next);
			AssignEffectTextures((EffectRecord *)effect, (FileSection *)sub);
			CreateEffectModels((EffectRecord *)effect, (FileSection *)((BYTE *)entry + sub->next));
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
		}
	}
}

// Address: 0x0002ACE0
// Status: matching
static void BindEventEffects(EventInfo * info, void * file) {
	file = (BYTE *)file + 0x10;
	info->effectFileCnt = ((FileSection *)file)->count;
	if (info->effectFileCnt > 0) {
		FileSectionEntry * entry = &((FileSection *)file)->first;
		for (UINT i = 0; i < info->effectFileCnt; i++) {
			FileSectionEntry * cur = entry;
			entry++;
			EventEffect * effect = info->effectFiles[i].head;
			FileSectionEntry * sub = (FileSectionEntry *)((BYTE *)(entry + 1));
			BindEffectModels((EffectRecord *)effect, (FileSection *)sub);
			BindEffectSprites((EffectRecord *)effect, (FileSection *)((BYTE *)entry + sub->next));
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
		}
	}
}

// The model data of one of the three kinds of secondary models (the same three as
// parseEventDatSection050607, in the .bin): each model takes the data of its entry.
// The table is chosen by a switch over kind, as in parseEventDatSection050607.
static inline void attachModelData(EventInfo * info, void * file, int kind) {
	file = (BYTE *)file + 0x10;
	FileSectionEntry * entry = &((FileSection *)file)->first;
	for (UINT i = 0; i < info->lookModelCnts[kind]; i++) {
		FileSectionEntry * cur = entry;
		entry++;
		Progress ** models;
		switch (kind) {
		case 2: models = info->lookModels[2]; break;
		case 1: models = info->lookModels[1]; break;
		case 0: models = info->lookModels[0]; break;
		}
		models[i]->partTextures = (UINT *)entry;
		entry = (FileSectionEntry *)((BYTE *)file + cur->next);
	}
}

// Address: 0x0002AD60
// Status: matching
// The dialogue section uses the item++ form of ReadEnemySections (entry = part, part = entry,
// entry += 2), and the .bin state is a ternary (neg; sbb; add 4). The static helpers take
// (info, file) like their siblings: the caller evaluates the register argument between the
// pushes in parameter order.
// Event .dat has two language-dependent scene sections, dialogue, models,
// secondary models, textures, effects and an optional wave bank. The .bin stays
// resident: all later tables and model data point into that buffer.
BOOL FileManager::readEvent() {
	char path[260] = { 0 };
	UINT id = this->eventReader.eventId;
	EventInfo * info = EVENTS[id];
	FileSectionEntry * part;
	switch (this->eventState.progress) {
	case 0:
		if (this->eventLoaded[id] != 0) {
			this->eventState.progress = 4;
			return FALSE;
		}
		strcpy(path, "D:\\Media\\Event\\Event\\");
		strcat(path, g_eventMappings[findInEventMappingArray(id)].filename);
		strcat(path, ".dat");
		if (this->BeginReadFromPath(path, (void **)&this->eventBin)) this->eventState.progress = 1;
		break;
	case 1:
		if (this->CacheHeldFile()) {
			part = &((FileSection *)this->eventBin)->first;
			if (this->eventState.language != eLANGUAGE_JA) parseEventDatScene_LTCG((UINT *)part, info, this->eventState.language);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			if (this->eventState.language == eLANGUAGE_JA) parseEventDatScene_LTCG((UINT *)part, info, eLANGUAGE_JA);
			{
				FileSectionEntry * entry = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
				part = entry;
				entry += 2;
				if (entry->size != 0) PlatformEventDialogue(entry + 1, entry->size);   // Port: European discs have a sixth language
				if (entry->size != 0) parseEventDatDialogue_LTCG(info, (UINT *)(entry + 1), this->eventState.language);
			}
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatModels(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatSection050607(info, part, 0);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatSection050607(info, part, 1);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatSection050607(info, part, 2);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatSection08(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatSection09(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatTextures(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			parseEventDatEffects(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventBin + part->next);
			part++;
			if (((FileSection *)part)->count > 0) AddWavInfo(info->id + 100, part);
			VirtualFree((void *)this->eventBin, 0, MEM_RELEASE);
			this->eventBin = 0;
			this->eventState.progress = 2;
			return FALSE;
		}
		break;
	case 2:
		if (info->kindCnt != 0) info->modelData = (UINT **)operator new(info->kindCnt * 4);
		if (info->resourceFileCnt != 0) info->resources = (void **)operator new((info->resourceFileCnt + info->extraResourceCnt_MAYBE) * 4);
		if (info->sceneAnimationCnt != 0) info->sceneAnimations = (void **)operator new(info->sceneAnimationCnt * 4);
		memset(info->modelData, 0, info->kindCnt * 4);
		memset(info->resources, 0, info->resourceFileCnt * 4);
		memset(info->sceneAnimations, 0, info->sceneAnimationCnt * 4);
		id = this->eventReader.eventId;
		strcpy(path, "D:\\Media\\Event\\Event\\");
		strcat(path, g_eventMappings[findInEventMappingArray(id)].filename);
		strcat(path, ".bin");
		this->eventState.progress = this->BeginReadFromPath(path, (void **)&this->eventFiles[id]) ? 3 : 4;
		return FALSE;
	case 3:
		if (this->CacheHeldFile()) {
			part = &((FileSection *)this->eventFiles[this->eventReader.eventId])->first;
			info->binData = part + 3;
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			BindPartModelData(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			attachModelData(info, part, 0);
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			attachModelData(info, part, 1);
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			attachModelData(info, part, 2);
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			BindClothModelData(part, info);
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			BindSectionSlots(info, part);
			part = (FileSectionEntry *)((BYTE *)this->eventFiles[this->eventReader.eventId] + part->next);
			FileSectionEntry * section = part;
			part++;
			FileSectionEntry * entry = part + 1;
			for (int i = 0; i < (int)info->sceneAnimationCnt; i++) {
				info->sceneAnimations[i] = (BYTE *)(entry + 1);
				info->sceneAnimations[i] = (BYTE *)info->sceneAnimations[i] + 8;
				RelocateCameraMotion(info->sceneAnimations[i]);
				entry = (FileSectionEntry *)((BYTE *)part + entry->next);
			}
			BindEventEffects(info, (BYTE *)this->eventFiles[this->eventReader.eventId] + section->next);
			ConfigureSecondaryModels(info);
			this->eventState.progress = 4;
			return FALSE;
		}
		break;
	case 4:
		this->eventReader.reading_MAYBE = FALSE;
		this->eventLoaded[id] = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0002B340
// Status: matching
// Release one event in the original's ownership order. Several table deletes are
// guarded even though operator delete accepts NULL; their order follows the binary.
void FileManager::freeEvent(UINT id) {
	EventInfo * info = EVENTS[id];
	UINT i;
	if (info != NULL) {
		if (info->clothGrids != NULL) {
			for (i = 0; i < info->clothCnt; i++) {
				if (info->clothGrids[i] != NULL) delete info->clothGrids[i];
			}
			operator delete(info->clothGrids);
		}
		if (info->sceneAnimations != NULL) operator delete(info->sceneAnimations);
		if (info->resources != NULL) operator delete(info->resources);
		if (info->modelData != NULL) operator delete(info->modelData);
		VirtualFree((void *)this->eventFiles[id], 0, MEM_RELEASE);
		this->eventFiles[id] = 0;
		ReleaseWavInfo(info->id + 100);
		if (info->effectFileCnt > 0) {
			for (i = 0; i < info->effectFileCnt; i++) {
				EventEffect * effect = info->effectFiles[i].head;
				while (effect != NULL) {
					if (effect->mesh != NULL) delete effect->mesh;
					g_textureSlots.ReleaseTexture(effect->textureKey);
					EventEffect * next = effect->next;
					operator delete(effect);
					effect = next;
				}
			}
			operator delete(info->effectFiles);
		}
		for (i = 0; i < info->textureCnt; i++) g_textureSlots.ReleaseTexture(info->textures[i]);
		if (info->textures != NULL) operator delete(info->textures);
		if (info->extraParts != NULL) {
			for (i = 0; i < info->kindCnt; i++) {
				if (info->extraParts[i] != NULL && info->updateFlags[i] == 1) delete info->extraParts[i];
			}
			operator delete(info->extraParts);
		}
		if (info->clothModels != NULL) {
			for (i = 0; i < info->clothCnt; i++) {
				if (info->clothModels[i] != NULL) delete info->clothModels[i];
			}
			operator delete(info->clothModels);
		}
		if (info->lookModels[2] != NULL) {
			for (i = 0; i < info->lookModelCnts[2]; i++) {
				if (info->lookModels[2][i] != NULL) delete info->lookModels[2][i];
			}
			operator delete(info->lookModels[2]);
		}
		if (info->lookModels[1] != NULL) {
			for (i = 0; i < info->lookModelCnts[1]; i++) {
				if (info->lookModels[1][i] != NULL) delete info->lookModels[1][i];
			}
			operator delete(info->lookModels[1]);
		}
		if (info->lookModels[0] != NULL) {
			for (i = 0; i < info->lookModelCnts[0]; i++) {
				if (info->lookModels[0][i] != NULL) delete info->lookModels[0][i];
			}
			operator delete(info->lookModels[0]);
		}
		if (info->parts != NULL) {
			for (i = 0; i < info->kindCnt; i++) {
				if (info->parts[i] != NULL) {
					if (info->updateFlags[i] == 1) {
						for (UINT j = 0; j < info->partCount[i]; j++) {
							if (info->parts[i][j] != NULL) delete info->parts[i][j];
						}
					}
					operator delete(info->parts[i]);
				}
			}
			operator delete(info->parts);
		}
		if (info->partCount != NULL) operator delete(info->partCount);
		if (info->texts != NULL) {
			for (i = 0; i < info->lineCounts[info->language]; i++) {
				if (info->texts[i] != NULL) operator delete(info->texts[i]);
			}
			operator delete(info->texts);
		}
		for (UINT language = 0; language < 5; language++) {
			if (info->pageFrames[language] != NULL) {
				for (i = 0; i < info->lineCounts[language]; i++) {
					if (info->pageFrames[language][i] != NULL) operator delete(info->pageFrames[language][i]);
				}
				operator delete(info->pageFrames[language]);
			}
		}
		for (UINT language = 0; language < 5; language++) {
			if (info->lineWaits[language] != NULL) operator delete(info->lineWaits[language]);
		}
		for (UINT language = 0; language < 5; language++) {
			if (info->secondBoxFlags[language] != NULL) operator delete(info->secondBoxFlags[language]);
		}
		for (UINT language = 0; language < 5; language++) {
			if (info->lineStyles[language] != NULL) operator delete(info->lineStyles[language]);
		}
		for (UINT language = 0; language < 5; language++) {
			if (info->textIds[language] != NULL) operator delete(info->textIds[language]);
		}
		for (UINT language = 0; language < 5; language++) {
			if (info->pageCounts[language] != NULL) operator delete(info->pageCounts[language]);
		}
		if (info->sceneAnimationNames != NULL) {
			for (i = 0; i < info->sceneAnimationCnt; i++) {
				if (info->sceneAnimationNames[i] != NULL) operator delete(info->sceneAnimationNames[i]);
			}
		}
		if (info->sceneAnimationNames != NULL) operator delete(info->sceneAnimationNames);
		if (info->kindNames != NULL) {
			for (i = 0; i < info->kindCnt; i++) {
				if (info->kindNames[i] != NULL) operator delete(info->kindNames[i]);
			}
		}
		if (info->moverFlags != NULL) operator delete(info->moverFlags);
		if (info->kindUnusedB_MAYBE != NULL) operator delete(info->kindUnusedB_MAYBE);
		if (info->characterIds != NULL) operator delete(info->characterIds);
		if (info->updateFlags != NULL) operator delete(info->updateFlags);
		if (info->kindUnusedA_MAYBE != NULL) operator delete(info->kindUnusedA_MAYBE);
		if (info->hasExtraPart != NULL) operator delete(info->hasExtraPart);
		if (info->playerSlot != NULL) operator delete(info->playerSlot);
		if (info->shaderMode_MAYBE != NULL) operator delete(info->shaderMode_MAYBE);
		if (info->textureKeyKind != NULL) operator delete(info->textureKeyKind);
		if (info->drawMode_MAYBE != NULL) operator delete(info->drawMode_MAYBE);
		if (info->hidesOtherParts != NULL) operator delete(info->hidesOtherParts);
		if (info->kindNames != NULL) operator delete(info->kindNames);
		if (info->resourceNames != NULL) {
			for (i = 0; i < info->resourceFileCnt; i++) {
				if (info->resourceNames[i] != NULL) operator delete(info->resourceNames[i]);
			}
			operator delete(info->resourceNames);
		}
		for (i = 0; i < info->resourceFileCnt; i++) {
			if (info->resourceHeaders[i] != NULL) operator delete(info->resourceHeaders[i]);
		}
		if (info->resourceHeaders != NULL) operator delete(info->resourceHeaders);
		if (info->resourceUnusedB_MAYBE != NULL) operator delete(info->resourceUnusedB_MAYBE);
		if (info->resourceUnusedA_MAYBE != NULL) operator delete(info->resourceUnusedA_MAYBE);
		if (info->resourceFetched_MAYBE != NULL) operator delete(info->resourceFetched_MAYBE);
		if (info->ids_MAYBE != NULL) operator delete(info->ids_MAYBE);
		for (i = 0; i < info->pathCnt; i++) {
			if (info->curves[i] != NULL) operator delete(info->curves[i]);
		}
		if (info->curves != NULL) operator delete(info->curves);
		if (info->pathValues != NULL) {
			for (i = 0; i < info->pathCnt; i++) {
				if (info->pathValues[i] != NULL) operator delete(info->pathValues[i]);
			}
			operator delete(info->pathValues);
		}
		if (info->pathPoints != NULL) {
			for (i = 0; i < info->pathCnt; i++) {
				if (info->pathPoints[i] != NULL) operator delete(info->pathPoints[i]);
			}
			operator delete(info->pathPoints);
		}
		if (info->pathTilts != NULL) operator delete(info->pathTilts);
		if (info->pathEased != NULL) operator delete(info->pathEased);
		if (info->pathPointCounts != NULL) operator delete(info->pathPointCounts);
		if (info->soundList != NULL) operator delete(info->soundList);
		if (info->soundFrames != NULL) operator delete(info->soundFrames);
		if (info->fadeWhite != NULL) operator delete(info->fadeWhite);
		if (info->fadeToBlack != NULL) operator delete(info->fadeToBlack);
		if (info->fadeDurations != NULL) operator delete(info->fadeDurations);
		if (info->fadeFrames != NULL) operator delete(info->fadeFrames);
		for (i = 0; i < info->actorCnt; i++) {
			Actor * actor = &info->actors[i];
			if (actor != NULL) {
				if (actor->voiceAnimations != NULL) operator delete(actor->voiceAnimations);
				if (actor->voiceStopFrames != NULL) operator delete(actor->voiceStopFrames);
				if (actor->voiceStartFrames != NULL) operator delete(actor->voiceStartFrames);
				if (actor->effectUnused_MAYBE != NULL) operator delete(actor->effectUnused_MAYBE);
				if (actor->effectDirections != NULL) operator delete(actor->effectDirections);
				if (actor->effectPositions != NULL) operator delete(actor->effectPositions);
				if (actor->effectParts != NULL) operator delete(actor->effectParts);
				if (actor->effectModels != NULL) operator delete(actor->effectModels);
				if (actor->effectKinds != NULL) operator delete(actor->effectKinds);
				if (actor->effectStopFrames != NULL) operator delete(actor->effectStopFrames);
				if (actor->effectStartFrames != NULL) operator delete(actor->effectStartFrames);
				if (actor->lookValues != NULL) operator delete(actor->lookValues);
				if (actor->lookSlots != NULL) operator delete(actor->lookSlots);
				if (actor->lookFrames != NULL) operator delete(actor->lookFrames);
				if (actor->cueParts != NULL) operator delete(actor->cueParts);
				if (actor->cueModels != NULL) operator delete(actor->cueModels);
				if (actor->cuePositions != NULL) operator delete(actor->cuePositions);
				if (actor->cueUnused_MAYBE != NULL) operator delete(actor->cueUnused_MAYBE);
				if (actor->cueVolumes != NULL) operator delete(actor->cueVolumes);
				if (actor->cueSounds != NULL) operator delete(actor->cueSounds);
				if (actor->cueStopFrames != NULL) operator delete(actor->cueStopFrames);
				if (actor->cueStartFrames != NULL) operator delete(actor->cueStartFrames);
				if (actor->fovEased != NULL) operator delete(actor->fovEased);
				if (actor->fovKeys != NULL) operator delete(actor->fovKeys);
				if (actor->fovValues != NULL) operator delete(actor->fovValues);
				if (actor->angleEased != NULL) operator delete(actor->angleEased);
				if (actor->angleKeys != NULL) operator delete(actor->angleKeys);
				if (actor->angleValues != NULL) operator delete(actor->angleValues);
				if (actor->turnEased != NULL) operator delete(actor->turnEased);
				if (actor->turnKeys != NULL) operator delete(actor->turnKeys);
				if (actor->turnValues != NULL) operator delete(actor->turnValues);
				if (actor->followStartFrames != NULL) operator delete(actor->followStartFrames);
				if (actor->followEndFrames != NULL) operator delete(actor->followEndFrames);
				if (actor->followActorIndices != NULL) operator delete(actor->followActorIndices);
				if (actor->followOffsets != NULL) operator delete(actor->followOffsets);
				if (actor->sceneSpeeds != NULL) operator delete(actor->sceneSpeeds);
				if (actor->sceneAngles != NULL) operator delete(actor->sceneAngles);
				if (actor->scenePositions != NULL) operator delete(actor->scenePositions);
				if (actor->sceneParents != NULL) operator delete(actor->sceneParents);
				if (actor->sceneStartFrames != NULL) operator delete(actor->sceneStartFrames);
				if (actor->sceneFlags != NULL) operator delete(actor->sceneFlags);
				if (actor->sceneEndFrames != NULL) operator delete(actor->sceneEndFrames);
				if (actor->sceneFrames != NULL) operator delete(actor->sceneFrames);
				if (actor->sceneIds_MAYBE != NULL) operator delete(actor->sceneIds_MAYBE);
				if (actor->animationSpeeds != NULL) operator delete(actor->animationSpeeds);
				if (actor->animationUnused_MAYBE != NULL) operator delete(actor->animationUnused_MAYBE);
				if (actor->animationRandomStarts != NULL) operator delete(actor->animationRandomStarts);
				if (actor->animationLengths != NULL) operator delete(actor->animationLengths);
				if (actor->animationLoops != NULL) operator delete(actor->animationLoops);
				if (actor->animationEndFrames != NULL) operator delete(actor->animationEndFrames);
				if (actor->animationStartFrames != NULL) operator delete(actor->animationStartFrames);
				if (actor->animationIds != NULL) operator delete(actor->animationIds);
				if (actor->spanEndFrames_MAYBE != NULL) operator delete(actor->spanEndFrames_MAYBE);
				if (actor->spanStartFrames_MAYBE != NULL) operator delete(actor->spanStartFrames_MAYBE);
				if (actor->spanIds_MAYBE != NULL) operator delete(actor->spanIds_MAYBE);
				if (actor->pathEndFrames != NULL) operator delete(actor->pathEndFrames);
				if (actor->pathStartFrames != NULL) operator delete(actor->pathStartFrames);
				if (actor->pathIndices != NULL) operator delete(actor->pathIndices);
			}
		}
		operator delete(info->actors);
		operator delete(EVENTS[id]);
		EVENTS[id] = NULL;
		this->eventLoaded[id] = FALSE;
	}
}

// Address: 0x001EC490
UINT g_akumuModelFlags[16] = { 0x4903, 0x4903, 0x4942, 0x109, 0x4907, 0x4907, 0x4907, 0x4907, 0x4907, 0x4907, 0x4907, 0x4907, 0x903, 0x903, 0x4981, 0x4981 };

// Address: 0x001EC4D0
UINT g_armModelFlags[10] = { 0x842, 0x842, 0x803, 0x803, 0x803, 0x803, 0x807, 0x807, 0x807, 0x807 };

// Address: 0x001EC4F8
UINT g_armedModelFlags[3] = { 0x403, 0x442, 0xc400 };

// Address: 0x001EC504
UINT g_barricadModelFlags[4] = { 0x4881, 0x4802, 0x4200, 0x4800 };

// Address: 0x001EC514
UINT g_benzModelFlags[4] = { 0x8c0, 0x200, 0x8c0, 0xc400 };

// Address: 0x001EC524
UINT g_effectModelFlags[4] = { 0x4200, 0x4201, 0x4201, 0x4201 };

// Address: 0x001EC534
UINT g_fireModelFlags[5] = { 0x842, 0x807, 0x807, 0x807, 0x807 };

// Address: 0x001EC548
UINT g_harrierModelFlags[7] = { 0x4c2, 9, 0x4483, 0xc400, 0x4401, 0x401, 0x4401 };

// Address: 0x001EC564
UINT g_hayashiModelFlags[13] = { 0x842, 0x807, 0x807, 0x807, 0x807, 0x807, 0x807, 0x807, 0x807, 0x807, 0x807, 0x807, 0x200 };

// Address: 0x001EC598
UINT g_heliModelFlags[5] = { 0x4c2, 0x481, 9, 0x200, 0xc400 };

// Address: 0x001EC5AC
UINT g_keikanModelFlags[2] = { 0x442, 0x801 };

// Address: 0x001EC5B4
UINT g_kigurumiModelFlags[5] = { 0x403, 0x442, 0x403, 0x442, 0x483 };

// Address: 0x001EC5C8
UINT g_lastStageModelFlags[4] = { 0x4800, 0x4800, 0x4800, 0x4800 };

// Address: 0x001EC5D8
UINT g_lightModelFlags[5] = { 0x4c2, 0x4c2, 0x200, 0x200, 0x800 };

// Address: 0x001EC5EC
UINT g_manikinModelFlags[1] = { 0x4842 };

// Address: 0x001EC5F0
UINT g_noiseModelFlags[2] = { 0x803, 0xc400 };

// Address: 0x001EC5F8
UINT g_patcarModelFlags[5] = { 0x8c2, 0x200, 0x800, 0x8c2, 0xc400 };

// Address: 0x001EC60C
UINT g_roboModelFlags[8] = { 0x2882, 9, 0x4285, 0x800, 0x4200, 0x200, 0x2882, 0x4285 };

// Address: 0x001EC62C
UINT g_switchModelFlags[6] = { 0x14881, 0x148c0, 0x14881, 0x148c0, 0x14881, 0x148c0 };

// Address: 0x001EC644
UINT g_tankModelFlags[4] = { 0x2482, 0x442, 0x200, 0x200 };

// Address: 0x001EC654
UINT g_towerModelFlags[6] = { 0x4803, 0x4803, 0x4807, 9, 0x4807, 0x4807 };

// Address: 0x001EC66C
UINT g_trainModelFlags[6] = { 0x802, 0x2882, 0x4201, 0x4403, 0x2882, 0 };

// Address: 0x001EC684
UINT g_zakoModelFlags[3] = { 0x442, 0x442, 0 };

// Address: 0x001EC690
EventMapping g_eventMappings[301] = {
	{ 0, "e000", { 0xffffffff, 0, 0 } },
	{ 1, "e001", { 0xffffffff, 0, 0 } },
	{ 2, "e002", { 0xffffffff, 0, 0 } },
	{ 3, "e003", { 0xffffffff, 0, 0 } },
	{ 4, "e004", { 0xffffffff, 0, 0 } },
	{ 5, "e005", { 0xffffffff, 0, 0 } },
	{ 6, "e006", { 0xffffffff, 0, 0 } },
	{ 7, "e007", { 0xffffffff, 0, 0 } },
	{ 8, "e008", { 0xffffffff, 0, 0 } },
	{ 9, "e009", { 0xffffffff, 0, 0 } },
	{ 0xa, "e010", { 0xffffffff, 0, 0 } },
	{ 0xb, "e011", { 0xffffffff, 0, 0 } },
	{ 0xc, "e012", { 0xffffffff, 0, 0 } },
	{ 0xd, "e013", { 0xffffffff, 0, 0 } },
	{ 0xe, "e014", { 0xffffffff, 0, 0 } },
	{ 0xf, "e015", { 0xffffffff, 0, 0 } },
	{ 0x10, "e016", { 0xffffffff, 0, 0 } },
	{ 0x11, "e017", { 0xffffffff, 0, 0 } },
	{ 0x12, "e018", { 0xffffffff, 0, 0 } },
	{ 0x13, "e019", { 0xffffffff, 0, 0 } },
	{ 0x14, "e020", { 0xffffffff, 0, 0 } },
	{ 0x15, "e021", { 0xffffffff, 0, 0 } },
	{ 0x16, "e022", { 0xffffffff, 0, 0 } },
	{ 0x17, "e023", { 0xffffffff, 0, 0 } },
	{ 0x18, "e024", { 0xffffffff, 0, 0 } },
	{ 0x19, "e025", { 0xffffffff, 0, 0 } },
	{ 0x1a, "e026", { 0xffffffff, 0, 0 } },
	{ 0x1b, "e027", { 0xffffffff, 0, 0 } },
	{ 0x1c, "e028", { 0xffffffff, 0, 0 } },
	{ 0x1d, "e029", { 0xffffffff, 0, 0 } },
	{ 0x1e, "e030", { 0xffffffff, 0, 0 } },
	{ 0x1f, "e031", { 0xffffffff, 0, 0 } },
	{ 0x20, "e032", { 0xffffffff, 0, 0 } },
	{ 0x21, "e033", { 0xffffffff, 0, 0 } },
	{ 0x22, "e034", { 0xffffffff, 0, 0 } },
	{ 0x23, "e035", { 0xffffffff, 0, 0 } },
	{ 0x24, "e036", { 0xffffffff, 0, 0 } },
	{ 0x25, "e037", { 0xffffffff, 0, 0 } },
	{ 0x26, "e038", { 0xffffffff, 0, 0 } },
	{ 0x27, "e039", { 0xffffffff, 0, 0 } },
	{ 0x28, "e040", { 0xffffffff, 0, 0 } },
	{ 0x29, "e041", { 0xffffffff, 0, 0 } },
	{ 0x2a, "e042", { 0xffffffff, 0, 0 } },
	{ 0x2b, "e043", { 0xffffffff, 0, 0 } },
	{ 0x2c, "e044", { 0xffffffff, 0, 0 } },
	{ 0x2d, "e045", { 0xffffffff, 0, 0 } },
	{ 0x2e, "e046", { 0xffffffff, 0, 0 } },
	{ 0x2f, "e047", { 0xffffffff, 0, 0 } },
	{ 0x30, "e048", { 0xffffffff, 0, 0 } },
	{ 0x31, "e049", { 0xffffffff, 0, 0 } },
	{ 0x32, "e050", { 0xffffffff, 0, 0 } },
	{ 0x33, "e051", { 0xffffffff, 0, 0 } },
	{ 0x34, "e052", { 0xffffffff, 0, 0 } },
	{ 0x35, "e053", { 0xffffffff, 0, 0 } },
	{ 0x36, "e054", { 0xffffffff, 0, 0 } },
	{ 0x37, "e055", { 0xffffffff, 0, 0 } },
	{ 0x38, "e056", { 0xffffffff, 0, 0 } },
	{ 0x39, "e057", { 0xffffffff, 0, 0 } },
	{ 0x3a, "e058", { 0xffffffff, 0, 0 } },
	{ 0x3b, "e059", { 0xffffffff, 0, 0 } },
	{ 0x3c, "e060", { 0xffffffff, 0, 0 } },
	{ 0x3d, "e061", { 0xffffffff, 0, 0 } },
	{ 0x3e, "e062", { 0xffffffff, 0, 0 } },
	{ 0x3f, "e063", { 0xffffffff, 0, 0 } },
	{ 0x40, "e064", { 0xffffffff, 0, 0 } },
	{ 0x41, "e065", { 0xffffffff, 0, 0 } },
	{ 0x42, "e066", { 0xffffffff, 0, 0 } },
	{ 0x43, "e067", { 0xffffffff, 0, 0 } },
	{ 0x44, "e068", { 0xffffffff, 0, 0 } },
	{ 0x45, "e069", { 0xffffffff, 0, 0 } },
	{ 0x46, "e070", { 0xffffffff, 0, 0 } },
	{ 0x47, "e071", { 0xffffffff, 0, 0 } },
	{ 0x48, "e072", { 0xffffffff, 0, 0 } },
	{ 0x49, "e073", { 0xffffffff, 0, 0 } },
	{ 0x4a, "e074", { 0xffffffff, 0, 0 } },
	{ 0x4b, "e075", { 0xffffffff, 0, 0 } },
	{ 0x4c, "e076", { 0xffffffff, 0, 0 } },
	{ 0x4d, "e077", { 0xffffffff, 0, 0 } },
	{ 0x4e, "e078", { 0xffffffff, 0, 0 } },
	{ 0x4f, "e079", { 0xffffffff, 0, 0 } },
	{ 0x50, "e080", { 0xffffffff, 0, 0 } },
	{ 0x51, "e081", { 0xffffffff, 0, 0 } },
	{ 0x52, "e082", { 0xffffffff, 0, 0 } },
	{ 0x53, "e083", { 0xffffffff, 0, 0 } },
	{ 0x54, "e084", { 0xffffffff, 0, 0 } },
	{ 0x55, "e085", { 0xffffffff, 0, 0 } },
	{ 0x56, "e086", { 0xffffffff, 0, 0 } },
	{ 0x57, "e087", { 0xffffffff, 0, 0 } },
	{ 0x58, "e088", { 0xffffffff, 0, 0 } },
	{ 0x59, "e089", { 0xffffffff, 0, 0 } },
	{ 0x5a, "e090", { 0xffffffff, 0, 0 } },
	{ 0x5b, "e091", { 0xffffffff, 0, 0 } },
	{ 0x5c, "e092", { 0xffffffff, 0, 0 } },
	{ 0x5d, "e093", { 0xffffffff, 0, 0 } },
	{ 0x5e, "e094", { 0xffffffff, 0, 0 } },
	{ 0x5f, "e095", { 0xffffffff, 0, 0 } },
	{ 0x60, "e096", { 0xffffffff, 0, 0 } },
	{ 0x61, "e097", { 0xffffffff, 0, 0 } },
	{ 0x62, "e098", { 0xffffffff, 0, 0 } },
	{ 0x63, "e099", { 0xffffffff, 0, 0 } },
	{ 0x64, "e100", { 0xffffffff, 0, 0 } },
	{ 0x65, "e101", { 0xffffffff, 0, 0 } },
	{ 0x66, "e102", { 0xffffffff, 0, 0 } },
	{ 0x67, "e103", { 0xffffffff, 0, 0 } },
	{ 0x68, "e104", { 0xffffffff, 0, 0 } },
	{ 0x69, "e105", { 0xffffffff, 0, 0 } },
	{ 0x6a, "e106", { 0xffffffff, 0, 0 } },
	{ 0x6b, "e107", { 0xffffffff, 0, 0 } },
	{ 0x6c, "e108", { 0xffffffff, 0, 0 } },
	{ 0x6d, "e109", { 0xffffffff, 0, 0 } },
	{ 0x6e, "e110", { 0xffffffff, 0, 0 } },
	{ 0x6f, "e111", { 0xffffffff, 0, 0 } },
	{ 0x70, "e112", { 0xffffffff, 0, 0 } },
	{ 0x71, "e113", { 0xffffffff, 0, 0 } },
	{ 0x72, "e114", { 0xffffffff, 0, 0 } },
	{ 0x73, "e115", { 0xffffffff, 0, 0 } },
	{ 0x74, "e116", { 0xffffffff, 0, 0 } },
	{ 0x75, "e117", { 0xffffffff, 0, 0 } },
	{ 0x76, "e118", { 0xffffffff, 0, 0 } },
	{ 0x77, "e119", { 0xffffffff, 0, 0 } },
	{ 0x78, "e120", { 0xffffffff, 0, 0 } },
	{ 0x79, "e121", { 0xffffffff, 0, 0 } },
	{ 0x7a, "e122", { 0xffffffff, 0, 0 } },
	{ 0x7b, "e123", { 0xffffffff, 0, 0 } },
	{ 0x7c, "e124", { 0xffffffff, 0, 0 } },
	{ 0x7d, "e125", { 0xffffffff, 0, 0 } },
	{ 0x7e, "e126", { 0xffffffff, 0, 0 } },
	{ 0x7f, "e127", { 0xffffffff, 0, 0 } },
	{ 0x80, "e128", { 0xffffffff, 0, 0 } },
	{ 0x81, "e129", { 0xffffffff, 0, 0 } },
	{ 0x82, "e130", { 0xffffffff, 0, 0 } },
	{ 0x83, "e131", { 0xffffffff, 0, 0 } },
	{ 0x84, "e132", { 0xffffffff, 0, 0 } },
	{ 0x85, "e133", { 0xffffffff, 0, 0 } },
	{ 0x86, "e134", { 0xffffffff, 0, 0 } },
	{ 0x87, "e135", { 0xffffffff, 0, 0 } },
	{ 0x88, "e136", { 0xffffffff, 0, 0 } },
	{ 0x89, "e137", { 0xffffffff, 0, 0 } },
	{ 0x8a, "e138", { 0xffffffff, 0, 0 } },
	{ 0x8b, "e139", { 0xffffffff, 0, 0 } },
	{ 0x8c, "e140", { 0xffffffff, 0, 0 } },
	{ 0x8d, "e141", { 0xffffffff, 0, 0 } },
	{ 0x8e, "e142", { 0xffffffff, 0, 0 } },
	{ 0x8f, "e143", { 0xffffffff, 0, 0 } },
	{ 0x90, "e144", { 0xffffffff, 0, 0 } },
	{ 0x91, "e145", { 0xffffffff, 0, 0 } },
	{ 0x92, "e146", { 0xffffffff, 0, 0 } },
	{ 0x93, "e147", { 0xffffffff, 0, 0 } },
	{ 0x94, "e148", { 0xffffffff, 0, 0 } },
	{ 0x95, "e149", { 0xffffffff, 0, 0 } },
	{ 0x96, "e150", { 0xffffffff, 0, 0 } },
	{ 0x97, "e151", { 0xffffffff, 0, 0 } },
	{ 0x98, "e152", { 0xffffffff, 0, 0 } },
	{ 0x99, "e153", { 0xffffffff, 0, 0 } },
	{ 0x9a, "e154", { 0xffffffff, 0, 0 } },
	{ 0x9b, "e155", { 0xffffffff, 0, 0 } },
	{ 0x9c, "e156", { 0xffffffff, 0, 0 } },
	{ 0x9d, "e157", { 0xffffffff, 0, 0 } },
	{ 0x9e, "e158", { 0xffffffff, 0, 0 } },
	{ 0x9f, "e159", { 0xffffffff, 0, 0 } },
	{ 0xa0, "e160", { 0xffffffff, 0, 0 } },
	{ 0xa1, "e161", { 0xffffffff, 0, 0 } },
	{ 0xa2, "e162", { 0xffffffff, 0, 0 } },
	{ 0xa3, "e163", { 0xffffffff, 0, 0 } },
	{ 0xa4, "e164", { 0xffffffff, 0, 0 } },
	{ 0xa5, "e165", { 0xffffffff, 0, 0 } },
	{ 0xa6, "e166", { 0xffffffff, 0, 0 } },
	{ 0xa7, "e167", { 0xffffffff, 0, 0 } },
	{ 0xa8, "e168", { 0xffffffff, 0, 0 } },
	{ 0xa9, "e169", { 0xffffffff, 0, 0 } },
	{ 0xaa, "e170", { 0xffffffff, 0, 0 } },
	{ 0xab, "e171", { 0xffffffff, 0, 0 } },
	{ 0xac, "e172", { 0xffffffff, 0, 0 } },
	{ 0xad, "e173", { 0xffffffff, 0, 0 } },
	{ 0xae, "e174", { 0xffffffff, 0, 0 } },
	{ 0xaf, "e175", { 0xffffffff, 0, 0 } },
	{ 0xb0, "e176", { 0xffffffff, 0, 0 } },
	{ 0xb1, "e177", { 0xffffffff, 0, 0 } },
	{ 0xb2, "e178", { 0xffffffff, 0, 0 } },
	{ 0xb3, "e179", { 0xffffffff, 0, 0 } },
	{ 0xb4, "e180", { 0xffffffff, 0, 0 } },
	{ 0xb5, "e181", { 0xffffffff, 0, 0 } },
	{ 0xb6, "e182", { 0xffffffff, 0, 0 } },
	{ 0xb7, "e183", { 0xffffffff, 0, 0 } },
	{ 0xb8, "e184", { 0xffffffff, 0, 0 } },
	{ 0xb9, "e185", { 0xffffffff, 0, 0 } },
	{ 0xba, "e186", { 0xffffffff, 0, 0 } },
	{ 0xbb, "e187", { 0xffffffff, 0, 0 } },
	{ 0xbc, "e188", { 0xffffffff, 0, 0 } },
	{ 0xbd, "e189", { 0xffffffff, 0, 0 } },
	{ 0xbe, "e190", { 0xffffffff, 0, 0 } },
	{ 0xbf, "e191", { 0xffffffff, 0, 0 } },
	{ 0xc0, "e192", { 0xffffffff, 0, 0 } },
	{ 0xc1, "e193", { 0xffffffff, 0, 0 } },
	{ 0xc2, "e194", { 0xffffffff, 0, 0 } },
	{ 0xc3, "e195", { 0xffffffff, 0, 0 } },
	{ 0xc4, "e196", { 0xffffffff, 0, 0 } },
	{ 0xc5, "e197", { 0xffffffff, 0, 0 } },
	{ 0xc6, "e198", { 0xffffffff, 0, 0 } },
	{ 0xc7, "e199", { 0xffffffff, 0, 0 } },
	{ 0xc8, "e200", { 0xffffffff, 0, 0 } },
	{ 0xc9, "e201", { 0xffffffff, 0, 0 } },
	{ 0xca, "e202", { 0xffffffff, 0, 0 } },
	{ 0xcb, "e203", { 0xffffffff, 0, 0 } },
	{ 0xcc, "e204", { 0xffffffff, 0, 0 } },
	{ 0xcd, "e205", { 0xffffffff, 0, 0 } },
	{ 0xce, "e206", { 0xffffffff, 0, 0 } },
	{ 0xcf, "e207", { 0xffffffff, 0, 0 } },
	{ 0xd0, "e208", { 0xffffffff, 0, 0 } },
	{ 0xd1, "e209", { 0xffffffff, 0, 0 } },
	{ 0xd2, "e210", { 0xffffffff, 0, 0 } },
	{ 0xd3, "e211", { 0xffffffff, 0, 0 } },
	{ 0xd4, "e212", { 0xffffffff, 0, 0 } },
	{ 0xd5, "e213", { 0xffffffff, 0, 0 } },
	{ 0xd6, "e214", { 0xffffffff, 0, 0 } },
	{ 0xd7, "e215", { 0xffffffff, 0, 0 } },
	{ 0xd8, "e216", { 0xffffffff, 0, 0 } },
	{ 0xd9, "e217", { 0xffffffff, 0, 0 } },
	{ 0xda, "e218", { 0xffffffff, 0, 0 } },
	{ 0xdb, "e219", { 0xffffffff, 0, 0 } },
	{ 0xdc, "e220", { 0xffffffff, 0, 0 } },
	{ 0xdd, "e221", { 0xffffffff, 0, 0 } },
	{ 0xde, "e222", { 0xffffffff, 0, 0 } },
	{ 0xdf, "e223", { 0xffffffff, 0, 0 } },
	{ 0xe0, "e224", { 0xffffffff, 0, 0 } },
	{ 0xe1, "e225", { 0xffffffff, 0, 0 } },
	{ 0xe2, "e226", { 0xffffffff, 0, 0 } },
	{ 0xe3, "e227", { 0xffffffff, 0, 0 } },
	{ 0xe4, "e228", { 0xffffffff, 0, 0 } },
	{ 0xe5, "e229", { 0xffffffff, 0, 0 } },
	{ 0xe6, "e230", { 0xffffffff, 0, 0 } },
	{ 0xe7, "e231", { 0xffffffff, 0, 0 } },
	{ 0xe8, "e232", { 0xffffffff, 0, 0 } },
	{ 0xe9, "e233", { 0xffffffff, 0, 0 } },
	{ 0xea, "e234", { 0xffffffff, 0, 0 } },
	{ 0xeb, "e235", { 0xffffffff, 0, 0 } },
	{ 0xec, "e236", { 0xffffffff, 0, 0 } },
	{ 0xed, "e237", { 0xffffffff, 0, 0 } },
	{ 0xee, "e238", { 0xffffffff, 0, 0 } },
	{ 0xef, "e239", { 0xffffffff, 0, 0 } },
	{ 0xf0, "e240", { 0xffffffff, 0, 0 } },
	{ 0xf1, "e241", { 0xffffffff, 0, 0 } },
	{ 0xf2, "e242", { 0xffffffff, 0, 0 } },
	{ 0xf3, "e243", { 0xffffffff, 0, 0 } },
	{ 0xf4, "e244", { 0xffffffff, 0, 0 } },
	{ 0xf5, "e245", { 0xffffffff, 0, 0 } },
	{ 0xf6, "e246", { 0xffffffff, 0, 0 } },
	{ 0xf7, "e247", { 0xffffffff, 0, 0 } },
	{ 0xf8, "e248", { 0xffffffff, 0, 0 } },
	{ 0xf9, "e249", { 0xffffffff, 0, 0 } },
	{ 0xfa, "e250", { 0xffffffff, 0, 0 } },
	{ 0xfb, "e251", { 0xffffffff, 0, 0 } },
	{ 0xfc, "e252", { 0xffffffff, 0, 0 } },
	{ 0xfd, "e253", { 0xffffffff, 0, 0 } },
	{ 0xfe, "e254", { 0xffffffff, 0, 0 } },
	{ 0xff, "e255", { 0xffffffff, 0, 0 } },
	{ 0x100, "e256", { 0xffffffff, 0, 0 } },
	{ 0x101, "e257", { 0xffffffff, 0, 0 } },
	{ 0x102, "e258", { 0xffffffff, 0, 0 } },
	{ 0x103, "e259", { 0xffffffff, 0, 0 } },
	{ 0x104, "e260", { 0xffffffff, 0, 0 } },
	{ 0x105, "e261", { 0xffffffff, 0, 0 } },
	{ 0x106, "e262", { 0xffffffff, 0, 0 } },
	{ 0x107, "e263", { 0xffffffff, 0, 0 } },
	{ 0x108, "e264", { 0xffffffff, 0, 0 } },
	{ 0x109, "e265", { 0xffffffff, 0, 0 } },
	{ 0x10a, "e266", { 0xffffffff, 0, 0 } },
	{ 0x10b, "e267", { 0xffffffff, 0, 0 } },
	{ 0x10c, "e268", { 0xffffffff, 0, 0 } },
	{ 0x10d, "e269", { 0xffffffff, 0, 0 } },
	{ 0x10e, "e270", { 0xffffffff, 0, 0 } },
	{ 0x10f, "e271", { 0xffffffff, 0, 0 } },
	{ 0x110, "e272", { 0xffffffff, 0, 0 } },
	{ 0x111, "e273", { 0xffffffff, 0, 0 } },
	{ 0x112, "e274", { 0xffffffff, 0, 0 } },
	{ 0x113, "e275", { 0xffffffff, 0, 0 } },
	{ 0x114, "e276", { 0xffffffff, 0, 0 } },
	{ 0x115, "e277", { 0xffffffff, 0, 0 } },
	{ 0x116, "e278", { 0xffffffff, 0, 0 } },
	{ 0x117, "e279", { 0xffffffff, 0, 0 } },
	{ 0x118, "e280", { 0xffffffff, 0, 0 } },
	{ 0x119, "e281", { 0xffffffff, 0, 0 } },
	{ 0x11a, "e282", { 0xffffffff, 0, 0 } },
	{ 0x11b, "e283", { 0xffffffff, 0, 0 } },
	{ 0x11c, "e284", { 0xffffffff, 0, 0 } },
	{ 0x11d, "e285", { 0xffffffff, 0, 0 } },
	{ 0x11e, "e286", { 0xffffffff, 0, 0 } },
	{ 0x11f, "e287", { 0xffffffff, 0, 0 } },
	{ 0x120, "e288", { 0xffffffff, 0, 0 } },
	{ 0x121, "e289", { 0xffffffff, 0, 0 } },
	{ 0x122, "e290", { 0xffffffff, 0, 0 } },
	{ 0x123, "e291", { 0xffffffff, 0, 0 } },
	{ 0x124, "e292", { 0xffffffff, 0, 0 } },
	{ 0x125, "e293", { 0xffffffff, 0, 0 } },
	{ 0x126, "e294", { 0xffffffff, 0, 0 } },
	{ 0x127, "e295", { 0xffffffff, 0, 0 } },
	{ 0x128, "e296", { 0xffffffff, 0, 0 } },
	{ 0x129, "e297", { 0xffffffff, 0, 0 } },
	{ 0x12a, "e298", { 0xffffffff, 0, 0 } },
	{ 0x12b, "e299", { 0xffffffff, 0, 0 } },
	{ -1, 0, { 0xffffffff, 0, 0 } }
};

// Address: 0x001EDE14
int g_drawIndexWithMesh_MAYBE[5] = { 5, 3, 4, 5, 5 };

// Address: 0x001EDE28
int g_drawIndexWithoutMesh_MAYBE[5] = { 2, 0, 1, 2, 2 };
