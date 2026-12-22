/* JSRF Decompilation: MUSASHI/MatrixStack.asm: Smilebit's matrix stack, written in
   x86 assembly, as C++ Each function does what the assembly does, in the same order of
   floating-point operations: the packed ones on a Vec4 (a row of a matrix is
   one Vec4, a coefficient is splatted over four lanes and multiplied into a row; the sums add in the same
   order), the scalar ones in float. The Pentium III's rcpss and rsqrtss are piii.h's. The x87 loads and stores of
   a float (LookAt, GetTranslate, SetTranslate) move the value unchanged, so they are float copies here.

   The matrices are rows of four floats, 16 floats a matrix; the stack's top is **g_lplpCurrentMatrix, which
   PushMatrix and PopMatrix move by 16 floats. Rotate uses the first matrix of the stack's base as its scratch
   space, and LookAt the statically allocated matrix g_lpMMatrixLookAt and g_MMatrixScratchVectors. */

#include <xtl.h>
#include <string.h>
#include "MMatrix.hpp"
#include "MMath.hpp"
#include "piii.h"
#include "vec4.h"

extern float g_MMatrixScratchVectors[2][4];   // MUSASHI/MMatrix.cpp
extern float const g_fThrees[];   // MUSASHI/MMatrix.cpp
extern float * g_lpMatrixStackBase;   // MUSASHI/MMatrix.cpp
extern float * * g_lplpCurrentMatrix;   // MUSASHI/MMatrix.cpp

#define S g_MMatrixScratchVectors

static inline float * CurrentMatrix() { return *g_lplpCurrentMatrix; }
static inline Vec4 Row(const float * m, int row) { return Load4(m + row * 4); }
static inline void SetRow(float * m, int row, Vec4 v) { Store4(m + row * 4, v); }

// The sine and cosine of a 16-bit angle: the table's pair at byte offset (angle >> 1) & 0x7ff8
static inline const MGLSINCOS * SinCosOf(int angle) {
	return (const MGLSINCOS *)((const char *)s_lpSinCosTable + ((angle >> 1) & 0x7ff8));
}

// The matrix as the identity, its rows 0 to 2 (the rotation, with the zeros of the last column), or all four
static inline void SetIdentityRotation(float * m) {
	m[0] = 1.0f; m[1] = 0.0f; m[2] = 0.0f; m[3] = 0.0f;
	m[4] = 0.0f; m[5] = 1.0f; m[6] = 0.0f; m[7] = 0.0f;
	m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f; m[11] = 0.0f;
}

// Address: 0x001BA8A0
// Replace the top of the stack with an identity matrix
void __cdecl IdentityMatrix() {
	float * m = CurrentMatrix();
	SetIdentityRotation(m);
	m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

// Address: 0x001BA8F0
// Replace the top of the stack with the given matrix
void __fastcall LoadMatrix(float * p0) {
	float * m = CurrentMatrix();
	Vec4 r0 = Row(p0, 0), r1 = Row(p0, 1), r2 = Row(p0, 2), r3 = Row(p0, 3);
	SetRow(m, 0, r0); SetRow(m, 1, r1); SetRow(m, 2, r2); SetRow(m, 3, r3);
}

// Address: 0x001BA950
// Copy the top of the matrix stack to out
void __fastcall StoreMatrix(float * p0) {
	float * m = CurrentMatrix();
	Vec4 r0 = Row(m, 0), r1 = Row(m, 1), r2 = Row(m, 2), r3 = Row(m, 3);
	SetRow(p0, 0, r0); SetRow(p0, 1, r1); SetRow(p0, 2, r2); SetRow(p0, 3, r3);
}

// Address: 0x001BA9B0
float * __cdecl GetCurrentMatrixPointer() {
	return CurrentMatrix();
}

// Address: 0x001BA9C0
// Push a new matrix onto the stack, a copy of the previous top
void __fastcall PushMatrix() {
	float * * slot = g_lplpCurrentMatrix;
	float * m = *slot;
	float * pushed = m + 16;
	*slot = pushed;
	Vec4 r0 = Row(m, 0), r1 = Row(m, 1), r2 = Row(m, 2), r3 = Row(m, 3);
	SetRow(pushed, 0, r0); SetRow(pushed, 1, r1); SetRow(pushed, 2, r2); SetRow(pushed, 3, r3);
}

// Address: 0x001BAA00
// Push an identity matrix onto the stack
void __cdecl PushIdentityMatrix() {
	float * * slot = g_lplpCurrentMatrix;
	float * m = *slot + 16;
	*slot = m;
	SetIdentityRotation(m);
	m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

// Address: 0x001BAA50
// Remove the top of the matrix stack
void __fastcall PopMatrix() {
	float * * slot = g_lplpCurrentMatrix;
	*slot = *slot - 16;
}

// Address: 0x001BAA60
// Set the translation of the current matrix to (x, y, z) taken through the matrix: row 3 + x * row 0 + (y * row 1 +
// z * row 2)
void __cdecl SetTranslateTransformed(float p0, float p1, float p2) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p0) * Row(m, 0);
	Vec4 y = Splat(p1) * Row(m, 1);
	Vec4 z = Splat(p2) * Row(m, 2);
	x = x + Row(m, 3);
	y = y + z;
	SetRow(m, 3, x + y);
}

