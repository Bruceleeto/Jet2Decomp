// The simple renderer: fixed function OpenGL that only fills triangles. Vertices are processed on the CPU (vertex.cpp),
// and a pass has one texture, as on the Dreamcast: what the Xbox did with several in one is drawn as several passes.
//
// JSRF_SHOTS="38 42.5": saves the picture at those seconds of the game's clock as shot_<seconds>.bmp, for tests.
#define GL_GLEXT_PROTOTYPES
#include <SDL2/SDL.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <unordered_map>
#include <vector>
#include "../platform.h"
#include "../texture.h"
#include "vertex.h"
#include "../../src/MUSASHI/Renderer.hpp"

namespace {

// ---- textures: made from the game's memory when first drawn ----

struct Target { GLuint frame, depth; UINT width, height; };
struct Texture {
	GLuint name;
	DWORD format, size, data;   // of the header it was made from
	UINT levels;
	float width, height;        // of a linear one, whose coordinates count texels; else 1
	Target target;
	DWORD sampling[4];          // the wrap and filter states it was last drawn with
};

SDL_Window * s_window;
UINT s_draws, s_drawn;        // for JSRF_TIMES
UINT s_width, s_height;
GLuint s_screenColour;
Target s_screen;
Target * s_target = &s_screen;
D3DVIEWPORT8 & s_viewport = g_vertexState.viewport;

std::unordered_map<D3DTexture *, Texture> s_textures;
D3DTexture * s_bound[4];
pthread_mutex_t s_changedLock = PTHREAD_MUTEX_INITIALIZER;
std::vector<D3DTexture *> s_changed;   // by any thread; GL is the drawing thread's alone

void Unswizzle(const BYTE * from, BYTE * to, UINT width, UINT height, UINT bytes) {
	UINT mx = 0, my = 0;
	for (UINT i = 1, bit = 1; i < width || i < height; i <<= 1) {
		if (i < width) mx |= bit, bit <<= 1;
		if (i < height) my |= bit, bit <<= 1;
	}
	for (UINT y = 0, oy = 0; y < height; y++, oy = (oy - my) & my)
		for (UINT x = 0, ox = 0; x < width; x++, ox = (ox - mx) & mx, to += bytes) memcpy(to, from + (ox + oy) * bytes, bytes);
}

DWORD Argb(DWORD a, DWORD r, DWORD g, DWORD b) { return a << 24 | r << 16 | g << 8 | b; }
DWORD Five(DWORD v) { v &= 31; return v << 3 | v >> 2; }
DWORD Texel(DWORD format, const BYTE * at) {
	DWORD v = *at;
	switch (BitsPerPixel(format)) {
	case 16: v = *(const WORD *)at; break;
	case 32: v = *(const DWORD *)at; break;
	}
	switch (format) {
	case 0x00: case 0x13: return Argb(255, v, v, v);
	case 0x01: case 0x1B: return Argb(v, v, v, v);
	case 0x19: case 0x1F: return Argb(v, 255, 255, 255);
	case 0x02: case 0x10: return Argb(v & 0x8000 ? 255 : 0, Five(v >> 10), Five(v >> 5), Five(v));
	case 0x03: case 0x1C: return Argb(255, Five(v >> 10), Five(v >> 5), Five(v));
	case 0x04: case 0x1D: return Argb((v >> 12) * 17, (v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17);
	case 0x05: case 0x11: return Argb(255, Five(v >> 11), (v >> 3 & 0xFC) | (v >> 9 & 3), Five(v));
	case 0x06: case 0x12: return v;
	case 0x07: case 0x1E: return v | 0xFF000000;
	case 0x1A: case 0x20: return Argb(v >> 8, v & 255, v & 255, v & 255);
	case 0x28: case 0x17: return Argb(v >> 8, v & 255, v >> 8, v & 255);
	default: return 0xFFFF00FF;
	}
}

void Upload(const D3DTexture * t, Texture & texture) {
	Layout layout(t);
	std::vector<BYTE> plain;
	std::vector<DWORD> pixels;
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	for (UINT level = 0; level < layout.levels; level++) {
		const BYTE * from = (const BYTE *)t->Data + layout.Offset(level);
		UINT width = layout.Width(level), height = layout.Height(level), bytes = BitsPerPixel(layout.format) / 8;
		if (IsCompressed(layout.format)) {
			GLenum format = layout.format == 0x0C ? GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
			              : layout.format == 0x0E ? GL_COMPRESSED_RGBA_S3TC_DXT3_EXT : GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
			glCompressedTexImage2D(GL_TEXTURE_2D, level, format, width, height, 0, layout.Slice(level), from);
			continue;
		}
		UINT pitch = layout.Pitch(level);
		if (!layout.linear) {
			plain.resize(pitch * height);
			Unswizzle(from, plain.data(), width, height, bytes);
			from = plain.data();
		}
		pixels.resize(width * height);
		for (UINT y = 0; y < height; y++)
			for (UINT x = 0; x < width; x++) pixels[y * width + x] = Texel(layout.format, from + y * pitch + x * bytes);
		glTexImage2D(GL_TEXTURE_2D, level, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels.data());
	}
}

void Delete(Texture & texture) {
	if (texture.target.frame) {
		if (s_target == &texture.target) s_target = &s_screen;
		glDeleteFramebuffers(1, &texture.target.frame);
		glDeleteRenderbuffers(1, &texture.target.depth);
	}
	glDeleteTextures(1, &texture.name);
}

void ForgetChanged() {
	pthread_mutex_lock(&s_changedLock);
	std::vector<D3DTexture *> changed;
	changed.swap(s_changed);
	pthread_mutex_unlock(&s_changedLock);
	for (D3DTexture * t : changed) {
		auto found = s_textures.find(t);
		if (found == s_textures.end()) continue;
		Delete(found->second);
		s_textures.erase(found);
	}
}

// The GL texture of one of the game's, left bound
Texture & Use(D3DTexture * t, bool asTarget = false) {
	Texture & texture = s_textures[t];
	if (texture.name && (texture.format != t->Format || texture.size != t->Size || texture.data != t->Data)) {
		Delete(texture);
		texture = Texture();
	}
	if (texture.name) {
		glBindTexture(GL_TEXTURE_2D, texture.name);
		return texture;
	}
	Layout layout(t);
	texture.format = t->Format;
	texture.size = t->Size;
	texture.data = t->Data;
	texture.levels = layout.levels;
	texture.width = layout.linear ? layout.width : 1;
	texture.height = layout.linear ? layout.height : 1;
	glGenTextures(1, &texture.name);
	glBindTexture(GL_TEXTURE_2D, texture.name);
	if (asTarget) {
		texture.levels = 1;
		// without alpha in the format, what the scene leaves there must not be read back
		DWORD f = layout.format;
		bool opaque = f == 0x03 || f == 0x05 || f == 0x07 || f == 0x11 || f == 0x1C || f == 0x1E;
		glTexImage2D(GL_TEXTURE_2D, 0, opaque ? GL_RGB8 : GL_RGBA8, layout.width, layout.height, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
	} else {
		Upload(t, texture);
	}
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, texture.levels - 1);
	return texture;
}

void MakeTarget(Target & target, GLuint colour, UINT width, UINT height) {
	target.width = width;
	target.height = height;
	glGenFramebuffers(1, &target.frame);
	glBindFramebuffer(GL_FRAMEBUFFER, target.frame);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colour, 0);
	glGenRenderbuffers(1, &target.depth);
	glBindRenderbuffer(GL_RENDERBUFFER, target.depth);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, target.depth);
	GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
	if (status != GL_FRAMEBUFFER_COMPLETE) PlatformLog("render: a %ux%u target is incomplete (%x)\n", width, height, status);
}

