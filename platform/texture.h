/* The layout of a texture in memory, from its Xbox header. */
#ifndef PLATFORM_TEXTURE_H
#define PLATFORM_TEXTURE_H
#include <algorithm>
#include <xtl.h>

inline UINT BitsPerPixel(DWORD format) {
	switch (format) {
	case 0x0C: return 4;                                                      // DXT1
	case 0x00: case 0x01: case 0x0B: case 0x0E: case 0x0F: case 0x13: case 0x19: case 0x1B: case 0x1F: return 8;
	case 0x06: case 0x07: case 0x12: case 0x1E: case 0x2A: case 0x2B: case 0x2E: case 0x2F: case 0x33:
	case 0x3A: case 0x3B: case 0x3C: case 0x3F: case 0x40: case 0x41: return 32;
	default: return 16;
	}
}
inline bool IsCompressed(DWORD format) { return format == 0x0C || format == 0x0E || format == 0x0F; }
inline bool IsLinear(DWORD format) {
	return (format >= 0x10 && format <= 0x18) || (format >= 0x1B && format <= 0x25) || (format >= 0x2E && format <= 0x31)
	    || format == 0x35 || format == 0x37 || (format >= 0x3D && format <= 0x41);
}

struct Layout {
	DWORD format;
	UINT width, height, depth, levels, pitch;   // pitch: of a linear one
	bool linear, cube;
	explicit Layout(const D3DPixelContainer * t) {
		format = t->Format >> 8 & 0xFF;
		linear = t->Size != 0;
		cube = (t->Format & 4) != 0;
		if (linear) {
			width = (t->Size & 0xFFF) + 1;
			height = (t->Size >> 12 & 0xFFF) + 1;
			pitch = ((t->Size >> 24) + 1) * 64;
			depth = levels = 1;
		} else {
			width = 1 << (t->Format >> 20 & 0xF);
			height = 1 << (t->Format >> 24 & 0xF);
			depth = 1 << (t->Format >> 28 & 0xF);
			levels = std::max(t->Format >> 16 & 0xF, (DWORD)1);
			pitch = 0;
		}
	}
	UINT Width(UINT level) const { return std::max(width >> level, 1u); }
	UINT Height(UINT level) const { return std::max(height >> level, 1u); }
	UINT Depth(UINT level) const { return std::max(depth >> level, 1u); }
	UINT Pitch(UINT level) const {
		if (linear) return pitch;
		if (IsCompressed(format)) return (Width(level) + 3) / 4 * (format == 0x0C ? 8 : 16);
		return Width(level) * BitsPerPixel(format) / 8;
	}
	UINT Slice(UINT level) const { return Pitch(level) * (IsCompressed(format) ? (Height(level) + 3) / 4 : Height(level)); }
	UINT Offset(UINT level) const {
		UINT offset = 0;
		for (UINT i = 0; i < level; i++) offset += Slice(i) * Depth(i);
		return offset;
	}
	UINT Bytes() const { return cube ? (Offset(levels) + 127 & ~127) * 6 : Offset(levels); }
};

#endif
