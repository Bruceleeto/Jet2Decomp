#include "vertex.h"
#include <math.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include "../../src/MUSASHI/Renderer.hpp"
#include "../profile.h"

VertexState g_vertexState;

// ---- reading vertices ----

namespace {

const int N = 16;   // vertices a program runs at once: one lane of each component
typedef float Lane[N] __attribute__((aligned(16)));

UINT TypeSize(BYTE type) {
	UINT n = type >> 4;
	switch (type & 15) {
	case 0: return 4;                         // a colour
	case 1: case 5: return 2 * n;             // shorts
	case 2: return type == 0x72 ? 12 : 4 * n; // floats
	case 4: return n;                         // bytes
	case 6: return 4;
	default: return 0;
	}
}

// Not memcpy, which is a call on the SH4 for as little as this
inline void Copy3(float * to, const float * from) { to[0] = from[0], to[1] = from[1], to[2] = from[2]; }
inline void Copy4(float * to, const float * from) { to[0] = from[0], to[1] = from[1], to[2] = from[2], to[3] = from[3]; }

enum { PIECE = 32 };                         // vertices read at once
// The vertices listed of a stream: where they are, or unpacked
struct Piece {
	const uint8_t * data;
	UINT stride;
	const UINT * at;
};
Piece ReadPiece(const VertexStream * streams, UINT stream, const UINT * list, UINT count) {
	static const UINT inOrder[PIECE] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 };
	static float unpacked[PIECE][16];
	const VertexStream & s = streams[stream];
	if (stream || s.stride) return { s.data, s.stride, list };
	UINT size = UnpackSome(s.data, list, count, unpacked);
	return { (const uint8_t *)unpacked, size, inOrder };
}
// Of count slots from the n-th listed on, the numbers in the streams
inline void Numbers(const Vertices & v, const UINT * slots, UINT n, UINT count, UINT * list) {
	for (UINT i = 0; i < count; i++) {
		UINT slot = slots ? slots[n + i] : n + i;
		list[i] = v.which ? v.which[slot] : v.first + slot;
	}
}

// One attribute of count vertices, to four floats each
void Fetch(const Piece & piece, UINT offset, BYTE type, UINT count, float (*out)[4]) {
	int n = std::min(type >> 4, 4);
	const uint8_t * data = piece.data + offset, * source;
	const UINT stride = piece.stride, * at = piece.at;
#define VERTICES for (UINT i = 0; i < count && (source = data + at[i] * stride, true); i++)
	switch (type) {
	case 0x40:
		VERTICES {
			DWORD c = *(const DWORD *)source;
			out[i][0] = (float)(int)(c >> 16 & 255) * (1 / 255.0f);
			out[i][1] = (float)(int)(c >> 8 & 255) * (1 / 255.0f);
			out[i][2] = (float)(int)(c & 255) * (1 / 255.0f);
			out[i][3] = (float)(int)(c >> 24) * (1 / 255.0f);
		}
		return;
	case 0x12: VERTICES out[i][0] = *(const float *)source, out[i][1] = out[i][2] = 0, out[i][3] = 1; return;
	case 0x22: VERTICES out[i][0] = ((const float *)source)[0], out[i][1] = ((const float *)source)[1], out[i][2] = 0, out[i][3] = 1; return;
	case 0x32: VERTICES Copy3(out[i], (const float *)source), out[i][3] = 1; return;
	case 0x42: VERTICES Copy4(out[i], (const float *)source); return;
	}
	VERTICES {
		out[i][0] = out[i][1] = out[i][2] = 0;
		out[i][3] = 1;
		switch (type & 15) {
		case 1: for (int k = 0; k < n; k++) out[i][k] = std::max(((const SHORT *)source)[k] / 32767.0f, -1.0f); break;
		case 5: for (int k = 0; k < n; k++) out[i][k] = ((const SHORT *)source)[k]; break;
		case 4: for (int k = 0; k < n; k++) out[i][k] = source[k] / 255.0f; break;
		case 6: {
			int32_t packed = *(const int32_t *)source;
			out[i][0] = (packed << 21 >> 21) / 1023.0f;
			out[i][1] = (packed << 10 >> 21) / 1023.0f;
			out[i][2] = (packed >> 22) / 511.0f;
			break;
		}
		}
	}
#undef VERTICES
}

// What a register holds that the vertex does not have
const float * Missing(int reg) {
	static const float white[4] = { 1, 1, 1, 1 }, zero[4] = { 0, 0, 0, 1 };
	return reg == 3 ? white : zero;
}

// ---- programs ----

struct Source { uint8_t kind, index, relative, negate, swizzle[4]; };   // kind: 0 zero, 1 temporary, 2 input, 3 constant
struct Op {
	uint8_t mac, ilu, macMask, macTo, iluMask, iluTo, outMask, out, outFromIlu;
	uint8_t macDirect, iluDirect;    // the registers its unit writes at once: 0 none, 1 temporaries, 2 outputs
	Source a, b, c;
};

uint32_t Field(uint32_t word, int low, int bits) { return word >> low & ((1u << bits) - 1); }

Source MakeSource(const DWORD * in, uint32_t negate, uint32_t swizzle, uint32_t temporary, uint32_t kind) {
	Source s = {};
	s.kind = kind;
	s.negate = negate;
	if (kind == 1) s.index = temporary < 13 ? temporary : 0;
	if (kind == 2) s.index = Field(in[1], 9, 4);
	if (kind == 3) {
		s.index = Field(in[1], 13, 8);
		s.relative = Field(in[3], 1, 1);
		if (s.index >= 192 && !s.relative) s.kind = 0;
	}
	for (int i = 0; i < 4; i++) s.swizzle[i] = swizzle >> (6 - 2 * i) & 3;
	return s;
}

}  // namespace

struct Code {
	std::vector<Op> ops;
	std::vector<uint8_t> used;   // the constants read by number
	uint32_t inputs;             // the registers read
	bool clears;                 // it reads a temporary before it writes it
};
struct VertexProgram {
	VertexLayout layout;
	Code all, place, rest;       // place: only what makes the position; rest: only what makes the others
	Skin skin;
	bool split;                  // whether those two are the less work, with most vertices needing no rest
};

