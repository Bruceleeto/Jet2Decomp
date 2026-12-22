/* KallistiOS's malloc (kos_malloc.inc, as it is there) on an arena, its names dl_ */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#define malloc dl_malloc
#define calloc dl_calloc
#define realloc dl_realloc
#define memalign dl_memalign
#define free dl_free
#define cfree dl_cfree
#define valloc dl_valloc
#define pvalloc dl_pvalloc
#define mallinfo dl_mallinfo
#define mallopt dl_mallopt
#define malloc_stats dl_malloc_stats
#define malloc_trim dl_malloc_trim
#define malloc_usable_size dl_malloc_usable_size
#include <malloc.h>   /* its struct mallinfo by the same name */
#define __used __attribute__((used))
#define sbrk HeapMore
#define PAGESIZE 4096
#define DBG_CRITICAL stderr
#define dbglog fprintf
/* heap.cpp has the lock */
typedef int mutex_t;
#define MUTEX_INITIALIZER 0
#define mutex_lock_irqsafe(m) 0
#define mutex_unlock(m) 0
#define mutex_is_locked(m) 0
#include "kos_malloc.inc"
