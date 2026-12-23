#include "texture.h"
#include "../profile.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unordered_map>
#include <vector>
#include "../platform.h"
#include "../draw/draw.h"
#include "../draw/texel.h"
#include "../../src/MUSASHI/MGameGL.hpp"

extern "C" D3DTexture * PlatformEmptyTexture(UINT width, UINT height);

namespace {

// The game loads and frees on several threads
pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
struct Locked {
	Locked() { pthread_mutex_lock(&s_lock); }
	~Locked() { pthread_mutex_unlock(&s_lock); }
};
std::unordered_map<D3DTexture *, PvrTexture> s_textures;
std::vector<pvr_ptr_t> s_freed[2];    // by the frame being made, and by the one the chip may still draw
const size_t SPARE = 800 * 1024;     // with less than this left, textures are loaded at half their size
size_t s_room;
UINT s_halved;
UINT s_decoded, s_decodedBytes, s_refused;   // the last is what did not fit so far

void Free(PvrTexture & t) {
	if (t.memory) s_freed[0].push_back(t.memory);
	t.memory = NULL;
}

pvr_ptr_t Allocate(size_t bytes) {
	pvr_ptr_t memory = pvr_mem_available() >= bytes ? pvr_mem_malloc(bytes) : NULL;
	if (!memory) s_refused += bytes;
	return memory;
}

// ---- the Xbox's textures ----

DWORD Mix(DWORD a, DWORD b, int x, int y) {
	DWORD r = 0;
	for (int s = 0; s < 32; s += 8) r |= ((a >> s & 255) * x + (b >> s & 255) * y) / (x + y) << s;
	return r;
}

void DecodeBlocks(DWORD format, const BYTE * from, UINT width, UINT height, DWORD * to) {
	for (UINT by = 0; by < height; by += 4)
		for (UINT bx = 0; bx < width; bx += 4) {
			const BYTE * alpha = from;
			if (format != 0x0C) from += 8;
			WORD c0 = *(const WORD *)from, c1 = *(const WORD *)(from + 2);
			DWORD bits = *(const DWORD *)(from + 4), c[4];
			from += 8;
			c[0] = Texel(5, (const BYTE *)&c0), c[1] = Texel(5, (const BYTE *)&c1);
			if (c0 > c1 || format != 0x0C) c[2] = Mix(c[0], c[1], 2, 1), c[3] = Mix(c[0], c[1], 1, 2);
			else c[2] = Mix(c[0], c[1], 1, 1), c[3] = 0;
			BYTE a[8] = { alpha[0], alpha[1] };
			for (int i = 1; i < 7; i++) a[i + 1] = a[0] > a[1] ? (a[0] * (7 - i) + a[1] * i) / 7 : i < 5 ? (a[0] * (5 - i) + a[1] * i) / 5 : i == 5 ? 0 : 255;
			for (UINT i = 0; i < 16; i++, bits >>= 2) {
				DWORD texel = c[bits & 3];
				if (format == 0x0E) texel = (texel & 0xFFFFFF) | (alpha[i / 2] >> (i & 1) * 4 & 15) * 17 << 24;
				if (format == 0x0F) texel = (texel & 0xFFFFFF) | a[*(const unsigned long long *)alpha >> (16 + i * 3) & 7] << 24;
				UINT x = bx + i % 4, y = by + i / 4;
				if (x < width && y < height) to[y * width + x] = texel;
			}
		}
}

// The first level as plain texels, on a side of a power of two
void Decode(const D3DTexture * t, std::vector<DWORD> & texels, UINT & width, UINT & height) {
	Layout layout(t);
	UINT w = layout.width, h = layout.height, bytes = BitsPerPixel(layout.format) / 8, pitch = layout.Pitch(0);
	for (width = 8; width < w; width *= 2) {}
	for (height = 8; height < h; height *= 2) {}
	std::vector<DWORD> own(w * h);
	const BYTE * from = (const BYTE *)t->Data;
	if (IsCompressed(layout.format)) {
		DecodeBlocks(layout.format, from, w, h, own.data());
	} else {
		std::vector<BYTE> plain;
		if (!layout.linear) {
			plain.resize(pitch * h);
			Unswizzle(from, plain.data(), w, h, bytes);
			from = plain.data();
		}
		for (UINT y = 0; y < h; y++)
			for (UINT x = 0; x < w; x++) own[y * w + x] = Texel(layout.format, from + y * pitch + x * bytes);
	}
	// a tiny one is repeated to eight; what is past a linear one's end is its edge
	texels.resize(width * height);
	for (UINT y = 0; y < height; y++)
		for (UINT x = 0; x < width; x++)
			texels[y * width + x] = own[(layout.linear ? std::min(y, h - 1) : y % h) * w + (layout.linear ? std::min(x, w - 1) : x % w)];
}

void Halve(std::vector<DWORD> & texels, UINT & width, UINT & height) {
	UINT w = width / 2, h = height / 2;
	for (UINT y = 0; y < h; y++)
		for (UINT x = 0; x < w; x++) {
			const DWORD * at = &texels[y * 2 * width + x * 2], four[4] = { at[0], at[1], at[width], at[width + 1] };
			DWORD r = 0;
			for (int s = 0; s < 32; s += 8) {
				DWORD sum = 2;
				for (DWORD v : four) sum += v >> s & 255;
				r |= sum / 4 << s;
			}
			texels[y * w + x] = r;
		}
	width = w, height = h;
}

UINT Twiddled(UINT x, UINT y, UINT width, UINT height) {
	UINT at = 0, bit = 0, low = std::min(width, height);
	for (UINT i = 1; i < low; i <<= 1, bit += 2) at |= (y & i ? 1 : 0) << bit | (x & i ? 2 : 0) << bit;
	return at + ((width > height ? x : y) & ~(low - 1)) * low;
}

void Store(const std::vector<DWORD> & texels, UINT width, UINT height, int format, uint16_t * to) {
	for (UINT y = 0; y < height; y++)
		for (UINT x = 0; x < width; x++) {
			DWORD v = texels[y * width + x], a = v >> 24, r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255;
			to[Twiddled(x, y, width, height)] = format == PVR_TXRFMT_RGB565 ? r >> 3 << 11 | g >> 2 << 5 | b >> 3
				: format == PVR_TXRFMT_ARGB1555 ? (a > 127) << 15 | r >> 3 << 10 | g >> 3 << 5 | b >> 3
				: a >> 4 << 12 | r >> 4 << 8 | g >> 4 << 4 | b >> 4;
		}
}

void Upload(const D3DTexture * source, PvrTexture & t) {
	PROFILE(PROFILE_TEXTURES);
	std::vector<DWORD> texels;
	UINT width, height;
	Layout layout(source);
	Decode(source, texels, width, height);
	t.linear = layout.linear;
	t.texelsWide = width, t.texelsHigh = height;
	t.mipmapped = layout.levels > 1 && width == height;
	while (std::max(width, height) > (t.mipmapped ? 256u : 512u) && std::min(width, height) > 8) Halve(texels, width, height);
	bool clear = false, half = false;
	for (DWORD v : texels) clear |= v >> 24 < 16, half |= v >> 24 >= 16 && v >> 24 < 240;
	t.alpha = clear || half;
	t.format = half ? PVR_TXRFMT_ARGB4444 : clear ? PVR_TXRFMT_ARGB1555 : PVR_TXRFMT_RGB565;
	t.width = width, t.height = height;
	size_t count = t.mipmapped ? 3 + (width * width * 4 - 1) / 3 : width * height;
	std::vector<uint16_t> data(count + 16);
	if (t.mipmapped) for (;;) {
		Store(texels, width, height, t.format, &data[3 + (width * width - 1) / 3]);
		if (width == 1) break;
		Halve(texels, width, height);
	} else Store(texels, width, height, t.format, data.data());
	size_t bytes = count * 2 + 31 & ~31;
	t.memory = Allocate(bytes);
	if (t.memory) pvr_txr_load(data.data(), t.memory, bytes);
	s_decoded++;
	s_decodedBytes += bytes;
}

void Forget(D3DTexture * texture) {
	auto found = s_textures.find(texture);
	if (found == s_textures.end()) return;
	Free(found->second);
	s_textures.erase(found);
}

// Nothing is kept of one whose memory was written
void Renew(const D3DTexture * texture, PvrTexture & t) {
	DWORD from[3] = { texture->Format, texture->Size, texture->Data };
	if (!memcmp(t.from, from, sizeof from)) return;
	Free(t);
	t = PvrTexture();
	memcpy(t.from, from, sizeof from);
}

}  // namespace