namespace {

// The operands an operation reads, and which components of each (bit k: the k-th)
struct Reads { const Source * source[3]; int components[3]; };
Reads ReadsOf(const Op & op) {
	Reads r = {};
	int mask = op.macMask | (op.outFromIlu ? 0 : op.outMask), wanted = 0, iluMask = op.iluMask | (op.outFromIlu ? op.outMask : 0), ilu = 0;
	for (int k = 0; k < 4; k++) wanted |= (mask >> (3 - k) & 1) << k, ilu |= (iluMask >> (3 - k) & 1) << k;
	if (op.mac) {
		bool dot = op.mac >= 5 && op.mac <= 7;
		r.source[0] = &op.a, r.components[0] = op.mac == 13 ? 1 : op.mac == 5 || op.mac == 6 ? 7 : dot ? 15 : wanted;
		if (op.mac != 1 && op.mac != 3 && op.mac != 13) r.source[1] = &op.b, r.components[1] = op.mac == 5 ? 7 : dot ? 15 : wanted;
		if (op.mac == 3 || op.mac == 4) r.source[2] = &op.c, r.components[2] = wanted;
	}
	if (op.ilu) r.source[2] = &op.c, r.components[2] |= op.ilu == 1 ? ilu : op.ilu == 7 ? 11 : 1;
	return r;
}
int Registers(const Source & s, int components) {
	int read = 0;
	for (int k = 0; k < 4; k++) if (components >> k & 1) read |= 8 >> s.swizzle[k];
	return read;
}

// The operations that the wanted registers need, of all; masks as in the operations, 8 for x
Code MakeCode(const std::vector<Op> & all, int position, int others) {
	Code code = {};
	int temporaries[13] = {}, outputs[16] = {};
	bool address = false;
	temporaries[12] = position;
	for (int i = 3; i < 16; i++) outputs[i] = others;
	for (size_t n = all.size(); n--;) {
		Op op = all[n];
		int & out = op.out ? outputs[op.out] : temporaries[12];
		int macMask = op.macMask, iluMask = op.iluMask, outMask = op.outMask;
		op.macMask &= temporaries[op.macTo], op.iluMask &= temporaries[op.iluTo], op.outMask &= out;
		if (macMask) temporaries[op.macTo] &= ~macMask;
		if (iluMask) temporaries[op.iluTo] &= ~iluMask;
		out &= ~outMask;
		if (op.mac == 13 ? !address : !op.macMask && (op.outFromIlu || !op.outMask)) op.mac = 0;
		if (op.mac == 13) address = false;
		if (!op.iluMask && !(op.outFromIlu && op.outMask)) op.ilu = 0;
		if (!op.mac && !op.ilu) continue;
		Reads reads = ReadsOf(op);
		for (int i = 0; i < 3; i++) {
			const Source * s = reads.source[i];
			if (!s || !reads.components[i]) continue;
			if (s->kind == 1) temporaries[s->index] |= Registers(*s, reads.components[i]);
			if (s->kind == 3 && s->relative) address = true;
		}
		code.ops.push_back(op);
	}
	std::reverse(code.ops.begin(), code.ops.end());

	bool used[192] = {};
	int written[13] = {};
	for (Op & op : code.ops) {
		Reads reads = ReadsOf(op);
		for (int i = 0; i < 3; i++) {
			const Source * s = reads.source[i];
			if (!s) continue;
			if (s->kind == 1) code.clears |= (Registers(*s, reads.components[i]) & ~written[s->index]) != 0;
			if (s->kind == 2) code.inputs |= 1 << s->index;
			if (s->kind == 3 && !s->relative) used[s->index] = true;
		}
		// A result that goes to one register, which the operation does not read, needs no copy
		auto read = [&](int temporary) {
			for (const Source * s : { &op.a, &op.b, &op.c }) if (s->kind == 1 && s->index == temporary) return true;
			return false;
		};
		int macOut = op.outFromIlu ? 0 : op.outMask, iluOut = op.outFromIlu ? op.outMask : 0;
		if (op.macMask && !macOut) op.macDirect = read(op.macTo) ? 0 : 1;
		if (macOut && !op.macMask) op.macDirect = !op.out && read(12) ? 0 : 2;
		if (op.ilu == 1 && (op.macDirect || !(op.macMask | macOut))) {
			if (op.iluMask && !iluOut) op.iluDirect = read(op.iluTo) ? 0 : 1;
			if (iluOut && !op.iluMask) op.iluDirect = !op.out && read(12) ? 0 : 2;
		}
		written[op.macTo] |= op.macMask, written[op.iluTo] |= op.iluMask;
		if (!op.out) written[12] |= op.outMask;
	}
	code.clears |= (position & ~written[12]) != 0;
	for (int i = 0; i < 192; i++) if (used[i]) code.used.push_back(i);
	return code;
}

// ---- programs that only move vertices with bones ----

// What a component of a register holds, as far as Skin goes
enum Holds : uint8_t { UNWRITTEN, UNKNOWN, AN_INPUT, A_CONSTANT, AN_INDEX, A_SHARE, PLACE, PART_PLACE, TURNED, PART_TURNED, CLIP, LIGHT, SHADE, TINT, TERM };
struct Value {
	Holds holds;
	uint8_t reg, component;          // the input or constant; of PLACE, TURNED and CLIP the component is the row
	bool negative;
	int8_t bone;                     // the index's component it was moved by; -1: a constant matrix; 2: two of them, by the weight
	uint16_t by, plus;               // constants: of PLACE, along the normal; of CLIP, added
	Skin::Term term;
};
struct Matcher {
	Skin skin = {};
	Value r[13][4] = {}, o[16][4] = {};
	int address = -1, moved = NOT_MOVED;
	enum { NOT_MOVED = -2 };
	bool two = false;

	uint16_t Constant(const Value & v) { return v.holds == A_CONSTANT && !v.negative ? v.reg * 4 + v.component : NO_CONSTANT; }
	Value Read(const Source & s, int k) {
		int from = s.swizzle[k];
		Value v = { UNKNOWN };
		if (s.kind == 1) v = r[s.index][from];
		if (s.kind == 2) v.holds = AN_INPUT, v.reg = s.index, v.component = from;
		if (s.kind == 3 && !s.relative) v.holds = A_CONSTANT, v.reg = s.index, v.component = from;
		v.negative ^= s.negate != 0;
		return v;
	}
	// Components 0 to n - 1 of an operand are those of one thing in order
	bool Whole(const Source & s, int n, Value & v) {
		v = Read(s, 0);
		for (int k = 0; k < n; k++) {
			Value w = Read(s, k);
			if (w.holds != v.holds || w.reg != v.reg || w.component != k || w.negative || w.bone != v.bone || (w.by != v.by && k != 3)) return false;
		}
		return true;
	}
	bool Set(uint8_t & to, int value) { return to && to != value ? false : (to = value, true); }
	// All that it makes is of the same bones
	bool Same(int bone) { return moved != NOT_MOVED && moved != bone ? false : (moved = bone, true); }

