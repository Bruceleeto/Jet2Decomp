/* JSRF Decompilation: MUSASHI/SseHelpers.cpp
MUSASHI, 0x00186950-0x00186B80: the last object of the library, hand written SSE and x87 helpers
(the same kind as DeviceSetup.cpp and MMath.cpp: scalar SSE with fixed registers and no frame,
which this compiler cannot produce). See SseHelpers.hpp.

*/

#include "fold_SseHelpers.h"
#include "SseHelpers.hpp"

#include <x86intrin.h>
#include "piii.h"
#include <math.h>

static inline float RcpSS(float x) { return Reciprocal(x); }
static inline float RsqrtSS(float x) { return ReciprocalSqrt(x); }

// Address: 0x00186950
// Status: matching
// out = u * v, component by component.
D3DVECTOR * __fastcall elementMul(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->x * v->x, y = u->y * v->y, z = u->z * v->z;
	out->x = x; out->y = y; out->z = z;
	return out;
}

// Address: 0x00186990
// Status: matching
// out = a * b + c, component by component.
void __fastcall ElementMulAdd(float * out, float * a, float * b, float * c) {
	float x = a[0] * b[0] + c[0], y = a[1] * b[1] + c[1], z = a[2] * b[2] + c[2];
	out[0] = x; out[1] = y; out[2] = z;
}

// Address: 0x001869E0
// Status: matching
// out = (red, green, blue) of the packed colour, each divided by 255 (as the reciprocal estimate
// rcpss, multiplied).
void __fastcall unpack3(D3DVECTOR * out, UINT packed) {
	float s = RcpSS(255.0f);
	out->x = (float)(((int)packed >> 16) & 0xFF) * s;
	out->y = (float)(((int)packed >> 8) & 0xFF) * s;
	out->z = (float)(packed & 0xFF) * s;
}

// Address: 0x00186A30
// Status: matching
// out = (red, green, blue, alpha) of the packed colour, each divided by 255 (rcpss).
void __fastcall unpack4(D3DVECTOR4 * out, UINT packed) {
	float s = RcpSS(255.0f);
	out->x = (float)(((int)packed >> 16) & 0xFF) * s;
	out->y = (float)(((int)packed >> 8) & 0xFF) * s;
	out->z = (float)(packed & 0xFF) * s;
	out->w = (float)(packed >> 24) * s;
}

// Address: 0x00186A90
// Status: matching
// The reciprocal estimate 1 / x (rcpss, about 12 bits), returned in st(0) through g_floatResults.
float __cdecl ReciprocalEstimate(float x) {
	float r = RcpSS(x);
	g_floatResults[0] = r;
	return r;
}

// Address: 0x00186AB0
// Status: matching
// x raised to the power exponent with the x87 instructions: 2 ^ (exponent * log2 x), split into
// the integer and fractional parts for f2xm1 and fscale.
float __cdecl FloatPow(float x, float exponent) {
	return (float)exp2((double)exponent * log2((double)x));
}

// Address: 0x00186AD0
// Status: matching
// The unit normal of the triangle (a, b, c): the cross product of (b - a) and (c - b), scaled by
// the reciprocal square root estimate rsqrtss of its squared length.
void __fastcall TriangleNormal(D3DVECTOR * out, const D3DVECTOR * a, const D3DVECTOR * b, const D3DVECTOR * c) {
	float p0 = b->x - a->x, p1 = b->y - a->y, p2 = b->z - a->z;
	float q0 = c->x - b->x, q1 = c->y - b->y, q2 = c->z - b->z;
	float x = p1 * q2 - q1 * p2;
	float y = p2 * q0 - q2 * p0;
	float z = p0 * q1 - q0 * p1;
	float r = RsqrtSS(x * x + y * y + z * z);
	out->x = x * r; out->y = y * r; out->z = z * r;
}
#include "fold_SseHelpers_end.h"
