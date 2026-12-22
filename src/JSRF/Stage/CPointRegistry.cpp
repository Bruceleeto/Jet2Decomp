/* JSRF Decompilation: JSRF/Stage/CPointRegistry.cpp
Object 0x0006DA80-0x0006DFFF: CPointRegistry, registered
points and the queries that search them each frame.

Object edges: the previous object (CTalkEvent) ends with the constructor and
scalar deleting destructor of CTalkEvent. This one ends with what waited
for the point search: the scalar deleting destructor, then the two members
defined ahead of the search they expand. CTextureSlots (CTextureSlots)
follows.
*/

#include <string.h>
#include "CPointRegistry.hpp"
#include "../Files/SaveData.hpp" // g_scratchPad
#include "../../MUSASHI/MMath.hpp"

// Address: 0x0006DA80
// Status: matching
CPointRegistry::CPointRegistry() {
	this->points = NULL;
	this->pointsTail = &this->points;
	for (int i = 0; i < 256; i++) {
		this->buckets[i] = NULL;
		this->bucketTails[i] = &this->buckets[i];
	}
	this->queries = NULL;
	this->queriesTail = &this->queries;
	this->nextId = 1;
}

inline CPointRegistry::~CPointRegistry() {
}

// Address: 0x0006DAE0
// Status: matching
// Adds a point and returns its id.
int CPointRegistry::AddMember(int type, BOOL lockTarget_MAYBE, int owner, int team) {
	RegisteredPoint * point = (RegisteredPoint *)operator new(sizeof(RegisteredPoint));
	memset(point, 0, sizeof(RegisteredPoint));
	point->type = type;
	point->id = this->nextId;
	this->nextId++;
	point->owner = owner;
	point->lockTarget_MAYBE = lockTarget_MAYBE;
	point->team = team;
	point->enabled = TRUE;
	UINT bucket = point->id & 0xFF;
	*this->bucketTails[bucket] = point;
	point->bucketPrev = this->bucketTails[bucket];
	this->bucketTails[bucket] = &point->bucketNext;
	*this->pointsTail = point;
	point->prev = this->pointsTail;
	this->pointsTail = &point->next;
	return point->id;
}

// Address: 0x0006DF10
// Status: matching
// CPointRegistry::`scalar_deleting_destructor'. It waits for the destructor
// and the two members below for the search, so the three end the object.

// Address: 0x0006DF30
// Status: matching
// Removes a point from its bucket and from the list of all points.
void CPointRegistry::RemovePoint(int id) {
	RegisteredPoint * point = this->FindPoint(id);
	if (point != NULL) {
		*point->bucketPrev = point->bucketNext;
		if (point->bucketNext != NULL) {
			point->bucketNext->bucketPrev = point->bucketPrev;
		} else {
			this->bucketTails[point->id & 0xFF] = point->bucketPrev;
		}
		*point->prev = point->next;
		if (point->next != NULL) {
			point->next->prev = point->prev;
		} else {
			this->pointsTail = point->prev;
		}
		operator delete(point);
	}
}

// Address: 0x0006DFC0
// Status: matching
void CPointRegistry::SetPointPosition(int id, D3DVECTOR * position) {
	RegisteredPoint * point = this->FindPoint(id);
	if (point != NULL) {
		point->position.x = position->x;
		point->position.y = position->y;
		point->position.z = position->z;
	}
}

// Address: 0x0006DB80
// Status: matching
RegisteredPoint * CPointRegistry::FindPoint(int id) {
	for (RegisteredPoint * point = this->buckets[id & 0xFF]; point != NULL; point = point->next) {
		if (point->id == id) {
			return point;
		}
	}
	return NULL;
}

// Address: 0x0006DBB0
// Status: matching
// Empties the query list and clears the hit counts of every point.
void CPointRegistry::clearFieldsInSomeLinkedList() {
	this->queries = NULL;
	this->queriesTail = &this->queries;
	for (RegisteredPoint * point = this->points; point != NULL; point = point->next) {
		point->hitCount = 0;
		point->pickCount = 0;
	}
}