	Value Product(const Op & op, int n) {
		Value none = { UNKNOWN }, a, v = { UNKNOWN };
		if (!Whole(op.a, n, a) || op.b.kind != 3 || op.b.negate) return none;
		for (int k = 0; k < n; k++) if (op.b.swizzle[k] != k) return none;
		int c = op.b.index;
		if (a.holds == AN_INPUT && c >= 100) {
			// by a row of a matrix: a position is input 0, all else a normal
			bool place = n == 4 && a.reg == 0;
			if (!place && (n != 3 || !Set(skin.normal, a.reg))) return none;
			if (!skin.bones) skin.bones = c, skin.still = !op.b.relative;
			if (skin.still == (op.b.relative != 0) || c < skin.bones || c > skin.bones + 3 || (op.b.relative && address < 0)) return none;
			v.holds = place ? PLACE : TURNED, v.component = c - skin.bones, v.bone = skin.still ? -1 : address, v.by = NO_CONSTANT;
			return v;
		}
		if (op.b.relative) return none;
		if (a.holds == PLACE && n == 4) {
			if (!skin.camera) skin.camera = c, skin.grow = a.by;
			if (c < skin.camera || c > skin.camera + 3 || a.by != skin.grow || !Same(a.bone)) return none;
			v.holds = CLIP, v.component = c - skin.camera, v.plus = NO_CONSTANT;
			return v;
		}
		if (a.holds == TURNED && n == 3) v.holds = LIGHT, v.reg = c, v.bone = a.bone;
		return v;
	}
	Value Multiply(const Value & a, const Value & b, bool swapped = false) {
		Value v = { UNKNOWN };
		if (a.holds == AN_INPUT && Constant(b) != NO_CONSTANT && b.reg == 96) v.holds = AN_INDEX, v.reg = a.reg, v.component = a.component, v.by = Constant(b);
		else if ((a.holds == PLACE || a.holds == TURNED) && !a.negative && b.holds == AN_INPUT && !b.negative && !b.component && Set(skin.weight, b.reg) && a.bone >= 0) {
			v = a, v.holds = a.holds == PLACE ? PART_PLACE : PART_TURNED;
		} else if (a.holds == A_CONSTANT && !a.negative && (b.holds == SHADE || (a.component == 3 && b.holds == A_CONSTANT && b.component == 1 && b.reg == 96))) {
			v.holds = TINT, v.reg = a.reg, v.component = a.component;
		} else if (!swapped) return Multiply(b, a, true);
		return v;
	}
	Value Add(const Value & a, const Value & c, bool swapped = false) {
		Value v = { UNKNOWN };
		if (a.holds == A_CONSTANT && !a.negative && a.reg == 96 && a.component == 1 && c.holds == AN_INPUT && c.negative && !c.component) v.holds = A_SHARE, v.reg = c.reg;
		else if (a.holds == AN_INPUT && !a.negative && Constant(c) != NO_CONSTANT) v.holds = TERM, v.term = { Skin::INPUT, a.reg, a.component, false, NO_CONSTANT, Constant(c) };
		else if (a.holds == CLIP && a.component == 3 && Constant(c) != NO_CONSTANT) v = a, v.plus = Constant(c);
		else if (!swapped) return Add(c, a, true);
		return v;
	}
	Value MultiplyAdd(const Value & a, const Value & b, const Value & c) {
		Value v = { UNKNOWN };
		uint16_t by = Constant(b), plus = Constant(c);
		if ((a.holds == PLACE || a.holds == TURNED) && !a.negative && b.holds == A_SHARE && !b.negative && b.reg == skin.weight && c.holds == (a.holds == PLACE ? PART_PLACE : PART_TURNED)
				&& c.component == a.component && a.bone >= 0 && a.bone != c.bone && !c.negative) {
			if (two && (skin.index[0] != c.bone || skin.index[1] != a.bone)) return v;
			two = true, skin.index[0] = c.bone, skin.index[1] = a.bone;
			v = a, v.bone = 2;
		} else if (a.holds == TURNED && !a.negative && c.holds == PLACE && !c.negative && a.component == c.component && a.bone == c.bone && by != NO_CONSTANT) {
			v = c, v.by = by;
		} else if (a.holds == LIGHT && a.negative && by != NO_CONSTANT && by == plus && Set(skin.light, a.reg) && (!skin.half || skin.half == by) && Same(a.bone)) {
			v.holds = SHADE, skin.half = by;
		} else if ((a.holds == LIGHT || (a.holds == TURNED && a.component < 3)) && by != NO_CONSTANT && plus != NO_CONSTANT && Same(a.bone)) {
			v.holds = TERM;
			v.term = { (uint8_t)(a.holds == LIGHT ? Skin::LIGHT : Skin::NORMAL), a.reg, a.component, a.negative, by, plus };
		}
		return v;
	}
	void Run(const std::vector<Op> & ops) {
		for (const Op & op : ops) {
			bool viewport = false;
			for (const Source * s : { &op.a, &op.b, &op.c }) viewport |= s->kind == 3 && !s->relative && (s->index == 58 || s->index == 59);
			if (viewport) continue;      // the device's own, at the end
			Value m[4], l[4];
			for (int k = 0; k < 4; k++) m[k] = l[k] = { UNKNOWN };
			for (int k = 0; k < 4; k++) {
				if (op.mac == 1) m[k] = Read(op.a, k);
				if (op.mac == 2) m[k] = Multiply(Read(op.a, k), Read(op.b, k));
				if (op.mac == 3) m[k] = Add(Read(op.a, k), Read(op.c, k));
				if (op.mac == 4) m[k] = MultiplyAdd(Read(op.a, k), Read(op.b, k), Read(op.c, k));
				if (op.ilu == 1) l[k] = Read(op.c, k);
			}
			if (op.mac == 5 || op.mac == 7) m[0] = m[1] = m[2] = m[3] = Product(op, op.mac == 5 ? 3 : 4);
			int next = address;
			if (op.mac == 13) {
				Value a = Read(op.a, 0);
				next = -1;
				if (a.holds == AN_INDEX && !a.negative && Set(skin.indices, a.reg) && (!skin.indexScale || skin.indexScale == a.by)) skin.indexScale = a.by, next = a.component;
			}
			for (int k = 0; k < 4; k++) {
				int bit = 8 >> k;
				if (op.macMask & bit) r[op.macTo][k] = m[k];
				if (op.iluMask & bit) r[op.iluTo][k] = l[k];
				if (op.outMask & bit) (op.out ? o[op.out] : r[12])[k] = op.outFromIlu ? l[k] : m[k];
			}
			address = next;
		}
	}
	bool TermOf(const Value & v, const VertexLayout & layout, Skin::Term & to) {
		to = {};
		if (v.holds == TERM) to = v.term;
		else if (v.holds == AN_INPUT && !v.negative) to = { Skin::INPUT, v.reg, v.component, false, NO_CONSTANT, NO_CONSTANT };
		else return v.holds == UNWRITTEN;
		const auto & slot = layout.slot[to.from];
		return to.kind != Skin::INPUT || (layout.present >> to.from & 1 && !slot.stream && (slot.type & 15) == 2 && slot.type >> 4 > to.component);
	}
	Skin Find(const std::vector<Op> & ops, const VertexLayout & layout) {
		skin.grow = NO_CONSTANT;
		Run(ops);
		auto is = [&](int reg, BYTE type) { return layout.present >> reg & 1 && !layout.slot[reg].stream && layout.slot[reg].type == type; };
		const Value * clip = r[12], * colour = o[3], * fog = o[5];
		if (!two) skin.weight = 0, skin.index[0] = moved < 0 ? 0 : moved;
		skin.places = skin.bones && skin.camera && is(0, 0x32) && (!skin.normal || is(skin.normal, 0x32)) && (!skin.weight || is(skin.weight, 0x12))
			&& (skin.still || (is(skin.indices, 0x44) && skin.indexScale));
		for (int k = 0; k < 4; k++) skin.places &= clip[k].holds == CLIP && clip[k].component == k && !clip[k].negative;
		skin.back = clip[3].plus;

		skin.shades = skin.places;
		for (int k = 0; k < 4; k++) {
			skin.shades &= o[4][k].holds == UNWRITTEN && colour[k].holds == colour[0].holds && fog[k].holds == fog[0].holds;
			if (colour[k].holds != UNWRITTEN) skin.shades &= (colour[k].holds == A_CONSTANT || colour[k].holds == TINT) && !colour[k].negative && colour[k].reg == colour[0].reg && colour[k].component == k;
			if (fog[k].holds != UNWRITTEN) skin.shades &= fog[k].holds == PLACE && !fog[k].negative && fog[k].component == 2 && fog[k].bone == moved && fog[k].by == skin.grow;
		}
		skin.fogged = fog[0].holds != UNWRITTEN;
		skin.colour = colour[0].holds == UNWRITTEN ? 0 : colour[0].reg;
		if (colour[0].holds != TINT) skin.light = 0;
		for (int t = 0; t < 4; t++) {
			const Value * uv = o[9 + t];
			skin.shades &= uv[2].holds == UNWRITTEN && uv[3].holds == UNWRITTEN && TermOf(uv[0], layout, skin.uv[t][0]) && TermOf(uv[1], layout, skin.uv[t][1]);
		}
		return skin;
	}
};


}  // namespace