void ForgetState();
void UseTarget(Target * target) {
	ForgetState();
	s_target = target;
	glBindFramebuffer(GL_FRAMEBUFFER, target->frame);
	glViewport(0, 0, target->width, target->height);
	g_vertexState.targetWidth = target->width;
	g_vertexState.targetHeight = target->height;
}
// A texture that is drawn on has its first row at the top, as the game's coordinates expect: upside down for GL
bool Flipped() { return s_target != &s_screen; }

void Scissor(int x, int y, int width, int height) {
	glScissor(x, Flipped() ? y : (int)s_target->height - y - height, width, height);
}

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

enum { SOURCE_COLOUR, SOURCE_TEXTURE, SOURCE_PRODUCT, SOURCE_DECAL };
enum { BLEND_DRAW, BLEND_MULTIPLY, BLEND_ADD, BLEND_OVER };
struct Colour {      // of a vertex: a constant, times one of its colours or not
	int vertex;      // 0 none, 1 diffuse, 2 specular
	float factor[3];
};
struct Alpha {
	int vertex;      // as a colour's; 3, 4 and 5 are the diffuse colour's red, green and blue
	float factor;
};
struct Pass {
	int stage;       // whose texture and coordinates; -1 none
	int rgb, alpha;  // SOURCE_
	int blend;       // BLEND_
	int scale;
	Colour colour, added;
	Alpha opacity;
};
const Colour WHITE = { 0, { 1, 1, 1 } }, BLACK = { 0, { 0, 0, 0 } }, DIFFUSE = { 1, { 1, 1, 1 } };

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
		if (!(layer == 2 ? p.third : p.fourth) || !s_bound[layer]) continue;
		Alpha weight = { 2, 1 };
		if (p.weightConstant) weight = { 0, s_pixelConstants[layer - 2][3] };
		if (!weight.vertex && weight.factor <= 0) continue;
		passes.push_back(MakePass(layer, SOURCE_TEXTURE, SOURCE_PRODUCT, BLEND_OVER, WHITE, weight));
	}
	if (p.second && s_bound[1]) {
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
		bool texture = s_bound[stage] != NULL;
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

// ---- drawing ----

// Most draws have the states of the one before. Whatever else changes GL's own calls ForgetState.
int s_lastEnvironment;
float s_lastBias, s_lastScale[2];
DWORD s_lastState[32];
void ForgetState() {
	s_lastEnvironment = -1;
	s_lastBias = -1e9f;
	s_lastScale[0] = -1;
	s_lastState[0] = ~0u;
}

void Enable(GLenum what, bool on) {
	if (on) glEnable(what);
	else glDisable(what);
}

void Environment(const Pass & p) {
	int environment = p.stage < 0 ? 0 : 1 | p.rgb << 1 | p.alpha << 3 | p.scale << 5;
	if (environment != s_lastEnvironment) {
		s_lastEnvironment = environment;
		if (!environment) {
			glDisable(GL_TEXTURE_2D);
			return;
		}
		glEnable(GL_TEXTURE_2D);
		static const GLenum rgb[4] = { GL_REPLACE, GL_REPLACE, GL_MODULATE, GL_INTERPOLATE }, alpha[3] = { GL_REPLACE, GL_REPLACE, GL_MODULATE };
		glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, rgb[p.rgb]);
		glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_RGB, p.rgb == SOURCE_COLOUR ? GL_PRIMARY_COLOR : GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_RGB, GL_PRIMARY_COLOR);
		glTexEnvi(GL_TEXTURE_ENV, GL_SRC2_RGB, GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_RGB, GL_SRC_ALPHA);
		glTexEnvi(GL_TEXTURE_ENV, GL_RGB_SCALE, p.scale);
		glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, alpha[p.alpha]);
		glTexEnvi(GL_TEXTURE_ENV, GL_SRC0_ALPHA, p.alpha == SOURCE_COLOUR ? GL_PRIMARY_COLOR : GL_TEXTURE);
		glTexEnvi(GL_TEXTURE_ENV, GL_SRC1_ALPHA, GL_PRIMARY_COLOR);
	}
	if (!environment) return;

	Texture & texture = Use(s_bound[p.stage]);
	const DWORD * t = g_stageStates[p.stage];
	DWORD sampling[4] = { t[D3DTSS_ADDRESSU] | t[D3DTSS_ADDRESSV] << 8, t[D3DTSS_MINFILTER] | t[D3DTSS_MAGFILTER] << 8, t[D3DTSS_MIPFILTER], 1 };
	if (memcmp(sampling, texture.sampling, sizeof sampling)) {
		memcpy(texture.sampling, sampling, sizeof sampling);
		static const GLenum wraps[6] = { GL_REPEAT, GL_REPEAT, GL_MIRRORED_REPEAT, GL_CLAMP_TO_EDGE, GL_CLAMP_TO_BORDER, GL_CLAMP_TO_EDGE };
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wraps[std::min(t[D3DTSS_ADDRESSU], (DWORD)5)]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wraps[std::min(t[D3DTSS_ADDRESSV], (DWORD)5)]);
		bool smooth = t[D3DTSS_MINFILTER] != D3DTEXF_POINT;
		GLenum small = smooth ? GL_LINEAR : GL_NEAREST;
		if (texture.levels > 1 && t[D3DTSS_MIPFILTER] == D3DTEXF_POINT) small = smooth ? GL_LINEAR_MIPMAP_NEAREST : GL_NEAREST_MIPMAP_NEAREST;
		if (texture.levels > 1 && t[D3DTSS_MIPFILTER] >= D3DTEXF_LINEAR) small = smooth ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, small);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, t[D3DTSS_MAGFILTER] == D3DTEXF_POINT ? GL_NEAREST : GL_LINEAR);
	}
	float bias = *(const float *)&t[D3DTSS_MIPMAPLODBIAS];
	if (bias != s_lastBias) glTexEnvf(GL_TEXTURE_FILTER_CONTROL, GL_TEXTURE_LOD_BIAS, s_lastBias = bias);
	if (texture.width != s_lastScale[0] || texture.height != s_lastScale[1]) {
		glMatrixMode(GL_TEXTURE);
		glLoadIdentity();
		glScalef(1 / texture.width, 1 / texture.height, 1);
		s_lastScale[0] = texture.width;
		s_lastScale[1] = texture.height;
	}
}

