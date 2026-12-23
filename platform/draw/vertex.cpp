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

// One attribute of count vertices, to four floats each
void Fetch(const uint8_t * source, UINT stride, BYTE type, UINT count, float (*out)[4]) {
	int n = std::min(type >> 4, 4);
#define VERTICES for (UINT i = 0; i < count; i++, source += stride)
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
	case 0x22: VERTICES memcpy(out[i], source, 8), out[i][2] = 0, out[i][3] = 1; return;
	case 0x32: VERTICES memcpy(out[i], source, 12), out[i][3] = 1; return;
	case 0x42: VERTICES memcpy(out[i], source, 16); return;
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

// floorf without the call
inline float Floor(float x) {
	float whole = (float)(int)x;
	return whole > x ? whole - 1 : whole;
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

struct VertexProgram {
	VertexLayout layout;
	std::vector<Op> ops;
	std::vector<uint8_t> used;   // the constants read by number
	uint32_t inputs;             // the registers read
};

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
	bool used[192] = {};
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
		for (const Source * s : { &op.a, &op.b, &op.c })
			if (s->kind == 3 && !s->relative) used[s->index] = true;
			else if (s->kind == 2) program->inputs |= 1 << s->index;
		program->ops.push_back(op);
		if (Field(in[3], 0, 1)) break;
	}
	for (int i = 0; i < 192; i++)
		if (used[i]) program->used.push_back(i);
	return program;
}
void FreeVertexProgram(VertexProgram * program) { delete program; }

namespace {

#define EACH for (int i = 0; i < N; i++)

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

