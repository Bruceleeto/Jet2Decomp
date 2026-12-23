// What can be seen of a stage from where the camera is: tools/sight.py worked it out, and wrote it
// beside the stage's files. The map is a grid of cells. For each cell that the camera can be in
// there is a bit for each group of the stage's triangles, and a group is a block of a packed list
// (pack.cpp). The cells are kept in chunks, of which those last used are in memory.
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <vector>
#include "draw.h"
#include "../platform.h"

namespace {
struct Head { char magic[4]; uint32_t groups, step, chunk, meshes, chunks; };
struct Mesh { uint32_t model, hash, first; };
struct Chunk { int32_t x, z; uint32_t at, bytes, cells; };
struct Cell { int8_t y, x, z, unused; };           // x and z from the chunk's first

struct Sight {
	const void * stage;
	HANDLE file;
	Head head;
	std::vector<Mesh> meshes;
	std::vector<Chunk> chunks;
};
std::vector<Sight *> s_sights;

struct Loaded { const Sight * sight; const Chunk * chunk; std::vector<BYTE> data; };
Loaded s_loaded[2];                 // the one last used first
std::vector<BYTE> s_seen;           // the bits of the camera's cell
const Sight * s_from;               // the stage they are of; NULL: all is drawn
int s_cell[3];

const Sight * s_packing;            // the stage and the model whose meshes are being made
uint32_t s_model;

bool Read(HANDLE file, uint32_t at, void * out, uint32_t bytes) {
	DWORD done = 0;
	SetFilePointer(file, at, NULL, FILE_BEGIN);
	return ReadFile(file, out, bytes, &done, NULL) && done == bytes;
}

const Sight * Find(const void * stage) {
	for (const Sight * s : s_sights) if (s->stage == stage) return s;
	return NULL;
}

const Chunk * ChunkAt(const Sight & s, int x, int z) {
	for (const Chunk & c : s.chunks) if (c.x == x && c.z == z) return &c;
	return NULL;
}

// A chunk's bytes, read if they are not here; NULL if they cannot be
const BYTE * Load(const Sight & s, const Chunk & chunk) {
	if (s_loaded[0].chunk == &chunk) return s_loaded[0].data.data();
	std::swap(s_loaded[0], s_loaded[1]);
	Loaded & l = s_loaded[0];
	if (l.chunk == &chunk) return l.data.data();
	l.sight = &s;
	l.chunk = NULL;
	l.data.resize(chunk.bytes);
	if (!Read(s.file, chunk.at, l.data.data(), chunk.bytes)) return NULL;
	l.chunk = &chunk;
	return l.data.data();
}

// Changes the bits by a cell's: a count of bytes that stay, a count of bytes that change, those;
// until all have been
const BYTE * Change(const BYTE * from, BYTE * bits, UINT bytes) {
	for (UINT at = 0; at < bytes;) {
		at += *from++;
		for (UINT others = *from++; others; others--) bits[at++] ^= *from++;
	}
	return from;
}

// The bits of a cell; false if the camera was not thought to get there
bool SeenFrom(const Sight & s, const int cell[3]) {
	int side = s.head.chunk;
	int x = (int)floorf((float)cell[0] / side), z = (int)floorf((float)cell[2] / side);
	const Chunk * chunk = ChunkAt(s, x, z);
	if (!chunk) return false;
	const BYTE * data = Load(s, *chunk);
	if (!data) return false;
	const Cell * cells = (const Cell *)data;
	UINT wanted = 0;
	for (; wanted < chunk->cells; wanted++) {
		const Cell & c = cells[wanted];
		if (c.y == cell[1] && c.x == cell[0] - x * side && c.z == cell[2] - z * side) break;
	}
	if (wanted == chunk->cells) return false;
	s_seen.assign((s.head.groups + 7) / 8, 0);
	const BYTE * from = data + chunk->cells * sizeof(Cell);
	for (UINT i = 0; i <= wanted; i++) from = Change(from, s_seen.data(), s_seen.size());
	return true;
}
}  // namespace

void RenderSightOpen(const void * stage, const char * path) {
	// for tests: all is drawn, whether it can be seen or not
	static const bool none = getenv("JSRF_NOSIGHT") != NULL;
	WIN32_FIND_DATA found;
	if (none || !g_packVertices) return;
	HANDLE there = FindFirstFileA(path, &found);
	if (there == INVALID_HANDLE_VALUE) return;
	CloseHandle(there);
	HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (file == INVALID_HANDLE_VALUE) return;
	Sight * s = new Sight;
	s->stage = stage;
	s->file = file;
	bool good = Read(file, 0, &s->head, sizeof(Head)) && !memcmp(s->head.magic, "SEE1", 4);
	if (good) {
		s->meshes.resize(s->head.meshes);
		s->chunks.resize(s->head.chunks);
		UINT meshes = s->head.meshes * sizeof(Mesh);
		good = Read(file, sizeof(Head), s->meshes.data(), meshes)
			&& Read(file, sizeof(Head) + meshes, s->chunks.data(), s->head.chunks * sizeof(Chunk));
	}
	if (good) {
		s_sights.push_back(s);
		return;
	}
	PlatformLog("sight: %s is not as it should be", path);
	CloseHandle(file);
	delete s;
}

void RenderSightClose(const void * stage) {
	for (size_t i = 0; i < s_sights.size(); i++) {
		Sight * s = s_sights[i];
		if (s->stage != stage) continue;
		if (s_from == s) s_from = NULL;
		for (Loaded & l : s_loaded) if (l.sight == s) l = Loaded();
		CloseHandle(s->file);
		delete s;
		s_sights.erase(s_sights.begin() + i);
		return;
	}
}

void RenderSightModel(const void * stage, UINT model) {
	s_packing = stage ? Find(stage) : NULL;
	s_model = model;
}

void RenderSightFrom(const void * stage, const float * camera) {
	const Sight * s = Find(stage);
	if (!s) {
		s_from = NULL;
		return;
	}
	int cell[3];
	for (int i = 0; i < 3; i++) cell[i] = (int)floorf(camera[i] / s->head.step);
	if (s_from == s && !memcmp(cell, s_cell, sizeof cell)) return;
	memcpy(s_cell, cell, sizeof cell);
	s_from = SeenFrom(*s, cell) ? s : NULL;
}

UINT SightGroup(uint32_t hash) {
	if (!s_packing) return NO_GROUP;
	for (const Mesh & m : s_packing->meshes) if (m.model == s_model && m.hash == hash) return m.first;
	PlatformLog("sight: a mesh of model %u is not in the list", s_model);
	return NO_GROUP;
}

const BYTE * SeenGroups() { return s_from ? s_seen.data() : NULL; }