VertexProgram * MakeVertexProgram(const DWORD * token, const DWORD * code) {
	VertexProgram * program = new VertexProgram();
	UINT stream = 0, offset = 0;
	for (; *token != 0xFFFFFFFF; token++) {
		DWORD t = *token;
		if (t >> 29 == 1) {
			stream = t & 15;
			offset = 0;
		} else if (t >> 29 == 2) {
			if (t & 0x10000000) {
				offset += (t & 0x08000000 ? 1 : 4) * (t >> 16 & 15);
				continue;
			}
			UINT reg = t & 31;
			BYTE type = (BYTE)(t >> 16);
			if (type != 2 && reg < 16 && stream < 4) {
				program->layout.slot[reg] = { (uint8_t)stream, type, (uint16_t)offset };
				program->layout.present |= 1 << reg;
			}
			offset += TypeSize(type);
		} else if (t >> 29 == 4) {
			token += 4 * (t >> 25 & 15);   // constants of its own: the game has none
		}
	}
	std::vector<Op> ops;
	UINT length = code[0] >> 16;
	code++;
	for (UINT n = 0; n < length; n++, code += 4) {
		const DWORD * in = code;
		Op op = {};
		op.ilu = Field(in[1], 25, 3);
		op.mac = Field(in[1], 21, 4);
		if (op.mac > 13) op.mac = 0;
		op.a = MakeSource(in, Field(in[1], 8, 1), Field(in[1], 0, 8), Field(in[2], 28, 4), Field(in[2], 26, 2));
		op.b = MakeSource(in, Field(in[2], 25, 1), Field(in[2], 17, 8), Field(in[2], 13, 4), Field(in[2], 11, 2));
		op.c = MakeSource(in, Field(in[2], 10, 1), Field(in[2], 2, 8), Field(in[2], 0, 2) << 2 | Field(in[3], 30, 2), Field(in[3], 28, 2));
		uint32_t to = Field(in[3], 20, 4);
		if (to > 12) to = 0;
		op.macTo = to;
		op.iluTo = op.mac ? 1 : to;   // when both units write, the second one's is always r1
		op.macMask = op.mac && op.mac != 13 ? Field(in[3], 24, 4) : 0;
		op.iluMask = op.ilu ? Field(in[3], 16, 4) : 0;
		op.outFromIlu = Field(in[3], 2, 1);
		if (Field(in[3], 11, 1) && (op.outFromIlu ? op.ilu != 0 : op.mac && op.mac != 13)) op.outMask = Field(in[3], 12, 4);
		op.out = Field(in[3], 3, 8) & 15;
		ops.push_back(op);
		if (Field(in[3], 0, 1)) break;
	}
	program->all = MakeCode(ops, 15, 15);
	program->place = MakeCode(ops, 15, 0);
	program->rest = MakeCode(ops, 0, 15);
	program->split = program->place.ops.size() + program->rest.ops.size() / 2 < program->all.ops.size();
	program->skin = Matcher().Find(program->all.ops, program->layout);
	program->skin.layout = &program->layout;
	return program;
}
void FreeVertexProgram(VertexProgram * program) { delete program; }

namespace {

#define EACH for (int i = 0; i < N; i++)
inline void CopyLane(float * __restrict to, const float * from) { EACH to[i] = from[i]; }

struct Machine {
	Lane v[16][4], r[13][4], o[16][4], c[192][4];
	int a0[N];
	float constants[192][4];

	// One component of an operand: where it already is, or made in scratch
	const float * Read(const Source & s, int component, float * scratch) {
		static const Lane zero = {};
		int from = s.swizzle[component];
		const float * lane;
		switch (s.kind) {
		case 1: lane = r[s.index][from]; break;
		case 2: lane = v[s.index][from]; break;
		case 3:
			if (!s.relative) {
				lane = c[s.index][from];
				break;
			}
			EACH {
				int index = s.index + a0[i];
				scratch[i] = index >= 0 && index < 192 ? constants[index][from] : 0;
			}
			lane = scratch;
			break;
		default: lane = zero;
		}
		if (!s.negate) return lane;
		EACH scratch[i] = -lane[i];
		return scratch;
	}

