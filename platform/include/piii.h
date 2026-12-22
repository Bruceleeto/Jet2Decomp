/* The Pentium III's reciprocal estimates (rcpss and rsqrtss, 12 bits), worked out in full. */
#ifndef PIII_H
#define PIII_H

#include <math.h>

static inline float Reciprocal(float x) { return 1.0f / x; }
static inline float ReciprocalSqrt(float x) { return 1.0f / sqrtf(x); }

#endif