void DrawState(const Pass & p, bool later) {
	const DWORD * rs = g_renderStates;
	static const BYTE read[] = { D3DRS_ALPHABLENDENABLE, D3DRS_ZENABLE, D3DRS_ZWRITEENABLE, D3DRS_ZFUNC, D3DRS_ALPHATESTENABLE, D3DRS_ALPHAREF,
		D3DRS_ALPHAFUNC, D3DRS_BLENDOP, D3DRS_SRCBLEND, D3DRS_DESTBLEND, D3DRS_COLORWRITEENABLE, D3DRS_CULLMODE, D3DRS_SHADEMODE,
		D3DRS_FILLMODE, D3DRS_ZBIAS, D3DRS_STENCILENABLE, D3DRS_STENCILFUNC, D3DRS_STENCILREF, D3DRS_STENCILMASK, D3DRS_STENCILFAIL,
		D3DRS_STENCILZFAIL, D3DRS_STENCILPASS, D3DRS_STENCILWRITEMASK, D3DRS_FOGENABLE, D3DRS_FOGCOLOR };
	DWORD state[32] = { (DWORD)(p.blend | later << 4 | Flipped() << 5), g_stageStates[0][D3DTSS_ALPHAKILL] };
	for (size_t i = 0; i < sizeof read; i++) state[2 + i] = rs[read[i]];
	if (!memcmp(state, s_lastState, sizeof state)) return;
	memcpy(s_lastState, state, sizeof state);
	bool blended = rs[D3DRS_ALPHABLENDENABLE] != 0, depth = rs[D3DRS_ZENABLE] != 0, writes = rs[D3DRS_ZWRITEENABLE] != 0;
	Enable(GL_DEPTH_TEST, depth);
	// a later pass goes where the first one did
	glDepthFunc(later && writes ? GL_EQUAL : rs[D3DRS_ZFUNC]);
	glDepthMask(writes && !later);
	Enable(GL_ALPHA_TEST, !later && (rs[D3DRS_ALPHATESTENABLE] || g_stageStates[0][D3DTSS_ALPHAKILL]));
	if (rs[D3DRS_ALPHATESTENABLE]) glAlphaFunc(rs[D3DRS_ALPHAFUNC], (rs[D3DRS_ALPHAREF] & 255) / 255.0f);
	else glAlphaFunc(GL_GREATER, 0);
	Enable(GL_BLEND, blended || p.blend != BLEND_DRAW);
	switch (p.blend) {
	case BLEND_DRAW:
		glBlendEquation(rs[D3DRS_BLENDOP] ? rs[D3DRS_BLENDOP] : GL_FUNC_ADD);
		glBlendFunc(rs[D3DRS_SRCBLEND], rs[D3DRS_DESTBLEND]);
		break;
	case BLEND_MULTIPLY: glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_DST_COLOR, GL_ZERO); break;
	case BLEND_ADD: glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_ONE, GL_ONE); break;
	case BLEND_OVER: glBlendEquation(GL_FUNC_ADD); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); break;
	}
	DWORD mask = rs[D3DRS_COLORWRITEENABLE];
	glColorMask(mask >> 16 & 1, mask >> 8 & 1, mask & 1, (mask >> 24 & 1) && !later);
	Enable(GL_CULL_FACE, rs[D3DRS_CULLMODE] != D3DCULL_NONE);
	glCullFace(GL_BACK);
	glFrontFace((rs[D3DRS_CULLMODE] == D3DCULL_CW) != Flipped() ? GL_CCW : GL_CW);
	glShadeModel(rs[D3DRS_SHADEMODE] == D3DSHADE_FLAT ? GL_FLAT : GL_SMOOTH);
	glPolygonMode(GL_FRONT_AND_BACK, rs[D3DRS_FILLMODE] ? rs[D3DRS_FILLMODE] : GL_FILL);
	float bias = -(float)(int)rs[D3DRS_ZBIAS];
	Enable(GL_POLYGON_OFFSET_FILL, bias != 0);
	glPolygonOffset(bias, bias);
	Enable(GL_STENCIL_TEST, rs[D3DRS_STENCILENABLE] && !later);
	if (rs[D3DRS_STENCILENABLE]) {
		glStencilFunc(rs[D3DRS_STENCILFUNC], rs[D3DRS_STENCILREF], rs[D3DRS_STENCILMASK]);
		glStencilOp(rs[D3DRS_STENCILFAIL], rs[D3DRS_STENCILZFAIL], rs[D3DRS_STENCILPASS]);
		glStencilMask(rs[D3DRS_STENCILWRITEMASK]);
	}
	// what lies over a fogged pass is fogged so that the fog's colour is left as it was
	Enable(GL_FOG, rs[D3DRS_FOGENABLE] != 0);
	float fog[4] = {};
	for (int i = 0; i < 3; i++)
		fog[i] = p.blend == BLEND_MULTIPLY ? 1 : p.blend == BLEND_ADD ? 0 : (rs[D3DRS_FOGCOLOR] >> (16 - 8 * i) & 255) / 255.0f;
	glFogfv(GL_FOG_COLOR, fog);
}

