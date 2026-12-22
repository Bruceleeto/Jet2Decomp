/* JSRF Decompilation: JSRF/Graffiti/GraffitiTagSave.cpp
Object 0x0012C9D0-0x001302AF: members of the graffiti menu CGraffitiMenu (the action
eACTID_GRAFFITIMENU) that read the pad on the two-entry boxes (0x12C9D0, 0x12CAA0), name, write, read
and check the custom tag saves on the hard disk (0x12CB40-0x12DF40), cut the picture of a tag into
tiles and save it (0x12DFC0, 0x12E240), load a tag back into the editor (0x12EB90-0x12EEF0) and scan
the disk for the saved tags (0x12F1D0-0x12F2B0); then the members of the page CGraffitiTagSelect that
read the pad on its list of five entries (0x12F2F0), draw a number (0x12F4D0) and draw the list with
the blocks of memory a tag needs (0x12F600). Functions are in original address order.

*/

#include <string.h>
#include "GraffitiMenuTypes.hpp"
#include "../Core/KeyframeAnimation.hpp"
#include "../Files/Language.hpp"
#include "../Input/PadHost.hpp"

extern char ** g_tagSizeHintTexts[6];  // language pointers to the page hints at 0x0013017F
// The object's .bss, in the original's order. Three of them are file-local: the original schedules stores to
// those past later loads of members (0x12E240, 0x12D120) and keeps the frame counter on the FPU across an int
// load (0x12F600), which VC7 only does for a static whose address is never taken; as externals, every one of
// those functions differs.
// Address: 0x002590D8
WORD g_palette[4096] = {0};
// Address: 0x0025B0D8
BYTE g_tagHeader[16] = {0};
// Address: 0x0025B0E8
WCHAR g_saveGameName[16] = {0};
// Address: 0x0025B108
static BYTE * g_compressedTiles = 0;
// Address: 0x0025B10C
static BYTE * g_tileCheckBuffer = 0;
// Address: 0x0025B110
WORD * g_picture16 = 0;
// Address: 0x0025B114
DWORD * g_picture32 = 0;
// Address: 0x0025B118
DWORD g_spareWordC_MAYBE = 0;
// Address: 0x0025B11C
static float g_listMotionFrame = 0.0f;

// Address: 0x0012C9D0
// Status: matching
// The input of a two-entry box (0 yes, 1 no): left and right pick the entry, A or start confirm it (1 for
// the first entry, -1 for the second) and B or back cancel (-1); returns 0 while nothing is chosen. A lost
// controller (padState) blocks the input. Shows the models of the box.
int CGraffitiMenu::InputYesNo() {
	int result = 0;
	if (this->padState == 0) {
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
			this->pageBoxEntry = 0;
			this->PlayMenuSound(3);
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
			this->pageBoxEntry = 1;
			this->PlayMenuSound(3);
		}
		if (this->pageBoxEntry < 0 || this->pageBoxEntry > 1) {
			this->pageBoxEntry = 1;
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
			if (this->pageBoxEntry == 0) {
				result = 1;
				this->PlayMenuSound(0);
			} else {
				result = -1;
				this->PlayMenuSound(2);
			}
		}
		if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
			result = -1;
			this->PlayMenuSound(2);
		}
	}
	this->modelShown[0x27] = 1;
	this->modelShown[0x2B] = 1;
	if (this->pageBoxEntry == 0) {
		this->modelShown[0x2A] = 1;
		this->modelShown[0x25] = 1;
	} else {
		this->modelShown[0x29] = 1;
		this->modelShown[0x26] = 1;
	}
	return result;
}

// Address: 0x0012CAA0
// Status: matching
// The same input as InputYesNo without the models and without the check of the controller.
int CGraffitiMenu::InputYesNoBare() {
	int result = 0;
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) {
		this->pageBoxEntry = 0;
		this->PlayMenuSound(3);
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) {
		this->pageBoxEntry = 1;
		this->PlayMenuSound(3);
	}
	if (this->pageBoxEntry < 0 || this->pageBoxEntry > 1) {
		this->pageBoxEntry = 1;
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 5) {
		if (this->pageBoxEntry == 0) {
			result = 1;
			this->PlayMenuSound(0);
		} else {
			result = -1;
			this->PlayMenuSound(2);
		}
	}
	if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
		result = -1;
		this->PlayMenuSound(2);
	}
	return result;
}

// Address: 0x0012CB40
// Status: matching
// Quality: stand-in (a tens test with two identical arms for the registers, and locals that only order the arithmetic and the stores)
// The identical tens arms preserve the original's ecx quotient and edx character constants: VC7 merges
// them after allocating registers. The redundant condition is a stand-in; the original test is unknown.
// Plain division, digit types, declaration order and independent hundreds/tens tests lose that allocation.
// An else-if chain keeps the allocation, but then every spelling of the ones digit with hundreds becomes number +
// hundreds * 0xFF9C - tens * 10. The text of FormatGraffitiName and WriteSaveName, whose ones digit reads
// number / 100 again, gives this arithmetic, nested or as an else-if chain, but puts hundreds in ecx and tens in edx.
// Names the save of the tag in slot `index`: GRAFFITI and the number index + 1 in three digits (the
// WCHAR name g_saveGameName that XCreateSaveGame takes).
void CGraffitiMenu::MakeSaveName(DWORD page, int index) {
	WORD ones;
	short tens;
	int hundreds;
	int number = index + 1;
	this->saveNumber = number;
	if (number >= 100) {
		hundreds = number / 100;
		if (number >= 10) {
			tens = (number - hundreds * 100) / 10;
		} else {
			tens = (number - hundreds * 100) / 10;
		}
		int hundredsValue = hundreds * 100;  // the local fixes the order of the arithmetic
		ones = tens * -10 - hundredsValue + number;
	} else {
		hundreds = 0;
		if (number >= 10) {
			tens = number / 10;
			ones = number + tens * -10;
		} else {
			tens = 0;
			ones = number & 0xF;
		}
	}
	g_saveGameName[0] = 'G';
	g_saveGameName[1] = 'R';
	g_saveGameName[2] = 'A';
	g_saveGameName[3] = 'F';
	g_saveGameName[4] = 'F';
	g_saveGameName[5] = 'I';
	g_saveGameName[6] = 'T';
	g_saveGameName[7] = 'I';
	g_saveGameName[8] = hundreds + '0';
	int tensDigit = tens + '0';  // the local fixes the order of the stores
	g_saveGameName[9] = tensDigit;
	g_saveGameName[10] = ones + '0';
	g_saveGameName[11] = 0;
}

// Address: 0x0012CC40
// Status: matching
// Allocates the two blocks that the tag save is staged in: 0x80000 bytes
// (read and written as the pixel data) and 0x100000.
void CGraffitiMenu::AllocSaveBlocks() {
	g_picture16 = (WORD *)operator new(0x80000);
	g_picture32 = (DWORD *)operator new(0x100000);
}

// Address: 0x0012CC70
// Status: matching
// Frees the two blocks of AllocSaveBlocks.
void CGraffitiMenu::FreeSaveBlocks() {
	if (g_picture16 != NULL) {
		operator delete(g_picture16);
		g_picture16 = NULL;
	}
	if (g_picture32 != NULL) {
		operator delete(g_picture32);
		g_picture32 = NULL;
	}
}

