/* Texels of the Xbox's formats, one at a time. */
#ifndef DRAW_TEXEL_H
#define DRAW_TEXEL_H
#include <string.h>
#include "../texture.h"

inline void Unswizzle(const BYTE * from, BYTE * to, UINT width, UINT height, UINT bytes) {
	UINT mx = 0, my = 0;
	for (UINT i = 1, bit = 1; i < width || i < height; i <<= 1) {
		if (i < width) mx |= bit, bit <<= 1;
		if (i < height) my |= bit, bit <<= 1;
	}
	for (UINT y = 0, oy = 0; y < height; y++, oy = (oy - my) & my)
		for (UINT x = 0, ox = 0; x < width; x++, ox = (ox - mx) & mx, to += bytes) memcpy(to, from + (ox + oy) * bytes, bytes);
}

inline DWORD Argb(DWORD a, DWORD r, DWORD g, DWORD b) { return a << 24 | r << 16 | g << 8 | b; }
inline DWORD Five(DWORD v) { v &= 31; return v << 3 | v >> 2; }
inline DWORD Texel(DWORD format, const BYTE * at) {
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
#endif
