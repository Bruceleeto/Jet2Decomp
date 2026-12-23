// The simple renderer: fixed function OpenGL that only fills triangles, processed on the CPU (platform/draw).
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
#include "../draw/draw.h"
#include "../draw/texel.h"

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
UINT s_width, s_height;
GLuint s_screenColour;
Target s_screen;
Target * s_target = &s_screen;
D3DVIEWPORT8 & s_viewport = g_vertexState.viewport;

std::unordered_map<D3DTexture *, Texture> s_textures;
pthread_mutex_t s_changedLock = PTHREAD_MUTEX_INITIALIZER;
std::vector<D3DTexture *> s_changed;   // by any thread; GL is the drawing thread's alone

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

	Texture & texture = Use(g_bound[p.stage]);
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

GLenum Mode(D3DPRIMITIVETYPE type) {
	static const GLenum modes[10] = { GL_POINTS, GL_POINTS, GL_LINES, GL_LINE_LOOP, GL_LINE_STRIP, GL_TRIANGLES, GL_TRIANGLE_STRIP,
	                                  GL_TRIANGLE_FAN, GL_QUADS, GL_QUAD_STRIP };
	return type < 10 ? modes[type] : GL_POLYGON;
}

}  // namespace

void DrawBatch(const Batch & batch) {
	static std::vector<GLVertex> vertices;
	if (!s_window) return;
	ForgetChanged();
	const DWORD * rs = g_renderStates;
	bool blended = rs[D3DRS_ALPHABLENDENABLE] != 0, shine = rs[D3DRS_SPECULARENABLE] != 0;
	float upright = Flipped() ? -1 : 1;
	if (vertices.size() < batch.used) vertices.resize(batch.used);
	const BYTE * at = (const BYTE *)vertices.data();
	glVertexPointer(4, GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, position));
	glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(GLVertex), at + offsetof(GLVertex, colour));
	glSecondaryColorPointer(3, GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, added));
	glFogCoordPointer(GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, fog));
	glTexCoordPointer(4, GL_FLOAT, sizeof(GLVertex), at + offsetof(GLVertex, uv));
	if (batch.transformed) glDisable(GL_SCISSOR_TEST);
	else {
		glEnable(GL_SCISSOR_TEST);
		Scissor(s_viewport.X, s_viewport.Y, s_viewport.Width, s_viewport.Height);
	}
	glEnable(GL_COLOR_SUM);
	ShadeBatch(batch, NULL, batch.used);
	for (size_t n = 0; n < batch.passCount; n++) {
		const Pass & p = batch.passes[n];
		if (n && blended && p.blend == BLEND_MULTIPLY) continue;   // it would darken what is behind
		for (UINT i = 0; i < batch.used; i++) {
			const Shaded & v = batch.shaded[i];
			GLVertex & to = vertices[i];
			float colour[4];
			PassColours(p, v, blended, shine, colour, to.added);
			for (int k = 0; k < 4; k++) to.colour[k] = Byte(colour[k]);
			memcpy(to.position, batch.places[i], 16);
			to.position[1] *= upright;
			to.fog = v.fog;
			if (p.stage >= 0) {
				const float * uv = v.uv[p.stage];
				to.uv[0] = uv[0], to.uv[1] = uv[1], to.uv[2] = 0, to.uv[3] = batch.program ? 1 : uv[3];
			}
		}
		Environment(p);
		DrawState(p, n && p.blend != BLEND_DRAW);   // graffiti's layers do not follow the first, which may be empty
		if (batch.indices) glDrawElements(Mode(batch.type), batch.count, GL_UNSIGNED_SHORT, batch.indices);
		else glDrawArrays(Mode(batch.type), 0, batch.count);
	}
}

namespace {

// ---- the window ----

void SaveShot() {
	char name[64];
	if (!DrawShot(name)) return;
	std::vector<BYTE> rows(s_width * s_height * 4), upright(rows.size());
	glBindFramebuffer(GL_READ_FRAMEBUFFER, s_screen.frame);
	glReadPixels(0, 0, s_width, s_height, GL_BGRA, GL_UNSIGNED_BYTE, rows.data());
	for (UINT y = 0; y < s_height; y++) memcpy(&upright[y * s_width * 4], &rows[(s_height - 1 - y) * s_width * 4], s_width * 4);
	SDL_Surface * picture = SDL_CreateRGBSurfaceFrom(upright.data(), s_width, s_height, 32, s_width * 4, 0xFF0000, 0xFF00, 0xFF, 0);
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
	InputRead();
}

void Changed(D3DTexture * texture) {
	pthread_mutex_lock(&s_changedLock);
	if (std::find(s_changed.begin(), s_changed.end(), texture) == s_changed.end()) s_changed.push_back(texture);
	pthread_mutex_unlock(&s_changedLock);
}

}  // namespace

void RenderStart(UINT width, UINT height) {
	if (s_window) return;
	s_width = width;
	s_height = height;
	if (SDL_Init(SDL_INIT_VIDEO)) {
		PlatformLog("render: SDL: %s\n", SDL_GetError());
		_exit(1);
	}
	s_window = SDL_CreateWindow("JSRF", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width * 3 / 2, height * 3 / 2,
	                            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (!s_window || !SDL_GL_CreateContext(s_window)) {
		PlatformLog("render: no window: %s\n", SDL_GetError());
		_exit(1);
	}
	InputStart();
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

void RenderSwap(DWORD flags) {
	if (flags != 2) DrawTimes();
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

void RenderTextureChanged(D3DTexture * texture) { Changed(texture); }
void RenderTextureFreed(D3DTexture * texture) {
	for (D3DTexture *& bound : g_bound)
		if (bound == texture) bound = NULL;
	Changed(texture);
}
D3DTexture * RenderConverted(const TextureDesc *) { return NULL; }

bool DrawScenery(const Scenery &) { return false; }
bool PlaceSkin(const Skin &, const Vertices &, UINT, float (*)[4]) { return false; }
bool ShadeSkin(const Skin &, const Vertices &, const UINT *, UINT, Shaded *) { return false; }
bool DrawsNothing() { return false; }
const bool g_packVertices = false, g_targetsInMemory = true;
const char * const g_discFolder = "game", * const g_cacheFolder = "cache";