// Address: 0x0012CCB0
// Status: matching
// Writes the custom tag of size tagSize as the save game `saveGameName` of the drive `drive`: the header,
// four buffers, the layer and the pen, each preceded in the first half of the file by its signature
// (XCalculateSignature), then copies the image of the tag beside it. Returns 1 when written. A failed
// signature leaves the file open, as the original. The last two arguments are not used. The signature is
// cleared by a loop (a `{ 0 }` initializer stores the first dword apart from the others).
int CGraffitiMenu::WriteTagSave(char drive, unsigned short * saveGameName, UINT tagSize, DWORD page_MAYBE, DWORD slot_MAYBE) {
	char root[] = "X:\\";
	root[0] = drive;
	char path[304];
	if (XCreateSaveGame(root, saveGameName, OPEN_ALWAYS, 0, path, 0x104) != ERROR_SUCCESS) {
		return 0;
	}
	char * end = path + strlen(path);
	strcpy(end, g_graffitiSaveFileName);
	DeleteFile(path);
	HANDLE hFile = CreateFile(path, GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return 0;
	}
	DWORD written;
	WriteFile(hFile, g_tagHeader, 0x10, &written, NULL);
	DWORD signature[5];
	for (int i = 0; i < 5; i++) {
		signature[i] = 0;
	}
	HANDLE hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	if (XCalculateSignatureUpdate(hCalcSig, g_tagHeader, 0x10) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_palette, g_bufferSizes[tagSize][0]) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_picture16, g_bufferSizes[tagSize][2]) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_picture32, g_bufferSizes[tagSize][1]) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	if (XCalculateSignatureUpdate(hCalcSig, g_compressedTiles, g_bufferSizes[tagSize][3]) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	BYTE * layer = (BYTE *)this->layers[tagSize];
	if (XCalculateSignatureUpdate(hCalcSig, layer, 0x2D0) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return 0;
	}
	if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)&this->pen, 0x10) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		return 0;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)signature);
	if (!WriteFile(hFile, signature, 0x14, &written, NULL)) {
		CloseHandle(hFile);
		return 0;
	}
	WriteFile(hFile, g_palette, g_bufferSizes[tagSize][0], &written, NULL);
	if (!WriteFile(hFile, g_picture16, g_bufferSizes[tagSize][2], &written, NULL)) {
		return 0;
	}
	if (!WriteFile(hFile, g_picture32, g_bufferSizes[tagSize][1], &written, NULL)) {
		return 0;
	}
	if (!WriteFile(hFile, g_compressedTiles, g_bufferSizes[tagSize][3], &written, NULL)) {
		return 0;
	}
	if (!WriteFile(hFile, layer, 0x2D0, &written, NULL)) {
		return 0;
	}
	if (!WriteFile(hFile, &this->pen, 0x10, &written, NULL)) {
		return 0;
	}
	CloseHandle(hFile);
	strcpy(end, g_saveImageName);
	SetFileAttributes(path, FILE_ATTRIBUTE_NORMAL);
	DeleteFile(path);
	CopyFile(tagSaveImagePaths[tagSize], path, FALSE);
	return 1;
}

// Address: 0x0012D120
// Status: matching
// Quality: stand-in (a test of the file handle with two identical arms for the registers, and the file name appended in a one-iteration loop)
// The identical layer-signature arms keep the layer pointer in ebp across the signature checks. VC7
// merges them after register allocation; the condition is a stand-in for an unknown original test.
// Using a spilled value for that test instead leaves a dead load; a layer pointer local, as in WriteTagSave,
// is spilled as in the plain call. A valued final memcmp also gets the frame and pointer registers right, but
// changes the original's zero-only repe cmpsd comparison.
// The one-iteration strcpy loop and the static g_tileCheckBuffer preserve address and store scheduling.
// Reads the custom tag of the save game GRAFFITInnn of slot `slot` on the drive `drive` into the
// buffers and checks it: the size of the file, that the tag has the size of this->variant, and the seven
// signatures of its parts. Sets the flag of the slot and returns 1 when the tag is good. A failed read leaves
// the file open, as the original.
int CGraffitiMenu::ReadVariantTagSave(char drive, DWORD page, int slot) {
	char root[] = "X:\\";
	root[0] = drive;
	MakeSaveName(page, slot);
	char path[304];
	if (XCreateSaveGame(root, g_saveGameName, OPEN_EXISTING, 0, path, 0x104) != ERROR_SUCCESS) {
		return 0;
	}
	for (int i = 0; i < 1; i++) {
		strcpy(path + strlen(path), g_graffitiSaveFileName);
	}
	memset(g_tagHeader, ' ', sizeof g_tagHeader);
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return 0;
	}
	DWORD sizeHigh;
	DWORD size = GetFileSize(hFile, &sizeHigh);
	if (sizeHigh <= 0 && size >= 0x10) {
		DWORD read;
		ReadFile(hFile, g_tagHeader, 0x10, &read, NULL);
		UINT kind = g_tagHeader[0];
		if (size == g_bufferSizes[kind][1] + g_bufferSizes[kind][2] + g_bufferSizes[kind][3] + 0x37C + g_bufferSizes[kind][0] && kind == this->variant) {
			DWORD signatures[7][5];
			memset(signatures, 0, sizeof signatures);
			for (UINT i = 0; i < 7; i++) {
				if (!ReadFile(hFile, signatures[i], 0x14, &read, NULL)) {
					goto closeFile;
				}
			}
			if (!ReadFile(hFile, g_palette, g_bufferSizes[this->variant][0], &read, NULL)) {
				return 0;
			}
			if (!ReadFile(hFile, g_picture16, g_bufferSizes[this->variant][2], &read, NULL)) {
				return 0;
			}
			if (!ReadFile(hFile, g_picture32, g_bufferSizes[this->variant][1], &read, NULL)) {
				return 0;
			}
			g_tileCheckBuffer = (BYTE *)operator new(g_compressedDwords[this->variant] << 2);
			if (!ReadFile(hFile, g_tileCheckBuffer, g_bufferSizes[this->variant][3], &read, NULL)) {
				operator delete(g_tileCheckBuffer);
				return 0;
			}
			if (!ReadFile(hFile, this->layers[kind], 0x2D0, &read, NULL)) {
				return 0;
			}
			if (!ReadFile(hFile, &this->layerPens[kind], 0x10, &read, NULL)) {
				return 0;
			}
			DWORD computed[5];
			HANDLE hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, g_tagHeader, 0x10) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[0], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_palette, g_bufferSizes[this->variant][0]) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[1], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_picture16, g_bufferSizes[this->variant][2]) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[2], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_picture32, g_bufferSizes[this->variant][1]) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[3], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, g_tileCheckBuffer, g_bufferSizes[this->variant][3]) != ERROR_SUCCESS) {
				XCalculateSignatureEnd(hCalcSig, NULL);
				operator delete(g_tileCheckBuffer);
				goto closeFile;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[4], computed, sizeof computed) != 0) {
				operator delete(g_tileCheckBuffer);
				goto closeFile;
			}
			operator delete(g_tileCheckBuffer);
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (hFile) {
				if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)this->layers[kind], 0x2D0) != ERROR_SUCCESS) {
					goto signatureFailed;
				}
			} else {
				if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)this->layers[kind], 0x2D0) != ERROR_SUCCESS) {
					goto signatureFailed;
				}
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[5], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)&this->layerPens[kind], 0x10) != ERROR_SUCCESS) {
signatureFailed:
				XCalculateSignatureEnd(hCalcSig, NULL);
				goto closeFile;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[6], computed, sizeof computed) != 0) {
				CloseHandle(hFile);
				return 0;
			}
			CloseHandle(hFile);
			if (g_tagHeader[4] != 'J' || g_tagHeader[5] != 'S' || g_tagHeader[6] != 'R' || g_tagHeader[7] != 'F') {
				return 0;
			}
			this->slotGood[slot] = 1;
			return 1;
		}
	}
closeFile:
	CloseHandle(hFile);
	return 0;
}