	void Run(const VertexProgram & program) {
		Lane sa[4], sb[4], sc[4], m[4], l[4];
		for (const Op & op : program.ops) {
			const float * M[4] = { m[0], m[1], m[2], m[3] }, * L[4] = { l[0], l[1], l[2], l[3] };
			int need = op.macMask | (op.outFromIlu ? 0 : op.outMask);
			switch (op.mac) {
			case 0: break;
			case 5: case 6: case 7: {
				const float * a[4], * b[4];
				for (int k = 0; k < 4; k++) a[k] = Read(op.a, k, sa[k]), b[k] = Read(op.b, k, sb[k]);
				float * sum = m[0];
				if (op.mac == 5) EACH sum[i] = a[0][i] * b[0][i] + a[1][i] * b[1][i] + a[2][i] * b[2][i];
				else if (op.mac == 6) EACH sum[i] = a[0][i] * b[0][i] + a[1][i] * b[1][i] + a[2][i] * b[2][i] + b[3][i];
				else EACH sum[i] = a[0][i] * b[0][i] + a[1][i] * b[1][i] + a[2][i] * b[2][i] + a[3][i] * b[3][i];
				M[1] = M[2] = M[3] = sum;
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
					case 1: memcpy(to, a, sizeof(Lane)); break;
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
			if (op.ilu == 1) for (int k = 0; k < 4; k++) if (L[k] != l[k]) memcpy(l[k], L[k], sizeof(Lane)), L[k] = l[k];
			for (int k = 0; k < 4; k++) {
				int bit = 8 >> k;
				if (op.macMask & bit) memcpy(r[op.macTo][k], M[k], sizeof(Lane));
				if (op.iluMask & bit) memcpy(r[op.iluTo][k], L[k], sizeof(Lane));
				if (op.outMask & bit) memcpy(op.out ? o[op.out][k] : r[12][k], op.outFromIlu ? L[k] : M[k], sizeof(Lane));
			}
		}
	}
};

float Saturate(float x) { return x > 0 ? x < 1 ? x : 1 : 0; }

void RunProgram(const VertexProgram & program, const VertexStream * streams, UINT first, UINT count, UINT stages, Shaded * out) {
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

	for (UINT done = 0; done < count; done += N, out += N) {
		int n = std::min(count - done, (UINT)N);
		for (int reg = 0; reg < 16; reg++) {
			if (!(program.inputs >> reg & 1)) continue;
			const auto & slot = program.layout.slot[reg];
			const VertexStream & stream = streams[slot.stream];
			if (program.layout.present >> reg & 1 && stream.data) {
				float column[N][4] = {};
				Fetch(stream.data + (first + done) * stream.stride + slot.offset, stream.stride, slot.type, n, column);
				for (int k = 0; k < 4; k++) EACH machine.v[reg][k][i] = column[i][k];
			} else {
				for (int k = 0; k < 4; k++) EACH machine.v[reg][k][i] = Missing(reg)[k];
			}
		}
		memset(machine.r, 0, sizeof machine.r);
		memset(machine.a0, 0, sizeof machine.a0);
		for (int reg = 0; reg < 16; reg++)
			for (int k = 0; k < 4; k++) EACH machine.o[reg][k][i] = k == 3 || reg == 5 ? 1.0f : 0.0f;
		machine.Run(program);
		for (int i = 0; i < n; i++) {
			Shaded & v = out[i];
			const auto & r = machine.r[12];
			float w = r[3][i];
			if (fabsf(w) < 1e-10f) w = w < 0 ? -1e-10f : 1e-10f;
			v.position[0] = (r[0][i] * 2 / s.targetWidth - 1) * w;
			v.position[1] = (1 - r[1][i] * 2 / s.targetHeight) * w;
			v.position[2] = (r[2][i] * 2 - 1) * w;
			v.position[3] = w;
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
void Rotate(const float * v, const float m[3][3], float * out) {
	for (int j = 0; j < 3; j++) out[j] = v[0] * m[0][j] + v[1] * m[1][j] + v[2] * m[2][j];
}
float Dot(const float * a, const float * b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
void Normalize(float * v) {
	float length = sqrtf(Dot(v, v));
	if (length > 0) for (int i = 0; i < 3; i++) v[i] /= length;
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

void RunFixed(const VertexLayout & layout, bool transformed, const VertexStream * streams, UINT first, UINT count, UINT stages, Shaded * out) {
	const VertexState & s = g_vertexState;
	const DWORD * rs = g_renderStates;
	const D3DVIEWPORT8 & view = s.viewport;
	bool lighting = rs[D3DRS_LIGHTING] && !transformed, specular = rs[D3DRS_SPECULARENABLE] != 0;
	const D3DMATRIX & viewMatrix = s.transforms[D3DTS_VIEW];
	D3DMATRIX worldView, all;
	Multiply(s.transforms[D3DTS_WORLD], viewMatrix, &worldView);
	Multiply(worldView, s.transforms[D3DTS_PROJECTION], &all);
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
	auto material = [&](DWORD source, const D3DCOLORVALUE & own, const float * const * v) -> const float * {
		if (rs[D3DRS_COLORVERTEX] && (source == 1 || source == 2) && layout.present >> (2 + source) & 1) return v[2 + source];
		return &own.r;
	};

	UINT reads = 1 | 1 << 3 | 1 << 4;
	bool normalled = lighting, eyed = lighting || fog;
	for (int stage = 0; stage < 4; stage++) {
		if (!(stages >> stage & 1)) continue;
		DWORD select = g_stageStates[stage][D3DTSS_TEXCOORDINDEX];
		reads |= 1 << (9 + (select & 3));
		if (select >> 16 & 7) normalled = eyed = true;
	}
	if (normalled) reads |= 1 << 2;
	const UINT BATCH = 32;
	static float columns[13][BATCH][4];
	for (int reg = 0; reg < 13; reg++)
		if (reads >> reg & 1 && !(layout.present >> reg & 1 && streams[layout.slot[reg].stream].data))
			for (UINT i = 0; i < BATCH; i++) memcpy(columns[reg][i], Missing(reg), 16);

	for (UINT n = 0; n < count; n++, out++) {
		UINT at32 = n % BATCH;
		if (!at32) {
			for (int reg = 0; reg < 13; reg++) {
				const auto & slot = layout.slot[reg];
				const VertexStream & stream = streams[slot.stream];
				if (reads & layout.present & 1 << reg && stream.data)
					Fetch(stream.data + (first + n) * stream.stride + slot.offset, stream.stride, slot.type, std::min(BATCH, count - n), columns[reg]);
			}
		}
		const float * v[13];
		for (int reg = 0; reg < 13; reg++) v[reg] = columns[reg][at32];
		float eye[4] = { 0, 0, 1, 1 }, normal[3] = { 0, 0, 1 };
		memcpy(out->diffuse, v[3], 16);
		memcpy(out->specular, v[4], 16);
		if (transformed) {
			float w = v[0][3] == 0 ? 1 : 1 / fabsf(v[0][3]);
			out->position[0] = (v[0][0] * 2 / s.targetWidth - 1) * w;
			out->position[1] = (1 - v[0][1] * 2 / s.targetHeight) * w;
			out->position[2] = (Saturate(v[0][2]) * 2 - 1) * w;
			out->position[3] = w;
			eye[2] = w;
		} else {
			float at[4] = { v[0][0], v[0][1], v[0][2], 1 }, clip[4];
			Transform(at, all, clip);
			if (eyed) Transform(at, worldView, eye);
			if (normalled) {
				Rotate(v[2], normals, normal);
				if (rs[D3DRS_NORMALIZENORMALS]) Normalize(normal);
			}
			float w = clip[3];
			out->position[0] = (clip[0] * view.Width + w * (2 * view.X + view.Width)) / s.targetWidth - w;
			out->position[1] = w - (w * (2 * view.Y + view.Height) - clip[1] * view.Height) / s.targetHeight;
			out->position[2] = 2 * (clip[2] * (view.MaxZ - view.MinZ) + w * view.MinZ) - w;
			out->position[3] = w;
		}
		if (lighting) {
			const float * md = material(rs[D3DRS_DIFFUSEMATERIALSOURCE], s.material.Diffuse, v);
			const float * ma = material(rs[D3DRS_AMBIENTMATERIALSOURCE], s.material.Ambient, v);
			const float * ms = material(rs[D3DRS_SPECULARMATERIALSOURCE], s.material.Specular, v);
			const float * me = material(rs[D3DRS_EMISSIVEMATERIALSOURCE], s.material.Emissive, v);
			float d[3], sp[3] = {};
			for (int i = 0; i < 3; i++) d[i] = me[i] + ma[i] * ambient[i];
			for (int k = 0; k < lightCount; k++) {
				const Light & l = lights[k];
				float to[3], fade = 1;
				if (l.type == D3DLIGHT_DIRECTIONAL) {
					memcpy(to, l.direction, 12);
				} else {
					for (int i = 0; i < 3; i++) to[i] = l.position[i] - eye[i];
					float distance = sqrtf(Dot(to, to));
					if (distance > l.range) continue;
					fade = 1 / std::max(l.attenuation[0] + distance * (l.attenuation[1] + distance * l.attenuation[2]), 1e-6f);
					Normalize(to);
				}
				float facing = std::max(Dot(normal, to), 0.0f);
				for (int i = 0; i < 3; i++) d[i] += fade * (md[i] * l.diffuse[i] * facing + ma[i] * l.ambient[i]);
				if (specular && facing > 0) {
					float half[3] = { to[0], to[1], to[2] - 1 };
					if (rs[D3DRS_LOCALVIEWER]) {
						float seen[3] = { eye[0], eye[1], eye[2] };
						Normalize(seen);
						for (int i = 0; i < 3; i++) half[i] = to[i] - seen[i];
					}
					Normalize(half);
					float shine = Dot(normal, half);
					if (shine > 0) {
						shine = powf(shine, power) * fade;
						for (int i = 0; i < 3; i++) sp[i] += shine * l.specular[i] * ms[i];
					}
				}
			}
			for (int i = 0; i < 3; i++) out->diffuse[i] = Saturate(d[i]), out->specular[i] = Saturate(sp[i]);
			out->diffuse[3] = Saturate(md[3]);
			out->specular[3] = 0;
		}
		out->fog = 1;
		if (fog) {
			if (transformed || rs[D3DRS_FOGTABLEMODE] == D3DFOG_NONE) {
				out->fog = v[4][3];
			} else {
				float depth = rs[D3DRS_RANGEFOGENABLE] ? sqrtf(Dot(eye, eye)) : fabsf(eye[2]);
				switch (rs[D3DRS_FOGTABLEMODE]) {
				case D3DFOG_EXP: out->fog = expf(-depth * fogDensity); break;
				case D3DFOG_EXP2: out->fog = expf(-(depth * fogDensity) * (depth * fogDensity)); break;
				default: out->fog = fogEnd != fogStart ? (fogEnd - depth) / (fogEnd - fogStart) : 1;
				}
			}
		}
		for (int stage = 0; stage < 4; stage++) {
			if (!(stages >> stage & 1)) continue;
			DWORD select = g_stageStates[stage][D3DTSS_TEXCOORDINDEX], flags = g_stageStates[stage][D3DTSS_TEXTURETRANSFORMFLAGS];
			float t[4];
			memcpy(t, v[9 + (select & 3)], 16);
			t[3] = 1;
			if (transformed) {
				memcpy(out->uv[stage], t, 16);
				continue;
			}
			UINT generate = select >> 16 & 7;
			if (generate == 1) {
				memcpy(t, normal, 12);
			} else if (generate == 2) {
				memcpy(t, eye, 12);
			} else if (generate == 3) {
				float seen[3] = { eye[0], eye[1], eye[2] };
				Normalize(seen);
				float along = 2 * Dot(seen, normal);
				for (int i = 0; i < 3; i++) t[i] = seen[i] - along * normal[i];
			}
			UINT size = flags & 7;
			if (size) {
				if (!generate) t[2] = 1, t[3] = 0;
				float moved[4];
				Transform(t, s.transforms[D3DTS_TEXTURE0 + stage], moved);
				memcpy(t, moved, 16);
				if (!(flags & 0x100)) t[3] = 1;
				else if (size == 2) t[3] = t[1], t[1] = 0;
				else if (size == 3) t[3] = t[2];
			}
			memcpy(out->uv[stage], t, 16);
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

void ShadeVertices(const VertexProgram * program, const VertexLayout * layout, bool transformed,
                   const VertexStream * streams, UINT first, UINT count, UINT stages, Shaded * out) {
	PROFILE(program ? PROFILE_PROGRAMS : PROFILE_FIXED);
	if (program) RunProgram(*program, streams, first, count, stages, out);
	else RunFixed(*layout, transformed, streams, first, count, stages, out);
}
