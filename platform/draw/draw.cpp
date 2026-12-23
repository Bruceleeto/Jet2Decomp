// The states the game sets, and its draws made into batches of passes.
#include "draw.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <algorithm>
#include <vector>
#include "../platform.h"
#include "../profile.h"

D3DTexture * g_bound[4];
UINT g_triangles;
UINT g_draws, g_drawn, g_shaded;

namespace {

D3DVIEWPORT8 & s_viewport = g_vertexState.viewport;

// ---- pixel programs ----

struct PixelProgram {
	bool bump;           // the second texture alone, which the first displaces: drawn where it is
	bool bumpLit;        // by the vertex colour
	bool third, fourth;  // layers over the first texture, by their alpha and a weight
	bool weightConstant; // the weight: a constant, or the alpha of the second vertex colour
	int second;          // the second texture after them: 0 not there, 1 multiplies, 2 lies over it by its alpha
	bool paint;          // graffiti: four textures, each by its alpha and a channel of the vertex colour
};
struct Handle { VertexProgram * vertex; PixelProgram * pixel; };
std::vector<Handle> s_handles;

DWORD s_vertexShader;
VertexLayout s_formatLayout;
PixelProgram * s_pixelProgram;
float s_pixelConstants[16][4];
VertexStream s_streams[4];

// ---- passes ----

Pass MakePass(int stage, int rgb, int alpha, int blend, Colour colour, Alpha opacity) {
	Pass p = { stage, rgb, alpha, blend, 1, colour, BLACK, opacity };
	return p;
}

void ProgramPasses(std::vector<Pass> & passes) {
	const PixelProgram & p = *s_pixelProgram;
	if (p.paint) {
		// two marks beside each other of the layer behind, then of the one in front. The Xbox adds the two of a layer; laid
		// one over the other they are the same but where they meet, and the game's weights go to 1.5 to fill that.
		static const int channels[4] = { 1, 5, 4, 3 };
		for (int stage = 0; stage < 4; stage++)
			passes.push_back(MakePass(stage, SOURCE_TEXTURE, SOURCE_PRODUCT, BLEND_DRAW, WHITE, { channels[stage], 1 }));
		return;
	}
	if (p.bump) {
		if (p.bumpLit) passes.push_back(MakePass(1, SOURCE_PRODUCT, SOURCE_COLOUR, BLEND_DRAW, DIFFUSE, { 1, 1 }));
		else passes.push_back(MakePass(1, SOURCE_TEXTURE, SOURCE_TEXTURE, BLEND_DRAW, WHITE, { 0, 1 }));
		return;
	}
	passes.push_back(MakePass(0, SOURCE_PRODUCT, SOURCE_PRODUCT, BLEND_DRAW, DIFFUSE, { 1, 1 }));
	for (int layer = 2; layer < 4; layer++) {
		if (!(layer == 2 ? p.third : p.fourth) || !g_bound[layer]) continue;
		Alpha weight = { 2, 1 };
		if (p.weightConstant) weight = { 0, s_pixelConstants[layer - 2][3] };
		if (!weight.vertex && weight.factor <= 0) continue;
		passes.push_back(MakePass(layer, SOURCE_TEXTURE, SOURCE_PRODUCT, BLEND_OVER, WHITE, weight));
	}
	if (p.second && g_bound[1]) {
		if (p.second == 1) passes.push_back(MakePass(1, SOURCE_TEXTURE, SOURCE_TEXTURE, BLEND_MULTIPLY, WHITE, { 0, 1 }));
		else passes.push_back(MakePass(1, SOURCE_TEXTURE, SOURCE_TEXTURE, BLEND_OVER, WHITE, { 0, 1 }));
	}
}

// The arguments of a stage's operation
enum { ARG_TEXTURE, ARG_CURRENT, ARG_VERTEX };
int Kind(DWORD arg, bool texture) {
	arg &= 15;
	if (arg == D3DTA_TEXTURE) return texture ? ARG_TEXTURE : ARG_CURRENT;
	return arg == D3DTA_CURRENT || arg == D3DTA_TEMP ? ARG_CURRENT : ARG_VERTEX;
}
Colour VertexColour(DWORD arg) {
	Colour c = WHITE;
	switch (arg & 15) {
	case D3DTA_DIFFUSE: c.vertex = 1; break;
	case D3DTA_SPECULAR: c.vertex = 2; break;
	case D3DTA_TFACTOR: for (int i = 0; i < 3; i++) c.factor[i] = (g_renderStates[D3DRS_TEXTUREFACTOR] >> (16 - 8 * i) & 255) / 255.0f; break;
	}
	return c;
}
Alpha VertexAlpha(DWORD arg) {
	switch (arg & 15) {
	case D3DTA_DIFFUSE: return { 1, 1 };
	case D3DTA_SPECULAR: return { 2, 1 };
	case D3DTA_TFACTOR: return { 0, (g_renderStates[D3DRS_TEXTUREFACTOR] >> 24) / 255.0f };
	default: return { 0, 1 };
	}
}
Colour Times(Colour a, const Colour & b) {
	if (b.vertex) a.vertex = b.vertex;
	for (int i = 0; i < 3; i++) a.factor[i] *= b.factor[i];
	return a;
}
Alpha Times(Alpha a, const Alpha & b) {
	if (b.vertex) a.vertex = b.vertex;
	a.factor *= b.factor;
	return a;
}

void StagePasses(std::vector<Pass> & passes) {
	Pass base = MakePass(-1, SOURCE_COLOUR, SOURCE_COLOUR, BLEND_DRAW, DIFFUSE, { 1, 1 });
	float factorAlpha = (g_renderStates[D3DRS_TEXTUREFACTOR] >> 24) / 255.0f;
	std::vector<Pass> over;
	for (int stage = 0; stage < 4; stage++) {
		const DWORD * t = g_stageStates[stage];
		DWORD op = t[D3DTSS_COLOROP], alphaOp = t[D3DTSS_ALPHAOP];
		if (op <= D3DTOP_DISABLE) break;
		if (op == D3DTOP_BUMPENVMAP || op == D3DTOP_BUMPENVMAPLUMINANCE) continue;   // it displaces the next one's texture: not drawn
		bool texture = g_bound[stage] != NULL;
		int one = Kind(t[D3DTSS_COLORARG1], texture), two = Kind(t[D3DTSS_COLORARG2], texture);
		if (op == D3DTOP_SELECTARG1) two = one;
		if (op == D3DTOP_SELECTARG2) one = two;
		DWORD otherArg = op == D3DTOP_SELECTARG2 || one == ARG_TEXTURE ? t[D3DTSS_COLORARG2] : t[D3DTSS_COLORARG1];
		if (op != D3DTOP_SELECTARG1 && op != D3DTOP_SELECTARG2 && one == ARG_CURRENT && two == ARG_VERTEX) otherArg = t[D3DTSS_COLORARG2];
		int other = one == ARG_TEXTURE ? two : two == ARG_TEXTURE ? one : Kind(otherArg, texture);
		bool textured = one == ARG_TEXTURE || two == ARG_TEXTURE;
		bool first = base.stage < 0;

		if (textured && first) {
			base.stage = stage;
			Colour mine = other == ARG_VERTEX ? VertexColour(otherArg) : base.colour;
			switch (op) {
			case D3DTOP_SELECTARG1: case D3DTOP_SELECTARG2:
				base.rgb = SOURCE_TEXTURE;
				break;
			case D3DTOP_ADD: case D3DTOP_ADDSMOOTH:
				base.rgb = SOURCE_TEXTURE;
				base.added = mine;
				break;
			case D3DTOP_BLENDTEXTUREALPHA: case D3DTOP_BLENDTEXTUREALPHAPM:
				base.rgb = SOURCE_DECAL;
				base.colour = mine;
				break;
			case D3DTOP_BLENDFACTORALPHA:
				base.rgb = SOURCE_PRODUCT;
				base.colour = WHITE;
				base.added = mine;
				for (int i = 0; i < 3; i++) base.colour.factor[i] = factorAlpha, base.added.factor[i] *= 1 - factorAlpha;
				break;
			default:
				base.rgb = SOURCE_PRODUCT;
				base.colour = mine;
				base.scale = op == D3DTOP_MODULATE2X ? 2 : op == D3DTOP_MODULATE4X ? 4 : 1;
			}
		} else if (textured) {
			switch (op) {
			case D3DTOP_SELECTARG1: case D3DTOP_SELECTARG2:
				over.clear();
				base.stage = stage;
				base.rgb = SOURCE_TEXTURE;
				base.added = BLACK;
				break;
			case D3DTOP_ADD: case D3DTOP_ADDSMOOTH: case D3DTOP_ADDSIGNED:
				over.push_back(MakePass(stage, SOURCE_TEXTURE, SOURCE_TEXTURE, BLEND_ADD, WHITE, { 0, 1 }));
				break;
			case D3DTOP_BLENDTEXTUREALPHA: case D3DTOP_BLENDTEXTUREALPHAPM:
				over.push_back(MakePass(stage, SOURCE_TEXTURE, SOURCE_TEXTURE, BLEND_OVER, WHITE, { 0, 1 }));
				break;
			case D3DTOP_BLENDFACTORALPHA:
				over.push_back(MakePass(stage, SOURCE_TEXTURE, SOURCE_COLOUR, BLEND_OVER, WHITE, { 0, factorAlpha }));
				break;
			case D3DTOP_BLENDDIFFUSEALPHA:
				over.push_back(MakePass(stage, SOURCE_TEXTURE, SOURCE_COLOUR, BLEND_OVER, WHITE, { 1, 1 }));
				break;
			default:
				over.push_back(MakePass(stage, SOURCE_TEXTURE, SOURCE_TEXTURE, BLEND_MULTIPLY, WHITE, { 0, 1 }));
			}
		} else if (other == ARG_VERTEX) {
			Colour mine = VertexColour(otherArg);
			if (op == D3DTOP_SELECTARG1 || op == D3DTOP_SELECTARG2) {
				base.rgb = SOURCE_COLOUR;
				base.colour = mine;
				over.clear();
			} else if (op == D3DTOP_ADD) {
				base.added = mine;
			} else {
				base.colour = Times(base.rgb == SOURCE_TEXTURE ? WHITE : base.colour, mine);
				if (base.rgb == SOURCE_TEXTURE) base.rgb = SOURCE_PRODUCT;
				if (one == ARG_VERTEX && two == ARG_VERTEX) base.colour = Times(VertexColour(t[D3DTSS_COLORARG1]), VertexColour(t[D3DTSS_COLORARG2]));
			}
		}

		if (alphaOp <= D3DTOP_DISABLE || (!first && base.stage != stage)) continue;   // a later texture's alpha: not drawn
		one = Kind(t[D3DTSS_ALPHAARG1], texture), two = Kind(t[D3DTSS_ALPHAARG2], texture);
		DWORD args[2] = { t[D3DTSS_ALPHAARG1], t[D3DTSS_ALPHAARG2] };
		if (alphaOp == D3DTOP_SELECTARG1) two = one, args[1] = args[0];
		if (alphaOp == D3DTOP_SELECTARG2) one = two, args[0] = args[1];
		bool select = alphaOp == D3DTOP_SELECTARG1 || alphaOp == D3DTOP_SELECTARG2;
		if (one == ARG_TEXTURE || two == ARG_TEXTURE) {
			if (base.stage < 0) base.stage = stage;
			int rest = one == ARG_TEXTURE ? two : one;
			if (rest == ARG_TEXTURE) base.alpha = SOURCE_TEXTURE;
			else base.alpha = SOURCE_PRODUCT;
			if (rest == ARG_VERTEX) base.opacity = VertexAlpha(one == ARG_TEXTURE ? args[1] : args[0]);
		} else {
			Alpha mine = base.opacity;
			if (one == ARG_VERTEX) mine = select ? VertexAlpha(args[0]) : Times(mine, VertexAlpha(args[0]));
			if (two == ARG_VERTEX && !select) mine = one == ARG_VERTEX ? Times(VertexAlpha(args[0]), VertexAlpha(args[1])) : Times(mine, VertexAlpha(args[1]));
			base.opacity = mine;
		}
	}
	passes.push_back(base);
	passes.insert(passes.end(), over.begin(), over.end());
}

void MakePasses(std::vector<Pass> & passes) {
	passes.clear();
	if (s_pixelProgram) ProgramPasses(passes);
	else StagePasses(passes);
}
void Untextured(std::vector<Pass> & passes) {
	for (Pass & p : passes)
		if (p.stage >= 0 && !g_bound[p.stage]) p.stage = -1, p.rgb = p.alpha = SOURCE_COLOUR;
}

// ---- drawing ----

// JSRF_NOPROGRAMS=1, a test: without what a vertex program draws, which is the characters and what else moves with bones
bool Unwanted() {
	static const bool none = getenv("JSRF_NOPROGRAMS") != NULL;
	return none && s_vertexShader & 1;
}
// Most of what is seen: not lit, no colours of its own, no fog, and coordinates that nothing is done to
bool DrawAsScenery(UINT count, const void * indices, UINT first, const D3DMATRIX & clip) {
	static std::vector<Pass> passes;
	const DWORD * rs = g_renderStates;
	const Packed * mesh = (const Packed *)s_streams[0].data;
	if (rs[D3DRS_LIGHTING] || rs[D3DRS_FOGENABLE] || !rs[D3DRS_ZENABLE] || mesh->format & 0xC0) return false;
	MakePasses(passes);
	Untextured(passes);
	for (const Pass & p : passes)
		if (p.stage >= 0 && (g_stageStates[p.stage][D3DTSS_TEXCOORDINDEX] >> 16 || g_stageStates[p.stage][D3DTSS_TEXTURETRANSFORMFLAGS])) return false;
	Scenery s = { mesh, indices, first, count, &clip, passes.data(), passes.size() };
	return DrawScenery(s);
}
struct Place { float at[4]; };
// which: the vertices that the indices are the places of, or NULL
void Draw(D3DPRIMITIVETYPE type, UINT count, const VertexStream * streams, const WORD * indices, const WORD * which = NULL, UINT whichCount = 0) {
	static std::vector<Shaded> shaded;
	static std::vector<Place> places;
	static std::vector<WORD> own;
	static std::vector<Pass> passes;
	if (!count || Unwanted() || DrawsNothing()) return;
	PROFILE(PROFILE_DRAWS);
	const VertexProgram * program = s_vertexShader & 1 ? s_handles[s_vertexShader >> 4 & 0xFFF].vertex : NULL;
	bool transformed = !program && (s_vertexShader & 0xE) == 4;

	UINT low = 0, high = count - 1;
	if (which) {
		high = whichCount - 1;
	} else if (indices) {
		low = 0xFFFF, high = 0;
		for (UINT i = 0; i < count; i++) low = std::min(low, (UINT)indices[i]), high = std::max(high, (UINT)indices[i]);
	}
	UINT used = high - low + 1;
	g_draws++;
	g_drawn += used;
	g_triangles += type == D3DPT_TRIANGLELIST ? count / 3 : type == D3DPT_QUADLIST ? count / 2 : type >= D3DPT_TRIANGLESTRIP ? count - std::min(count, 2u) : 0;
	const DWORD * rs = g_renderStates;
	bool sprites = type == D3DPT_POINTLIST && rs[D3DRS_POINTSPRITEENABLE];
	MakePasses(passes);
	if (sprites && g_bound[3]) passes.assign(1, MakePass(3, SOURCE_PRODUCT, SOURCE_PRODUCT, BLEND_DRAW, DIFFUSE, { 1, 1 }));
	Untextured(passes);
	UINT stages = 0;
	for (const Pass & p : passes)
		if (p.stage >= 0) stages |= 1 << p.stage;
	if (shaded.size() < used) shaded.resize(used), places.resize(used);
	Vertices vertices = { program, &s_formatLayout, transformed, streams, which, low, stages };
	bool whole = PlaceVertices(vertices, used, &places[0].at, shaded.data());
	if (sprites) {
		// a square about each point, with the texture of the last stage
		std::vector<Shaded> corners;
		std::vector<Place> cornerPlaces;
		if (!whole) ShadeVertices(vertices, NULL, used, shaded.data());
		whole = true;
		float size = *(const float *)&rs[D3DRS_POINTSIZE], c = *(const float *)&rs[D3DRS_POINTSCALE_C];
		for (UINT i = 0; i < count; i++) {
			UINT slot = indices ? indices[i] - low : i;
			Shaded v = shaded[slot];
			float w = places[slot].at[3], wide = size;
			if (w <= 0) continue;
			if (rs[D3DRS_POINTSCALEENABLE] && c > 0) wide = s_viewport.Height * size / (sqrtf(c) * w);
			wide = std::min(wide, 64.0f);
			for (int k = 0; k < 4; k++) {
				Shaded corner = v;
				float x = k == 1 || k == 2, y = k > 1;
				Place at = places[slot];
				at.at[0] += (x * 2 - 1) * wide / g_vertexState.targetWidth * w;
				at.at[1] -= (y * 2 - 1) * wide / g_vertexState.targetHeight * w;
				cornerPlaces.push_back(at);
				corner.uv[3][0] = x, corner.uv[3][1] = y, corner.uv[3][3] = 1;
				corners.push_back(corner);
			}
		}
		if (corners.empty()) return;
		shaded.swap(corners);
		places.swap(cornerPlaces);
		used = count = shaded.size();
		indices = NULL;
		type = D3DPT_QUADLIST;
	}
	if (indices && low) {
		own.resize(count);
		for (UINT i = 0; i < count; i++) own[i] = indices[i] - low;
		indices = own.data();
	}
	Batch batch = { &places[0].at, shaded.data(), whole ? NULL : &vertices, used, type, count, indices, passes.data(), passes.size(), transformed, program != NULL };
	DrawBatch(batch);
}

DWORD NewHandle(VertexProgram * vertex, PixelProgram * pixel) {
	s_handles.push_back({ vertex, pixel });
	return 0x10000 + 16 * (s_handles.size() - 1);
}


}  // namespace