struct GLVertex { float position[4]; BYTE colour[4]; float added[3]; float fog; float uv[4]; };

BYTE Byte(float x) { return x <= 0 ? 0 : x >= 1 ? 255 : (BYTE)(x * 255 + 0.5f); }

void Draw(GLenum mode, UINT count, const VertexStream * streams, const WORD * indices) {
	static std::vector<Shaded> shaded;
	static std::vector<GLVertex> vertices;
	static std::vector<WORD> own;
	static std::vector<Pass> passes;
	if (!count || !s_window) return;
	ForgetChanged();
	const VertexProgram * program = s_vertexShader & 1 ? s_handles[s_vertexShader >> 4 & 0xFFF].vertex : NULL;
	bool transformed = !program && (s_vertexShader & 0xE) == 4;

	UINT low = 0, high = count - 1;
	if (indices) {
		low = 0xFFFF, high = 0;
		for (UINT i = 0; i < count; i++) low = std::min(low, (UINT)indices[i]), high = std::max(high, (UINT)indices[i]);
	}
	UINT used = high - low + 1;
	s_draws++;
	s_drawn += used;
	const DWORD * rs = g_renderStates;
	bool sprites = mode == GL_POINTS && rs[D3DRS_POINTSPRITEENABLE];
	passes.clear();
	if (s_pixelProgram) ProgramPasses(passes);
	else StagePasses(passes);
	if (sprites && s_bound[3]) passes.assign(1, MakePass(3, SOURCE_PRODUCT, SOURCE_PRODUCT, BLEND_DRAW, DIFFUSE, { 1, 1 }));
	for (Pass & p : passes)
		if (p.stage >= 0 && !s_bound[p.stage]) p.stage = -1, p.rgb = p.alpha = SOURCE_COLOUR;
	UINT stages = 0;
	for (const Pass & p : passes)
		if (p.stage >= 0) stages |= 1 << p.stage;
	if (shaded.size() < used) shaded.resize(used);
	ShadeVertices(program, &s_formatLayout, transformed, streams, low, used, stages, shaded.data());
	if (sprites) {
		// a square about each point, with the texture of the last stage
		std::vector<Shaded> corners;
		float size = *(const float *)&rs[D3DRS_POINTSIZE], c = *(const float *)&rs[D3DRS_POINTSCALE_C];
		for (UINT i = 0; i < count; i++) {
			Shaded v = shaded[indices ? indices[i] - low : i];
			float w = v.position[3], wide = size;
			if (w <= 0) continue;
			if (rs[D3DRS_POINTSCALEENABLE] && c > 0) wide = s_viewport.Height * size / (sqrtf(c) * w);
			wide = std::min(wide, 64.0f);
			for (int k = 0; k < 4; k++) {
				Shaded corner = v;
				float x = k == 1 || k == 2, y = k > 1;
				corner.position[0] += (x * 2 - 1) * wide / s_target->width * w;
				corner.position[1] -= (y * 2 - 1) * wide / s_target->height * w;
				corner.uv[3][0] = x, corner.uv[3][1] = y, corner.uv[3][3] = 1;
				corners.push_back(corner);
			}
		}
		if (corners.empty()) return;
		shaded.swap(corners);
		used = count = shaded.size();
		indices = NULL;
		mode = GL_QUADS;
	}
	if (indices && low) {
		own.resize(count);
		for (UINT i = 0; i < count; i++) own[i] = indices[i] - low;
		indices = own.data();
	}

	bool blended = rs[D3DRS_ALPHABLENDENABLE] != 0, shine = rs[D3DRS_SPECULARENABLE] != 0;
	float upright = Flipped() ? -1 : 1;
	if (vertices.size() < used) vertices.resize(used);
	const BYTE * at = (const BYTE *)vertices.data();
	glVertexPointer(4, GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, position));
	glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(GLVertex), at + offsetof(GLVertex, colour));
	glSecondaryColorPointer(3, GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, added));
	glFogCoordPointer(GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, fog));
	glTexCoordPointer(4, GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, uv));
	if (transformed) glDisable(GL_SCISSOR_TEST);
	else {
		glEnable(GL_SCISSOR_TEST);
		Scissor(s_viewport.X, s_viewport.Y, s_viewport.Width, s_viewport.Height);
	}
	glEnable(GL_COLOR_SUM);
	for (size_t n = 0; n < passes.size(); n++) {
		const Pass & p = passes[n];
		if (n && blended && p.blend == BLEND_MULTIPLY) continue;   // it would darken what is behind
		static const float white[4] = { 1, 1, 1, 1 };
		for (UINT i = 0; i < used; i++) {
			const Shaded & v = shaded[i];
			GLVertex & to = vertices[i];
			const float * sources[3] = { white, v.diffuse, v.specular };
			memcpy(to.position, v.position, 16);
			to.position[1] *= upright;
			for (int k = 0; k < 3; k++) {
				to.colour[k] = Byte(sources[p.colour.vertex][k] * p.colour.factor[k]);
				to.added[k] = sources[p.added.vertex][k] * p.added.factor[k];
				if (shine && p.blend != BLEND_MULTIPLY && p.blend != BLEND_ADD) to.added[k] += v.specular[k];
			}
			float opacity = (p.opacity.vertex < 3 ? sources[p.opacity.vertex][3] : v.diffuse[p.opacity.vertex - 3]) * p.opacity.factor;
			if (p.blend != BLEND_DRAW && blended) opacity *= v.diffuse[3];
			to.colour[3] = Byte(opacity);
			to.fog = v.fog;
			if (p.stage >= 0) {
				const float * uv = v.uv[p.stage];
				to.uv[0] = uv[0], to.uv[1] = uv[1], to.uv[2] = 0, to.uv[3] = program ? 1 : uv[3];
			}
		}
		Environment(p);
		DrawState(p, n && p.blend != BLEND_DRAW);   // graffiti's layers do not follow the first, which may be empty
		if (indices) glDrawElements(mode, count, GL_UNSIGNED_SHORT, indices);
		else glDrawArrays(mode, 0, count);
	}
}

