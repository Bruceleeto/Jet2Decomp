/* JSRF Decompilation: JSRF/Files/MapStageLoaders.cpp
Object begins at 0x352D0 (a fresh EH block, after the SprNorm reader), and
continues through the stage and effect-reader setup at 0x3687F. The next EH
block starts at 0x36880.
*/
#include <string.h>
#include "MapStageLoaders.hpp"
#include "../Effect/EffectView.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../../MUSASHI/Renderer.hpp"

// Address: 0x000352D0
// Status: matching
// Frees both the partly loaded and the resident SprNorm resources.
void FileManager::freeSprNorm(UINT id) {
	if (this->sprNormPending != NULL) {
		if (this->sprNormPending->sprites != NULL) { operator delete(this->sprNormPending->sprites); this->sprNormPending->sprites = NULL; }
		if (this->sprNormPending->models != NULL) {
			for (UINT i = 0; i < this->sprNormPending->modelCount; i++) delete this->sprNormPending->models[i];
			operator delete(this->sprNormPending->models); this->sprNormPending->models = NULL;
		}
		if (this->sprNormPending->data != NULL) { operator delete(this->sprNormPending->data); this->sprNormPending->data = NULL; }
		if (this->sprNormPending->textures != NULL) {
			for (UINT i = 0; i < this->sprNormPending->textureCount; i++) g_textureSlots.ReleaseTexture(this->sprNormPending->textures[i]);
			operator delete(this->sprNormPending->textures); this->sprNormPending->textures = NULL;
		}
		if (this->sprNormPending->common != NULL) VirtualFree(this->sprNormPending->common, 0, 0x8000);
		if (this->sprNormPending->device != 0) ((CBufferEntryList *)this->sprNormPending->device)->Release();
		operator delete(this->sprNormPending); this->sprNormPending = NULL;
		if (this->sprNormFileBuf != NULL) { VirtualFree(this->sprNormFileBuf, 0, 0x8000); this->sprNormFileBuf = NULL; }
	}
	if (this->sprNormLoaded != NULL) {
		if (this->sprNormLoaded->sprites != NULL) { operator delete(this->sprNormLoaded->sprites); this->sprNormLoaded->sprites = NULL; }
		if (this->sprNormLoaded->models != NULL) {
			for (UINT i = 0; i < this->sprNormLoaded->modelCount; i++) delete this->sprNormLoaded->models[i];
			operator delete(this->sprNormLoaded->models); this->sprNormLoaded->models = NULL;
		}
		if (this->sprNormLoaded->data != NULL) { operator delete(this->sprNormLoaded->data); this->sprNormLoaded->data = NULL; }
		if (this->sprNormLoaded->textures != NULL) {
			for (UINT i = 0; i < this->sprNormLoaded->textureCount; i++) g_textureSlots.ReleaseTexture(this->sprNormLoaded->textures[i]);
			operator delete(this->sprNormLoaded->textures); this->sprNormLoaded->textures = NULL;
		}
		if (this->sprNormLoaded->common != NULL) VirtualFree(this->sprNormLoaded->common, 0, 0x8000);
		if (this->sprNormLoaded->device != 0) ((CBufferEntryList *)this->sprNormLoaded->device)->Release();
		operator delete(this->sprNormLoaded); this->sprNormLoaded = NULL;
	}
}

// Address: 0x00035560
// Status: matching
// Queues the map for an id.
BOOL FileManager::initMap(UINT id) {
	this->mapState = 0; this->mapReadPending = TRUE; this->mapId = id;
	return TRUE;
}

// Address: 0x00035590
// Status: matching
BOOL FileManager::checkMap(UINT id) {
	for (MapRecord * p = this->mapList; p != NULL; p = p->next) if (p->id == id) return TRUE;
	return FALSE;
}

// Address: 0x000355C0
// Status: matching
void * FileManager::getMap(UINT id, UINT y, UINT z) {
	for (MapRecord * p = this->mapList; p != NULL; p = p->next) {
		if (p->id == id) switch (y) {
		case 0: return (void *)p->textures[z];
		case 1: return p->models[z];
		case 2: return p->sprites[z];
		case 3: return p->binTable[z];
		}
	}
	return NULL;
}