// Address: 0x001BAAA0
void __fastcall SetTranslateTransformedCoord(float * p0) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p0[0]), y = Splat(p0[1]), z = Splat(p0[2]);
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	x = x + Row(m, 3);
	y = y + z;
	SetRow(m, 3, x + y);
}

// Address: 0x001BAAE0
// Subtract v taken through the matrix from the translation: row 3 - x * row 0 - (y * row 1 + z * row 2)
void __fastcall TranslateTransformed(float * p0) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p0[0]), y = Splat(p0[1]), z = Splat(p0[2]);
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	Vec4 t = Row(m, 3);
	t = t - x;
	y = y + z;
	SetRow(m, 3, t - y);
}

// Address: 0x001BAB20
// Apply the matrix to v and store the result in out. A null v is the zero vector: the translation.
void __fastcall TransformVertex(float * p0, float * p1) {
	float * m = CurrentMatrix();
	if (p1 == NULL) {
		float x = m[12], y = m[13], z = m[14];
		p0[0] = x; p0[1] = y; p0[2] = z;
		return;
	}
	Vec4 x = Splat(p1[0]), y = Splat(p1[1]), z = Splat(p1[2]);
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	x = x + Row(m, 3);
	y = y + z;
	x = x + y;
	Store3(p0, x);
}

// Address: 0x001BABA0
// Transform n 3D vectors from the src member to the dst member: four floats a vertex are written (the last one is
// the matrix's own, 1 for an affine one), the members stepping by their strides in bytes. The assembly counts n
// down before it tests, so that 0 is 2^32 vertices.
void __fastcall TransformVertices(MGLTRANSFORMVERTICES * p0, DWORD p1) {
	char * dst = (char *)p0->m_lpfDst;
	const char * src = (const char *)p0->m_lpfSrc;
	int dstStride = (int)(size_t)p0->m_lpfDstStrideBytes;
	int srcStride = (int)(size_t)p0->m_lpfSrcStrideBytes;
	const float * m = CurrentMatrix();
	DWORD n = p1;
	do {
		const float * v = (const float *)src;
		Vec4 x = Splat(v[0]), y = Splat(v[1]), z = Splat(v[2]);
		x = x * Row(m, 0);
		y = y * Row(m, 1);
		z = z * Row(m, 2);
		x = x + Row(m, 3);
		y = y + z;
		x = x + y;
		Store4(dst, x);
		src += srcStride;
		dst += dstStride;
	} while (--n != 0);
}

// Address: 0x001BAC00
// Apply the linear part of the current matrix to v, storing the result in out
void __fastcall TransformNormal(float * p0, float * p1) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p1[0]), y = Splat(p1[1]), z = Splat(p1[2]);
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	x = x + y;
	x = x + z;
	Store3(p0, x);
}

// Address: 0x001BAC50
// Rotate the current matrix by three 16-bit angles (about z, then y, then x)
void __fastcall RotateCoord(int * p0, int p1) {
	int ax = p0[0], ay = p0[1], az = p0[2];
	RotateZ(az);
	RotateY(ay);
	RotateX(ax);
}

