/* JSRF Decompilation: JSRF/Files/StageBin.cpp
StageBin, CStageRegions, CTalkRegistry, 0x0006A1B0-0x0006C6E0.
*/

#include <string.h>
#include "../Mission/RacePathManager.hpp"
#include "../../MUSASHI/MMatrix.hpp"
#include "../Stage/CStageRegions.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../../MUSASHI/Renderer.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "Records.hpp"

inline BOOL IsRegionVisible(CStageRegions * regions, int id) {
	if (id >= 0 && (regions->visible[id >> 5] & (1 << (id & 0x1F)))) {
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0006A1B0
// Status: matching
// Whether every model set of the group is loaded.
BOOL StageBin::IsGroupLoaded(int group) {
	for (UINT i = this->fileBuf->groupModelSets[group]; i < this->fileBuf->groupModelSets[group + 1]; i++) {
		if (this->modelSets[i].list == NULL) {
			return FALSE;
		}
	}
	return TRUE;
}

// Address: 0x0006A1F0
// Status: matching
// Releases the model sets of a group; a model is freed with its last set.
void StageBin::ReleaseGroup(int group) {
	for (UINT i = this->fileBuf->groupModelSets[group]; i < this->fileBuf->groupModelSets[group + 1]; i++) {
		if (this->modelSets[i].list != NULL) {
			for (UINT j = 0; j < this->modelSets[i].list->count; j++) {
				UINT model = this->modelSets[i].list->models[j];
				this->models[model].refs--;
				if (this->models[model].refs <= 0) {
					if (this->models[model].textures != NULL) {
						operator delete(this->models[model].textures);
					}
					this->models[model].textures = NULL;
					if (this->models[model].progress != NULL) {
						delete this->models[model].progress;
					}
					this->models[model].progress = NULL;
				}
			}
			operator delete(this->modelSets[i].list);
			this->modelSets[i].list = NULL;
		}
		if (this->modelSets[i].handle != 0) {
			g_textureSlots.ReleaseTextureList(this->modelSets[i].handle);
			this->modelSets[i].handle = 0;
		}
	}
}

// Address: 0x0006A300
// Status: matching
// Keeps the per-stage texture animation chunks (five per group).
void StageBin::KeepTextureAnimations(void * stageTBinBuf) {
	this->stageTBinBuf = stageTBinBuf;
	BinChunk * file = (BinChunk *)stageTBinBuf;
	BinEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		if (entry->size != 0) {
			BinChunk * chunk = (BinChunk *)((BYTE *)file + entry->offset);
			BinEntry * sub = &chunk->first;
			for (UINT k = 0; k < chunk->count; k++) {
				if (k >= 5) {
					break;
				}
				if (sub->size != 0) {
					BYTE * data = (BYTE *)chunk + sub->offset;
					RelocateEntries(data);
					this->textureAnims[i][k] = (short *)data;
				}
				sub = (BinEntry *)((BYTE *)chunk + sub->next);
			}
		}
		entry = (BinEntry *)((BYTE *)file + entry->next);
	}
}

// Address: 0x0006A3C0
// Status: matching
// Chunks 21 and 20 name the argument of ParseTexture in a local (data); written
// inline, VC7 computes it in ecx/edx instead of eax.
// Loads the stage's extra models: chunks 0-19 in pairs (textures, then the
// models drawn with them), chunks 20-22 textures for g_textureSlots.
void StageBin::LoadExtraModels(void * stageTBinBuf) {
	BinChunk * file = (BinChunk *)stageTBinBuf;
	BinEntry * entry = &file->first;
	UINT k;
	for (UINT i = 0; i < file->count; i++) {
		if (i < 20) {
			UINT n = i >> 1;
			if (i & 1) {
				if (entry->size != 0) {
					BinChunk * chunk = (BinChunk *)((BYTE *)file + entry->offset);
					BinEntry * sub = &chunk->first;
					for (k = 0; k < chunk->count; k++) {
						if (k >= 5) {
							break;
						}
						if (sub->size != 0) {
							BYTE * data = (BYTE *)chunk + sub->offset;
							RelocateModels(data, data + 0x10);
							this->progresses[n][k] = new Progress;
							this->progresses[n][k]->flags &= ~2;
							this->progresses[n][k]->flags &= ~8;
							this->progresses[n][k]->flags |= 8;
							this->progresses[n][k]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)(data + 0x10));
							this->progresses[n][k]->partTextures = (UINT *)this->textures[n][k];
							this->progresses[n][k]->drawMode = 0;
						}
						sub = (BinEntry *)((BYTE *)chunk + sub->next);
					}
				}
			} else if (entry->size != 0) {
				BinChunk * chunk = (BinChunk *)((BYTE *)file + entry->offset);
				BinEntry * sub = &chunk->first;
				for (k = 0; k < chunk->count; k++) {
					if (k >= 5) {
						break;
					}
					if (sub->size != 0) {
						void * texture = operator new(sub->size);
						this->textures[n][k] = texture;
						memcpy(texture, (BYTE *)chunk + sub->offset, sub->size);
					}
					sub = (BinEntry *)((BYTE *)chunk + sub->next);
				}
			}
		} else {
			switch (i) {
			case 22:
				if (entry->size != 0) {
					BinChunk * chunk = (BinChunk *)((BYTE *)file + entry->offset);
					BinEntry * sub = &chunk->first;
					for (k = 0; k < chunk->count; k++) {
						if (k >= 10) {
							break;
						}
						if (sub->size != 0) {
							this->key101Handles[k] = g_textureSlots.ParseTexture((BYTE *)chunk + sub->offset);
						}
						sub = (BinEntry *)((BYTE *)chunk + sub->next);
					}
				}
				break;
			case 21:
				if (entry->size != 0) {
					BinChunk * chunk = (BinChunk *)((BYTE *)file + entry->offset);
					BinEntry * sub = &chunk->first;
					for (k = 0; k < chunk->count; k++) {
						if (k >= 10) {
							break;
						}
						if (sub->size != 0) {
							BYTE * data = (BYTE *)chunk + sub->offset;
							this->key100Handles[k] = g_textureSlots.ParseTexture(data);
						}
						sub = (BinEntry *)((BYTE *)chunk + sub->next);
					}
				}
				break;
			case 20:
				if (entry->size != 0) {
					BinChunk * chunk = (BinChunk *)((BYTE *)file + entry->offset);
					BinEntry * sub = &chunk->first;
					for (k = 0; k < chunk->count; k++) {
						if (k >= 5) {
							break;
						}
						if (sub->size != 0) {
							BYTE * data = (BYTE *)chunk + sub->offset;
							this->extraTextures[this->extraTextureCount] = g_textureSlots.ParseTexture(data);
							this->extraTextureCount++;
						}
						sub = (BinEntry *)((BYTE *)chunk + sub->next);
					}
				}
				break;
			}
		}
		entry = (BinEntry *)((BYTE *)file + entry->next);
	}
}

