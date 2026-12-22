/* JSRF Decompilation: MUSASHI/LinearCurve.cpp
MUSASHI, 0x0015F390-0x0015FA5F: the methods of the curve objects (the linear curve CLinearCurve,
the cubic curve CCubicCurve and its base CCubicCurveBase), then the vertical blank counter, the time
stamp counter and a comparison of interface ids. See CManagerFactory.hpp. The file keeps the name it
had when it began at 0x0015F3D0.

Compiler facts used for the curves. The classes have virtual functions in slot order, so the
vtables are emitted with the constructors. The shared part of both kinds
(keys, scale, count) is a base without virtual functions: its constructor runs first and the
derived constructor stores the vtable pointer after it.
*/

#include "CManagerFactory.hpp"
#include "CEventGroup.hpp"
#include "MMatrix.hpp" // D3DVECTOR4

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The device whose vertical blank callback setVBlankCallback sets
#include <xtl.h>

extern UINT g_vblankCount;

#include <x86intrin.h>

// Address: 0x0015F390
// Status: matching
// Slot 3 of the linear curve: sets up the table of keys (the shared initializer) and counts the
// object.
HRESULT __stdcall CLinearCurve::Initialize(void * points, UINT stride, UINT count) {
	HRESULT hr = this->InitKeys(points, stride, count);
	if (hr >= 0) {
		g_linearCurveCount++;
	}
	return hr;
}

// Address: 0x0015F3C0
// Status: matching
// Counts the object off; Release calls it before it frees the curve.
void __stdcall CLinearCurve::DecrementCurveCount() {
	g_linearCurveCount--;
}

// Address: 0x0015F3D0
// Status: matching
// Makes segment `segment` the current one (if the table has it): its two end keys.
void __fastcall SetCurrentSegment(CurveKeys * keys, int segment) {
	if (keys->last > segment) {
		BYTE * key = keys->first + (int)segment * keys->stride;
		keys->key0 = key;
		keys->key1 = key + keys->stride;
	}
}

// Address: 0x0015F3F0
// Status: matching
// Linear interpolation of the current segment: out = key0 + (key1 - key0) * t, with the end keys
// returned without computing at t = 0 and t = 1.
void __fastcall InterpolateLinear(CurveKeys * keys, float * out, float t) {
	DWORD bits = *(DWORD *)&t;
	if (bits == 0) {
		_mm_storeu_ps(out, _mm_loadu_ps((float *)keys->key0));
	} else if (bits == 0x3f800000) {
		_mm_storeu_ps(out, _mm_loadu_ps((float *)keys->key1));
	} else {
		__m128 a = _mm_loadu_ps((float *)keys->key0);
		__m128 b = _mm_loadu_ps((float *)keys->key1);
		_mm_storeu_ps(out, _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(t))));
	}
}

// Address: 0x0015F450
// Status: matching
// Slots 6 and 7: gives the curve its table of keys (the descriptor was made by the initializer).
void __stdcall CLinearCurve::ReplaceKeys(void * points, UINT stride, UINT count) {
	SetKeys(points, stride, count);
}

// Address: 0x0015F480
// Status: matching
// The index of the current segment.
UINT __stdcall CLinearCurve::GetSegment() {
	CurveKeys * keys = this->keys;
	return (UINT)(keys->key0 - keys->first) / keys->stride;
}

// Address: 0x0015F4A0
// Status: matching
void __stdcall CLinearCurve::SelectSegment(int segment) {
	SetCurrentSegment(this->keys, segment);
}

// Address: 0x0015F4C0
// Status: matching
// Interpolates inside the current segment.
void __stdcall CLinearCurve::InterpolateSegment(float * out, float t) {
	InterpolateLinear(this->keys, out, t);
}

// Copies the position of a key (its first three floats).
static inline void CopyKey(D3DVECTOR4 * out, const BYTE * key) {
	const D3DVECTOR * k = (const D3DVECTOR *)key;
	out->x = k->x;
	out->y = k->y;
	out->z = k->z;
}

// Address: 0x0015F4E0
// Status: matching
// The key copies go through the inline CopyKey (as the cubic curve calls its key routines);
// copied in place, VC7 assigns other registers to the t == 0 exit.
// Position on the whole curve for t in 0..1: the two ends are keys, in between the segment and
// the fraction come from t * scale.
void __stdcall CLinearCurve::GetPoint(D3DVECTOR4 * out, float t) {
	if (t != 0.0f) {
		if (t != 1.0f) {
			float position = t * this->scale;
			int segment = tint(position);
			SetCurrentSegment(this->keys, segment);
			InterpolateLinear(this->keys, (float *)out, position - segment);
		} else {
			CopyKey(out, this->keys->first + this->keys->stride * this->keys->last);
		}
	} else {
		CopyKey(out, this->keys->first);
	}
}