// Address: 0x001BAC70
// Rotate the current matrix by the given 16-bit angle about the axis (Rodrigues' formula). The stack's base
// holds the rotation as it is made (its first matrix), and the cosine goes to scratchVectors[0][0]. The four
// floats read at the rotation are its axis and its angle as a bit pattern, so the fourth lane is nonsense that is
// written to the base's last column, as the assembly does.
void __fastcall Rotate(MGLROTATE * p0) {
	const D3DVECTOR4 * one = g_lpMMatrix1Vector;
	const MGLSINCOS * sc = SinCosOf(p0->angle);
	float cs = sc->cos, sn = sc->sin;
	float * b = g_lpMatrixStackBase;
	S[0][0] = cs;

	Vec4 oneMinusCos = Load4(&one->x);
	Vec4 axis = Load4(p0);
	Vec4 sine = Splat(sn);
	oneMinusCos = oneMinusCos - Splat(cs);
	sine = sine * axis;
	oneMinusCos = oneMinusCos * axis;
	SetRow(b, 3, sine);
	Vec4 ax = Splat(axis.x), ay = Splat(axis.y), az = Splat(axis.z);
	ax = ax * oneMinusCos;
	ay = ay * oneMinusCos;
	az = az * oneMinusCos;
	SetRow(b, 0, ax);
	SetRow(b, 1, ay);
	SetRow(b, 2, az);

	float * m = CurrentMatrix();
	Vec4 a, c, d;
	a = Splat(b[0] + S[0][0]);
	c = Splat(b[1] + b[14]);
	d = Splat(b[2] - b[13]);
	a = a * Row(m, 0);
	c = c * Row(m, 1);
	d = d * Row(m, 2);
	a = a + c;
	a = a + d;

	Vec4 e, f, g;
	e = Splat(b[4] - b[14]);
	f = Splat(b[5] + S[0][0]);
	g = Splat(b[6] + b[12]);
	e = e * Row(m, 0);
	f = f * Row(m, 1);
	g = g * Row(m, 2);
	e = e + f;
	e = e + g;

	Vec4 h, i, j;
	h = Splat(b[8] + b[13]);
	i = Splat(b[9] - b[12]);
	j = Splat(b[10] + S[0][0]);
	h = h * Row(m, 0);
	i = i * Row(m, 1);
	j = j * Row(m, 2);
	h = h + i;
	h = h + j;

	SetRow(m, 0, a);
	SetRow(m, 1, e);
	SetRow(m, 2, h);
}

// Address: 0x001BADB0
// Multiply m and the matrix at the top of the stack, replacing the latter: each row of m (a, b, c) makes
// a * row 0 + b * row 1 + c * row 2 of the old top, the translation row also + d * row 3
void __fastcall MultiMatrix(float * p0) {
	float * m = CurrentMatrix();
	Vec4 r0 = Row(m, 0), r1 = Row(m, 1), r2 = Row(m, 2), r3 = Row(m, 3);
	for (int k = 0; k < 3; k++) {
		Vec4 x = Splat(p0[k * 4 + 0]), y = Splat(p0[k * 4 + 1]), z = Splat(p0[k * 4 + 2]);
		x = x * r0;
		y = y * r1;
		z = z * r2;
		x = x + y;
		x = x + z;
		SetRow(m, k, x);
	}
	Vec4 x = Splat(p0[12]), y = Splat(p0[13]), z = Splat(p0[14]), w = Splat(p0[15]);
	x = x * r0;
	y = y * r1;
	z = z * r2;
	w = w * r3;
	x = x + y;
	z = z + w;
	x = x + z;
	SetRow(m, 3, x);
}

// Address: 0x001BAE90
// Multiply the matrix at the top of the stack and m, replacing the former (MultiMatrix with the order swapped): each
// row of the old top (a, b, c) makes a * row 0 + b * row 1 + c * row 2 of m, the translation row also + d * row 3
void __fastcall MultiMatrixReverse(float * p0) {
	float * m = CurrentMatrix();
	Vec4 r0 = Row(p0, 0), r1 = Row(p0, 1), r2 = Row(p0, 2), r3 = Row(p0, 3);
	for (int k = 0; k < 3; k++) {
		Vec4 x = Splat(m[k * 4 + 0]), y = Splat(m[k * 4 + 1]), z = Splat(m[k * 4 + 2]);
		x = x * r0;
		y = y * r1;
		z = z * r2;
		x = x + y;
		x = x + z;
		SetRow(m, k, x);
	}
	Vec4 x = Splat(m[12]), y = Splat(m[13]), z = Splat(m[14]), w = Splat(m[15]);
	x = x * r0;
	y = y * r1;
	z = z * r2;
	w = w * r3;
	x = x + y;
	z = z + w;
	x = x + z;
	SetRow(m, 3, x);
}

// The matrix of g_lpMMatrixLookAt: nine of its floats set (the others kept), then multiplied into the current one
static void LookAtRotation(float a, float b, float c, float d, float e, float f, float g, float h, float i) {
	float * l = g_lpMMatrixLookAt;
	l[0] = a; l[1] = b; l[2] = c;
	l[4] = d; l[5] = e; l[6] = f;
	l[8] = g; l[9] = h; l[10] = i;
	MultiMatrixReverse(l);
}