	void Run(const Code & program) {
		Lane sa[4], sb[4], sc[4], ownM[4], l[4];
		for (const Op & op : program.ops) {
			Lane * m = op.macDirect == 1 ? r[op.macTo] : op.macDirect == 2 ? op.out ? o[op.out] : r[12] : ownM;
			const float * M[4] = { m[0], m[1], m[2], m[3] }, * L[4] = { l[0], l[1], l[2], l[3] };
			int need = op.macMask | (op.outFromIlu ? 0 : op.outMask);
			switch (op.mac) {
			case 0: break;
			case 5: case 6: case 7: {
				const float * a[4], * b[4];
				for (int k = 0; k < 4; k++) a[k] = Read(op.a, k, sa[k]), b[k] = Read(op.b, k, sb[k]);
				int least = need & 8 ? 0 : need & 4 ? 1 : need & 2 ? 2 : 3;   // the first component it goes to
				float * sum = m[least];
				if (op.mac == 5) EACH sum[i] = a[0][i] * b[0][i] + a[1][i] * b[1][i] + a[2][i] * b[2][i];
				else if (op.mac == 6) EACH sum[i] = a[0][i] * b[0][i] + a[1][i] * b[1][i] + a[2][i] * b[2][i] + b[3][i];
				else EACH sum[i] = a[0][i] * b[0][i] + a[1][i] * b[1][i] + a[2][i] * b[2][i] + a[3][i] * b[3][i];
				if (op.macDirect) for (int k = least + 1; k < 4; k++) if (need & 8 >> k) CopyLane(m[k], sum);
				M[0] = M[1] = M[2] = M[3] = sum;
				break;
			}
			case 13: {
				const float * a = Read(op.a, 0, sa[0]);
				EACH a0[i] = (int)Floor(a[i] + 0.001f);
				break;
			}
			default:
				for (int k = 0; k < 4; k++) {
					if (!(need & 8 >> k)) continue;
					const float * a = Read(op.a, k, sa[0]);
					const float * b = op.mac == 1 || op.mac == 3 ? NULL : Read(op.b, k, sb[0]);
					const float * c = op.mac == 3 || op.mac == 4 ? Read(op.c, k, sc[0]) : NULL;
					float * to = m[k];
					switch (op.mac) {
					case 1: CopyLane(to, a); break;
					case 2: EACH to[i] = a[i] * b[i]; break;
					case 3: EACH to[i] = a[i] + c[i]; break;
					case 4: EACH to[i] = a[i] * b[i] + c[i]; break;
					case 8: EACH to[i] = k == 0 ? 1 : k == 1 ? a[i] * b[i] : k == 2 ? a[i] : b[i]; break;
					case 9: EACH to[i] = a[i] < b[i] ? a[i] : b[i]; break;
					case 10: EACH to[i] = a[i] > b[i] ? a[i] : b[i]; break;
					case 11: EACH to[i] = a[i] < b[i] ? 1.0f : 0.0f; break;
					case 12: EACH to[i] = a[i] >= b[i] ? 1.0f : 0.0f; break;
					}
				}
			}
			if (op.iluDirect) {
				Lane * to = op.iluDirect == 1 ? r[op.iluTo] : op.out ? o[op.out] : r[12];
				int mask = op.iluDirect == 1 ? op.iluMask : op.outMask;
				for (int k = 0; k < 4; k++) if (mask & 8 >> k) CopyLane(to[k], Read(op.c, k, l[k]));
				continue;
			}
			if (op.ilu == 1) {
				for (int k = 0; k < 4; k++) L[k] = Read(op.c, k, l[k]);
			} else if (op.ilu) {
				const float * x = Read(op.c, 0, sc[0]);
				switch (op.ilu) {
				case 2: case 3: EACH l[0][i] = x[i] == 0 ? 1.884467e19f : 1 / x[i]; L[1] = L[2] = L[3] = l[0]; break;
				case 4: EACH l[0][i] = x[i] == 0 ? 1.884467e19f : 1 / sqrtf(fabsf(x[i])); L[1] = L[2] = L[3] = l[0]; break;
				case 5: EACH l[0][i] = exp2f(Floor(x[i])), l[1][i] = x[i] - Floor(x[i]), l[2][i] = exp2f(x[i]), l[3][i] = 1; break;
				case 6:
					EACH {
						float a = std::max(fabsf(x[i]), 1e-37f), e = Floor(log2f(a));
						l[0][i] = e, l[1][i] = a / exp2f(e), l[2][i] = log2f(a), l[3][i] = 1;
					}
					break;
				case 7: {
					const float * y = Read(op.c, 1, sc[1]), * w = Read(op.c, 3, sc[3]);
					EACH {
						l[0][i] = l[3][i] = 1;
						l[1][i] = x[i] > 0 ? x[i] : 0;
						l[2][i] = x[i] > 0 && y[i] > 0 ? powf(y[i], std::min(std::max(w[i], -127.9961f), 127.9961f)) : 0;
					}
					break;
				}
				}
			}
			// Both units have read their registers before either writes one. What they wrote may be a register itself
			// (a MOV of the second unit), so that one goes through its own lanes.
			if (op.ilu == 1) for (int k = 0; k < 4; k++) if (L[k] != l[k]) CopyLane(l[k], L[k]), L[k] = l[k];
			if (op.macDirect && !op.ilu) continue;
			for (int k = 0; k < 4; k++) {
				int bit = 8 >> k;
				if (op.macMask & bit && !op.macDirect) CopyLane(r[op.macTo][k], M[k]);
				if (op.iluMask & bit) CopyLane(r[op.iluTo][k], L[k]);
				if (op.outMask & bit && !(op.macDirect == 2)) CopyLane(op.out ? o[op.out][k] : r[12][k], op.outFromIlu ? L[k] : M[k]);
			}
		}
	}
};

inline float Saturate(float x) { return x > 0 ? x < 1 ? x : 1 : 0; }

// places, shaded: NULL if not wanted
void RunProgram(const Code & program, const Vertices & from, const UINT * slots, UINT count, float (*places)[4], Shaded * shaded) {
	const VertexLayout & layout = from.program->layout;
	const VertexStream * streams = from.streams;
	const UINT stages = from.stages;
	static Machine machine;
	const VertexState & s = g_vertexState;
	const D3DVIEWPORT8 & view = s.viewport;
	memcpy(machine.constants, s.constants, sizeof s.constants);
	// the device's own two: from the program's clip space to the viewport
	float scale[4] = { view.Width * 0.5f, view.Height * -0.5f, view.MaxZ - view.MinZ, 0 };
	float offset[4] = { view.X + view.Width * 0.5f, view.Y + view.Height * 0.5f, view.MinZ, 0 };
	memcpy(machine.constants[58], scale, 16);
	memcpy(machine.constants[59], offset, 16);
	for (uint8_t index : program.used)
		for (int k = 0; k < 4; k++) EACH machine.c[index][k][i] = machine.constants[index][k];

	// what a program does not write stays as it is here, for all of the vertices
	for (int reg = 0; reg < 16; reg++) {
		for (int k = 0; k < 4; k++) EACH machine.o[reg][k][i] = k == 3 || reg == 5 ? 1.0f : 0.0f;
		if (program.inputs >> reg & 1 && !(layout.present >> reg & 1 && streams[layout.slot[reg].stream].data))
			for (int k = 0; k < 4; k++) EACH machine.v[reg][k][i] = Missing(reg)[k];
	}
	const float acrossScale = 2 / s.targetWidth, downScale = 2 / s.targetHeight;
	for (UINT done = 0; done < count; done += N) {
		int n = std::min(count - done, (UINT)N);
		UINT list[N];
		Numbers(from, slots, done, n, list);
		Piece pieces[4];
		UINT read = 0;
		for (int reg = 0; reg < 16; reg++) {
			if (!(program.inputs >> reg & 1)) continue;
			const auto & slot = layout.slot[reg];
			if (layout.present >> reg & 1 && streams[slot.stream].data) {
				if (!(read >> slot.stream & 1)) pieces[slot.stream] = ReadPiece(streams, slot.stream, list, n), read |= 1 << slot.stream;
				float column[N][4];
				for (int i = n; i < N; i++) column[i][0] = column[i][1] = column[i][2] = column[i][3] = 0;
				Fetch(pieces[slot.stream], slot.offset, slot.type, n, column);
				for (int k = 0; k < 4; k++) EACH machine.v[reg][k][i] = column[i][k];
			}
		}
		if (program.clears) memset(machine.r, 0, sizeof machine.r);
		memset(machine.a0, 0, sizeof machine.a0);
		machine.Run(program);
		if (places) for (int i = 0; i < n; i++) {
			float * place = places[slots ? slots[done + i] : done + i];
			const auto & r = machine.r[12];
			float w = r[3][i];
			if (fabsf(w) < 1e-10f) w = w < 0 ? -1e-10f : 1e-10f;
			place[0] = (r[0][i] * acrossScale - 1) * w;
			place[1] = (1 - r[1][i] * downScale) * w;
			place[2] = (r[2][i] * 2 - 1) * w;
			place[3] = w;
		}
		if (shaded) for (int i = 0; i < n; i++) {
			Shaded & v = shaded[slots ? slots[done + i] : done + i];
			for (int k = 0; k < 4; k++) {
				v.diffuse[k] = Saturate(machine.o[3][k][i]);
				v.specular[k] = Saturate(machine.o[4][k][i]);
			}
			v.fog = machine.o[5][0][i];
			for (int t = 0; t < 4; t++)
				if (stages >> t & 1) for (int k = 0; k < 4; k++) v.uv[t][k] = machine.o[9 + t][k][i];
		}
	}
}

// ---- the fixed pipeline ----

void Multiply(const D3DMATRIX & a, const D3DMATRIX & b, D3DMATRIX * out) {
	D3DMATRIX r;
	for (int i = 0; i < 4; i++)
		for (int j = 0; j < 4; j++)
			r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
	*out = r;
}
inline __attribute__((always_inline)) void Transform(const float * v, const D3DMATRIX & m, float * out) {
	for (int j = 0; j < 4; j++) out[j] = v[0] * m.m[0][j] + v[1] * m.m[1][j] + v[2] * m.m[2][j] + v[3] * m.m[3][j];
}
inline void Rotate(const float * v, const float m[3][3], float * out) {
	for (int j = 0; j < 3; j++) out[j] = v[0] * m[0][j] + v[1] * m[1][j] + v[2] * m[2][j];
}
inline float Dot(const float * a, const float * b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Normalize(float * v) {
	float square = Dot(v, v);
	if (!(square > 0)) return;
	float scale = 1 / sqrtf(square);
	v[0] *= scale, v[1] *= scale, v[2] *= scale;
}
// The inverse transposed, which keeps normals upright under a scale
void NormalMatrix(const D3DMATRIX & m, float out[3][3]) {
	for (int i = 0; i < 3; i++)
		for (int j = 0; j < 3; j++) {
			int a = (i + 1) % 3, b = (i + 2) % 3, c = (j + 1) % 3, d = (j + 2) % 3;
			out[i][j] = m.m[a][c] * m.m[b][d] - m.m[a][d] * m.m[b][c];
		}
	float determinant = m.m[0][0] * out[0][0] + m.m[0][1] * out[0][1] + m.m[0][2] * out[0][2];
	if (determinant == 0) return;
	for (int i = 0; i < 9; i++) out[0][i] /= determinant;
}

struct Light {
	int type;
	float diffuse[4], specular[4], ambient[4], position[4], direction[3], range, attenuation[3];
};

void PlaceFixed(const Vertices & from, UINT count, float (*places)[4]) {
	const VertexState & s = g_vertexState;
	const D3DVIEWPORT8 & view = s.viewport;
	const auto & slot = from.layout->slot[0];
	const bool packed = !slot.stream && !from.streams[0].stride;
	// to the clip space of the whole target, by way of the viewport's
	D3DMATRIX all, place;
	ClipMatrix(&all);
	place = all;
	for (int i = 0; i < 4; i++) {
		const float * c = all.m[i];
		place.m[i][0] = (c[0] * view.Width + c[3] * (2 * view.X + view.Width)) / s.targetWidth - c[3];
		place.m[i][1] = c[3] - (c[3] * (2 * view.Y + view.Height) - c[1] * view.Height) / s.targetHeight;
		place.m[i][2] = 2 * (c[2] * (view.MaxZ - view.MinZ) + c[3] * view.MinZ) - c[3];
	}
	const float acrossScale = 2 / s.targetWidth, downScale = 2 / s.targetHeight;
	for (UINT n = 0; n < count; n += PIECE) {
		const UINT size = std::min((UINT)PIECE, count - n);
		UINT list[PIECE];
		float at[PIECE][4];
		Numbers(from, NULL, n, size, list);
		if (packed) UnpackPlaces(from.streams[0].data, list, size, at);
		else Fetch(ReadPiece(from.streams, slot.stream, list, size), slot.offset, slot.type, size, at);
		for (UINT i = 0; i < size; i++) {
			float x = at[i][0], y = at[i][1], z = at[i][2], * to = places[n + i];
			if (from.transformed) {
				float w = at[i][3] == 0 ? 1 : 1 / fabsf(at[i][3]);
				to[0] = (x * acrossScale - 1) * w;
				to[1] = (1 - y * downScale) * w;
				to[2] = (Saturate(z) * 2 - 1) * w;
				to[3] = w;
			} else {
				for (int j = 0; j < 4; j++) to[j] = x * place.m[0][j] + y * place.m[1][j] + z * place.m[2][j] + place.m[3][j];
			}
		}
	}
}

void ShadeFixed(const Vertices & from, const UINT * slots, UINT count, Shaded * shaded) {
	const VertexLayout & layout = *from.layout;
	const bool transformed = from.transformed;
	const VertexStream * streams = from.streams;
	const UINT stages = from.stages;
	const VertexState & s = g_vertexState;
	const DWORD * rs = g_renderStates;
	bool lighting = rs[D3DRS_LIGHTING] && !transformed, specular = rs[D3DRS_SPECULARENABLE] != 0;
	const D3DMATRIX & viewMatrix = s.transforms[D3DTS_VIEW];
	D3DMATRIX worldView;
	Multiply(s.transforms[D3DTS_WORLD], viewMatrix, &worldView);
	float normals[3][3], ambient[3];
	NormalMatrix(worldView, normals);
	for (int i = 0; i < 3; i++) ambient[i] = (rs[D3DRS_AMBIENT] >> (16 - 8 * i) & 255) / 255.0f;
	Light lights[8];
	int lightCount = 0;
	for (int n = 0; lighting && n < 32 && lightCount < 8; n++) {
		if (!s.lightOn[n]) continue;
		const D3DLIGHT8 & from = s.lights[n];
		Light & l = lights[lightCount++];
		l.type = from.Type;
		memcpy(l.diffuse, &from.Diffuse, 16);
		memcpy(l.specular, &from.Specular, 16);
		memcpy(l.ambient, &from.Ambient, 16);
		float at[4] = { from.Position.x, from.Position.y, from.Position.z, 1 };
		Transform(at, viewMatrix, l.position);
		float along[4] = { -from.Direction.x, -from.Direction.y, -from.Direction.z, 0 }, turned[4];
		Transform(along, viewMatrix, turned);
		memcpy(l.direction, turned, 12);
		Normalize(l.direction);
		l.range = from.Range;
		l.attenuation[0] = from.Attenuation0;
		l.attenuation[1] = from.Attenuation1;
		l.attenuation[2] = from.Attenuation2;
	}
	float power = std::max(s.material.Power, 0.0001f);
	bool fog = rs[D3DRS_FOGENABLE] != 0;
	float fogStart = *(const float *)&rs[D3DRS_FOGSTART], fogEnd = *(const float *)&rs[D3DRS_FOGEND];
	float fogDensity = *(const float *)&rs[D3DRS_FOGDENSITY];
	// The colours of the material: the vertex's register, or one for all
	auto material = [&](DWORD source, const D3DCOLORVALUE & own, const float ** all) -> int {
		*all = &own.r;
		return rs[D3DRS_COLORVERTEX] && (source == 1 || source == 2) && layout.present >> (2 + source) & 1 ? 2 + source : 0;
	};
	const float * md, * ma, * ms, * me;
	const int mdFrom = material(rs[D3DRS_DIFFUSEMATERIALSOURCE], s.material.Diffuse, &md), maFrom = material(rs[D3DRS_AMBIENTMATERIALSOURCE], s.material.Ambient, &ma);
	const int msFrom = material(rs[D3DRS_SPECULARMATERIALSOURCE], s.material.Specular, &ms), meFrom = material(rs[D3DRS_EMISSIVEMATERIALSOURCE], s.material.Emissive, &me);

	struct Stage { int to, from; UINT generate, size; bool divided; const D3DMATRIX * matrix; } used[4];
	int usedCount = 0;
	UINT reads = 1 << 3 | 1 << 4;
	bool normalled = lighting, localViewer = rs[D3DRS_LOCALVIEWER] != 0;
	bool eyed = fog && rs[D3DRS_RANGEFOGENABLE];   // where it is to the eye, and not only how far in front of it
	for (int k = 0; k < lightCount; k++) eyed |= lights[k].type != D3DLIGHT_DIRECTIONAL || (specular && localViewer);
	for (int stage = 0; stage < 4; stage++) {
		if (!(stages >> stage & 1)) continue;
		DWORD select = g_stageStates[stage][D3DTSS_TEXCOORDINDEX], flags = g_stageStates[stage][D3DTSS_TEXTURETRANSFORMFLAGS];
		Stage & t = used[usedCount++];
		t = { stage, 9 + (int)(select & 3), select >> 16 & 7, flags & 7, (flags & 0x100) != 0, &s.transforms[D3DTS_TEXTURE0 + stage] };
		if (transformed) t.generate = t.size = 0;
		reads |= 1 << t.from;
		if (t.generate) normalled = eyed = true;
	}
	if (normalled) reads |= 1 << 2;
	const DWORD fogMode = transformed ? D3DFOG_NONE : rs[D3DRS_FOGTABLEMODE];
	const bool deep = fog && fogMode != D3DFOG_NONE;
	if (!transformed && (eyed || deep)) reads |= 1;
	static float columns[13][PIECE][4];
	UINT fetched = 0;
	for (int reg = 0; reg < 13; reg++) {
		if (!(reads >> reg & 1)) continue;
		if (layout.present >> reg & 1 && streams[layout.slot[reg].stream].data) fetched |= 1 << reg;
		else for (UINT i = 0; i < PIECE; i++) Copy4(columns[reg][i], Missing(reg));
	}
	const bool normalize = rs[D3DRS_NORMALIZENORMALS] != 0, rangeFog = rs[D3DRS_RANGEFOGENABLE] != 0;
	const float fogScale = fogEnd != fogStart ? 1 / (fogEnd - fogStart) : 0, fogFrom = fogEnd != fogStart ? fogEnd * fogScale : 1;

	for (UINT n = 0; n < count; n += PIECE) {
		const UINT size = std::min((UINT)PIECE, count - n);
		UINT list[PIECE], read = 0;
		Piece pieces[4];
		Numbers(from, slots, n, size, list);
		for (int reg = 0; reg < 13; reg++) {
			if (!(fetched >> reg & 1)) continue;
			const auto & slot = layout.slot[reg];
			if (!(read >> slot.stream & 1)) pieces[slot.stream] = ReadPiece(streams, slot.stream, list, size), read |= 1 << slot.stream;
			Fetch(pieces[slot.stream], slot.offset, slot.type, size, columns[reg]);
		}
		for (UINT i = 0; i < size; i++) {
			Shaded * out = &shaded[slots ? slots[n + i] : n + i];
			const float * at = columns[0][i];
			float eye[3] = { 0, 0, 1 }, normal[3] = { 0, 0, 1 };
			if (!transformed) {
				float x = at[0], y = at[1], z = at[2];
				if (eyed) for (int j = 0; j < 3; j++) eye[j] = x * worldView.m[0][j] + y * worldView.m[1][j] + z * worldView.m[2][j] + worldView.m[3][j];
				else if (deep) eye[2] = x * worldView.m[0][2] + y * worldView.m[1][2] + z * worldView.m[2][2] + worldView.m[3][2];
				if (normalled) {
					Rotate(columns[2][i], normals, normal);
					if (normalize) Normalize(normal);
				}
			}
			if (!lighting) {
				Copy4(out->diffuse, columns[3][i]);
				Copy4(out->specular, columns[4][i]);
			} else {
				if (mdFrom) md = columns[mdFrom][i];
				if (maFrom) ma = columns[maFrom][i];
				if (msFrom) ms = columns[msFrom][i];
				if (meFrom) me = columns[meFrom][i];
				float d[3], sp[3] = { 0, 0, 0 };
				for (int c = 0; c < 3; c++) d[c] = me[c] + ma[c] * ambient[c];
				for (int k = 0; k < lightCount; k++) {
					const Light & l = lights[k];
					float to[3], fade = 1;
					if (l.type == D3DLIGHT_DIRECTIONAL) {
						Copy3(to, l.direction);
					} else {
						for (int c = 0; c < 3; c++) to[c] = l.position[c] - eye[c];
						float distance = sqrtf(Dot(to, to));
						if (distance > l.range) continue;
						fade = 1 / std::max(l.attenuation[0] + distance * (l.attenuation[1] + distance * l.attenuation[2]), 1e-6f);
						Normalize(to);
					}
					float facing = std::max(Dot(normal, to), 0.0f);
					for (int c = 0; c < 3; c++) d[c] += fade * (md[c] * l.diffuse[c] * facing + ma[c] * l.ambient[c]);
					if (specular && facing > 0) {
						float half[3] = { to[0], to[1], to[2] - 1 };
						if (localViewer) {
							float seen[3] = { eye[0], eye[1], eye[2] };
							Normalize(seen);
							for (int c = 0; c < 3; c++) half[c] = to[c] - seen[c];
						}
						Normalize(half);
						float shine = Dot(normal, half);
						if (shine > 0) {
							shine = powf(shine, power) * fade;
							for (int c = 0; c < 3; c++) sp[c] += shine * l.specular[c] * ms[c];
						}
					}
				}
				for (int c = 0; c < 3; c++) out->diffuse[c] = Saturate(d[c]), out->specular[c] = Saturate(sp[c]);
				out->diffuse[3] = Saturate(md[3]);
				out->specular[3] = 0;
			}
			if (!fog) {
				out->fog = 1;
			} else if (fogMode == D3DFOG_NONE) {
				out->fog = columns[4][i][3];
			} else {
				float depth = rangeFog ? sqrtf(Dot(eye, eye)) : fabsf(eye[2]);
				if (fogMode == D3DFOG_EXP) out->fog = expf(-depth * fogDensity);
				else if (fogMode == D3DFOG_EXP2) out->fog = expf(-(depth * fogDensity) * (depth * fogDensity));
				else out->fog = fogFrom - depth * fogScale;
			}
			for (int k = 0; k < usedCount; k++) {
				const Stage & stage = used[k];
				const float * from = columns[stage.from][i];
				float * uv = out->uv[stage.to];
				if (!stage.generate && !stage.size) {
					Copy3(uv, from);
					uv[3] = 1;
					continue;
				}
				float t[4] = { from[0], from[1], from[2], 1 };
				if (stage.generate == 1) {
					Copy3(t, normal);
				} else if (stage.generate == 2) {
					Copy3(t, eye);
				} else if (stage.generate == 3) {
					float seen[3] = { eye[0], eye[1], eye[2] };
					Normalize(seen);
					float along = 2 * Dot(seen, normal);
					for (int c = 0; c < 3; c++) t[c] = seen[c] - along * normal[c];
				}
				if (stage.size) {
					if (!stage.generate) t[2] = 1, t[3] = 0;
					float moved[4];
					Transform(t, *stage.matrix, moved);
					Copy4(t, moved);
					if (!stage.divided) t[3] = 1;
					else if (stage.size == 2) t[3] = t[1], t[1] = 0;
					else if (stage.size == 3) t[3] = t[2];
				}
				Copy4(uv, t);
			}
		}
	}
}

}  // namespace

void LayoutOfFormat(DWORD format, VertexLayout * layout) {
	memset(layout, 0, sizeof *layout);
	UINT offset = 0;
	auto add = [&](int reg, BYTE type) {
		layout->slot[reg] = { 0, type, (uint16_t)offset };
		layout->present |= 1 << reg;
		offset += TypeSize(type);
	};
	DWORD position = format & 0xE;
	if (position == 4) {
		add(0, 0x42);
	} else if (position) {
		add(0, 0x32);
		if (position >= 6) add(1, (BYTE)((position - 4) / 2 << 4 | 2));
	}
	if (format & 0x10) add(2, 0x32);
	if (format & 0x40) add(3, 0x40);
	if (format & 0x80) add(4, 0x40);
	static const BYTE sizes[4] = { 0x22, 0x32, 0x42, 0x12 };
	for (UINT i = 0; i < (format >> 8 & 15) && i < 4; i++) add(9 + i, sizes[format >> (16 + 2 * i) & 3]);
}

void ClipMatrix(D3DMATRIX * all) {
	const VertexState & s = g_vertexState;
	D3DMATRIX worldView;
	Multiply(s.transforms[D3DTS_WORLD], s.transforms[D3DTS_VIEW], &worldView);
	Multiply(worldView, s.transforms[D3DTS_PROJECTION], all);
}

bool PlaceVertices(const Vertices & v, UINT count, float (*places)[4], Shaded * shaded) {
	PROFILE(v.program ? PROFILE_PROGRAMS : PROFILE_FIXED);
	if (!v.program) return PlaceFixed(v, count, places), false;
	if (v.program->skin.places && PlaceSkin(v.program->skin, v, count, places)) return false;
	if (v.program->split) return RunProgram(v.program->place, v, NULL, count, places, NULL), false;
	return RunProgram(v.program->all, v, NULL, count, places, shaded), true;
}
void ShadeVertices(const Vertices & v, const UINT * slots, UINT count, Shaded * shaded) {
	PROFILE(v.program ? PROFILE_PROGRAMS : PROFILE_FIXED);
	if (v.program && v.program->skin.shades && ShadeSkin(v.program->skin, v, slots, count, shaded)) return;
	if (v.program) RunProgram(v.program->rest, v, slots, count, NULL, shaded);
	else ShadeFixed(v, slots, count, shaded);
}