// Address: 0x0012D6C0
// Status: matching
// Quality: stand-in (a test of the file handle with two identical arms for the registers, and the file name appended in a one-iteration loop)
// The identical layer-signature arms preserve the pointer allocation, as in ReadVariantTagSave; their test is
// a stand-in. The file name is appended in a one-iteration loop, as in CheckTagSave.
// ReadVariantTagSave without the check of the tag size against variant: reads the custom tag of any size from the
// save game GRAFFITInnn of slot `slot` on the drive `drive` and checks its signatures.
int CGraffitiMenu::ReadTagSave(char drive, DWORD page, int slot) {
	char root[] = "X:\\";
	root[0] = drive;
	MakeSaveName(page, slot);
	char path[304];
	if (XCreateSaveGame(root, g_saveGameName, OPEN_EXISTING, 0, path, 0x104) != ERROR_SUCCESS) {
		return 0;
	}
	for (int i = 0; i < 1; i++) {
		strcpy(path + strlen(path), g_graffitiSaveFileName);
	}
	memset(g_tagHeader, ' ', sizeof g_tagHeader);
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return 0;
	}
	DWORD sizeHigh;
	DWORD size = GetFileSize(hFile, &sizeHigh);
	if (sizeHigh <= 0 && size >= 0x10) {
		DWORD read;
		ReadFile(hFile, g_tagHeader, 0x10, &read, NULL);
		UINT kind = g_tagHeader[0];
		if (size == g_bufferSizes[kind][1] + g_bufferSizes[kind][2] + g_bufferSizes[kind][3] + 0x37C + g_bufferSizes[kind][0]) {
			DWORD signatures[7][5];
			memset(signatures, 0, sizeof signatures);
			for (UINT i = 0; i < 7; i++) {
				if (!ReadFile(hFile, signatures[i], 0x14, &read, NULL)) {
					goto closeFile;
				}
			}
			if (!ReadFile(hFile, g_palette, g_bufferSizes[this->variant][0], &read, NULL)) {
				return 0;
			}
			if (!ReadFile(hFile, g_picture16, g_bufferSizes[this->variant][2], &read, NULL)) {
				return 0;
			}
			if (!ReadFile(hFile, g_picture32, g_bufferSizes[this->variant][1], &read, NULL)) {
				return 0;
			}
			g_tileCheckBuffer = (BYTE *)operator new(g_compressedDwords[this->variant] << 2);
			if (!ReadFile(hFile, g_tileCheckBuffer, g_bufferSizes[this->variant][3], &read, NULL)) {
				operator delete(g_tileCheckBuffer);
				return 0;
			}
			if (!ReadFile(hFile, this->layers[kind], 0x2D0, &read, NULL)) {
				return 0;
			}
			if (!ReadFile(hFile, &this->layerPens[kind], 0x10, &read, NULL)) {
				return 0;
			}
			DWORD computed[5];
			HANDLE hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, g_tagHeader, 0x10) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[0], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_palette, g_bufferSizes[this->variant][0]) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[1], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_picture16, g_bufferSizes[this->variant][2]) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[2], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_picture32, g_bufferSizes[this->variant][1]) != ERROR_SUCCESS) {
				goto signatureFailed;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[3], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, g_tileCheckBuffer, g_bufferSizes[this->variant][3]) != ERROR_SUCCESS) {
				XCalculateSignatureEnd(hCalcSig, NULL);
				operator delete(g_tileCheckBuffer);
				goto closeFile;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[4], computed, sizeof computed) != 0) {
				operator delete(g_tileCheckBuffer);
				goto closeFile;
			}
			operator delete(g_tileCheckBuffer);
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (hFile) {
				if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)this->layers[kind], 0x2D0) != ERROR_SUCCESS) {
					goto signatureFailed;
				}
			} else {
				if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)this->layers[kind], 0x2D0) != ERROR_SUCCESS) {
					goto signatureFailed;
				}
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[5], computed, sizeof computed) != 0) {
				goto closeFile;
			}
			hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)&this->layerPens[kind], 0x10) != ERROR_SUCCESS) {
signatureFailed:
				XCalculateSignatureEnd(hCalcSig, NULL);
				goto closeFile;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[6], computed, sizeof computed) != 0) {
				CloseHandle(hFile);
				return 0;
			}
			CloseHandle(hFile);
			if (g_tagHeader[4] != 'J' || g_tagHeader[5] != 'S' || g_tagHeader[6] != 'R' || g_tagHeader[7] != 'F') {
				return 0;
			}
			this->slotGood[slot] = 1;
			return 1;
		}
	}
closeFile:
	CloseHandle(hFile);
	return 0;
}

// Address: 0x0012DC50
// Status: matching
// Quality: stand-in (the file name appended in a one-iteration loop)
// The file name is appended in a one-iteration loop: VC7 removes the loop but forms the strcpy
// destination as (length - src) + path (sub, sub, lea) only in a loop body; written plainly it is
// (path + length) - src (lea, sub). All six such copies in the XBE have the loop form (docs/compiler.md
// section 7); the signatures below are read by a loop of one too. Clearing the flag before the root string
// and closing the file in both branches of the memcmp (the push of hFile is hoisted above the test) give
// the original order.
// Checks the save game GRAFFITInnn of slot `slot` on the drive `drive` by its header only: the size of
// the file, the signature of the header and 'JSRF'. Clears the flag of the slot first; when the save is good,
// sets it and records the tag size of the header in slotKind. The signatures are read by a loop of one
// over a buffer for seven, as for ReadVariantTagSave. A failed header read leaves the file open, as the original.
int CGraffitiMenu::CheckTagSave(char drive, DWORD page, int slot) {
	this->slotGood[slot] = 0;
	char root[] = "X:\\";
	root[0] = drive;
	MakeSaveName(page, slot);
	char path[304];
	if (XCreateSaveGame(root, g_saveGameName, OPEN_EXISTING, 0, path, 0x104) != ERROR_SUCCESS) {
		return 0;
	}
	for (int i = 0; i < 1; i++) {
		strcpy(path + strlen(path), g_graffitiSaveFileName);
	}
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return 0;
	}
	DWORD sizeHigh;
	DWORD size = GetFileSize(hFile, &sizeHigh);
	if (sizeHigh <= 0 && size >= 0x10) {
		BYTE header[16];
		DWORD read;
		memset(header, ' ', sizeof header);
		if (!ReadFile(hFile, header, 0x10, &read, NULL)) {
			return 0;
		}
		DWORD signatures[7][5];
		memset(signatures, 0, sizeof signatures);
		for (UINT i = 0; i < 1; i++) {
			if (!ReadFile(hFile, signatures[i], 0x14, &read, NULL)) {
				goto closeFile;
			}
		}
		HANDLE hCalcSig = XCalculateSignatureBegin(0);
		if (hCalcSig == INVALID_HANDLE_VALUE) {
			return 0;
		}
		if (XCalculateSignatureUpdate(hCalcSig, header, 0x10) != ERROR_SUCCESS) {
			XCalculateSignatureEnd(hCalcSig, NULL);
		} else {
			DWORD computed[5];
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[0], computed, sizeof computed) != 0) {
				CloseHandle(hFile);
				return 0;
			}
			CloseHandle(hFile);
			if (header[4] != 'J' || header[5] != 'S' || header[6] != 'R' || header[7] != 'F') {
				return 0;
			}
			this->slotGood[slot] = 1;
			this->slotKind[slot] = header[0];
			return 1;
		}
	}
closeFile:
	CloseHandle(hFile);
	return 0;
}

// Address: 0x0012DE40
// Status: matching
// Reads the free space of the drive of slot `slot` (0-7 the memory units, 8 the hard disk U:) into
// freeBytesAvailable, totalBytes and totalFreeBytes; FALSE for any other slot or when the call fails.
// The call is written in both branches: that is what hoists the push of the last argument above the test.
BOOL CGraffitiMenu::ReadFreeSpace(int slot) {
	char root[] = "X:\\";
	if (slot >= 0 && slot <= 8) {
		if (slot < 8) {
			root[0] = this->driveLetter;
			return GetDiskFreeSpaceEx(root, &this->freeBytesAvailable, &this->totalBytes, &this->totalFreeBytes) != 0;
		}
		root[0] = 'U';
		return GetDiskFreeSpaceEx(root, &this->freeBytesAvailable, &this->totalBytes, &this->totalFreeBytes) != 0;
	}
	return FALSE;
}

