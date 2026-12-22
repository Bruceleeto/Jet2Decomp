/* Ahead of every file of the game in the HEAP build: its memory comes from the arena of heap.cpp */
#ifndef HEAP_H
#define HEAP_H
#include <malloc.h>
#include <stdlib.h>
#ifdef __cplusplus
extern "C" {
#endif
void * HeapMalloc(size_t bytes);
void * HeapCalloc(size_t count, size_t bytes);
void * HeapMemalign(size_t alignment, size_t bytes);
void HeapFreeBlock(void * memory);
#ifdef __cplusplus
}
#endif
#ifndef HEAP_ITSELF
#define malloc HeapMalloc
#define calloc HeapCalloc
#define free HeapFreeBlock
#define posix_memalign(out, alignment, bytes) ((*(out) = HeapMemalign(alignment, bytes)) == NULL)
#endif
#endif
