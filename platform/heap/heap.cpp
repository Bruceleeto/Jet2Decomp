// The game on a heap like the Dreamcast's: KallistiOS's malloc on an arena of the size of its RAM, less what the image,
// KallistiOS and its stack take. As iortcw's DCSIM. Built with HEAP=1; what is not the game's (libstdc++, the threads'
// stacks) is not in it.
//   JSRF_HEAP=64           megabytes of RAM; 16 is a real console
//   JSRF_HEAP_AT="20 40"   writes what is in use 20 s after the first frame to heap_20.txt..., for tools/heap.py
#include <execinfo.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#define HEAP_ITSELF
#include "../platform.h"

extern "C" {
void * dl_malloc(size_t);
void * dl_memalign(size_t, size_t);
void dl_free(void *);
}

namespace {
// The game's code and data are 2.4 MB in build/sh4; the rest is a guess for the backend, KallistiOS and its own blocks
const size_t IMAGE = 3 << 20, STACK = 64 << 10;
const int FRAMES = 12, SLOTS = 1 << 18;
struct Block { void * memory; size_t bytes; void * frames[FRAMES]; };   // memory 1: there was one

pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
char * s_arena;
size_t s_room, s_taken, s_inUse, s_most;
Block * s_blocks;
double s_at[32];
int s_times, s_next;

unsigned Slot(void * memory) { return ((uintptr_t)memory >> 3) * 2654435761u >> 14; }

void * Map(size_t bytes) {
	void * memory = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (memory == MAP_FAILED) abort();
	return memory;
}

void Start() {
	if (s_arena) return;
	const char * megabytes = getenv("JSRF_HEAP"), * at = getenv("JSRF_HEAP_AT");
	s_room = (size_t)((megabytes ? atof(megabytes) : 64) * (1 << 20)) - IMAGE - STACK;
	s_blocks = (Block *)Map(SLOTS * sizeof(Block));
	for (char * end; at && s_times < 32; at = end) {
		s_at[s_times] = strtod(at, &end);
		if (end == at) break;
		s_times++;
	}
	s_arena = (char *)Map(s_room);
	void * warm[1];
	backtrace(warm, 1);   // loads libgcc
}

void Track(void * memory, size_t bytes) {
	if (!memory) return;
	unsigned at = Slot(memory);
	for (int tries = 0; (uintptr_t)s_blocks[at].memory > 1; at = (at + 1) % SLOTS)
		if (++tries == SLOTS) abort();
	void * frames[FRAMES + 2] = {};
	backtrace(frames, FRAMES + 2);
	s_blocks[at].memory = memory;
	s_blocks[at].bytes = bytes;
	memcpy(s_blocks[at].frames, frames + 2, sizeof s_blocks[at].frames);
	s_inUse += bytes;
	if (s_inUse > s_most) s_most = s_inUse;
}
void Untrack(void * memory) {
	for (unsigned at = Slot(memory);; at = (at + 1) % SLOTS) {
		if (!s_blocks[at].memory) return;
		if (s_blocks[at].memory != memory) continue;
		s_inUse -= s_blocks[at].bytes;
		s_blocks[at].memory = (void *)1;
		return;
	}
}

void Write(const char * when) {
	char name[64];
	snprintf(name, sizeof name, "heap_%s.txt", when);
	FILE * file = fopen(name, "w");
	if (!file) return;
	fprintf(file, "# in use %zu, most %zu, taken from the arena %zu of %zu\n", s_inUse, s_most, s_taken, s_room);
	for (int i = 0; i < SLOTS; i++) {
		if ((uintptr_t)s_blocks[i].memory <= 1) continue;
		fprintf(file, "%zu", s_blocks[i].bytes);
		for (int f = 0; f < FRAMES && s_blocks[i].frames[f]; f++) fprintf(file, " %p", s_blocks[i].frames[f]);
		fputc('\n', file);
	}
	fclose(file);
}

struct Locked {
	Locked() { pthread_mutex_lock(&s_lock); Start(); }
	~Locked() { pthread_mutex_unlock(&s_lock); }
};
bool Ours(void * memory) { return s_arena && memory >= s_arena && memory < s_arena + s_room; }

void Failed(size_t bytes) {
	static bool said;
	if (said) return;
	said = true;
	fprintf(stderr, "heap: no %zu bytes: %zu in use, %zu taken of %zu\n", bytes, s_inUse, s_taken, s_room);
	Write("full");
}
}  // namespace

extern "C" {

void * HeapMore(ptrdiff_t bytes) {
	if ((ptrdiff_t)s_taken + bytes > (ptrdiff_t)s_room || (ptrdiff_t)s_taken + bytes < 0) return (void *)-1;
	void * was = s_arena + s_taken;
	s_taken += bytes;
	return was;
}
void * HeapMalloc(size_t bytes) {
	Locked locked;
	void * memory = dl_malloc(bytes);
	if (!memory) Failed(bytes);
	Track(memory, bytes);
	return memory;
}
void * HeapCalloc(size_t count, size_t bytes) {
	void * memory = HeapMalloc(count * bytes);
	return memory ? memset(memory, 0, count * bytes) : NULL;
}
void * HeapMemalign(size_t alignment, size_t bytes) {
	Locked locked;
	void * memory = dl_memalign(alignment, bytes);
	if (!memory) Failed(bytes);
	Track(memory, bytes);
	return memory;
}
void HeapFreeBlock(void * memory) {
	if (!memory) return;
	if (!Ours(memory)) return free(memory);   // the C library's own: strdup and the like
	Locked locked;
	Untrack(memory);
	dl_free(memory);
}

}  // extern "C"

void PlatformHeapFrame() {
	Locked locked;
	static const double first = PlatformSeconds();
	double now = PlatformSeconds() - first;
	for (; s_next < s_times && now >= s_at[s_next]; s_next++) {
		char when[16];
		snprintf(when, sizeof when, "%g", s_at[s_next]);
		Write(when);
		fprintf(stderr, "heap at %s s: %.2f MB in use, most %.2f, %.2f taken from the arena\n", when,
			s_inUse / 1048576.0, s_most / 1048576.0, s_taken / 1048576.0);
	}
}