// Address: 0x0006A710
// Status: matching
void StageBin::SetAnimGroup(int group) {
	this->animGroup = group;
}

// Address: 0x0006A720
// Status: matching
StageVisuals * StageBin::GetVisuals() {
	return this->fileVisuals;
}

// Address: 0x0006A730
// Status: matching
void StageBin::SetExtraTextures() {
	for (UINT i = 0; i < 10; i++) {
		g_textureSlots.SetKey100Handle(i, this->key100Handles[i]);
		g_textureSlots.SetKey101Handle(i, this->key101Handles[i]);
	}
}

// Address: 0x0006A770
// Status: matching
void StageBin::AddTextureAnimations() {
	for (UINT k = 0; k < 5; k++) {
		if (this->textureAnims[this->animGroup][k] != NULL) {
			addModOrClamp((Motion *)this->textureAnims[this->animGroup][k], &this->animFrames[this->animGroup][k], g_textureAnimIncrements[k], FALSE);
		}
	}
}

// Address: 0x0006A7C0
// Status: matching
// Draws the sorted objects (type 1) in order.
void StageBin::DrawSorted() {
	StageDraw * draw = this->drawList;
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_specularEnable != TRUE) {
		g_specularEnable = TRUE;
		g_pMGameGLInterface->setSpecularEnable(TRUE);
	}
	for (; draw != NULL; draw = draw->next) {
		PushMatrix();
		MultiMatrix(draw->object->matrix);
		if (this->models[draw->object->model].progress != NULL) {
			if (g_lighting != this->models[draw->object->model].lighting) {
				g_lighting = this->models[draw->object->model].lighting;
				g_pMGameGLInterface->setLighting(this->models[draw->object->model].lighting);
			}
			this->models[draw->object->model].progress->stage1AlphaOffset = draw->object->modelValue_MAYBE;
			this->models[draw->object->model].progress->Draw(0, 0);
		}
		PopMatrix();
	}
	if (g_specularEnable != FALSE) {
		g_specularEnable = FALSE;
		g_pMGameGLInterface->setSpecularEnable(FALSE);
	}
}

// Address: 0x0006A8D0
// Status: matching
// One pass of a radix sort of the draw list on a byte of the key.
void StageBin::RadixPass(UINT shift) {
	int i;
	for (i = 0; i < 256; i++) {
		this->buckets[i] = NULL;
		this->bucketTails[i] = &this->buckets[i];
	}
	StageDraw * draw = this->drawList;
	while (draw != NULL) {
		UINT b = (draw->key >> shift) & 0xFF;
		*this->bucketTails[b] = draw;
		StageDraw * next = draw->next;
		draw->next = NULL;
		this->bucketTails[b] = &draw->next;
		draw = next;
	}
	this->drawList = NULL;
	this->drawTail = &this->drawList;
	for (i = 255; i >= 0; i--) {
		if (this->buckets[i] != NULL) {
			*this->drawTail = this->buckets[i];
			this->drawTail = this->bucketTails[i];
		}
	}
}

// Address: 0x0006A960
// Status: matching
void CStageRegions::setFirstMember(StageVisuals * visuals) {
	this->visuals = visuals;
}