// Address: 0x00035640
// Status: matching
// Reader of one map (D:\Media\Disp\map\stageNN.bin and .dat), in steps like the SprNorm
// reader: the .bin supplies three tables (data, sprites, binTable), the .dat the textures
// and the Progress models built over the data. The states 4 and 5, 7 and 8, 0xA and 0xB,
// 3 and 0xD, 0x10 and 0x11, 0x13 and 0x14 fall through; section and entry are set in the
// first state of a pair and are uninitialized when a continuation state is entered
// directly, as in the original.
// The order of the section, entry and currentSection assignments in each state decides
// which local gets which register: entry first in the four table states, currentSection
// first in the model state 0x14 (that gives the original's `mov ebx, eax; mov [..], eax`).
// The model loop switches on i - 1 (the original keeps i - 1 in a stack slot starting at
// -1 next to a byte offset for the arrays): for stage 0 every model except those listed
// (1 to 7, 0xE, 0xF, 0x12, 0x13, 0x16) gets the flag 0x40. The call that builds the model
// is written in both branches of the stage test, as the original has two copies.
BOOL FileManager::readMap() {
	char binPath[256];
	char datPath[256];
	FileSection * section;
	FileSectionEntry * entry;
	switch (this->mapState) {
	case 0:
		for (MapRecord * p = this->mapList; p != NULL; p = p->next) {
			if (p->id == this->mapId) {
				this->mapState = 0x17;
				return FALSE;
			}
		}
		this->mapPending = (MapRecord *)operator new(sizeof(MapRecord));
		memset(this->mapPending, 0, sizeof(MapRecord));
		this->mapPending->id = this->mapId;
		this->mapState = 1;
		break;
	case 1:
		wsprintf(binPath, "D:\\Media\\Disp\\map\\stage%02d.bin", this->mapPending->id);
		if (BeginReadFromPath(binPath, &this->mapFile)) {
			this->mapState = 2;
		}
		break;
	case 2:
		if (CacheHeldFile()) {
			RelocateSection((FileSection *)this->mapFile);
			this->mapNextSection = &((FileSection *)this->mapFile)->first;
			this->mapState = 4;
		}
		break;
	case 4:
		this->mapGroupStep_MAYBE = 0;
		this->mapState = 5;
	case 5:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;
		section = this->mapSection;
		this->mapCurrentSection = section;
		this->mapPending->data = (void **)operator new(section->count * 4);
		this->mapState = 6;
	case 6:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				this->mapPending->data[i] = (void *)entry->offset;
			} else {
				this->mapPending->data[i] = NULL;
			}
			this->mapPending->dataCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		this->mapState = 7;
		break;
	case 7:
		this->mapState = 8;
	case 8:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;
		section = this->mapSection;
		this->mapCurrentSection = section;
		this->mapPending->sprites = (void **)operator new(section->count * 4);
		this->mapState = 9;
	case 9:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				this->mapPending->sprites[i] = (void *)entry->offset;
				RelocateEntries(this->mapPending->sprites[i]);
			} else {
				this->mapPending->sprites[i] = NULL;
			}
			this->mapPending->spriteCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		this->mapState = 0xA;
		break;
	case 0xA:
		this->mapState = 0xB;
	case 0xB:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;
		section = this->mapSection;
		this->mapCurrentSection = section;
		this->mapPending->binTable = (void **)operator new(section->count * 4);
		this->mapState = 0xC;
	case 0xC:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				this->mapPending->binTable[i] = (void *)entry->offset;
			} else {
				this->mapPending->binTable[i] = NULL;
			}
			this->mapPending->binTableCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		this->mapState = 3;
		break;
	case 3:
		this->mapPending->file = this->mapFile;
		this->mapFile = NULL;
		this->mapState = 0xD;
	case 0xD:
		wsprintf(datPath, "D:\\Media\\Disp\\map\\stage%02d.dat", this->mapPending->id);
		if (BeginReadFromPath(datPath, &this->mapFile)) {
			this->mapState = 0xE;
		}
		break;
	case 0xE:
		if (CacheHeldFile()) {
			RelocateSection((FileSection *)this->mapFile);
			this->mapNextSection = &((FileSection *)this->mapFile)->first;
			this->mapState = 0x10;
		}
		break;
	case 0x10:
		this->mapGroupStep_MAYBE = 0;
		this->mapState = 0x11;
	case 0x11:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		entry = &this->mapSection->first;
		section = this->mapSection;
		this->mapCurrentSection = section;
		this->mapPending->textures = (DWORD *)operator new(section->count * 4);
		this->mapState = 0x12;
	case 0x12:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				this->mapPending->textures[i] = g_textureSlots.ParseTexture((void *)entry->offset);
			} else {
				this->mapPending->textures[i] = 0;
			}
			this->mapPending->textureCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		this->mapState = 0x13;
		break;
	case 0x13:
		this->mapGroupStep_MAYBE = 0;
		this->mapState = 0x14;
	case 0x14:
		this->mapSection = (FileSection *)this->mapNextSection->offset;
		this->mapNextSection = (FileSectionEntry *)this->mapNextSection->next;
		RelocateSection(this->mapSection);
		this->mapCurrentSection = this->mapSection;
		section = this->mapSection;
		entry = &section->first;
		this->mapPending->models = (Progress **)operator new(section->count * 4);
		this->mapState = 0x15;
	case 0x15:
		for (UINT i = 0; i < section->count; i++) {
			if (entry->size != 0) {
				void * nodes = (void *)(entry->offset + 0x10);
				RelocateModels((void *)entry->offset, nodes);
				this->mapPending->models[i] = new Progress;
				if (this->mapPending->id != 0) {
					this->mapPending->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)nodes);
				} else {
					switch (i - 1) {
					case 0: case 1: case 2: case 3: case 4: case 5: case 6:
					case 0xD: case 0xE: case 0x11: case 0x12: case 0x15:
						break;
					default:
						this->mapPending->models[i]->flags &= ~0x40;
						this->mapPending->models[i]->flags |= 0x40;
					}
					this->mapPending->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)nodes);
				}
				this->mapPending->models[i]->partTextures = (UINT *)this->mapPending->data[i];
			} else {
				this->mapPending->models[i] = NULL;
			}
			this->mapPending->modelCount++;
			entry = (FileSectionEntry *)entry->next;
		}
		this->mapState = 0x16;
		break;
	case 0x16:
		this->mapPending->prevNext = this->mapTail;
		*this->mapTail = this->mapPending;
		this->mapTail = &this->mapPending->next;
		this->mapPending = NULL;
		virtualFree(this->mapFile);
		this->mapFile = NULL;
		this->mapState = 0x17;
		break;
	case 0x17:
		this->mapReadPending = FALSE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00035DC0
