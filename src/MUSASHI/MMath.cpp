/* JSRF Decompilation: MUSASHI/MMath.cpp
Smilebit's MUSASHI math library: the random number generator, vector arithmetic in SSE
assembly, the 4096-entry sine/cosine table indexed by 16-bit angles (the 0x10000 = full circle
unit of the game) and a few scalar helpers. Object 0x0014C2A0-0x0014CDAF.

Like MMatrix, the vector routines were hand-written assembly (hence __asm and
__declspec(naked): the register use and the early `ret N` are the author's); the ones that
look like plain C (SeedRandom, Random, Sin, Cos, the table and library setup) are C++.
Every asm routine ends in `ALIGN 16`: the original pads each of them with the assembler's
`jmp`/`lea` alignment filler rather than int3.

Results of the float-returning functions pass through the g_floatResults scratch floats
(store, then fld) as in the original.
*/

#include "fold_MMath.h"
#include <xtl.h>
#include "MMatrix.hpp"
#include "MMath.hpp"

// [.rdata]
// Address: 0x001E0E9C
const float g_inv65536 = 1.5259022e-05f;
// Address: 0x001E0EA0
const float g_radToU16Angle1 = 10430.378f;
// Address: 0x001E0EA4
const float g_radToU16Angle2 = 10430.378f;
// Address: 0x001E0EA8
const float g_radToU16Angle3 = 10430.378f;
// Address: 0x001E0EAC
const float g_snapNegOneLow = -1.0000001f;
// Address: 0x001E0EB0
const float g_snapNegOneHigh = -0.9999999f;
// Address: 0x001E0EB4
const float g_snapOneLow = 0.9999999f;
// Address: 0x001E0EB8
const float g_snapOneHigh = 1.0000001f;
// Address: 0x001E0EBC
const float epsilon_neg = -1.1920929e-07f;
// Address: 0x001E0EC0
const float epsilon_pos = 1.1920929e-07f;
// Address: 0x001E0EC4
const float g_degreesToAngle = 182.04445f;
// Address: 0x001E0EC8
extern const float g_angleScaleAndHalf_MAYBE[2] = { 182.04445f, 0.5f };

extern unsigned int g_dwRandom;