void PvrStart() { s_room = pvr_mem_available(); }

PvrTexture * PvrUse(D3DTexture * texture) {
	Locked locked;
	PvrTexture & t = s_textures[texture];
	if (!t.converted && !t.target) {
		Renew(texture, t);
		if (!t.uploaded) Upload(texture, t), t.uploaded = true;
	}
	return t.memory ? &t : NULL;
}

const DWORD * PvrShades(D3DTexture * texture) {
	Layout layout(texture);
	if (IsCompressed(layout.format) || layout.linear || layout.width != 256 || layout.height != 256) return NULL;
	Locked locked;
	PvrTexture & t = s_textures[texture];
	if (t.converted || t.target) return NULL;
	Renew(texture, t);
	UINT width, height;
	if (t.shades.empty()) Decode(texture, t.shades, width, height);
	return t.shades.data();
}

PvrTexture * PvrTargetOf(D3DTexture * texture) {
	Locked locked;
	auto found = s_textures.find(texture);
	return found != s_textures.end() && found->second.target && found->second.memory ? &found->second : NULL;
}

void PvrMakeTarget(D3DTexture * texture) {
	Locked locked;
	PvrTexture & t = s_textures[texture];
	if (t.target) return;
	Free(t);
	Layout layout(texture);
	t = PvrTexture();
	t.target = true;
	// coordinates do not depend on its size, so that a small one will do
	for (t.width = 32; t.width < 256 && t.width < (int)layout.width; t.width *= 2) {}
	for (t.height = 32; t.height < 256 && t.height < (int)layout.height; t.height *= 2) {}
	t.linear = layout.linear;
	t.texelsWide = layout.width, t.texelsHigh = layout.height;
	t.format = PVR_TXRFMT_RGB565 | PVR_TXRFMT_NONTWIDDLED;
	t.memory = Allocate(t.width * t.height * 2);
}