// Address: 0x0006A970
// Status: matching
// Finds the region of position and marks the regions visible from it.
void CStageRegions::UpdateVisibleRegions(D3DVECTOR * position) {
	for (int b = 0; b < 8; b++) {
		this->visible[b] = 0;
	}
	RenderSightFrom(this->visuals, &position->x);   // not of the original
	if (this->visuals == NULL) {
		return;
	}
	for (UINT i = 0; i < this->visuals->count; i++) {
		if (someVecsDirectionCheck(position, ((StageVisual *)this->visuals->regions.p)[i].bounds)) {
			UINT j;
			for (j = 0; j < ((StageVisual *)this->visuals->regions.p)[i].subCount; j++) {
				if (someVecsDirectionCheck(position, ((StageSubRegion *)((StageVisual *)this->visuals->regions.p)[i].subs.p)[j].bounds)) {
					break;
				}
			}
			if (j < ((StageVisual *)this->visuals->regions.p)[i].subCount) {
				for (UINT k = 0; k < ((StageVisual *)this->visuals->regions.p)[i].visibleCount; k++) {
					UINT id = ((UINT *)((StageVisual *)this->visuals->regions.p)[i].visible.p)[k];
					this->visible[id >> 5] |= 1 << (id & 0x1F);
				}
				return;
			}
		}
	}
}

#define REGIONS(visuals) ((StageVisual *)(visuals)->regions.p)
// Turns an offset from base into a pointer
#define RELOCATE(field, base) ((field)->p = (BYTE *)(base) + (field)->o)

// Address: 0x0006AAA0
// Status: matching
// The region containing position, trying hint first; -1 if none.
int CStageRegions::FindRegion(D3DVECTOR * position, int hint) {
	if (this->visuals != NULL) {
		UINT j;
		if (hint >= 0 && hint < (int)this->visuals->count &&
		    someVecsDirectionCheck(position, REGIONS(this->visuals)[hint].bounds)) {
			for (j = 0; j < REGIONS(this->visuals)[hint].subCount; j++) {
				if (someVecsDirectionCheck(position, ((StageSubRegion *)REGIONS(this->visuals)[hint].subs.p)[j].bounds)) {
					break;
				}
			}
			if (j < REGIONS(this->visuals)[hint].subCount) {
				return hint;
			}
		}
		for (UINT i = 0; i < this->visuals->count; i++) {
			if (someVecsDirectionCheck(position, REGIONS(this->visuals)[i].bounds)) {
				for (j = 0; j < REGIONS(this->visuals)[i].subCount; j++) {
					if (someVecsDirectionCheck(position, ((StageSubRegion *)REGIONS(this->visuals)[i].subs.p)[j].bounds)) {
						break;
					}
				}
				if (j < REGIONS(this->visuals)[i].subCount) {
					return i;
				}
			}
		}
	}
	return -1;
}

// Region bit test of IsRegionMarked, also expanded in the StageBin draw code

// Address: 0x0006AC10
// Status: matching
int CStageRegions::IsRegionMarked(int region) {
	return IsRegionVisible(this, region);
}

// Address: 0x0006AC40
// Status: matching
// The value of the region at position, from its light zones.
float CStageRegions::GetRegionValue(D3DVECTOR * position, int hint) {
	int region = FindRegion(position, hint);
	if (region < 0) {
		return 0.0f;
	}
	float value = REGIONS(this->visuals)[region].value;
	for (UINT i = 0; i < REGIONS(this->visuals)[region].lightZoneCount; i++) {
		LightZone * zone = &((LightZone *)REGIONS(this->visuals)[region].lightZones.p)[i];
		float d = vDist(position, (D3DVECTOR *)zone);
		if (d < zone->inner) {
			value = zone->value;
			break;
		}
		if (d < zone->outer) {
			value = (zone->value2 - zone->value) * ((d - zone->inner) * zone->scale) + zone->value;
			break;
		}
	}
	return value;
}

// Address: 0x0006AD20
// Status: matching
// A colour from four floats (clamped to 0..1), the first in the top byte.
D3DCOLOR CStageRegions::PackColour(float * colour) {
	float c0 = colour[0];
	c0 = fmin(c0, 1.0f);
	c0 = fmax(c0, 0.0f);
	float c1 = colour[1];
	c1 = fmin(c1, 1.0f);
	c1 = fmax(c1, 0.0f);
	float c2 = colour[2];
	c2 = fmin(c2, 1.0f);
	c2 = fmax(c2, 0.0f);
	float c3 = colour[3];
	c3 = fmin(c3, 1.0f);
	c3 = fmax(c3, 0.0f);
	return ((((rint(c0 * 255.0f) << 8) | rint(c1 * 255.0f)) << 8 | rint(c2 * 255.0f)) << 8) | rint(c3 * 255.0f);
}

// Address: 0x0018AF10
// Status: matching
// Symbol: _$E1
// Address: 0x0018CAC0
// Status: matching
// Symbol: _$E2
// Statically initialized in the original (vtable in .data); its destructor
// is registered by initUnknownStatic22 (0x0018AF10).
CStageRegions g_stageRegions;

// Address: 0x0006BB80
// Status: matching
// CStageRegions::`scalar_deleting_destructor', generated here with the
// empty destructor inlined.
// Layout: stand-in (the empty destructor defined inline outside the class at this point, for where the scalar deleting destructor is emitted)
inline CStageRegions::~CStageRegions() {
}