// Address: 0x0012DEA0
// Status: matching
// Whether the hard disk has room for a save of the tag size `tagSize` once the save of size `replacedSize` (-1
// none) is replaced: TRUE when the free space read last (ReadFreeSpace, CheckHardDiskSpace) holds the four buffers plus 0xC494
// bytes, or would with the space of the replaced save (its buffers plus 0xC37C). FALSE above size 4.
BOOL CGraffitiMenu::HasRoomFor(int tagSize, int replacedSize) {
	if (replacedSize > 4) {
		return FALSE;
	}
	UINT needed = g_bufferSizes[tagSize][1] + g_bufferSizes[tagSize][2] + g_bufferSizes[tagSize][3] + 0xC494 + g_bufferSizes[tagSize][0];
	UINT freed;
	if (replacedSize < 0) {
		freed = 0;
	} else {
		freed = g_bufferSizes[replacedSize][2] + g_bufferSizes[replacedSize][3] + g_bufferSizes[replacedSize][1] + 0xC37C + g_bufferSizes[replacedSize][0];
	}
	if (this->freeBytesAvailable.u.HighPart > 0) {
		return TRUE;
	}
	if (this->freeBytesAvailable.u.LowPart >= needed) {
		return TRUE;
	}
	return this->freeBytesAvailable.u.LowPart + freed >= needed;
}

