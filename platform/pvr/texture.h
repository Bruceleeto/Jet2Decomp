/* Textures in video memory: those tools/convert.py made, and the Xbox's own decoded when first drawn. */
#ifndef PVR_TEXTURE_H
#define PVR_TEXTURE_H
#include <stdint.h>
#include <vector>
#include <xtl.h>
#define _Static_assert static_assert
#include <dc/pvr.h>

struct PvrTexture {
	pvr_ptr_t memory;                 // NULL: there was no room
	int format, width, height;        // PVR_TXRFMT_
	bool mipmapped, alpha;
	bool linear;                      // the game's coordinates count texels, of which the whole width has
	float texelsWide, texelsHigh;
	bool converted, target, uploaded;
	DWORD from[3];                    // the header it was made from
	std::vector<DWORD> shades;        // its texels, when they are read at the vertices
};
/* What follows a converted texture's description in the files */
struct ConvertedTexture {
	uint32_t format;                  // PVR_TXRFMT_
	uint16_t width, height;
	uint32_t bytes;
	uint32_t flags;                   // 1 mipmapped, 2 has alpha
};

void PvrStart();
PvrTexture * PvrUse(D3DTexture * texture);        // NULL when it has no memory
const DWORD * PvrShades(D3DTexture * texture);   // the texels of a plain one of 256 by 256, else NULL
PvrTexture * PvrTargetOf(D3DTexture * texture);   // of one to draw on, else NULL
void PvrMakeTarget(D3DTexture * texture);
void PvrCollect();                                // after a frame: gives back what the frame no longer uses
const char * PvrMemory();
#endif