extern __declspec(align(16)) D3DVECTOR4 g_zeroAndOneVectors[2];
#define g_oneVector (g_zeroAndOneVectors + 1)
// Address: 0x0022E590
__declspec(align(16)) D3DVECTOR4 g_zeroAndOneVectors[2] = { { 0.0f, 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };

extern D3DVECTOR4* g_lpMMatrix1Vector;
// Address: 0x0022E5B0
D3DVECTOR4* g_lpMMatrix1Vector = g_oneVector;


// Address: 0x0022E5C0
__declspec(align(16)) float g_identityFloats[16] = {
	1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
	0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
	0.0f, 0.0f, 0.0f, 1.0f
};

// Address: 0x0022E600
float * g_lpMMatrixLookAt = g_identityFloats;

// Address: 0x0022E604
float g_one_MAYBE = 1.0f;

// [.bss]
// Address: 0x00264BA4
MGLSINCOS * s_lpSinCosTable = 0;
// Address: 0x00264BA8
SMMathExport g_MMathExport = { 0 };
// Address: 0x00264BB4
float g_floatResults[8] = { 0 };
// Address: 0x00264BD4
unsigned int g_scratchState_MAYBE = 0;

#include <x86intrin.h>
#include "piii.h"
#include <math.h>

static inline float Rsqrt(float x) { return ReciprocalSqrt(x); }
static inline float Rcp(float x) { return Reciprocal(x); }
static inline int RoundSS(float x) { return _mm_cvtss_si32(_mm_set_ss(x)); }
static inline float Result(float x) { g_floatResults[0] = x; return x; }

// The x87's fistp rounds to the nearest, the even of two
static inline int Fistp(double x) {
	int r = (int)nearbyint(x);
	*(int *)&g_floatResults[0] = r;
	return r;
}

// Address: 0x0014C2A0
// Status: matching
void __cdecl SeedRandom(unsigned int seed) {
	g_dwRandom = seed;
}

// Address: 0x0014C2B0
// Status: matching
// A linear congruential generator: steps the state forward and returns a value on [0, 2^15).
// Assembly like FRandom: the fill behind its ret is the assembler's (a jmp over a lea), not the compiler's nops.
unsigned int __cdecl Random() {
	g_dwRandom = g_dwRandom * 0x55 + 0x7f;
	return g_dwRandom & 0x7fff;
}

// Address: 0x0014C2D0
// Status: matching
float __cdecl FRandom() {
	g_dwRandom = g_dwRandom * 0x55 + 0x7f;
	*(unsigned int *)&g_floatResults[0] = g_dwRandom & 0xffff;   // the original's fild reads it from there
	return (float)(int)(g_dwRandom & 0xffff) * g_inv65536;
}

// Address: 0x0014C300
// Status: matching
void __fastcall vSum(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->x + v->x, y = u->y + v->y, z = u->z + v->z;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C340
// Status: matching
void __fastcall vAdd(D3DVECTOR * u, D3DVECTOR * v) {
	u->x += v->x; u->y += v->y; u->z += v->z;
}

// Address: 0x0014C370
// Status: matching
void __fastcall vProd(D3DVECTOR * out, D3DVECTOR * v, float a) {
	float x = v->x * a, y = v->y * a, z = v->z * a;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C3B0
// Status: matching
void __fastcall vVecProd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->y * v->z - v->y * u->z;
	float y = u->z * v->x - v->z * u->x;
	float z = u->x * v->y - v->x * u->y;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C410
// Status: matching
void __fastcall vNormalized(D3DVECTOR * out, D3DVECTOR * v) {
	float r = Rsqrt(v->x * v->x + v->y * v->y + v->z * v->z);
	float x = v->x * r, y = v->y * r, z = v->z * r;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C460
// Status: matching
float __fastcall vNormalizedEx(D3DVECTOR * out, D3DVECTOR * v) {
	float n = v->x * v->x + v->y * v->y + v->z * v->z;
	float length = sqrtf(n);
	float r = Rsqrt(n);
	float x = v->x * r, y = v->y * r, z = v->z * r;
	out->x = x; out->y = y; out->z = z;
	return Result(length);
}

// Address: 0x0014C4C0
// Status: matching
void __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->x - v->x, y = u->y - v->y, z = u->z - v->z;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C500
// Status: matching
void __fastcall vSub(D3DVECTOR * u, D3DVECTOR * v) {
	u->x -= v->x; u->y -= v->y; u->z -= v->z;
}

// Address: 0x0014C530
// Status: matching
float __fastcall vDist(D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->x - v->x, y = u->y - v->y, z = u->z - v->z;
	return Result(sqrtf(x * x + y * y + z * z));
}

// Address: 0x0014C580
// Status: matching
float __fastcall vDistSquared(D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->x - v->x, y = u->y - v->y, z = u->z - v->z;
	return Result(x * x + y * y + z * z);
}

// Address: 0x0014C5C0
// Status: matching
void __fastcall vMultNorm(D3DVECTOR * out, D3DVECTOR * v, float a) {
	float r = Rsqrt(v->x * v->x + v->y * v->y + v->z * v->z) * a;
	float x = v->x * r, y = v->y * r, z = v->z * r;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C620
// Status: matching
float __fastcall Sin(int x) {
	return s_lpSinCosTable[(x & 0xffff) >> 4].sin;
}

// Address: 0x0014C640
// Status: matching
float __fastcall Cos(int x) {
	return s_lpSinCosTable[(x & 0xffff) >> 4].cos;
}

// Address: 0x0014C660
// Status: matching
float __fastcall Tan(int x) {
	MGLSINCOS * e = &s_lpSinCosTable[(x & 0xffff) >> 4];
	return Result(e->sin * Rcp(e->cos));
}

// Address: 0x0014C690
// Status: matching
int __cdecl rint(float x) {
	return RoundSS(x);
}

// Address: 0x0014C6A0
// Status: matching
int __cdecl tint(float x) {
	return _mm_cvtt_ss2si(_mm_set_ss(x));
}

// Address: 0x0014C6B0
// Status: matching
float __fastcall vNorm(D3DVECTOR * v) {
	return Result(sqrtf(v->x * v->x + v->y * v->y + v->z * v->z));
}

// Address: 0x0014C6F0
// Status: matching
float __fastcall vNormSquared(D3DVECTOR * v) {
	return Result(v->x * v->x + v->y * v->y + v->z * v->z);
}

// Address: 0x0014C730
// Status: matching
void __fastcall vAddProd(D3DVECTOR * u, D3DVECTOR * v, float a) {
	u->x += v->x * a; u->y += v->y * a; u->z += v->z * a;
}

// Address: 0x0014C770
// Status: matching
int __cdecl ACos(float x) {
	double d = x;
	return Fistp(atan2(d, sqrt(1.0 - d * d)) * g_radToU16Angle1);
}

// Address: 0x0014C7A0
// Status: matching
int __cdecl ASin(float x) {
	double d = x;
	return Fistp(atan2(sqrt(1.0 - d * d), d) * g_radToU16Angle2);
}

// Address: 0x0014C7D0
// Status: matching
int __cdecl ATan(float x, float y) {
	return Fistp(atan2((double)x, (double)y) * g_radToU16Angle3);
}

// Address: 0x0014C7F0
// Status: matching
float __cdecl FAbs(float x) {
	return fabsf(x);
}

// Address: 0x0014C800
// Status: matching
float __fastcall vDot(D3DVECTOR * u, D3DVECTOR * v) {
	return (float)((double)u->x * v->x + (double)u->y * v->y + (double)u->z * v->z);
}

// Address: 0x0014C820
// Status: matching
float __cdecl FSqrt(float x) {
	return Result(sqrtf(x));
}

// Address: 0x0014C840
// Status: matching
int __fastcall max(int x, int y) {
	return x > y ? x : y;
}

// Address: 0x0014C850
// Status: matching
float __cdecl fmax(float x, float y) {
	return y < x ? x : y;
}

// Address: 0x0014C870
// Status: matching
float __cdecl fmin(float x, float y) {
	return y < x ? y : x;
}

// Address: 0x0014C890
// Status: matching
// It subtracts x from y, scales the difference by z and adds x back afterwards. Assembly like
// vSubScaleAdd: the fill behind its ret is the assembler's (a jmp over a lea), not the compiler's nops.
float __cdecl sub_scale_add(float x, float y, float z) {
	return (float)(((double)y - x) * z + x);
}

// Address: 0x0014C8B0
// Status: matching
void __fastcall vSubScaleAdd(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v, float a) {
	float x = (v->x - u->x) * a + u->x;
	float y = (v->y - u->y) * a + u->y;
	float z = (v->z - u->z) * a + u->z;
	out->x = x; out->y = y; out->z = z;
}

// Address: 0x0014C910
// Status: matching
// Fills the table with sin and cos of every 16th 16-bit angle (4096 entries of 8 bytes). Values
// within 1.2e-7 of 0, 1 or -1 are snapped to exactly those. The two loads in the asm block
// (eax from pi, ecx from the saved edi slot) are dead leftovers of the original's asm, which
// the compiler never inserts there; they clobber eax and ecx, so the loop counters live in esi
// and edx.
int __cdecl InitializeSinCos() {
	MGLSINCOS * table = (MGLSINCOS *)VirtualAlloc(0, 0x8000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
	if (table != 0) {
		MGLSINCOS * entry = table;
		float pi = 3.14159265358979323846f;
		unsigned int angle = 0;
		do {
			float a = (float)angle * pi * 3.0517578e-05f;
			float s = (float)sin((double)a);
			float c = (float)cos((double)a);
			if (s < epsilon_pos && s > epsilon_neg) {
				s = 0.0f;
			} else if (s < g_snapOneHigh && s > g_snapOneLow) {
				s = 1.0f;
			} else if (s < g_snapNegOneHigh && s > g_snapNegOneLow) {
				s = -1.0f;
			}
			entry->sin = s;
			if (c < epsilon_pos && c > epsilon_neg) {
				c = 0.0f;
			} else if (c < g_snapOneHigh && c > g_snapOneLow) {
				c = 1.0f;
			} else if (c < g_snapNegOneHigh && c > g_snapNegOneLow) {
				c = -1.0f;
			}
			entry->cos = c;
			entry++;
			angle += 0x10;
		} while (angle < 0x10000);
		s_lpSinCosTable = table;
		return 0;
	}
	return E_OUTOFMEMORY;
}

// Address: 0x0014CAA0
// Status: matching
// Initializes the trigonometric table and clears the exported scratch results.
// Clearing the scratch-state word before the array keeps the rep-stos count
// load ahead of the zero-register initialization, as in the original.
int __cdecl MMath_Initialize() {
	int ret = InitializeSinCos();
	if (ret >= 0) {
		g_scratchState_MAYBE = 0;
		for (int i = 0; i < 8; i++) {
			g_floatResults[i] = 0.0f;
		}
		return 0;
	}
	return ret;
}

// Address: 0x0014CAD0
// Status: matching
void __cdecl UninitializeSinCos() {
	VirtualFree(s_lpSinCosTable, 0, MEM_RELEASE);
	s_lpSinCosTable = 0;
}

// Address: 0x0014CAF0
// Status: matching
SMVersion * __stdcall MMath_ExportLibrary() {
	g_MMathExport.m_lpSinCosTable = s_lpSinCosTable;
	g_MMathExport.version.m_dwVersion = 0x200;
	g_MMathExport.m_scratchState_MAYBE = g_scratchState_MAYBE;
	return &g_MMathExport.version;
}

// Address: 0x0014CB20
// Status: matching
unsigned int __stdcall MMath_ImportLibrary(SMMathExport * lib) {
	if (lib->version.m_wVersionMinor == 0) {
		if (lib->version.m_cVersionMajor == 2) {
			if (lib->m_lpSinCosTable != 0) {
				s_lpSinCosTable = lib->m_lpSinCosTable;
				return S_OK;
			} else return 0x80070057;
		} else return E_FAIL;
	} else return E_UNEXPECTED;
}

// Address: 0x0014CB60
// Status: matching
float __fastcall DistanceXZ(float * u, float * v) {
	float x = u[0] - v[0], z = u[2] - v[2];
	return Result(sqrtf(x * x + z * z));
}

// Address: 0x0014CBA0
// Status: matching
float __fastcall DistanceSquaredXZ(D3DVECTOR * u, D3DVECTOR * v) {
	float x = u->x - v->x, z = u->z - v->z;
	return Result(x * x + z * z);
}

// Address: 0x0014CBD0
// Status: matching
int __fastcall LerpColour(int a, int b, float t) {
	int r = a & 0xff0000, g = a & 0xff00, bl = a & 0xff;
	int dr = (b & 0xff0000) - r, dg = (b & 0xff00) - g, db = (b & 0xff) - bl;
	r += RoundSS((float)dr * t);
	g += RoundSS((float)dg * t);
	bl += RoundSS((float)db * t);
	return (r & 0xff0000) | (g & 0xff00) | (bl & 0xff);
}

// Address: 0x0014CC60
// Status: matching
int __fastcall clamp(int x, int min, int max) {
	int r = max;
	if (r > x) r = x;
	if (r < min) r = min;
	return r;
}

// Address: 0x0014CC80
// Status: matching
int __fastcall ClampUnsigned(int x, int y, int z) {
	unsigned int r = (unsigned int)z;
	if (r > (unsigned int)x) r = (unsigned int)x;
	if (r < (unsigned int)y) r = (unsigned int)y;
	return (int)r;
}

// Address: 0x0014CCA0
// Status: matching
float __cdecl FSat(float x, float min, float max) {
	return Result(_mm_cvtss_f32(_mm_min_ss(_mm_max_ss(_mm_set_ss(x), _mm_set_ss(min)), _mm_set_ss(max))));
}

// Address: 0x0014CCD0
// Status: matching
int __cdecl DegreesToAngle(float degrees) {
	return RoundSS(degrees * g_degreesToAngle);
}

// Address: 0x0014CCF0
// Status: matching
void __fastcall RotateVectorY(float * out, float * v, int angle) {
	MGLSINCOS * e = (MGLSINCOS *)((BYTE *)s_lpSinCosTable + ((angle >> 1) & 0x7ff8));
	float x = v[2] * e->sin + v[0] * e->cos;
	float y = v[1];
	float z = v[2] * e->cos - v[0] * e->sin;
	out[0] = x; out[1] = y; out[2] = z;
}

// Address: 0x0014CD50
// Status: matching
void __fastcall vInverse(D3DVECTOR * out, D3DVECTOR * v) {
	DWORD * s = (DWORD *)v, * d = (DWORD *)out;
	DWORD x = s[0] ^ 0x80000000, y = s[1] ^ 0x80000000, z = s[2] ^ 0x80000000;
	d[0] = x; d[1] = y; d[2] = z;
}

// Address: 0x0014CD80
// Status: matching
float __cdecl Hypot(float x, float y) {
	return Result(sqrtf(x * x + y * y));
}