// Address: 0x0012DF40
// Status: matching
// The size is summed in a loop: written out as one expression, VC7 sinks the sum below the HighPart test.
// Reads the free space of the hard disk U: and tells whether it holds a save of the tag size `tagSize` (the
// four buffers plus 0xC494 bytes).
BOOL CGraffitiMenu::CheckHardDiskSpace(int tagSize) {
	char root[] = "X:\\";
	root[0] = 'U';
	if (GetDiskFreeSpaceEx(root, &this->freeBytesAvailable, &this->totalBytes, &this->totalFreeBytes)) {
		UINT needed = 0xC494;
		for (int i = 0; i < 4; i++) {
			needed += g_bufferSizes[tagSize][i];
		}
		if (this->freeBytesAvailable.u.HighPart > 0 || this->freeBytesAvailable.u.LowPart >= needed) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x0012DFC0
// Status: matching
// The first loop is `rgba[k + n]` with k = i * 4: VC7 makes one pointer and runtime differences from it, with the
// second reference as the base, so alpha is written twice (if/else) to be that base, and VC7 turns the if/else into
// sete; dec; and. The tiles start at row * 0x80, col * 0x80 and row * 0x20: VC7 makes its own counters of the three
// products, in that order, and loads the one of the output rows straight into y.
// Cuts the picture of a custom tag of size index `size` into tiles of 128 by 128 pixels, has each one
// compressed and stores the result in g_compressedTiles.
int CGraffitiMenu::CompressPicture(UINT size) {
	UINT i = 0;
	BYTE * rgba = (BYTE *)operator new(g_pictureBytes[size]);
	DWORD * out = (DWORD *)operator new(0x10000);
	DWORD * tile = (DWORD *)operator new(0x10000);
	for (; i < g_picturePixels[size]; i++) {
		UINT c = g_savedPicture[i];
		UINT k = i * 4;
		if (c == 0xC618) {
			rgba[k + 3] = 0;
		} else {
			rgba[k + 3] = 0xFF;
		}
		rgba[k + 2] = (c >> 8) & 0xF8;
		rgba[k + 1] = (c >> 3) & 0xFC;
		rgba[k] = c << 3;
	}
	UINT row = 0;
	if (g_tileGrids[size].rows > 0) {
		do {
			UINT col = 0;
			if (g_tileGrids[size].columns > 0) {
				do {
					int k = 0;
					for (UINT y = row * 0x80; y < row * 0x80 + 0x80; y++) {
						for (UINT x = col * 0x80; x < col * 0x80 + 0x80; x++) {
							tile[k++] = ((DWORD *)rgba)[g_pictureWidths[size] * y + x];
						}
					}
					TextureDesc desc;
					desc.data = tile;
					desc.dimensions = 0x80;
					desc.flags = 0x3000106;
					desc.levels = 0;
					g_pMGameGLInterface->LoadTexture((UINT)out, &desc);
					k = 0;
					DWORD * tiles = (DWORD *)g_compressedTiles;
					for (UINT y = row * 0x20; y < row * 0x20 + 0x20; y++) {
						for (UINT x = col * 0x80; x < col * 0x80 + 0x80; x++) {
							tiles[g_pictureWidths[size] * y + x] = out[k++];
						}
					}
					col++;
				} while (col < g_tileGrids[size].columns);
			}
			row++;
		} while (row < g_tileGrids[size].rows);
	}
	operator delete(tile);
	operator delete(out);
	operator delete(rgba);
	return 0;
}

// Copies part k of the edited tag into the layer of the tag size, field by field in the order of the original
// (the padding bytes 0x05 and 0x0A are not copied); the original has this unrolled five times.
#define COPY_PART(k) 	this->layers[this->variant][k].id = this->parts[k].id; 	this->layers[this->variant][k].x = this->parts[k].x; 	this->layers[this->variant][k].y = this->parts[k].y; 	this->layers[this->variant][k].depth = this->parts[k].depth; 	this->layers[this->variant][k].angleX = this->parts[k].angleX; 	this->layers[this->variant][k].angleY = this->parts[k].angleY; 	this->layers[this->variant][k].angleZ = this->parts[k].angleZ; 	this->layers[this->variant][k].scaleX = this->parts[k].scaleX; 	this->layers[this->variant][k].scaleY = this->parts[k].scaleY; 	this->layers[this->variant][k].scaleZ = this->parts[k].scaleZ; 	this->layers[this->variant][k].colour = this->parts[k].colour; 	this->layers[this->variant][k].textureIndex = this->parts[k].textureIndex; 	this->layers[this->variant][k].style = this->parts[k].style

// Address: 0x0012E240
// Status: matching
// g_compressedTiles is static (see the top of the unit): that is what lets VC7 sink the store of the new buffer
// below the setup of the call of CompressPicture.
// Saves the tag in the buffers g_savedPixels-g_savedPicture (copied to the work buffers of the save, the tiles
// of the picture made) and the parts of the edited tag as the save of slot `slot` for the page
// `page`; deletes the save again when it could not be written. Returns the result of the write.
int CGraffitiMenu::SaveTag(DWORD page, DWORD slot) {
	UINT i = 0;
	if (g_pictureCounts[this->variant] > 0) {
		DWORD * palette = g_picture32;
		do {
			palette[i] = g_savedPixels[i];
			i++;
		} while (i < g_pictureCounts[this->variant]);
	}
	i = 0;
	if (g_paletteCounts[this->variant] > 0) {
		WORD * small = g_savedPalette;
		do {
			g_palette[i] = small[i];
			i++;
		} while (i < g_paletteCounts[this->variant]);
	}
	i = 0;
	if (g_pictureCounts[this->variant] > 0) {
		WORD * big = g_picture16;
		do {
			big[i] = g_savedPicture[i];
			i++;
		} while (i < g_pictureCounts[this->variant]);
	}
	g_compressedTiles = (BYTE *)operator new(g_compressedDwords[this->variant] << 2);
	this->CompressPicture(this->variant);
	for (i = 0; i < 15; i += 5) {
		COPY_PART(i);
		COPY_PART(i + 1);
		COPY_PART(i + 2);
		COPY_PART(i + 3);
		COPY_PART(i + 4);
	}
	g_tagHeader[0] = this->variant & 7;
	g_tagHeader[1] = (char)page * 0x1c + (char)slot;
	g_tagHeader[2] = 0;
	g_tagHeader[3] = 0;
	g_tagHeader[4] = 'J';
	g_tagHeader[5] = 'S';
	g_tagHeader[6] = 'R';
	g_tagHeader[7] = 'F';
	g_tagHeader[0xB] = 0;
	g_tagHeader[0xA] = 0;
	g_tagHeader[9] = 0;
	g_tagHeader[8] = 0;
	g_tagHeader[0xF] = 0;
	g_tagHeader[0xE] = 0;
	g_tagHeader[0xD] = 0;
	g_tagHeader[0xC] = 0;
	MakeSaveName(1, slot);
	int result = WriteTagSave(0x55, g_saveGameName, this->variant, page, slot + 0x1c);
	if (result == 1) {
		this->slotGood[slot] = result;
		this->slotKind[slot] = g_tagHeader[0];
	} else {
		char root[] = "X:\\";
		root[0] = 'U';
		XDeleteSaveGame(root, g_saveGameName);
	}
	operator delete(g_compressedTiles);
	return result;
}

// Address: 0x0012EB90
// Status: matching
// Loads the tag in slot `slot` (page `page`) from its save game: its picture goes to surfaceB, the
// parts and the pen of its kind are taken over into the edited tag and limited to their ranges. Returns 1
// when the tag was read.
int CGraffitiMenu::LoadTag(DWORD page, DWORD slot) {
	MakeSaveName(page, slot);
	if (ReadTagSave(0x55, page, slot) == 0) {
		return 0;
	}
	DWORD * pixels;
	this->surfaceA->Lock((void **)&pixels, 0, 0);
	DWORD * dst = pixels;
	UINT i = 0;
	if (g_pictureCounts[this->variant] > 0) {
		DWORD * src = g_picture32;
		do {
			dst[i] = src[i];
			i++;
		} while (i < g_pictureCounts[this->variant]);
	}
	this->surfaceA->Unlock();
	UINT kind = this->slotKind[slot];
	for (int n = 0; n < 15; n++) {
		this->parts[n].id = this->layers[kind][n].id;
		this->parts[n].x = this->layers[kind][n].x;
		this->parts[n].y = this->layers[kind][n].y;
		this->parts[n].depth = this->layers[kind][n].depth;
		this->parts[n].angleX = this->layers[kind][n].angleX;
		this->parts[n].angleY = this->layers[kind][n].angleY;
		this->parts[n].angleZ = this->layers[kind][n].angleZ;
		this->parts[n].scaleX = this->layers[kind][n].scaleX;
		this->parts[n].scaleY = this->layers[kind][n].scaleY;
		this->parts[n].scaleZ = this->layers[kind][n].scaleZ;
		this->parts[n].colour = this->layers[kind][n].colour;
		this->parts[n].textureIndex = this->layers[kind][n].textureIndex;
		this->parts[n].style = this->layers[kind][n].style;
		if (this->parts[n].id >= 0x84) {
			this->parts[n].id = -1;
		}
		if (this->parts[n].scaleX < 0.1f) {
			this->parts[n].scaleX = 0.1f;
		}
		if (this->parts[n].scaleY < 0.1f) {
			this->parts[n].scaleY = 0.1f;
		}
		if (this->parts[n].scaleX > 5.0f) {
			this->parts[n].scaleX = 5.0f;
		}
		if (this->parts[n].scaleY > 5.0f) {
			this->parts[n].scaleY = 5.0f;
		}
		if (this->parts[n].textureIndex >= 0x50) {
			this->parts[n].textureIndex = 0;
		}
	}
	this->pen.angleX = this->layerPens[kind].angleX;
	this->pen.angleY = this->layerPens[kind].angleY;
	this->pen.angleZ = this->layerPens[kind].angleZ;
	this->pen.size = this->layerPens[kind].size;
	if (this->pen.size <= 0 || this->pen.size > 7) {
		this->pen.size = 3;
	}
	if (this->pen.angleX < 0 || this->pen.angleX > 0x167) {
		this->pen.angleX = 0;
	}
	if (this->pen.angleY < 0 || this->pen.angleY > 0x167) {
		this->pen.angleY = 0;
	}
	if (this->pen.angleZ < 0 || this->pen.angleZ > 0x167) {
		this->pen.angleZ = 0;
	}
	return 1;
}

// Address: 0x0012EDC0
// Status: matching
// Loads the tag in slot `cell` (page `page`) from its save game and lays its picture out in surfaceD, which is
// 1024 pixels wide. Returns 1 when the tag was read.
int CGraffitiMenu::LoadTagPicture(int page, int cell) {
	MakeSaveName(page, cell);
	if (ReadTagSave(0x55, page, cell) == 0) {
		return 0;
	}
	DWORD * pixels;
	this->surfaceD->Lock((void **)&pixels, 0, 0);
	DWORD * dst = pixels;
	for (UINT row = 0; row < g_pictureExtents[this->variant].rows; row++) {
		for (UINT col = 0; col < g_pictureExtents[this->variant].columns; col++) {
			float y = ((float)row + g_picturePositions[this->variant].y) * 1024.0f;
			float x = (float)col + g_picturePositions[this->variant].x;
			dst[(int)(y + x)] = g_picture32[g_pictureExtents[this->variant].pitch * row + col];
		}
	}
	this->surfaceD->Unlock();
	return 1;
}

// Address: 0x0012EEF0
// Status: matching
// Reads the custom tag `tag` of the page `custom` from its save game for the graffiti editor. A tag that is
// missing clears the glyphs of the layers (0 returned); one of the size being edited is laid out in surfaceD
// like LoadTagPicture and its palette copied to the buffer of that size. Returns 1 when it was read.
int CGraffitiMenu::LoadCustomTag(BOOL custom, DWORD tag) {
	MakeSaveName(custom, tag);
	if (ReadVariantTagSave(0x55, custom, tag) == 0) {
		for (int n = 0; n < 15; n++) {
			this->layers[0][n].id = -1;
			this->layers[1][n].id = -1;
			this->layers[2][n].id = -1;
			this->layers[3][n].id = -1;
			this->layers[4][n].id = -1;
		}
		return 0;
	}
	if (g_tagHeader[0] != this->variant) {
		return 0;
	}
	DWORD * pixels;
	this->surfaceD->Lock((void **)&pixels, 0, 0);
	DWORD * dst = pixels;
	for (UINT row = 0; row < g_pictureExtents[this->variant].rows; row++) {
		for (UINT col = 0; col < g_pictureExtents[this->variant].columns; col++) {
			float y = ((float)row + g_picturePositions[this->variant].y) * 1024.0f;
			float x = (float)col + g_picturePositions[this->variant].x;
			dst[(int)(y + x)] = g_picture32[g_pictureExtents[this->variant].pitch * row + col];
		}
	}
	this->surfaceD->Unlock();
	switch (this->variant) {
	case 0: {
		UINT i = 0;
		if (g_pictureCounts[0] > 0) {
			WORD * src = g_picture16;
			do {
				g_tagBufferSS[i] = src[i];
				i++;
			} while (i < g_pictureCounts[this->variant]);
		}
		return 1;
	}
	case 1: {
		UINT i = 0;
		if (g_pictureCounts[1] > 0) {
			WORD * src = g_picture16;
			do {
				g_tagBufferS[i] = src[i];
				i++;
			} while (i < g_pictureCounts[this->variant]);
		}
		return 1;
	}
	case 2: {
		UINT i = 0;
		if (g_pictureCounts[2] > 0) {
			WORD * src = g_picture16;
			do {
				g_tagBufferM[i] = src[i];
				i++;
			} while (i < g_pictureCounts[this->variant]);
		}
		return 1;
	}
	case 3: {
		UINT i = 0;
		if (g_pictureCounts[3] > 0) {
			WORD * src = g_picture16;
			do {
				g_tagBufferL[i] = src[i];
				i++;
			} while (i < g_pictureCounts[this->variant]);
		}
		return 1;
	}
	case 4: {
		UINT i = 0;
		if (g_pictureCounts[4] > 0) {
			WORD * src = g_picture16;
			do {
				g_tagBufferXL[i] = src[i];
				i++;
			} while (i < g_pictureCounts[this->variant]);
		}
		break;
	}
	}
	return 1;
}

// Address: 0x0012F1D0
// Status: matching
// For the hard disk (slot 8): reads its free space and marks all 0x118 slots of tags as empty, then
// asks CheckTagSave to scan each of them. Returns 1; 0 for any other slot.
int CGraffitiMenu::ScanHardDisk(int slot) {
	if (slot != 8) {
		return 0;
	}
	ReadFreeSpace(8);
	for (int i = 0; i < 0x118; i++) {
		this->slotGood[i] = 0;
		this->slotKind[i] = 0xFF;
		CheckTagSave(0x55, 1, i);
	}
	return 1;
}

// Address: 0x0012F220
// Status: matching
// The thread started by StartScan: reads the free space of the hard disk U:, marks all 0x118 slots of
// tags as empty and scans each of them, then clears the global 0x1C8 and ends.
DWORD __stdcall ScanThread(void * unused) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	char root[] = "X:\\";
	root[0] = 'U';
	GetDiskFreeSpaceEx(root, &menu->freeBytesAvailable, &menu->totalBytes, &menu->totalFreeBytes);
	for (int i = 0; i < 0x118; i++) {
		menu->slotGood[i] = 0;
		menu->slotKind[i] = 0xFF;
		menu->CheckTagSave(0x55, 1, i);
	}
	g_lpActMan->SetGlobal((eGLOBAL)0x1C8, 1);
	ExitThread(0);
	return 0;
}

// Address: 0x0012F2B0
// Status: matching
// Sets the global 0x1C8 and starts the thread ScanThread that scans the hard disk, whatever the slot (not used). Returns 1.
int CGraffitiMenu::StartScan(UINT slot) {
	g_lpActMan->SetGlobal((eGLOBAL)0x1C8, 0);
	DWORD threadId;
	CreateThread(NULL, 0, ScanThread, NULL, 0, &threadId);
	return 1;
}

// Address: 0x0012F2F0
// Status: matching
// The input of the list of five entries: up and down (held for 0x19 frames they repeat every 5 frames) move
// the selection with a sound and wrap around; the models of the selected entry are shown. A or start confirm
// (returns 1), B or back cancel (returns -1); 0 while nothing is chosen. A lost controller (padState) blocks
// the input.
int CGraffitiTagSelect::InputTagSize() {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	int selected = this->tagSize;
	if (menu->padState == 0) {
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x1000) {
			menu->holdUp++;
		} else {
			menu->holdUp = 0;
		}
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x2000) {
			menu->holdDown++;
		} else {
			menu->holdDown = 0;
		}
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x4000) {
			menu->holdLeft++;
		} else {
			menu->holdLeft = 0;
		}
		if (g_activeControllerInput_MAYBE.heldButtonMask & 0x8000) {
			menu->holdRight++;
		} else {
			menu->holdRight = 0;
		}
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x4000) || menu->holdLeft > 0x19) {
			if (menu->holdLeft > 0x19) {
				menu->holdLeft = 0x14;
			}
			selected--;
			menu->PlayMenuSound(3);
		}
		if ((g_activeControllerInput_MAYBE.pressedButtonMask & 0x8000) || menu->holdRight > 0x19) {
			if (menu->holdRight > 0x19) {
				menu->holdRight = 0x14;
			}
			selected++;
			menu->PlayMenuSound(3);
		}
		if (selected > 4) {
			selected = 0;
		} else if (selected < 0) {
			selected = 4;
		}
	}
	this->tagSize = selected;
	menu->listShown[0x14] = 1;
	menu->listShown[0x13] = 1;
	menu->listShown[0x11] = 1;
	menu->listShown[0xF] = 1;
	menu->listShown[0x17] = 1;
	switch (this->tagSize) {
	case 0:
		menu->listShown[0x15] = 1;
		menu->listShown[0x14] = 0;
		break;
	case 1:
		menu->listShown[0x16] = 1;
		menu->listShown[0x13] = 0;
		break;
	case 2:
		menu->listShown[0x12] = 1;
		menu->listShown[0x11] = 0;
		break;
	case 3:
		menu->listShown[0x10] = 1;
		menu->listShown[0xF] = 0;
		break;
	case 4:
		menu->listShown[0x18] = 1;
		menu->listShown[0x17] = 0;
		break;
	}
	if (menu->padState == 0) {
		if (!(g_activeControllerInput_MAYBE.pressedButtonMask & 5)) {
			if (g_activeControllerInput_MAYBE.pressedButtonMask & 0xA) {
				menu->PlayMenuSound(2);
				return -1;
			}
		} else {
			menu->PlayMenuSound(0);
			return 1;
		}
	}
	return 0;
}

