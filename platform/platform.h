/* What the platform's own files share. */
#ifndef PLATFORM_H
#define PLATFORM_H
void PlatformLog(const char * format, ...) __attribute__((format(printf, 1, 2)));
double PlatformSpeed();     /* JSRF_SPEED: how much faster than real time the game's clock runs, for tests */
double PlatformSeconds();   /* of a clock that only goes forward */
#endif