// Status: matching
// Discards a partial map and unlinks the requested resident map.
void FileManager::freeMap(UINT id) {
	if (this->mapPending != NULL) {
		if (this->mapPending->binTable != NULL) { operator delete(this->mapPending->binTable); this->mapPending->binTable = NULL; }
		if (this->mapPending->sprites != NULL) { operator delete(this->mapPending->sprites); this->mapPending->sprites = NULL; }
		if (this->mapPending->models != NULL) {
			for (UINT i = 0; i < this->mapPending->modelCount; i++) delete this->mapPending->models[i];
			operator delete(this->mapPending->models); this->mapPending->models = NULL;
		}
		if (this->mapPending->data != NULL) { operator delete(this->mapPending->data); this->mapPending->data = NULL; }
		if (this->mapPending->textures != NULL) {
			for (UINT i = 0; i < this->mapPending->textureCount; i++) g_textureSlots.ReleaseTexture(this->mapPending->textures[i]);
			operator delete(this->mapPending->textures); this->mapPending->textures = NULL;
		}
		if (this->mapPending->file != NULL) { VirtualFree(this->mapPending->file, 0, 0x8000); this->mapPending->file = NULL; }
		operator delete(this->mapPending); this->mapPending = NULL;
		if (this->mapFile != NULL) { VirtualFree(this->mapFile, 0, 0x8000); this->mapFile = NULL; }
	}
	for (MapRecord * p = this->mapList; p != NULL; p = p->next) {
		if (p->id != id) continue;
		if (p->binTable != NULL) { operator delete(p->binTable); p->binTable = NULL; }
		if (p->sprites != NULL) { operator delete(p->sprites); p->sprites = NULL; }
		if (p->models != NULL) {
			for (UINT i = 0; i < p->modelCount; i++) delete p->models[i];
			operator delete(p->models); p->models = NULL;
		}
		if (p->data != NULL) { operator delete(p->data); p->data = NULL; }
		if (p->textures != NULL) {
			for (UINT i = 0; i < p->textureCount; i++) g_textureSlots.ReleaseTexture(p->textures[i]);
			operator delete(p->textures); p->textures = NULL;
		}
		if (p->file != NULL) { VirtualFree(p->file, 0, 0x8000); p->file = NULL; }
		*p->prevNext = p->next;
		if (p->next != NULL) p->next->prevNext = p->prevNext;
		else this->mapTail = p->prevNext;
		operator delete(p); return;
	}
}