void PvrCollect() {
	Locked locked;
	for (pvr_ptr_t memory : s_freed[1]) pvr_mem_free(memory);
	s_freed[1].clear();
	s_freed[0].swap(s_freed[1]);
}

const char * PvrMemory() {
	static char text[128];
	Locked locked;
	size_t left = pvr_mem_available();
	snprintf(text, sizeof text, "%u KB with %u KB left, %u KB refused, %u halved; %u made while running, %u KB", (unsigned)((s_room - left) / 1024),
	         (unsigned)(left / 1024), s_refused / 1024, s_halved, s_decoded, s_decodedBytes / 1024);
	s_decoded = s_decodedBytes = 0;
	return text;
}

void RenderTextureChanged(D3DTexture * texture) {
	Locked locked;
	auto found = s_textures.find(texture);
	if (found != s_textures.end() && !found->second.target) found->second.from[0] = 0;
}
void RenderTextureFreed(D3DTexture * texture) {
	for (D3DTexture *& bound : g_bound)
		if (bound == texture) bound = NULL;
	Locked locked;
	Forget(texture);
}

D3DTexture * RenderConverted(const TextureDesc * desc) {
	PROFILE(PROFILE_TEXTURES);
	const ConvertedTexture * from = (const ConvertedTexture *)desc->data;
	D3DTexture * texture = PlatformEmptyTexture(desc->width, desc->width);
	Locked locked;
	PvrTexture & t = s_textures[texture];
	t = PvrTexture();
	t.converted = true;
	t.format = from->format;
	t.width = from->width, t.height = from->height;
	t.mipmapped = from->flags & 1;
	t.alpha = from->flags & 2;
	UINT bytes = from->bytes;
	if (t.mipmapped && t.format & PVR_TXRFMT_VQ_ENABLE && t.width > 64 && pvr_mem_available() < SPARE) {
		// the largest level comes last: the others do without it, in a third of the memory
		t.width /= 2, t.height /= 2;
		bytes = 2048 + 1 + (t.width * t.width - 1) / 3 + 31 & ~31;
		s_halved++;
	}
	t.memory = Allocate(bytes);
	if (t.memory) pvr_txr_load(from + 1, t.memory, bytes);
	return texture;
}
