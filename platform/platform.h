/* What the platform's own files share. */
#ifndef PLATFORM_H
#define PLATFORM_H
void PlatformLog(const char * format, ...) __attribute__((format(printf, 1, 2)));
double PlatformSpeed();     /* JSRF_SPEED: how much faster than real time the game's clock runs, for tests */
double PlatformSeconds();   /* of a clock that only goes forward */
void PlatformEndFrame();    /* waits for a vertical blank after the one that the last frame ended at */
void PlatformEventDialogue(void * section, unsigned size);   // a European disc's, made the five languages the game reads
void PlatformStart();      // JSRF_START: straight into a mission
#ifdef HEAP
/* The game's memory from an arena the size of the Dreamcast's (platform/heap) */
#include "heap/heap.h"
void PlatformHeapFrame();
#endif
extern const char * const g_discFolder, * const g_cacheFolder;   /* where D: and Z: are: the renderer's, as its textures differ */
extern const bool g_targetsInMemory;   /* whether what is drawn on needs memory of the game's too */
extern const bool g_soundReadsSamples;   /* whether sound effects need their samples in memory */
struct _XINPUT_GAMEPAD;
void RendererPad(struct _XINPUT_GAMEPAD * pad);   /* adds what is pressed on the window's keyboard and on a real pad */
#endif