// Address: 0x0006BBA0
// Status: matching
// Quality: stand-in (a direction copied as a D3DVECTOR4 through casts)
// The light settings at position: from its region, blended by the region's
// zones, or g_defaultLightSettings outside every region.
void CStageRegions::GetLightSettings(D3DVECTOR * position, LightSettings * out) {
	int region = FindRegion(position, -1);
	if (region < 0) {
		*out = g_defaultLightSettings;
		return;
	}
	UINT i;
	float colour[4];
	out->specular1_MAYBE = REGIONS(this->visuals)[region].specular1_MAYBE;
	out->specular2_MAYBE = REGIONS(this->visuals)[region].specular2_MAYBE;
	colour[0] = ((REGIONS(this->visuals)[region].colour >> 24) & 0xFF) * (1.0f / 255.0f);
	colour[1] = ((REGIONS(this->visuals)[region].colour >> 16) & 0xFF) * (1.0f / 255.0f);
	colour[2] = ((REGIONS(this->visuals)[region].colour >> 8) & 0xFF) * (1.0f / 255.0f);
	colour[3] = (REGIONS(this->visuals)[region].colour & 0xFF) * (1.0f / 255.0f);
	for (i = 0; i < REGIONS(this->visuals)[region].colourZoneCount; i++) {
		ColourZone * zone = &((ColourZone *)REGIONS(this->visuals)[region].colourZones.p)[i];
		float d = vDist(position, (D3DVECTOR *)zone);
		if (d < zone->inner) {
			colour[0] = zone->inside[0];
			colour[1] = zone->inside[1];
			colour[2] = zone->inside[2];
			colour[3] = zone->inside[3];
			break;
		}
		if (d < zone->outer) {
			float t = (d - zone->inner) / (zone->outer - zone->inner);
			colour[0] = (zone->outside[0] - zone->inside[0]) * t + zone->inside[0];
			colour[1] = (zone->outside[1] - zone->inside[1]) * t + zone->inside[1];
			colour[2] = (zone->outside[2] - zone->inside[2]) * t + zone->inside[2];
			colour[3] = (zone->outside[3] - zone->inside[3]) * t + zone->inside[3];
			break;
		}
	}
	out->diffuseVertexData1 = PackColour(colour);
	colour[0] = ((REGIONS(this->visuals)[region].colour2 >> 24) & 0xFF) * (1.0f / 255.0f);
	colour[1] = ((REGIONS(this->visuals)[region].colour2 >> 16) & 0xFF) * (1.0f / 255.0f);
	colour[2] = ((REGIONS(this->visuals)[region].colour2 >> 8) & 0xFF) * (1.0f / 255.0f);
	colour[3] = (REGIONS(this->visuals)[region].colour2 & 0xFF) * (1.0f / 255.0f);
	for (i = 0; i < REGIONS(this->visuals)[region].colourZoneCount2; i++) {
		ColourZone * zone = &((ColourZone *)REGIONS(this->visuals)[region].colourZones2.p)[i];
		float d = vDist(position, (D3DVECTOR *)zone);
		if (d < zone->inner) {
			colour[0] = zone->inside[0];
			colour[1] = zone->inside[1];
			colour[2] = zone->inside[2];
			colour[3] = zone->inside[3];
			break;
		}
		if (d < zone->outer) {
			float t = (d - zone->inner) / (zone->outer - zone->inner);
			colour[0] = (zone->outside[0] - zone->inside[0]) * t + zone->inside[0];
			colour[1] = (zone->outside[1] - zone->inside[1]) * t + zone->inside[1];
			colour[2] = (zone->outside[2] - zone->inside[2]) * t + zone->inside[2];
			colour[3] = (zone->outside[3] - zone->inside[3]) * t + zone->inside[3];
			break;
		}
	}
	out->diffuseVertexData2 = PackColour(colour);
	out->lightDirection2.x = REGIONS(this->visuals)[region].direction.x;
	out->lightDirection2.y = REGIONS(this->visuals)[region].direction.y;
	out->lightDirection2.z = REGIONS(this->visuals)[region].direction.z;
	for (i = 0; i < REGIONS(this->visuals)[region].directionZoneCount; i++) {
		DirectionZone * zone = &((DirectionZone *)REGIONS(this->visuals)[region].directionZones.p)[i];
		float d = vDist(position, (D3DVECTOR *)zone);
		if (d < zone->inner) {
			out->lightDirection2.x = zone->inside.x;
			out->lightDirection2.y = zone->inside.y;
			out->lightDirection2.z = zone->inside.z;
			break;
		}
		if (d < zone->outer) {
			float t = (d - zone->inner) / (zone->outer - zone->inner);
			out->lightDirection2.x = (zone->outside.x - zone->inside.x) * t + zone->inside.x;
			out->lightDirection2.y = (zone->outside.y - zone->inside.y) * t + zone->inside.y;
			out->lightDirection2.z = (zone->outside.z - zone->inside.z) * t + zone->inside.z;
			break;
		}
	}
	TransformNormal(&out->lightDirection2.x, &out->lightDirection2.x);
	out->lightDirection1.x = REGIONS(this->visuals)[region].direction2.x;
	out->lightDirection1.y = REGIONS(this->visuals)[region].direction2.y;
	out->lightDirection1.z = REGIONS(this->visuals)[region].direction2.z;
	out->regionValue_MAYBE = REGIONS(this->visuals)[region].value;
	float light[3];
	float ambient[3];
	light[0] = ((REGIONS(this->visuals)[region].lightColour >> 16) & 0xFF) * (1.0f / 255.0f);
	light[1] = ((REGIONS(this->visuals)[region].lightColour >> 8) & 0xFF) * (1.0f / 255.0f);
	light[2] = (REGIONS(this->visuals)[region].lightColour & 0xFF) * (1.0f / 255.0f);
	ambient[0] = ((REGIONS(this->visuals)[region].ambient >> 16) & 0xFF) * (1.0f / 255.0f);
	ambient[1] = ((REGIONS(this->visuals)[region].ambient >> 8) & 0xFF) * (1.0f / 255.0f);
	ambient[2] = (REGIONS(this->visuals)[region].ambient & 0xFF) * (1.0f / 255.0f);
	for (i = 0; i < REGIONS(this->visuals)[region].lightZoneCount; i++) {
		LightZone * zone = &((LightZone *)REGIONS(this->visuals)[region].lightZones.p)[i];
		float d = vDist(position, (D3DVECTOR *)zone);
		if (d < zone->inner) {
			out->lightDirection1.x = zone->direction.x;
			out->lightDirection1.y = zone->direction.y;
			out->lightDirection1.z = zone->direction.z;
			out->regionValue_MAYBE = zone->value;
			light[0] = zone->colour[0];
			light[1] = zone->colour[1];
			light[2] = zone->colour[2];
			ambient[0] = zone->ambient[0];
			ambient[1] = zone->ambient[1];
			ambient[2] = zone->ambient[2];
			break;
		}
		if (d < zone->outer) {
			float t = (d - zone->inner) / (zone->outer - zone->inner);
			out->lightDirection1.x = (zone->direction2.x - zone->direction.x) * t + zone->direction.x;
			out->lightDirection1.y = (zone->direction2.y - zone->direction.y) * t + zone->direction.y;
			out->lightDirection1.z = (zone->direction2.z - zone->direction.z) * t + zone->direction.z;
			vNormalized(&out->lightDirection1, &out->lightDirection1);
			out->regionValue_MAYBE = (zone->value2 - zone->value) * t + zone->value;
			light[0] = (zone->colour2[0] - zone->colour[0]) * t + zone->colour[0];
			light[1] = (zone->colour2[1] - zone->colour[1]) * t + zone->colour[1];
			light[2] = (zone->colour2[2] - zone->colour[2]) * t + zone->colour[2];
			ambient[0] = (zone->ambient2[0] - zone->ambient[0]) * t + zone->ambient[0];
			ambient[1] = (zone->ambient2[1] - zone->ambient[1]) * t + zone->ambient[1];
			ambient[2] = (zone->ambient2[2] - zone->ambient[2]) * t + zone->ambient[2];
			break;
		}
	}
	*(D3DVECTOR4 *)&out->rotationDirection = *(D3DVECTOR4 *)&out->lightDirection1;
	TransformNormal(&out->lightDirection1.x, &out->lightDirection1.x);
	out->lightColour = PackRgb(light);
	out->ambient = PackRgb(ambient);
	out->fogEnable = REGIONS(this->visuals)[region].fogEnable;
	out->fog[0] = REGIONS(this->visuals)[region].fog[0];
	out->fog[1] = REGIONS(this->visuals)[region].fog[1];
	out->fog[2] = REGIONS(this->visuals)[region].fog[2];
	out->fogDensity = REGIONS(this->visuals)[region].fogDensity;
	g_pMGameGLInterface->SetFogColour(out->fog[0]);
	g_pMGameGLInterface->SetFogTable(out->fog[1], out->fog[2], out->fogDensity);
	out->key100Index = REGIONS(this->visuals)[region].key100Index;
	out->key101Index = REGIONS(this->visuals)[region].key101Index;
	out->missionValue_MAYBE = REGIONS(this->visuals)[region].missionValue_MAYBE;
}