void RenderSetTexture(DWORD stage, D3DTexture * texture) { g_bound[stage & 3] = texture; }
D3DTexture * RenderGetTexture(DWORD stage) { return g_bound[stage & 3]; }
void RenderSetTransform(DWORD type, const D3DMATRIX * matrix) { if (type < 10) g_vertexState.transforms[type] = *matrix; }
void RenderGetTransform(DWORD type, D3DMATRIX * matrix) { if (type < 10) *matrix = g_vertexState.transforms[type]; }
void RenderSetMaterial(const D3DMATERIAL8 * material) { g_vertexState.material = *material; }
HRESULT RenderSetLight(DWORD index, const D3DLIGHT8 * light) {
	if (index < 32) g_vertexState.lights[index] = *light;
	return S_OK;
}
HRESULT RenderEnableLight(DWORD index, BOOL enable) {
	if (index < 32) g_vertexState.lightOn[index] = enable != 0;
	return S_OK;
}

void RenderSetVertexShader(DWORD formatOrProgram) {
	if (formatOrProgram == s_vertexShader) return;
	s_vertexShader = formatOrProgram;
	if (!(formatOrProgram & 1)) LayoutOfFormat(formatOrProgram, &s_formatLayout);
}
DWORD RenderCreateVertexProgram(const DWORD * declaration, const DWORD * code) { return NewHandle(MakeVertexProgram(declaration, code), NULL) | 1; }
void RenderDeleteVertexProgram(DWORD program) {
	Handle & handle = s_handles[program >> 4 & 0xFFF];
	FreeVertexProgram(handle.vertex);
	handle.vertex = NULL;
}
void RenderSetVertexConstants(int first, const void * data, UINT count) {
	first += 96;
	if (first < 0 || first >= 192) return;
	memcpy(g_vertexState.constants[first], data, std::min(count, 192u - first) * 16);
}