// Address: 0x0015F580
// Status: matching
HRESULT __stdcall CLinearCurve::QueryInterface(const IID * riid, void * * ppvObject) {
	if (!memcmp(riid, &g_iidLinearCurve, sizeof(IID)) || !memcmp(riid, &IID_IUnknown, sizeof(IID))) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = NULL;
	return E_NOINTERFACE;
}

// Address: 0x0015F5E0
// Status: matching
// The index of the current segment (the keys around it start one before it: key1 is its start).
UINT __stdcall CCubicCurveBase::GetSegment() {
	CurveKeys * keys = this->keys;
	return (UINT)(keys->key1 - keys->first) / keys->stride;
}

// Address: 0x0015F600
// Status: matching
// out = *src (16 bytes)
void __fastcall CopyVector16(float * out, const float * src) {
	_mm_storeu_ps(out, _mm_loadu_ps(src));
}

// Address: 0x0015F610
// Status: matching
// out = the last key
void __fastcall CopyLastKey(float * out, CurveKeys * keys) {
	_mm_storeu_ps(out, _mm_loadu_ps((float *)(keys->first + (int)(keys->last * (int)keys->stride))));
}

// Address: 0x0015F630
// Status: matching
// Makes segment `segment` the current one: the four keys around it, the first and the last
// segment repeating their end key.
void __fastcall SetCubicSegment(CurveKeys * keys, int segment) {
	int lastSegment = keys->last - 1;
	int stride = keys->stride;
	BYTE * key = keys->first + segment * stride;
	if (segment == 0) {
		keys->key0 = key;
		keys->key1 = key;
		keys->key2 = key + stride;
		keys->key3 = key + stride * 2;
	} else if (segment == lastSegment) {
		keys->key0 = key - stride;
		keys->key1 = key;
		keys->key2 = key + stride;
		keys->key3 = key + stride;
	} else if (segment < lastSegment) {
		keys->key0 = key - stride;
		keys->key1 = key;
		keys->key2 = key + stride;
		keys->key3 = key + stride * 2;
	}
}

// Address: 0x0015F6B0
// Status: matching
// Cubic interpolation of the current segment: out = sum of the four keys, each times its weight
// from the table at the position 255 * t.
void __fastcall InterpolateCubic(CurveKeys * keys, float * out, float t) {
	int i = _mm_cvtt_ss2si(_mm_set_ss(255.0f * t));
	const float * w = keys->weights + i * 4;
	__m128 r = _mm_add_ps(
		_mm_add_ps(_mm_mul_ps(_mm_loadu_ps((float *)keys->key0), _mm_set1_ps(w[0])),
		           _mm_mul_ps(_mm_loadu_ps((float *)keys->key1), _mm_set1_ps(w[1]))),
		_mm_add_ps(_mm_mul_ps(_mm_loadu_ps((float *)keys->key2), _mm_set1_ps(w[2])),
		           _mm_mul_ps(_mm_loadu_ps((float *)keys->key3), _mm_set1_ps(w[3]))));
	_mm_storeu_ps(out, r);
}

// Address: 0x0015F730
// Status: matching
void __stdcall CCubicCurveBase::SelectSegment(int segment) {
	SetCubicSegment(this->keys, segment);
}

// Address: 0x0015F750
// Status: matching
void __stdcall CCubicCurveBase::InterpolateSegment(float * out, float t) {
	InterpolateCubic(this->keys, out, t);
}

// Address: 0x0015F770
// Status: matching
// The cubic counterpart of the linear curve's slot 8. At t = 0 the original hands the descriptor itself
// (not its first key) to the 16 byte copy.
void __stdcall CCubicCurve::GetPoint(D3DVECTOR4 * out, float t) {
	if (t != 0.0f) {
		if (t != 1.0f) {
			float position = t * this->scale;
			int segment = tint(position);
			SetCubicSegment(this->keys, segment);
			InterpolateCubic(this->keys, (float *)out, position - segment);
		} else {
			CopyLastKey((float *)out, this->keys);
		}
	} else {
		static const __declspec(align(16)) float origin[4] = { 0 };
		CopyVector16((float *)out, origin);
	}
}

// Address: 0x0015F800
// Status: matching
HRESULT __stdcall CCubicCurve::QueryInterface(const IID * riid, void * * ppvObject) {
	if (!memcmp(riid, &g_iidCubicCurve, sizeof(IID)) || !memcmp(riid, &IID_IUnknown, sizeof(IID))) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = NULL;
	return E_NOINTERFACE;
}