// Address: 0x0006AE30
// Status: matching
// A colour from three floats (clamped to 0..1).
D3DCOLOR CStageRegions::PackRgb(float * colour) {
	float c0 = colour[0];
	c0 = fmin(c0, 1.0f);
	c0 = fmax(c0, 0.0f);
	float c1 = colour[1];
	c1 = fmin(c1, 1.0f);
	c1 = fmax(c1, 0.0f);
	float c2 = colour[2];
	c2 = fmin(c2, 1.0f);
	c2 = fmax(c2, 0.0f);
	return (((rint(c0 * 255.0f) << 8) | rint(c1 * 255.0f)) << 8) | rint(c2 * 255.0f);
}

// Address: 0x0006AF00
// Status: matching
// The rail entries are indexed in place (a pointer local loads the offset
// before forming the entry address).
// Relocates the offsets of the stage file and allocates the model tables.
StageBin::StageBin(void * stgBinBuf) {
	UINT i;
	this->collisions = NULL;
	this->fileRails = NULL;
	this->fileVisuals = NULL;
	this->draws = NULL;
	this->fileBuf = (StageBinFile *)stgBinBuf;
	this->collisions = (StageCollisions *)((BYTE *)stgBinBuf + this->fileBuf->collisions);
	if (this->collisions->sets.o != 0) {
		this->collisions->sets.o += (UINT)this->collisions;
		for (i = 0; i < this->collisions->count; i++) {
			UINT groups = ((CollisionSet *)this->collisions->sets.p)[i].groups.o;
			if (groups != 0) {
				((CollisionSet *)this->collisions->sets.p)[i].groups.p = (BYTE *)this->collisions + groups;
				for (UINT j = 0; j < ((CollisionSet *)this->collisions->sets.p)[i].groupCount; j++) {
					UINT offset = ((CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p)[j].vertices.o;
					if (offset != 0) {
						CollisionGroup * groupList = (CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p;
						groupList[j].vertices.p = (BYTE *)this->collisions + offset;
					}
					offset = ((CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p)[j].edges.o;
					if (offset != 0) {
						((CollisionGroup *)((CollisionSet *)this->collisions->sets.p)[i].groups.p)[j].edges.p = (BYTE *)this->collisions + offset;
					}
				}
			}
		}
	}
	this->fileRails = (StageRails *)((BYTE *)stgBinBuf + this->fileBuf->rails);
	this->fileRails->lists.o += (UINT)this->fileRails;
	for (i = 0; i < 0x400; i++) {
		UINT offset = ((RailList *)this->fileRails->lists.p)[i].items.o;
		if (offset != 0) {
			((RailList *)this->fileRails->lists.p)[i].items.p = (BYTE *)this->fileRails + offset;
			OffPtr * items = (OffPtr *)((RailList *)this->fileRails->lists.p)[i].items.p;
			for (UINT j = 0; j < ((RailList *)this->fileRails->lists.p)[i].count; j++) {
				items[j].o += (UINT)this->fileRails;
				OffPtr * item = (OffPtr *)items[j].p;
				if (item->o < this->fileBuf->railOffsetLimit) {
					RELOCATE(item, this->fileRails);
				}
			}
		}
	}
	this->fileVisuals = (StageVisuals *)((BYTE *)stgBinBuf + this->fileBuf->visuals);
	this->fileVisuals->groups.o += (UINT)this->fileVisuals;
	this->fileVisuals->regions.o += (UINT)this->fileVisuals;
	for (i = 0; i < this->fileVisuals->count; i++) {
		((StageObjectGroup *)this->fileVisuals->groups.p)[i].objects.o += (UINT)this->fileVisuals;
		REGIONS(this->fileVisuals)[i].subs.o += (UINT)this->fileVisuals;
		REGIONS(this->fileVisuals)[i].visible.o += (UINT)this->fileVisuals;
		REGIONS(this->fileVisuals)[i].directionZones.o += (UINT)this->fileVisuals;
		REGIONS(this->fileVisuals)[i].colourZones.o += (UINT)this->fileVisuals;
		REGIONS(this->fileVisuals)[i].colourZones2.o += (UINT)this->fileVisuals;
		REGIONS(this->fileVisuals)[i].lightZones.o += (UINT)this->fileVisuals;
	}
	this->modelCnt = this->fileBuf->modelCount;
	this->models = (StageModel *)operator new(this->modelCnt * sizeof(StageModel));
	for (i = 0; i < this->modelCnt; i++) {
		this->models[i].progress = NULL;
		this->models[i].lighting = FALSE;
		this->models[i].refs = 0;
	}
	this->modelSets = (StageModelSet *)operator new(this->fileBuf->groupModelSets[2] * sizeof(StageModelSet));
	for (i = 0; i < this->fileBuf->groupModelSets[2]; i++) {
		this->modelSets[i].list = NULL;
		this->modelSets[i].handle = 0;
	}
	UINT objects = 0;
	for (i = 0; i < this->fileVisuals->count; i++) {
		objects += ((StageObjectGroup *)this->fileVisuals->groups.p)[i].count;
	}
	this->draws = (StageDraw *)VirtualAlloc(NULL, objects * sizeof(StageDraw), 0x3000, 4);
	this->stageTBinBuf = NULL;
	for (i = 0; i < 10; i++) {
		for (UINT k = 0; k < 5; k++) {
			this->progresses[i][k] = NULL;
			this->textures[i][k] = NULL;
			this->textureAnims[i][k] = NULL;
			this->animFrames[i][k] = 0.0f;
		}
	}
	for (i = 0; i < 10; i++) {
		this->key100Handles[i] = 0;
		this->key101Handles[i] = 0;
	}
	this->extraTextureCount = 0;
	this->animGroup = 0;
}

// Address: 0x0006C340
// Status: matching
// StageBin::`scalar_deleting_destructor', generated here.

// Address: 0x0020C638
float g_textureAnimIncrements[5] = { 0.005f, 0.05f, 0.1f, 0.25f, 0.5f };

// Address: 0x0020C650
LightSettings g_defaultLightSettings = { 0, 0xffffff, 0, 0, { 0.0f, -1.0f, 0.0f }, 0, { 0.0f, -1.0f, 0.0f }, 0, { 0.0f, -1.0f, 0.0f }, 0, 0x80000000, 0, 0x80000000, 0, 0, { 0, 0, 0 }, 0.0f, 0, 0, 0 };

extern DWORD g_keyIds_MAYBE[26];

// Address: 0x0006B270
// Status: matching
StageBin::~StageBin() {
	UINT i;
	RenderSightClose(this->fileVisuals);   // not of the original
	if (this->draws != NULL) {
		VirtualFree(this->draws, 0, 0x8000);
	}
	for (i = 0; i < 10; i++) {
		for (UINT k = 0; k < 5; k++) {
			if (this->textures[i][k] != NULL) {
				operator delete(this->textures[i][k]);
			}
			if (this->progresses[i][k] != NULL) {
				delete this->progresses[i][k];
			}
		}
	}
	if (this->stageTBinBuf != NULL) {
		VirtualFree(this->stageTBinBuf, 0, 0x8000);
	}
	for (i = 0; i < this->extraTextureCount; i++) {
		g_textureSlots.ReleaseTexture(this->extraTextures[i]);
	}
	for (i = 0; i < 10; i++) {
		if (this->key100Handles[i] != 0) {
			g_textureSlots.ReleaseTexture(this->key100Handles[i]);
		}
		if (this->key101Handles[i] != 0) {
			g_textureSlots.ReleaseTexture(this->key101Handles[i]);
		}
	}
	for (i = 0; i < 31; i++) {
		ReleaseGroup(i);
	}
	if (this->models != NULL) {
		operator delete(this->models);
	}
	if (this->modelSets != NULL) {
		operator delete(this->modelSets);
	}
}

// Address: 0x0006B390
// Status: matching
// The test of mode is kept with the same Create call in both arms: VC7 merges
// identical arms and drops the test otherwise.
// Loads model set modelSet from its records: each creates (or adds a
// reference to) a model; the set keeps the list of its models.
void StageBin::LoadModelSet(UINT modelSet, UINT * records) {
	BYTE * next = (BYTE *)records;
	UINT * ids = (UINT *)operator new(this->modelCnt * sizeof(UINT));
	UINT count = 0;
	UINT kind;
	while ((kind = ReadWord(next)) != 0) {
		UINT size = ReadWord(next + 8) + ReadWord(next + 16) * 4 + 0x14;
		UINT * record = (UINT *)AlignRecord(next, size);
		UINT model = record[1];
		UINT textureCount = record[4];
		UINT mode = record[3];
		if (this->models[model].progress != NULL) {
			this->models[model].refs++;
		} else {
			this->models[model].kind = kind;
			this->models[model].textures = operator new(textureCount * 4 + 4);
			memcpy(this->models[model].textures, &record[4], record[4] * 4 + 4);
			UINT * header = &record[textureCount + 5];
			ProgressNode * node = (ProgressNode *)&record[textureCount + 9];
			RelocateModels(header, node);
			if (node->textures != NULL) {
				node->textures->ambient = 0xFFFFFF;
				node->textures->emissive = 0;
			}
			if (kind > 0 && kind <= 4) {
				this->models[model].progress = new Progress;
				if (kind == 3 || kind == 4) {
					this->models[model].progress->flags &= ~0x20;
					this->models[model].progress->flags |= 0x20;
				}
				RenderSightModel(this->fileVisuals, model);   // not of the original
				if (mode != 0) {
					this->models[model].progress->Create(g_pMGameGLInterface, g_drawFactory, node);
				} else {
					this->models[model].progress->Create(g_pMGameGLInterface, g_drawFactory, node);
				}
				RenderSightModel(NULL, 0);
				this->models[model].progress->partTextures = (UINT *)this->models[model].textures;
				if (kind == 2 || kind == 4) {
					this->models[model].progress->drawMode = 2;
					this->models[model].progress->stage1Key = 0x101;
				} else {
					if (node->textures != NULL && node->textures->specular != 0 &&
					    node->textures->specular != 0xFFFFFF && node->textures->specular != 0xFF0000) {
						this->models[model].progress->drawMode = 2;
					} else {
						this->models[model].progress->drawMode = 6;
					}
					switch (mode) {
					case 2:
						this->models[model].progress->stage1Key = 0xFFFFFFFF;
						break;
					case 0:
						this->models[model].progress->drawMode = 2;
						this->models[model].lighting = TRUE;
						this->models[model].progress->stage1Key = 0x101;
						this->models[model].progress->flags &= ~1;
						this->models[model].progress->flags |= 1;
						break;
					case 1:
						this->models[model].progress->stage1Key = 0x101;
						break;
					}
				}
				this->models[model].refs = 1;
			}
		}
		next += size;
		ids[count] = model;
		count++;
	}
	this->modelSets[modelSet].list = (StageModelList *)operator new(count * 4 + 4);
	this->modelSets[modelSet].list->count = count;
	memcpy(this->modelSets[modelSet].list->models, ids, count * 4);
	if (ids != NULL) {
		operator delete(ids);
	}
	this->modelSets[modelSet].handle = g_textureSlots.ParseTextureList(next + 4);
}

// Address: 0x0006B6A0
// Status: matching
// Draws the extra models of the current set, then the static objects
// (type 0) of the visible regions.
void StageBin::DrawStatic() {
	BOOL fog = g_fogEnable;
	if (g_alphaBlendEnabled != TRUE) {
		g_alphaBlendEnabled = TRUE;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	if (g_fogEnable != FALSE) {
		g_fogEnable = FALSE;
		g_pMGameGLInterface->setFogEnable(FALSE);
	}
	PushMatrix();
	float matrix[16];
	StoreMatrix(matrix);
	matrix[12] = 0.0f;
	matrix[13] = 0.0f;
	matrix[14] = 0.0f;
	LoadMatrix(matrix);
	UINT k;
	for (k = 0; k < 5; k++) {
		if (this->progresses[this->animGroup][k] != NULL) {
			this->progresses[this->animGroup][k]->Draw((Motion *)this->textureAnims[this->animGroup][k], this->animFrames[this->animGroup][k]);
		}
	}
	PopMatrix();
	if (g_fogEnable != fog) {
		g_fogEnable = fog;
		g_pMGameGLInterface->setFogEnable(fog);
	}
	if (g_alphaBlendEnabled != FALSE) {
		g_alphaBlendEnabled = FALSE;
		g_pMGameGLInterface->setAlphaBlendEnabled(FALSE);
	}
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_specularEnable != TRUE) {
		g_specularEnable = TRUE;
		g_pMGameGLInterface->setSpecularEnable(TRUE);
	}
	for (UINT i = 0; i < this->fileVisuals->count; i++) {
		if (IsRegionVisible(&g_stageRegions, i)) {
			for (k = 0; k < ((StageObjectGroup *)this->fileVisuals->groups.p)[i].count; k++) {
				StageObject * object = &((StageObject *)((StageObjectGroup *)this->fileVisuals->groups.p)[i].objects.p)[k];
				if (object->type == 0) {
					PushMatrix();
					if (this->models[object->model].progress != NULL) {
						if (g_lighting != this->models[object->model].lighting) {
							g_lighting = this->models[object->model].lighting;
							g_pMGameGLInterface->setLighting(this->models[object->model].lighting);
						}
						this->models[object->model].progress->Draw(0, 0);
					}
					PopMatrix();
				}
			}
		}
	}
	if (g_specularEnable != FALSE) {
		g_specularEnable = FALSE;
		g_pMGameGLInterface->setSpecularEnable(FALSE);
	}
}

// Address: 0x0006B8F0
// Status: matching
// Draws the transparent objects (type 3) of the visible regions.
void StageBin::DrawTransparent() {
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	if (g_alphaBlendEnabled != TRUE) {
		g_alphaBlendEnabled = TRUE;
		g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
	}
	if (g_specularEnable != TRUE) {
		g_specularEnable = TRUE;
		g_pMGameGLInterface->setSpecularEnable(TRUE);
	}
	for (UINT i = 0; i < this->fileVisuals->count; i++) {
		if (IsRegionVisible(&g_stageRegions, i)) {
			for (UINT k = 0; k < ((StageObjectGroup *)this->fileVisuals->groups.p)[i].count; k++) {
				StageObject * object = &((StageObject *)((StageObjectGroup *)this->fileVisuals->groups.p)[i].objects.p)[k];
				if (object->type == 3) {
					PushMatrix();
					if (this->models[object->model].progress != NULL) {
						if (g_lighting != this->models[object->model].lighting) {
							g_lighting = this->models[object->model].lighting;
							g_pMGameGLInterface->setLighting(this->models[object->model].lighting);
						}
						this->models[object->model].progress->Draw(0, 0);
					}
					PopMatrix();
				}
			}
		}
	}
	if (g_specularEnable != FALSE) {
		g_specularEnable = FALSE;
		g_pMGameGLInterface->setSpecularEnable(FALSE);
	}
}

// Address: 0x0006BA80
// Status: matching
// Draws the objects with their own matrix (type 2) of the visible regions.
void StageBin::DrawOwnMatrix() {
	if (g_texIndexPerStage[0] != -1) {
		g_texIndexPerStage[0] = -1;
		g_pMGameGLInterface->setTextureByIndex(0, -1);
	}
	if (g_lighting != FALSE) {
		g_lighting = FALSE;
		g_pMGameGLInterface->setLighting(FALSE);
	}
	for (UINT i = 0; i < this->fileVisuals->count; i++) {
		if (IsRegionVisible(&g_stageRegions, i)) {
			for (UINT k = 0; k < ((StageObjectGroup *)this->fileVisuals->groups.p)[i].count; k++) {
				StageObject * object = &((StageObject *)((StageObjectGroup *)this->fileVisuals->groups.p)[i].objects.p)[k];
				if (object->type == 2) {
					PushMatrix();
					MultiMatrix(object->matrix);
					if (this->models[object->model].progress != NULL) {
						this->models[object->model].progress->Draw(0, 0);
					}
					PopMatrix();
				}
			}
		}
	}
}