GLenum Mode(D3DPRIMITIVETYPE type) {
	static const GLenum modes[10] = { GL_POINTS, GL_POINTS, GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES, GL_TRIANGLE_STRIP,
	                                  GL_TRIANGLE_FAN, GL_QUADS, GL_QUAD_STRIP };
	return type < 10 ? modes[type] : GL_POLYGON;
}

// ---- the window ----

XINPUT_GAMEPAD s_pad;
pthread_mutex_t s_padLock = PTHREAD_MUTEX_INITIALIZER;
SDL_GameController * s_controller;

void ReadInput() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) _exit(0);   // the game never ends, and its threads would go on using what exit() takes down
		if (event.type == SDL_CONTROLLERDEVICEADDED && !s_controller) s_controller = SDL_GameControllerOpen(event.cdevice.which);
		if (event.type == SDL_CONTROLLERDEVICEREMOVED && s_controller) SDL_GameControllerClose(s_controller), s_controller = NULL;
	}
	XINPUT_GAMEPAD pad = {};
	// The keyboard: arrows the left stick, IJKL the right one, TFGH the pad, the rest as listed
	const Uint8 * keys = SDL_GetKeyboardState(NULL);
	static const struct { SDL_Scancode key; WORD button; } buttons[] = {
		{ SDL_SCANCODE_T, 1 }, { SDL_SCANCODE_G, 2 }, { SDL_SCANCODE_F, 4 }, { SDL_SCANCODE_H, 8 },
		{ SDL_SCANCODE_RETURN, 0x10 }, { SDL_SCANCODE_BACKSPACE, 0x20 }, { SDL_SCANCODE_1, 0x40 }, { SDL_SCANCODE_2, 0x80 },
	};
	static const SDL_Scancode analog[8] = { SDL_SCANCODE_SPACE, SDL_SCANCODE_X, SDL_SCANCODE_Z, SDL_SCANCODE_C,
	                                        SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_A, SDL_SCANCODE_S };   // A B X Y black white LT RT
	for (const auto & b : buttons) if (keys[b.key]) pad.wButtons |= b.button;
	for (int i = 0; i < 8; i++) if (keys[analog[i]]) pad.bAnalogButtons[i] = 255;
	pad.sThumbLX = 32767 * (keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT]);
	pad.sThumbLY = 32767 * (keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN]);
	pad.sThumbRX = 32767 * (keys[SDL_SCANCODE_L] - keys[SDL_SCANCODE_J]);
	pad.sThumbRY = 32767 * (keys[SDL_SCANCODE_I] - keys[SDL_SCANCODE_K]);
	if (s_controller) {
		static const SDL_GameControllerButton digital[8] = {
			SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
			SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK };
		static const SDL_GameControllerButton face[6] = { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X,
			SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_LEFTSHOULDER };
		for (int i = 0; i < 8; i++) if (SDL_GameControllerGetButton(s_controller, digital[i])) pad.wButtons |= 1 << i;
		for (int i = 0; i < 6; i++) if (SDL_GameControllerGetButton(s_controller, face[i])) pad.bAnalogButtons[i] = 255;
		auto axis = [](SDL_GameControllerAxis which) { return (int)SDL_GameControllerGetAxis(s_controller, which); };
		pad.bAnalogButtons[6] = std::max((int)pad.bAnalogButtons[6], axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) >> 7);
		pad.bAnalogButtons[7] = std::max((int)pad.bAnalogButtons[7], axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >> 7);
		if (!pad.sThumbLX) pad.sThumbLX = axis(SDL_CONTROLLER_AXIS_LEFTX);
		if (!pad.sThumbLY) pad.sThumbLY = -1 - axis(SDL_CONTROLLER_AXIS_LEFTY);
		if (!pad.sThumbRX) pad.sThumbRX = axis(SDL_CONTROLLER_AXIS_RIGHTX);
		if (!pad.sThumbRY) pad.sThumbRY = -1 - axis(SDL_CONTROLLER_AXIS_RIGHTY);
	}
	pthread_mutex_lock(&s_padLock);
	s_pad = pad;
	pthread_mutex_unlock(&s_padLock);
}