void RenderSetPixelProgram(DWORD program) { s_pixelProgram = program ? s_handles[program >> 4 & 0xFFF].pixel : NULL; }
// The game's eleven (src/JSRF/Effect/SkinShaders.cpp) differ in few things, which are read from the definition
DWORD RenderCreatePixelProgram(const D3DPIXELSHADERDEF * d) {
	enum { CONSTANT0 = 1, DIFFUSE_REGISTER = 4, REGISTER0 = 12 };
	PixelProgram * p = new PixelProgram();
	DWORD modes = d->PSTextureModes, count = d->PSCombinerCount & 15;
	p->bump = (modes >> 5 & 31) == 6;
	p->bumpLit = p->bump && (d->PSRGBInputs[0] >> 24 & 15) == DIFFUSE_REGISTER;
	p->third = (modes >> 10 & 31) != 0;
	p->fourth = (modes >> 15 & 31) != 0;
	p->weightConstant = (d->PSAlphaInputs[1] >> 24 & 15) == CONSTANT0;
	p->paint = count == 8;
	if (modes >> 5 & 31 && count) p->second = (d->PSRGBInputs[count - 1] >> 24 & 15) == REGISTER0 ? 1 : 2;
	return NewHandle(NULL, p);
}
void RenderDeletePixelProgram(DWORD program) {
	Handle & handle = s_handles[program >> 4 & 0xFFF];
	if (s_pixelProgram == handle.pixel) s_pixelProgram = NULL;
	delete handle.pixel;
	handle.pixel = NULL;
}
void RenderSetPixelConstants(DWORD first, const void * data, UINT count) {
	if (first < 16) memcpy(s_pixelConstants[first], data, std::min(count, 16u - (UINT)first) * 16);
}

