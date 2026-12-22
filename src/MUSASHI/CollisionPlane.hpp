/* JSRF Decompilation: MUSASHI/CollisionPlane.hpp
MUSASHI's collision geometry (CollisionPlane.cpp): a plane, a plane through three points and a segment, all of SSE
vectors padded to 16 bytes, and the helpers that test and build them. */

#ifndef COLLISIONPLANE_HPP
#define COLLISIONPLANE_HPP

#include <xtl.h>

// A plane: a point on it, its distance term and the unit normal (0x20 bytes)
struct CollisionPlane {
	D3DVECTOR point;    // 0x00
	float     distance; // 0x0C, dot(point, normal)
	D3DVECTOR normal;   // 0x10
	DWORD     flags_MAYBE;
};

// A plane through three points (0x30 bytes), built by MakeTriangle
struct TrianglePlane : CollisionPlane {
	float *   cornerB;      // 0x20 second and third point (MakeTriangle)
	float *   cornerC;
	DWORD     pad_0x28[2];
};

// The line where two planes meet (0x20 bytes, filled by IntersectPlanes): a point and a direction
struct PlaneLine {
	D3DVECTOR point;     // 0x00
	DWORD     unused_0x0C;
	D3DVECTOR direction; // 0x10
	DWORD     unused_0x1C;
};

// A segment (0x30 bytes): the start, the direction and the end
struct SegmentRecord {
	D3DVECTOR start;     // 0x00
	DWORD     unused_0x0C;
	D3DVECTOR direction; // 0x10
	DWORD     unused_0x1C;
	D3DVECTOR end;       // 0x20
	DWORD     unused_0x2C;

	SegmentRecord() {}
};

// The helpers take their points, planes and segments as float pointers.
BOOL __fastcall IsPointBetween(float * segment, float * point);
float __fastcall DistanceToLine(float * out, float * point, float * segment);
void __cdecl MakeSegment(float * out, float * from, float * to);
BOOL __fastcall IsInTriangle(float * plane, float * point);
float __fastcall DistanceToPlane(float * out, float * point, float * plane);
void __cdecl MakePlane(float * plane, float * vertex0, float * vertex1, float * vertex2);
void __cdecl MakeTriangle(float * plane, float * vertex0, float * vertex1, float * vertex2);
float __cdecl DistanceBetweenLines(float * closestA, float * closestB, float * lineA, float * lineB);
BOOL __fastcall IntersectLinePlane(float * out, float * line, float * plane);
void __cdecl MakeLine(float * out, float * from_MAYBE, float * to_MAYBE);
BOOL __fastcall AreParallel(float * first_MAYBE, float * second_MAYBE);

#endif