void SaveShot() {
	static const double start = PlatformSeconds();
	static const char * next = getenv("JSRF_SHOTS");
	if (!next || !*next) return;
	char * end;
	double at = strtod(next, &end);
	if (end == next || PlatformSeconds() - start < at) return;
	next = end;
	std::vector<BYTE> rows(s_width * s_height * 4), upright(rows.size());
	glBindFramebuffer(GL_READ_FRAMEBUFFER, s_screen.frame);
	glReadPixels(0, 0, s_width, s_height, GL_BGRA, GL_UNSIGNED_BYTE, rows.data());
	for (UINT y = 0; y < s_height; y++) memcpy(&upright[y * s_width * 4], &rows[(s_height - 1 - y) * s_width * 4], s_width * 4);
	SDL_Surface * picture = SDL_CreateRGBSurfaceFrom(upright.data(), s_width, s_height, 32, s_width * 4, 0xFF0000, 0xFF00, 0xFF, 0);
	char name[64];
	snprintf(name, sizeof name, "shot_%g.bmp", at);
	SDL_SaveBMP(picture, name);
	SDL_FreeSurface(picture);
}

void Present() {
	SaveShot();
	int width, height;
	SDL_GL_GetDrawableSize(s_window, &width, &height);
	int w = std::min(width, height * 4 / 3), h = std::min(height, width * 3 / 4), x = (width - w) / 2, y = (height - h) / 2;
	glDisable(GL_SCISSOR_TEST);
	glColorMask(1, 1, 1, 1);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, s_screen.frame);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);
	glBlitFramebuffer(0, 0, s_width, s_height, x, y, x + w, y + h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
	SDL_GL_SwapWindow(s_window);
	GLenum error = glGetError();
	static int told;
	if (error && told++ < 10) PlatformLog("render: GL error %x\n", error);
	UseTarget(s_target);
	ReadInput();
}