// Address: 0x0006DBE0
// Status: matching
// Quality: stand-in (the unused pointer to the aligned g_scratchPad adds the word the frame needs: without it the
// frame is 4 bytes short, and no other word-sized local of the function was found that gives it)
// The two segment points belong to the whole function, so the copy into
// them stores each word before it loads the next; the bucket of the result
// is a local, which loads this ahead of it.
// For each query, finds the best point: enabled, of a type in the mask, not
// not excluded by excludeOwner or by team, within the distance and height ranges and
// within the direction cone. Queries with chained_MAYBE set record their value in
// every point whose id is the previous result; the others pick the nearest
// point (ties within 1.0 by distance) and record their value in it.
void CPointRegistry::calledDuringExec() {
	struct {
		D3DVECTOR a;
		float     aw;
		D3DVECTOR b;
		float     bw;
	} segments;
	ScratchPad * pad = &g_scratchPad;
	for (PointQuery * query = this->queries; query != NULL; query = query->next) {
		float bestDist = 1000.0f;
		float bestScore = 1000.0f;
		float cosAngle = Cos(query->angle >> 1);
		segments.a.x = query->segmentStart.x;
		segments.a.y = query->segmentStart.y;
		segments.a.z = query->segmentStart.z;
		segments.aw = 0.0f;
		segments.b.x = query->segmentEnd.x;
		segments.b.y = query->segmentEnd.y;
		segments.b.z = query->segmentEnd.z;
		segments.bw = 0.0f;
		int best = -1;
		for (RegisteredPoint * point = this->points; point != NULL; point = point->next) {
			if (!point->enabled) {
				continue;
			}
			if (query->excludeOwner == point->owner) {
				continue;
			}
			if (!(query->typeMask & (1 << point->type))) {
				continue;
			}
			if (point->team != -1 &&
			    !(query->teamMode_MAYBE == 0 && query->queryTeam != point->team) &&
			    !(query->teamMode_MAYBE == 1 && query->queryTeam == point->team)) {
				continue;
			}
			if (point->lockTarget_MAYBE) {
				best = point->id;
			}
			float d = DistanceXZ((float *)point, (float *)query);
			if (!(d >= query->minDistance)) {
				continue;
			}
			if (!(d <= query->maxDistance[point->type])) {
				continue;
			}
			float dy = point->position.y - query->position.y;
			if (!(dy > -query->heightBelow)) {
				continue;
			}
			if (!(dy < query->heightAbove)) {
				continue;
			}
			D3DVECTOR dir;
			vDiff(&dir, &point->position, &query->position);
			dir.y = 0.0f;
			vNormalized(&dir, &dir);
			if (!(vDot(&dir, &query->direction) >= cosAngle)) {
				continue;
			}
			if (query->chained_MAYBE) {
				if (query->result == point->id) {
					best = point->id;
					if (point->hitCount < 4) {
						point->hitValues[point->hitCount] = query->value;
						point->hitCount++;
					}
				}
			} else {
				D3DVECTOR nearest;
				float score = DistanceToLine((float *)&nearest, (float *)&point->position, (float *)&segments);
				if (point->id == query->result) {
					score -= 10.0f;
					if (score < 0.0f) {
						score = 0.0f;
					}
				}
				float dist = vDist(&query->position, &nearest);
				if (score < bestScore) {
					if (FAbs(score - bestScore) < 1.0f) {
						if (dist < bestDist) {
							bestScore = score;
							bestDist = dist;
							best = point->id;
						}
					} else {
						bestScore = score;
						bestDist = dist;
						best = point->id;
					}
				}
			}
		}
		if (best != -1 && !query->chained_MAYBE) {
			int bucket = best & 0xFF;
			for (RegisteredPoint * found = this->buckets[bucket]; found != NULL; found = found->next) {
				if (found->id == best) {
					if (found->pickCount < 4) {
						found->pickValues[found->pickCount] = query->value;
						found->pickCount++;
					}
					break;
				}
			}
		}
		query->result = best;
	}
}

// Address: 0x0006DEB0
// Status: matching
void CPointRegistry::SetPointEnabled(int id, BOOL enabled) {
	for (RegisteredPoint * point = this->buckets[id & 0xFF]; point != NULL; point = point->next) {
		if (point->id == id) {
			point->enabled = enabled;
			return;
		}
	}
}

// Address: 0x0006DEE0
// Status: matching
void CPointRegistry::AddQuery(PointQuery * query) {
	if (query != NULL) {
		*this->queriesTail = query;
		this->queriesTail = &query->next;
		query->next = NULL;
	}
}

// Address: 0x0018AF30
// Status: matching
// Symbol: _$E1
// Address: 0x0018CAE0
// Status: matching
// Symbol: _$E2
// Address: 0x00251F78
CPointRegistry g_pointRegistry;
