/* Four floats, for what Smilebit wrote with SSE's packed instructions. Plain C++: the operators work on each float by
   itself, in the order the original's instructions had, so the results are the same to the bit. Loads and stores do not
   need the 16 byte alignment of the original's. */
#ifndef VEC4_H
#define VEC4_H

#include <math.h>

struct Vec4 {
	float x, y, z, w;
};

static inline Vec4 MakeVec4(float x, float y, float z, float w) {
	Vec4 v;
	v.x = x; v.y = y; v.z = z; v.w = w;
	return v;
}

static inline Vec4 Load4(const void * p) {
	const float * f = (const float *)p;
	return MakeVec4(f[0], f[1], f[2], f[3]);
}

static inline void Store4(void * p, const Vec4 & v) {
	float * f = (float *)p;
	float x = v.x, y = v.y, z = v.z, w = v.w;
	f[0] = x; f[1] = y; f[2] = z; f[3] = w;
}

// The first three only: the fourth float at p is not touched
static inline void Store3(void * p, const Vec4 & v) {
	float * f = (float *)p;
	float x = v.x, y = v.y, z = v.z;
	f[0] = x; f[1] = y; f[2] = z;
}

static inline Vec4 Splat(float f) { return MakeVec4(f, f, f, f); }

static inline Vec4 operator+(const Vec4 & a, const Vec4 & b) { return MakeVec4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w); }
static inline Vec4 operator-(const Vec4 & a, const Vec4 & b) { return MakeVec4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w); }
static inline Vec4 operator*(const Vec4 & a, const Vec4 & b) { return MakeVec4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w); }

// To the nearest whole number, the even one of two: cvtss2si
static inline int RoundToInt(float x) { return (int)lrintf(x); }

#endif