// Address: 0x001BAF70
// Subtracts from from the translation of the current matrix, then multiplies in two or three rotations made in
// g_lpMMatrixLookAt (which turn the direction to - from toward an axis, by the Pentium III's reciprocal square
// roots of the squares, kept in the scratch vectors), then the angle about z
void __fastcall LookAt(float * p0, float * p1, int p2) {
	float * m = CurrentMatrix();
	{
		float x = m[12], y = m[13], z = m[14];
		x = x - p0[0];
		y = y - p0[1];
		z = z - p0[2];
		m[12] = x; m[13] = y; m[14] = z;
	}
	float dx = p1[0] - p0[0], dy = p1[1] - p0[1], dz = p1[2] - p0[2];
	S[1][2] = dx; S[0][1] = dy; S[1][0] = dz;
	float xx = dx * dx, yy = dy * dy, zz = dz * dz;
	S[1][3] = xx; S[0][2] = yy; S[1][1] = zz;

	float r = ReciprocalSqrt(xx + zz);
	if (!(r > g_fThrees[0])) {
		// the direction turns about y first
		S[0][3] = Reciprocal(r);
		float u = r * S[1][2], w = r * S[1][0];
		LookAtRotation(w, 0.0f, u, 0.0f, 1.0f, 0.0f, -u, 0.0f, w);
		float t = S[1][3];
		t = t + S[0][2];
		t = t + S[1][1];
		float r2 = ReciprocalSqrt(t);
		float v = r2 * S[0][1], q = r2 * S[0][3];
		LookAtRotation(1.0f, 0.0f, 0.0f, 0.0f, q, v, 0.0f, -v, q);
	} else {
		// the direction turns about x first, from the squares of y and z
		r = ReciprocalSqrt(yy + zz);
		S[0][3] = Reciprocal(r);
		float u = r * S[0][1], w = r * S[1][0];
		LookAtRotation(1.0f, 0.0f, 0.0f, 0.0f, w, u, 0.0f, -u, w);
		float t = S[1][3];
		t = t + S[0][2];
		t = t + S[1][1];
		float r2 = ReciprocalSqrt(t);
		float v = r2 * S[1][2], q = r2 * S[0][3];
		LookAtRotation(q, 0.0f, v, 0.0f, 1.0f, 0.0f, -v, 0.0f, q);
	}

	if (p2 == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(p2);
	float sn = sc->sin, cs = sc->cos;
	float * l = g_lpMMatrixLookAt;
	l[2] = 0.0f; l[6] = 0.0f; l[8] = 0.0f; l[9] = 0.0f; l[10] = 1.0f;
	l[0] = cs;
	l[5] = cs;
	l[4] = sn;
	l[1] = -sn;
	MultiMatrixReverse(l);
}

// Address: 0x001BB230
// Scale the current matrix by the given value in each dimension
void __cdecl Scale(float p0, float p1, float p2) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p0), y = Splat(p1), z = Splat(p2);
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	SetRow(m, 0, x); SetRow(m, 1, y); SetRow(m, 2, z);
}

// Address: 0x001BB270
void __fastcall ScaleCoord(float * p0) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p0[0]), y = Splat(p0[1]), z = Splat(p0[2]);
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	SetRow(m, 0, x); SetRow(m, 1, y); SetRow(m, 2, z);
}

// Address: 0x001BB2B0
// Scale the current matrix's three rows by the given value
void __cdecl ProportionalScale(float p0) {
	float * m = CurrentMatrix();
	Vec4 x = Splat(p0), y = x, z = x;
	x = x * Row(m, 0);
	y = y * Row(m, 1);
	z = z * Row(m, 2);
	SetRow(m, 0, x); SetRow(m, 1, y); SetRow(m, 2, z);
}