void RenderDraw(D3DPRIMITIVETYPE type, UINT count, const void * vertices, UINT stride, const WORD * indices) {
	VertexStream streams[4] = { { (const BYTE *)vertices, stride } };
	Draw(type, count, streams, indices);
}
void RenderSetStream(UINT stream, const void * vertices, UINT stride) { s_streams[stream & 3] = { (const BYTE *)vertices, stride }; }
void RenderDrawStream(D3DPRIMITIVETYPE type, UINT count, const WORD * indices) { Draw(type, count, s_streams, indices); }

// A piece at a time, for less memory: a vertex takes nine times as much on its way as in its mesh
void RenderDrawPacked(D3DPRIMITIVETYPE type, UINT total, const void * indices, UINT first) {
	PROFILE(PROFILE_UNPACK);
	if (Unwanted()) return;
	enum { PIECE = 3072 };               // indices: even, for strips, and of whole triangles
	static WORD seen[PIECE * 2 + 8];
	static std::vector<WORD> place;      // of each of the mesh's vertices among those used, between the least and the greatest
	static std::vector<WORD> which;
	const void * packed = s_streams[0].data;
	D3DMATRIX clip;
	bool fixed = !(s_vertexShader & 1);  // a program may move them anywhere
	if (fixed) ClipMatrix(&clip);
	if (fixed && type == D3DPT_TRIANGLELIST && DrawAsScenery(total, indices, first, clip)) return;
	UINT rest = type == D3DPT_TRIANGLESTRIP ? 2 : 0;   // the next piece begins with the last two
	for (UINT at = 0; at + rest < total; at += PIECE) {
		UINT count = UnpackInView(indices, first + at, std::min(total - at, PIECE + rest), packed, fixed ? &clip : NULL, seen);
		if (!count) continue;
		// only the vertices that they use, in their own order
		UINT low = 0xFFFF, high = 0, used = 0;
		for (UINT i = 0; i < count; i++) low = std::min(low, (UINT)seen[i]), high = std::max(high, (UINT)seen[i]);
		place.assign(high - low + 1, 0);
		for (UINT i = 0; i < count; i++) place[seen[i] - low] = 1;
		which.clear();
		for (UINT v = 0; v <= high - low; v++) if (place[v]) place[v] = used++, which.push_back(low + v);
		for (UINT i = 0; i < count; i++) seen[i] = place[seen[i] - low];
		Draw(type, count, s_streams, seen, which.data(), used);
	}
}

void DrawTimes() {
	DrawBudget();
	static const bool times = getenv("JSRF_TIMES") != NULL;
	static double last, since, work;
	static UINT frames;
	if (!times) return;
	timespec time;
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
	double used = time.tv_sec + time.tv_nsec / 1e9;
	clock_gettime(CLOCK_MONOTONIC, &time);
	double now = time.tv_sec + time.tv_nsec / 1e9;
	work += used - last;
	last = used;
	frames++;
	if (now - since < 1) return;
	PlatformLog("render: %.0f frames, %.1f ms each, %u draws, %u vertices\n", frames / (now - since), work * 1000 / frames, g_draws / frames, g_drawn / frames);
	since = now;
	work = frames = g_draws = g_drawn = 0;
}

bool DrawShot(char name[64]) {
	static const double start = PlatformSeconds();
	static const char * next = getenv("JSRF_SHOTS");
	if (!next || !*next) return false;
	char * end;
	double at = strtod(next, &end);
	if (end == next || PlatformSeconds() - start < at) return false;
	next = end;
	snprintf(name, 64, "shot_%g.bmp", at);
	return true;
}
