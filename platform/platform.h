/* What the platform's own files share. */
#ifndef PLATFORM_H
#define PLATFORM_H
void PlatformLog(const char * format, ...) __attribute__((format(printf, 1, 2)));
double PlatformSeconds();   /* of a clock that only goes forward */
#endif