// Address: 0x001BB2E0
// Rotate the current matrix by the given 16-bit angle about the x-axis: row 1 = cos * row 1 + sin * row 2, row 2 =
// cos * row 2 - sin * row 1. Zero is no rotation.
void __fastcall RotateX(int p0) {
	if (p0 == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(p0);
	float * m = CurrentMatrix();
	Vec4 cs = Splat(sc->cos), sn = Splat(sc->sin);
	Vec4 cs2 = cs, sn2 = sn;
	cs = cs * Row(m, 1);
	sn = sn * Row(m, 2);
	cs2 = cs2 * Row(m, 2);
	sn2 = sn2 * Row(m, 1);
	cs = cs + sn;
	cs2 = cs2 - sn2;
	SetRow(m, 1, cs);
	SetRow(m, 2, cs2);
}

// Address: 0x001BB330
// About the y-axis: row 0 = cos * row 0 - sin * row 2, row 2 = cos * row 2 + sin * row 0
void __fastcall RotateY(int p0) {
	if (p0 == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(p0);
	float * m = CurrentMatrix();
	Vec4 cs = Splat(sc->cos), sn = Splat(sc->sin);
	Vec4 cs2 = cs, sn2 = sn;
	cs = cs * Row(m, 0);
	sn = sn * Row(m, 2);
	cs2 = cs2 * Row(m, 2);
	sn2 = sn2 * Row(m, 0);
	cs = cs - sn;
	cs2 = cs2 + sn2;
	SetRow(m, 0, cs);
	SetRow(m, 2, cs2);
}

// Address: 0x001BB380
// About the z-axis: row 0 = cos * row 0 + sin * row 1, row 1 = cos * row 1 - sin * row 0
void __fastcall RotateZ(int p0) {
	if (p0 == 0)
		return;
	const MGLSINCOS * sc = SinCosOf(p0);
	float * m = CurrentMatrix();
	Vec4 cs = Splat(sc->cos), sn = Splat(sc->sin);
	Vec4 cs2 = cs, sn2 = sn;
	cs = cs * Row(m, 0);
	sn = sn * Row(m, 1);
	cs2 = cs2 * Row(m, 1);
	sn2 = sn2 * Row(m, 0);
	cs = cs + sn;
	cs2 = cs2 - sn2;
	SetRow(m, 0, cs);
	SetRow(m, 1, cs2);
}

// Address: 0x001BB3D0
// Set the non-translation part of the current matrix (its first three rows) to the identity
void __cdecl IdentityRotate() {
	SetIdentityRotation(CurrentMatrix());
}

// Address: 0x001BB410
// Pull the translation vector from the current matrix
void __fastcall GetTranslate(float * p0) {
	const float * m = CurrentMatrix();
	float x = m[12], y = m[13], z = m[14];
	p0[0] = x; p0[1] = y; p0[2] = z;
}

// Address: 0x001BB430
// Set the translation part of the current matrix (the zero vector for null)
void __fastcall SetTranslate(float * p0) {
	float * m = CurrentMatrix();
	if (p0 == NULL) {
		m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f;
		return;
	}
	float x = p0[0], y = p0[1], z = p0[2];
	m[12] = x; m[13] = y; m[14] = z;
}

// Address: 0x001BB460
// Invert the current matrix in place, by Gauss-Jordan elimination on its first three columns (the original's pivots are
// the Pentium III's reciprocal estimates)
void __cdecl InverseMatrix() {
	float * m = CurrentMatrix();
	for (int c = 0; c < 3; c++) {
		// the pivot row, scaled by the pivot's reciprocal, which takes the pivot's place
		float * pivotRow = m + c * 4;
		float r = Reciprocal(pivotRow[c]);
		Vec4 pivot = Load4(pivotRow) * Splat(r);
		(&pivot.x)[c] = r;
		SetRow(m, c, pivot);
		// the others: each less the pivot row times its float in the pivot's column, which counts as zero
		for (int k = 0; k < 4; k++) {
			if (k == c)
				continue;
			float * row = m + k * 4;
			float first = row[c];
			row[c] = 0.0f;
			SetRow(m, k, Load4(row) - Splat(first) * pivot);
		}
	}
}

// Address: 0x001BB5E0
// Turn the current matrix into its transpose
void __cdecl TransposeMatrix() {
	float * m = CurrentMatrix();
	for (int i = 0; i < 4; i++) {
		for (int j = i + 1; j < 4; j++) {
			float a = m[i * 4 + j], b = m[j * 4 + i];
			m[j * 4 + i] = a;
			m[i * 4 + j] = b;
		}
	}
}

// Address: 0x001BB630
// Shift the current matrix's translation by a along its x, y or z axis: row 3 = a * row k + row 3
static inline void TranslateAlong(float a, int k) {
	float * m = CurrentMatrix();
	Vec4 v = Splat(a) * Row(m, k);
	SetRow(m, 3, v + Row(m, 3));
}

void __cdecl TranslateX(float p0) { TranslateAlong(p0, 0); }   // Address: 0x001BB630
void __cdecl TranslateY(float p0) { TranslateAlong(p0, 1); }   // Address: 0x001BB650
void __cdecl TranslateZ(float p0) { TranslateAlong(p0, 2); }   // Address: 0x001BB670