void Changed(D3DTexture * texture) {
	pthread_mutex_lock(&s_changedLock);
	if (std::find(s_changed.begin(), s_changed.end(), texture) == s_changed.end()) s_changed.push_back(texture);
	pthread_mutex_unlock(&s_changedLock);
}

DWORD NewHandle(VertexProgram * vertex, PixelProgram * pixel) {
	s_handles.push_back({ vertex, pixel });
	return 0x10000 + 16 * (s_handles.size() - 1);
}

}  // namespace

void RenderStart(UINT width, UINT height) {
	if (s_window) return;
	s_width = width;
	s_height = height;
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) {
		PlatformLog("render: SDL: %s\n", SDL_GetError());
		_exit(1);
	}
	s_window = SDL_CreateWindow("JSRF", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width * 3 / 2, height * 3 / 2,
	                            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (!s_window || !SDL_GL_CreateContext(s_window)) {
		PlatformLog("render: no window: %s\n", SDL_GetError());
		_exit(1);
	}
	SDL_GL_SetSwapInterval(0);   // the game's own clock paces it
	PlatformLog("render: %s, %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
	glGenTextures(1, &s_screenColour);
	glBindTexture(GL_TEXTURE_2D, s_screenColour);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_BGRA, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	MakeTarget(s_screen, s_screenColour, width, height);
	UseTarget(&s_screen);
	s_viewport = { 0, 0, width, height, 0, 1 };
	glEnableClientState(GL_VERTEX_ARRAY);
	glEnableClientState(GL_COLOR_ARRAY);
	glEnableClientState(GL_SECONDARY_COLOR_ARRAY);
	glEnableClientState(GL_FOG_COORD_ARRAY);
	glEnableClientState(GL_TEXTURE_COORD_ARRAY);
	// the coordinate is the factor itself
	glFogi(GL_FOG_COORD_SRC, GL_FOG_COORD);
	glFogi(GL_FOG_MODE, GL_LINEAR);
	glFogf(GL_FOG_START, 1);
	glFogf(GL_FOG_END, 0);
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
}

// JSRF_TIMES=1: once a second, frames, the milliseconds of the thread's own processor time in a frame, draws and vertices
static void Times(double worked) {
	static double since, work;
	static UINT frames;
	work += worked;
	frames++;
	double now = SDL_GetTicks() / 1000.0;
	if (now - since < 1) return;
	PlatformLog("render: %.0f frames, %.1f ms each, %u draws, %u vertices\n", frames / (now - since), work * 1000 / frames, s_draws / frames, s_drawn / frames);
	since = now;
	work = frames = s_draws = s_drawn = 0;
}

void RenderSwap(DWORD flags) {
	static const bool times = getenv("JSRF_TIMES") != NULL;
	if (times && flags != 2) {
		static double last;
		timespec now;
		clock_gettime(CLOCK_THREAD_CPUTIME_ID, &now);
		double used = now.tv_sec + now.tv_nsec / 1e9;
		Times(used - last);
		last = used;
	}
	if (flags != 4) Present();
	if (flags != 2) PlatformEndFrame();
}

void RenderClear(DWORD flags, D3DCOLOR colour, float z, DWORD stencil) {
	ForgetState();
	GLbitfield bits = 0;
	if (flags & 0xF0) bits |= GL_COLOR_BUFFER_BIT;
	if (flags & 1) bits |= GL_DEPTH_BUFFER_BIT;
	if (flags & 2) bits |= GL_STENCIL_BUFFER_BIT;
	glColorMask(flags >> 4 & 1, flags >> 5 & 1, flags >> 6 & 1, flags >> 7 & 1);
	glDepthMask(1);
	glStencilMask(~0u);
	glClearColor((colour >> 16 & 255) / 255.0f, (colour >> 8 & 255) / 255.0f, (colour & 255) / 255.0f, (colour >> 24) / 255.0f);
	glClearDepth(z);
	glClearStencil(stencil);
	glEnable(GL_SCISSOR_TEST);
	Scissor(s_viewport.X, s_viewport.Y, s_viewport.Width, s_viewport.Height);
	glClear(bits);
}

void RenderSetTarget(D3DTexture * texture) {
	if (texture) {
		ForgetChanged();
		Texture & t = Use(texture, true);
		if (!t.target.frame) {
			Layout layout(texture);
			t.levels = 1;
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
			MakeTarget(t.target, t.name, layout.width, layout.height);
		}
		UseTarget(&t.target);
	} else {
		UseTarget(&s_screen);
	}
	// as Direct3D: a new target's viewport is all of it
	s_viewport = { 0, 0, s_target->width, s_target->height, 0, 1 };
}
void RenderSetViewport(const D3DVIEWPORT8 * viewport) { s_viewport = *viewport; }

void RenderSetTexture(DWORD stage, D3DTexture * texture) { s_bound[stage & 3] = texture; }
D3DTexture * RenderGetTexture(DWORD stage) { return s_bound[stage & 3]; }
void RenderTextureChanged(D3DTexture * texture) { Changed(texture); }
void RenderTextureFreed(D3DTexture * texture) {
	for (D3DTexture *& bound : s_bound)
		if (bound == texture) bound = NULL;
	Changed(texture);
}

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
	Draw(Mode(type), count, streams, indices);
}
void RenderSetStream(UINT stream, const void * vertices, UINT stride) { s_streams[stream & 3] = { (const BYTE *)vertices, stride }; }
void RenderDrawStream(D3DPRIMITIVETYPE type, UINT count, const WORD * indices) { Draw(Mode(type), count, s_streams, indices); }

// On top of the scripted presses: a stick goes to whichever is pushed further, as a real one at rest is never quite 0
void RendererPad(XINPUT_GAMEPAD * pad) {
	pthread_mutex_lock(&s_padLock);
	pad->wButtons |= s_pad.wButtons;
	for (int i = 0; i < 8; i++) pad->bAnalogButtons[i] = std::max(pad->bAnalogButtons[i], s_pad.bAnalogButtons[i]);
	if (abs(s_pad.sThumbLX) > abs(pad->sThumbLX)) pad->sThumbLX = s_pad.sThumbLX;
	if (abs(s_pad.sThumbLY) > abs(pad->sThumbLY)) pad->sThumbLY = s_pad.sThumbLY;
	if (abs(s_pad.sThumbRX) > abs(pad->sThumbRX)) pad->sThumbRX = s_pad.sThumbRX;
	if (abs(s_pad.sThumbRY) > abs(pad->sThumbRY)) pad->sThumbRY = s_pad.sThumbRY;
	pthread_mutex_unlock(&s_padLock);
}