// Address: 0x0012F4D0
// Status: matching
// Draws `number` (0 to 999, larger numbers show 999) at (x, y) in black, one digit every 12 pixels; the
// leading zeros are left out.
void CGraffitiTagSelect::DrawNumber(int number, float x, float y) {
	// Address: 0x0022866C
	// Symbol: ?digitStrings@?1??DrawNumber@CGraffitiTagSelect@@QAEXHMM@Z@4PAPADA
	// The digits in Shift-JIS. A static of this function: their strings lie behind the tables' strings and
	// ahead of DrawTagList's texts, the table behind the tables in .data.
	static char * digitStrings[10] = {
		"\202O",
		"\202P",
		"\202Q",
		"\202R",
		"\202S",
		"\202T",
		"\202U",
		"\202V",
		"\202W",
		"\202X"
	};
	if (number < 0) {
		return;
	}
	BOOL drawn = FALSE;
	int hundreds;
	if (number > 999) {
		number = 999;
	}
	if (number >= 100) {
		hundreds = number / 100;
	} else {
		hundreds = 0;
	}
	int tens;
	int rest = number - hundreds * 100;
	if (rest >= 10) {
		tens = rest / 10;
	} else {
		tens = 0;
	}
	// The clamp repeats the expression, as a max macro expands; through a local `ones` the subtraction
	// takes the register of number and the load of y is scheduled after it.
	int ones = (number - (tens + hundreds * 10) * 10) < 0 ? 0 : (number - (tens + hundreds * 10) * 10);
	if (hundreds > 0) {
		drawTextEx(x, y, 1.0f, 0xFF000000, 0.6f, 0.8f, digitStrings[hundreds]);
		drawn = TRUE;
	}
	if (tens > 0 || drawn) {
		drawTextEx(x + 12.0f, y, 1.0f, 0xFF000000, 0.6f, 0.8f, digitStrings[tens]);
	}
	drawTextEx(x + 24.0f, y, 1.0f, 0xFF000000, 0.6f, 0.8f, digitStrings[ones]);
}