// Address: 0x0015F860
// Status: matching
// Slot 3 of the cubic curve: the shared initializer, then the weights. The first object makes the
// table (4096 bytes, 256 sets of the weights of the cubic through the points at -1, 0, 1, 2 for
// the parameter i / 256, computed through the scratch float g_weightScratch: the bits of 1 + i / 256
// are built from the integer); the others share it.
HRESULT __stdcall CCubicCurve::Initialize(void * points, UINT stride, UINT count) {
	HRESULT hr = this->InitKeys(points, stride, count);
	if (hr < 0) {
		return hr;
	}
	if (g_cubicCurveCount == 0) {
		float (*weights)[4] = (float (*)[4])VirtualAlloc(NULL, 0x1000, 0x3000, 4);
		if (weights != NULL) {
			memset(weights, 0, 0x1000);
		}
		g_cubicWeights = (float *)weights;
		if (weights != NULL) {
			float (*w)[4] = weights;
			for (UINT i = 0; i < 256; w++, i++) {
				*(DWORD *)&g_weightScratch = (i | 0x7F00) << 15;
				g_weightScratch = g_weightScratch - 1.0f;
				float a = g_weightScratch - 1.0f;
				float b = g_weightScratch - 2.0f;
				float c = g_weightScratch + 1.0f;
				float w0 = -(g_weightScratch * b * a);
				(*w)[0] = w0 * 0.16666667f;
				(*w)[1] = c * b * a * 0.5f;
				float w2 = -(g_weightScratch * c * b);
				(*w)[2] = w2 * 0.5f;
				(*w)[3] = g_weightScratch * c * a * 0.16666667f;
			}
		} else {
			return E_OUTOFMEMORY;
		}
	}
	this->keys->weights = g_cubicWeights;
	g_cubicCurveCount++;
	return S_OK;
}

// Address: 0x0015F9A0
// Status: matching
// Called by the destructor of the cubic curve: the last one frees the shared weights.
void __stdcall CCubicCurve::ReleaseWeights() {
	if (--g_cubicCurveCount == 0 && g_cubicWeights != NULL) {
		VirtualFree(g_cubicWeights, 0, 0x8000);
		g_cubicWeights = NULL;
	}
}

// Address: 0x0015F9D0
// Status: matching
// The default vertical blank callback: counts the blanks.
void __stdcall incrementFrameCount() {
	g_vblankCount++;
}

// Address: 0x0015F9E0
// Status: matching
// 0 selects the counting callback, -1 removes the callback.
void __stdcall setVBlankCallback(D3DVBLANKCALLBACK callback) {
	if (callback == NULL) {
		callback = (D3DVBLANKCALLBACK)incrementFrameCount;
	} else if (callback == (D3DVBLANKCALLBACK)-1) {
		callback = NULL;
	}
	D3DDevice_SetVerticalBlankCallback(callback);
}

// Address: 0x0015FA10
// Status: matching
UINT __cdecl getVblankCount() {
	return g_vblankCount;
}

// Address: 0x0015FA20
// Status: matching
// Assembly: the fill behind its ret is the assembler's (a jmp over a lea), not the compiler's nops.
ULONGLONG __cdecl rdtsc() {
	return __rdtsc();
}

// Address: 0x0015FA30
// Status: matching
BOOL __cdecl IsSameIID(const IID * a, const IID * b) {
	if (a == b) {
		return TRUE;
	}
	return memcmp(a, b, sizeof(IID)) == 0;
}

// The interface ids of the two curves, behind their vtables.
// Address: 0x001E1804
const IID g_iidCubicCurve = { 0xc0399bc9, 0x594e, 0x4d5d, { 0xa8, 0x31, 0xf8, 0x9f, 0x9d, 0xee, 0x3a, 0x95 } };

// Address: 0x001E1814
const IID g_iidLinearCurve = { 0x7a333cdb, 0x8a29, 0x4b21, { 0xa3, 0x7f, 0x75, 0x3, 0x10, 0x83, 0x88, 0x3 } };

// The counts and the shared weights of the curves, and the vertical blank count.
// Address: 0x00265154
int g_linearCurveCount = 0;

// Address: 0x00265158
int g_curveScratch_MAYBE[4] = {0};

// Address: 0x00265168
int g_cubicCurveCount = 0;

// Address: 0x0026516C
float * g_cubicWeights = 0;

// Address: 0x00265170
float g_weightScratch = 0.0f;

// Address: 0x00265174
UINT g_vblankCount = 0;