// Address: 0x00036050
// Status: matching
// Starts a new stage, rejecting an id already on the resident list.
BOOL FileManager::initStage_MAYBE1(UINT stageId) {
	for (StagePtrs * p = this->stages; p; p = p->next) if (p->stageId == stageId) return FALSE;
	this->stgBinLoadState = 0; this->stageId = stageId;
	StagePtrs * entry = (StagePtrs *)operator new(sizeof(StagePtrs));
	this->stagePtrs = entry;
	memset(entry, 0, sizeof(StagePtrs));
	return TRUE;
}

// Address: 0x000360B0
// Status: matching
BOOL FileManager::checkStage_MAYBE1(UINT stageId) {
	for (StagePtrs * p = this->stages; p != NULL; p = p->next) if (p->stageId == stageId) return TRUE;
	return FALSE;
}

// Address: 0x000360E0
// Status: matching
StageBin * FileManager::getStage_MAYBE1(UINT stageId, UINT y, UINT z) {
	for (StagePtrs * p = this->stages; p != NULL; p = p->next) if (p->stageId == stageId) return p->stageBin;
	return NULL;
}

// Address: 0x00036110
// Status: matching
// Begins the remaining groups of an already resident stage.
BOOL FileManager::initStage_MAYBE2(UINT stageId) {
	for (StagePtrs * p = this->stages; p != NULL; p = p->next) {
		if (p->stageId == stageId) {
			if (p->stageBin->IsGroupLoaded(1)) return FALSE;
			this->stgBinLoadState = 0; this->stageId = stageId;
			this->stageNextModelSet = p->stageBin->fileBuf->groupModelSets[1];
			this->stageModelSetEnd = p->stageBin->fileBuf->groupModelSets[2]; this->stagePtrs = p;
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x00036190
// Status: matching
BOOL FileManager::checkStage_MAYBE2(UINT stageId) {
	for (StagePtrs * p = this->stages; p != NULL; p = p->next) if (p->stageId == stageId) return p->stageBin->IsGroupLoaded(1);
	return FALSE;
}

// Address: 0x000361C0
// Status: matching
BOOL FileManager::getStage_MAYBE2(UINT stageId, UINT y, UINT z) { return FALSE; }

// Address: 0x000361D0
// Status: matching
void FileManager::freeStage_MAYBE2(UINT id) {
	for (StagePtrs * p = this->stages; p != NULL; p = p->next) if (p->stageId == id) {
		if (p->stageBin == NULL) return;
		p->stageBin->ReleaseGroup(1); return;
	}
}

// Address: 0x00036210
// Status: matching
// The custom-stage drive is used for major 4 and minor ids outside 0..5.
void FileManager::makeStagePath(char * dst, char * suffix) {
	UINT id = this->stageId;
	UINT major = (id >> 16) % 10;
	UINT minor = (id & 0xFFFF) % 10;
	if (major != 4 && minor < 6) wsprintf(dst, "D:\\Media\\Stage\\Stg%1d%1d_%s", major, minor, suffix);
	else wsprintf(dst, "A:\\Media\\Stage\\Custom\\Stg%1d%1d_%s", major, minor, suffix);
}

// Address: 0x00036280
// Status: matching
// Each successful operation falls through into the next read step in the same
// frame. The stage .bin stays resident; textures take ownership of t.bin.
BOOL FileManager::readStage_MAYBE1() {
	char path[260];
	switch (this->stgBinLoadState) {
	case 0:
		makeStagePath(path, ".bin");
		if (!BeginReadFromPath(path, &this->stagePtrs->stageBinFileBuf)) break;
		this->stgBinLoadState = 1;
	case 1:
		if (!CacheHeldFile()) break;
		this->stagePtrs->stageBin = new StageBin(this->stagePtrs->stageBinFileBuf);
		makeStagePath(path, ".see");                                                     // not of the original
		RenderSightOpen(this->stagePtrs->stageBin->GetVisuals(), path);
		this->stgBinLoadState = 2;
	case 2:
		makeStagePath(path, "t.bin");
		if (!BeginReadFromPath(path, &this->stageFileBuf)) break;
		this->stgBinLoadState = 3;
	case 3:
		if (!CacheHeldFile()) break;
		this->stagePtrs->stageBin->KeepTextureAnimations(this->stageFileBuf);
		this->stageFileBuf = NULL; this->stgBinLoadState = 4;
	case 4:
		makeStagePath(path, "t.dat");
		if (!BeginReadFromPath(path, &this->stageFileBuf)) break;
		this->stgBinLoadState = 5;
	case 5:
		if (!CacheHeldFile()) break;
		this->stagePtrs->stageBin->LoadExtraModels(this->stageFileBuf);
		VirtualFree(this->stageFileBuf, 0, 0x8000); this->stageFileBuf = NULL;
		this->stgBinLoadState = 6;
		this->stageNextModelSet = this->stagePtrs->stageBin->fileBuf->groupModelSets[0];
		this->stageModelSetEnd = this->stagePtrs->stageBin->fileBuf->groupModelSets[1];
	case 6:
		if (this->stageNextModelSet < this->stageModelSetEnd) {
			makeStagePath(path, ""); wsprintf(path, "%s%02d.dat", path, this->stageNextModelSet);
			if (!BeginReadFromPath(path, &this->stageFileBuf)) break;
			this->stgBinLoadState = 7;
		} else goto done;
	case 7:
		if (CacheHeldFile()) {
			this->stagePtrs->stageBin->LoadModelSet(this->stageNextModelSet, (UINT *)this->stageFileBuf);
			VirtualFree(this->stageFileBuf, 0, 0x8000); this->stageFileBuf = NULL;
			this->stageNextModelSet++; this->stgBinLoadState = 6;
		}
		break;
	case 8: return TRUE;
	}
	return FALSE;
done:
	this->stagePtrs->prevNext = this->stagePointerToLinkedList; *this->stagePointerToLinkedList = this->stagePtrs;
	this->stagePointerToLinkedList = &this->stagePtrs->next; this->stagePtrs->stageId = this->stageId;
	this->stagePtrs = NULL; this->stgBinLoadState = 8; return TRUE;
}

// Address: 0x000365C0
// Status: matching
// The parameter is compared as an integer key.
void FileManager::freeStage_MAYBE1(char * path) {
	for (StagePtrs * p = this->stages; p != NULL; p = p->next) {
		if (p->stageId != (UINT)path) continue;
		delete p->stageBin;
		if (p->stageBinFileBuf != NULL) VirtualFree(p->stageBinFileBuf, 0, 0x8000);
		*p->prevNext = p->next;
		if (p->next != NULL) p->next->prevNext = p->prevNext;
		else this->stagePointerToLinkedList = p->prevNext;
		operator delete(p); return;
	}
}

// Address: 0x00036640
// Status: matching
// Reads only the deferred groups of an existing stage.
BOOL FileManager::readStage_MAYBE2() {
	char path[260];
	switch (this->stgBinLoadState) {
	case 0:
		if (this->stageNextModelSet < this->stageModelSetEnd) {
			makeStagePath(path, ""); wsprintf(path, "%s%02d.dat", path, this->stageNextModelSet);
			if (!BeginReadFromPath(path, &this->stageFileBuf)) return FALSE;
			this->stgBinLoadState = 1;
		} else goto done;
	case 1:
		if (CacheHeldFile()) {
			this->stagePtrs->stageBin->LoadModelSet(this->stageNextModelSet, (UINT *)this->stageFileBuf);
			VirtualFree(this->stageFileBuf, 0, 0x8000); this->stageFileBuf = NULL;
			this->stageNextModelSet++; this->stgBinLoadState = 0;
		}
		break;
	case 2: return TRUE;
	}
	return FALSE;
done:
	this->stagePtrs = NULL; this->stgBinLoadState = 2; return TRUE;
}