// Address: 0x0012F600
// Status: matching
// The page and pad tests form one && condition. This lets the failed pad test branch past the final
// memory compare; the compare is not split into a load and a test around the epilogue pops.
// The camera and light are function-scope locals (their stack slots do not overlap).
// The page DrawTagList draws: the models of the list (the entries 0x7C-0x80 lit by the selected entry), and
// under them the texts: how many more blocks of memory a tag of the selected size needs (page 5 of the menu,
// in the six languages), or the hints of the page.
void CGraffitiTagSelect::DrawTagList() {
	// Address: 0x00228694
	// Symbol: ?blocksNeeded@?1??DrawTagList@CGraffitiTagSelect@@QAEXXZ@4PAIA
	// The blocks of memory a tag of each size needs; in .data behind the digits of DrawNumber.
	static UINT blocksNeeded[5] = { 0xb, 0xb, 0x3c, 0x3c, 0x74 };
	CameraBlock camera;
	LightSettings light;
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	if (menu->phase == 4) {
		SampleCameraAnim(menu->cameraDat0, menu->cameraDat1, menu->cameraFrame, &camera);
		g_pMGameGLInterface->SetProjection(camera.fov, camera.nearZ, camera.farZ);
		LookAt(&camera.position.x, &camera.direction.x, camera.roll);
	}
	menu->listShown[0xA] = 1;
	menu->listShown[0] = 1;
	menu->listShown[1] = 1;
	menu->listShown[0x7C] = 1;
	menu->listShown[0x7D] = 1;
	menu->listShown[0x7E] = 1;
	menu->listShown[0x7F] = 1;
	menu->listShown[0x80] = 1;
	if (menu->phase == 5) {
		menu->listShown[0x14] = 1;
		menu->listShown[0x13] = 1;
		menu->listShown[0x11] = 1;
		menu->listShown[0xF] = 1;
		menu->listShown[0x17] = 1;
	}
	if (menu->listShown[0x79] == 0) {
		menu->listShown[0x7B] = 1;
		menu->secondPointerX = -24.0f;
		menu->secondPointerY = 5.4f;
		menu->secondPointerZ = 100.0f;
	}
	Motion * motion = menu->motionDat[2];
	if (motion != NULL) {
		int frames = motion->frames;
		if ((g_listMotionFrame = g_listMotionFrame + 1.0f) >= (float)frames) {
			g_listMotionFrame = 0.0f;
		}
	}
	if (g_alphaBlendEnabled != 1) {
		g_alphaBlendEnabled = 1;
		g_pMGameGLInterface->setAlphaBlendEnabled(1);
	}
	if (g_lighting != 0) {
		g_lighting = 0;
		g_pMGameGLInterface->setLighting(0);
	}
	if (g_textureOps[0] != 2) {
		g_textureOps[0] = 2;
		g_pMGameGLInterface->setTextureOps(0, 2);
	}
	if (g_textureOps[1] != 0) {
		g_textureOps[1] = 0;
		g_pMGameGLInterface->setTextureOps(1, 0);
	}
	g_pMGameGLInterface->SetBlendFunc(0x302, 0x303);
	for (int i = 0; i < 0x89; i++) {
		if (menu->listShown[i] == 0) {
			continue;
		}
		PushMatrix();
		switch (i) {
		case 0x7C:
		case 0x7D:
		case 0x7E:
		case 0x7F:
		case 0x80:
			if ((this->tagSize == 0 && i == 0x7C) || (this->tagSize == 1 && i == 0x7D) || (this->tagSize == 2 && i == 0x7E)
				|| (this->tagSize == 3 && i == 0x7F) || (this->tagSize == 4 && i == 0x80)) {
				g_lightStack.CopyDefaultPart(&light);
				light.fogEnable = FALSE;
				light.lightDirection1.x = 0.0f;
				light.lightDirection1.y = 0.0f;
				light.lightDirection1.z = 1.0f;
				light.lightColour = 0xFFFFFF;
				light.ambient = 0;
				g_lightStack.PushPart();
				g_lightStack.SetPart(&light);
				g_lightStack.ApplyPartLights(FALSE);
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->SetPartColour(0xFFFFFF00);
				menu->listProgress[i]->drawMode = 0;
				TranslateZ(menu->listDepth);
				menu->listProgress[i]->Draw(0, 0);
				g_lightStack.PopPart();
				break;
			}
			menu->listProgress[i]->flags &= ~1;
			menu->listProgress[i]->SetPartColour(0xFFFFFFFF);
		case 0:
		case 1:
			menu->listProgress[i]->drawMode = 0;
			TranslateZ(menu->listDepth);
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x7A:
		case 0x7B:
			if (menu->phase != 4) {
				if (menu->alpha >= 1.0f) {
					menu->listProgress[i]->drawMode = 2;
				} else {
					menu->listProgress[i]->drawMode = 0;
				}
				TranslateX(menu->secondPointerX);
				TranslateY(menu->secondPointerY);
				TranslateZ(menu->secondPointerZ);
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->flags |= 1;
				menu->listProgress[i]->alphaOverride = menu->alpha;
				menu->listProgress[i]->Draw(menu->motionDat[2], g_listMotionFrame);
			}
			menu->listProgress[i]->Draw(0, 0);
			break;
		case 0x79:
			if (menu->phase != 4) {
				menu->listProgress[0x79]->drawMode = 0;
				menu->listProgress[0x79]->flags &= ~1;
				TranslateZ(100.0f);
			}
			menu->listProgress[0x79]->Draw(0, 0);
			break;
		default:
			if (menu->phase != 4) {
				if (menu->alpha >= 1.0f) {
					menu->listProgress[i]->drawMode = 2;
				} else {
					menu->listProgress[i]->drawMode = 0;
				}
				menu->listProgress[i]->flags &= ~1;
				menu->listProgress[i]->flags |= 1;
				menu->listProgress[i]->alphaOverride = menu->alpha;
				TranslateZ(100.0f);
			}
			menu->listProgress[i]->Draw(0, 0);
			break;
		}
		PopMatrix();
	}
	if (menu->phase != 4) {
		D3DCOLOR colour;
		if (menu->alpha >= 1.0f) {
			colour = 0xFFFFFFFF;
		} else {
			colour = ((int)(menu->alpha * 255.0f) << 24) | 0xFFFFFF;
		}
		if (menu->listShown[0x79] == 1 && menu->padState == 0) {
			menu->ReadFreeSpace(8);
			int blocks = blocksNeeded[this->tagSize] - (menu->freeBytesAvailable.u.LowPart >> 14);
			switch (g_Language.Get()) {
			case 0:
				drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\x8aY\x93\x96\x82\xb7\x82\xe9\x83T\x83" "C\x83Y\x82\xcc\x83O\x83\x89\x83t\x83" "B\x83" "e\x83" "B\x81" "E\x83" "f\x81[\x83^\x82\xf0\x90V\x8bK\x82\xc9\x95\xdb\x91\xb6\x82\xb7\x82\xe9");
				drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\x82\xbd\x82\xdf\x82\xc9\x82\xcd\x81" "A\x8d\xc5\x91\xe5\x82\xc5\x82\xa0\x82\xc6\x81@\x81@\x83u\x83\x8d\x83" "b\x83N\x82\xcc\x8b\xf3\x82\xab\x97" "e\x97\xca\x82\xaa\x95K\x97v\x82\xc5\x82\xb7\x81" "B");
				drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\x82`\x83{\x83^\x83\x93\x82\xf0\x89\x9f\x82\xb5\x82\xc4\x95\xdb\x91\xb6\x82\xb9\x82\xb8\x82\xc9\x91\xb1\x82\xaf\x82\xe9\x82\xa9\x81" "A\x82" "a\x83{\x83^\x83\x93\x82\xf0\x89\x9f\x82\xb5\x82\xc4");
				drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\x8b\xf3\x82\xab\x83u\x83\x8d\x83" "b\x83N\x82\xf0\x8am\x95\xdb\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81" "B");
				drawTextEx(65.0f, 228.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\x82\xc8\x82\xa8\x82" "a\x83{\x83^\x83\x93\x82\xf0\x89\x9f\x82\xb7\x82\xc6\x81" "A\x83Q\x81[\x83\x80\x82\xcd\x83\x8a\x83Z\x83" "b\x83g\x82\xb3\x82\xea\x82\xc4\x82\xb5\x82\xdc\x82\xa2");
				drawTextEx(65.0f, 250.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "\x82\xdc\x82\xb7\x82\xcc\x82\xc5\x92\x8d\x88\xd3\x82\xb5\x82\xc4\x82\xad\x82\xbe\x82\xb3\x82\xa2\x81" "B");
				this->DrawNumber(blocks, 259.0f, 162.0f);
				break;
			case 1:
				drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "You need \x81@\x81@ more blocks of memory to save");
				drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "a graffiti of that size. ");
				drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Press the A button to continue without saving,");
				drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "or press the B button to try to create free blocks");
				drawTextEx(65.0f, 228.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "of memory.");
				drawTextEx(65.0f, 250.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Please be aware that the game will be reset if you");
				drawTextEx(65.0f, 272.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "press the B button.");
				this->DrawNumber(blocks, 155.0f, 140.0f);
				break;
			case 2:
				drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Il te faut \x81@\x81@ blocs de m\xe9moire libres pour ");
				drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "sauvegarder un graffiti de cette taille. ");
				drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Appuie sur le bouton A pour continuer sans ");
				drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "sauvegarder ou le bouton B pour lib\xe9rer des blocs ");
				drawTextEx(65.0f, 228.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "de m\xe9moire. La partie sera relanc\xe9" "e si tu ");
				drawTextEx(65.0f, 250.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "appuies sur le bouton B.");
				this->DrawNumber(blocks, 153.0f, 140.0f);
				break;
			case 3:
				drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Zum Speichern eines Graffitis dieser Gr??e ");
				drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "sind\x81@\x81@\x81@zus?tzl. Bl?cke n?tig. ");
				drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Dr?cke die A-Taste, um ohne Speichern ");
				drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "weiterzuspielen, oder die B-Taste, ");
				drawTextEx(65.0f, 228.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "um Speicherplatz freizumachen. ");
				drawTextEx(65.0f, 250.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Wenn du Letzteres machst, wird das Spiel neu gestartet!");
				this->DrawNumber(blocks, 105.0f, 162.0f);
				break;
			case 4:
				drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Necesitas\x81@\x81@\x81@bloques m\xe1s de memoria para guardar ");
				drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "un graffiti de ese tama\xf1o. ");
				drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Presiona el bot\xf3n A para continuar sin");
				drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "guardar o el bot\xf3n B para liberar m\xe1s bloques.");
				this->DrawNumber(blocks, 159.0f, 140.0f);
				break;
			case 5:
				drawTextEx(65.0f, 140.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Ti servono altri \x81@\x81@blocchi di memoria per ");
				drawTextEx(65.0f, 162.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "salvare un graffito di quelle dimensioni. ");
				drawTextEx(65.0f, 184.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "Premi il pulsante A per continuare senza salvare, ");
				drawTextEx(65.0f, 206.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "oppure il pulsante B per cercare di liberare ");
				drawTextEx(65.0f, 228.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "dei blocchi. Se premerai il pulsante B, ");
				drawTextEx(65.0f, 250.0f, 1.0f, 0xFF000000, 0.8f, 0.8f, "la partita andr\xe0 persa.");
				this->DrawNumber(blocks, 205.0f, 140.0f);
				break;
			}
		} else if (menu->padState == 0) {
			drawTextEx(48.0f, 378.0f, 1.0f, colour, 0.8f, 0.8f, g_tagSizeHintTexts[g_Language.Get()][0]);
			drawTextEx(90.0f, 173.0f, 1.0f, colour, 0.8f, 0.8f, g_backHintTexts[g_Language.Get()][0]);
		}
	}
	if (menu->padState != 0) {
		menu->showReconnectControllerMessage();
	}
}

extern UINT g_pictureCounts[5];

extern DWORD g_pictureCopyBytes_MAYBE[5];

extern UINT g_paletteCounts[5];

extern char * tagSaveImagePaths[5];

extern char * g_saveImageName;

extern char * g_graffitiSaveFileName;

extern UINT g_bufferSizes[5][4];

extern UINT g_picturePixels[5];

extern UINT g_pictureBytes[5];

extern TagTiles g_tileGrids[5];

extern UINT g_pictureWidths[5];

extern WORD g_palette[4096];

extern BYTE g_tagHeader[16];

extern WORD * g_picture16;

extern DWORD * g_picture32;

extern WCHAR g_saveGameName[16];

extern char * tagSizeHint_ja[1];

extern char * tagSizeHint_en[1];

extern char * tagSizeHint_fr[1];

extern char * tagSizeHint_de[1];

extern char * tagSizeHint_es[1];

extern char * tagSizeHint_it[1];

extern UINT g_compressedDwords[5];

extern TagExtent g_pictureExtents[5];

extern WORD * g_tagBufferSS;

extern WORD * g_tagBufferS;

extern WORD * g_tagBufferM;

extern WORD * g_tagBufferL;

extern WORD * g_tagBufferXL;

// Address: 0x002284B8
UINT g_pictureCounts[5] = {
	0x4000, 0x4000, 0x20000, 0x20000, 0x40000
};

// Address: 0x002284CC
DWORD g_pictureCopyBytes_MAYBE[5] = {
	0x10000, 0x10000, 0x80000, 0x80000, 0x100000
};

// Address: 0x002284E0
UINT g_paletteCounts[5] = { 0x400, 0x400, 0x600, 0x800, 0x1000 };

// Address: 0x002284F4
UINT g_compressedDwords[5] = {
	0x4000, 0x4000, 0x18000, 0x20000, 0x40000
};

// Address: 0x00228508
char * g_testImagePath_MAYBE = "D:\\Media\\TEST.TGA";

// Address: 0x0022850C
UINT g_tileSizes_MAYBE[5] = { 0x80, 0x80, 0x80, 0x80, 0x80 };

// Address: 0x00228520
UINT g_pictureHeights_MAYBE[5] = { 0x80, 0x180, 0x100, 0x200, 0x200 };

// Address: 0x00228534
UINT g_textureSizes_MAYBE[5] = { 0x100, 0x200, 0x400, 0x100, 0x400 };

// Address: 0x00228548
UINT g_pixelBufferBytes_MAYBE[5] = { 0x10000, 0x10000, 0x60000, 0x80000, 0x100000 };

// Address: 0x0022855C
TagExtent g_pictureExtents[5] = {
	{ 0x80, 0x80, 0x80 },
	{ 0x80, 0x80, 0x80 },
	{ 0x180, 0x100, 0x200 },
	{ 0x200, 0x100, 0x200 },
	{ 0x400, 0x100, 0x400 }
};

// Address: 0x00228598
char * tagSaveImagePaths[5] = {
	"D:\\Media\\Mark\\SaveImageSS.xbx",
	"D:\\Media\\Mark\\SaveImage_S.xbx",
	"D:\\Media\\Mark\\SaveImage_M.xbx",
	"D:\\Media\\Mark\\SaveImage_L.xbx",
	"D:\\Media\\Mark\\SaveImageXL.xbx"
};

// Address: 0x002285AC
char * g_saveImageName = "SaveImage.xbx";

// Address: 0x002285B0
char * g_graffitiSaveFileName = "\\save.dat";

// Address: 0x002285B8
UINT g_bufferSizes[5][4] = { { 0x800, 0x10000, 0x8000, 0x4000 }, { 0x800, 0x10000, 0x8000, 0x4000 }, { 0xc00, 0x80000, 0x40000, 0x20000 }, { 0x1000, 0x80000, 0x40000, 0x20000 }, { 0x2000, 0x100000, 0x80000, 0x40000 } };

// Address: 0x00228608
UINT g_picturePixels[5] = { 0x4000, 0x4000, 0x18000, 0x20000, 0x40000 };

// Address: 0x0022861C
UINT g_pictureBytes[5] = { 0x10000, 0x10000, 0x60000, 0x80000, 0x100000 };

// Address: 0x00228630
TagTiles g_tileGrids[5] = {
	{ 1, 1 },
	{ 1, 1 },
	{ 3, 2 },
	{ 4, 2 },
	{ 8, 2 }
};

// Address: 0x00228658
UINT g_pictureWidths[5] = { 0x80, 0x80, 0x180, 0x200, 0x400 };
