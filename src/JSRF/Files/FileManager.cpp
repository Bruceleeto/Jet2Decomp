/* JSRF Decompilation: JSRF/Files/FileManager.cpp
Object 0x0002D080-0x00030D63: FileManager code for the file types Mark default textures
(readMarkDefault), Mark press or tex (the graffiti images: init 0x2D240, read
0x2DBE0 and the helpers 0x2D480-0x2DA70), Mark (the loaders for list, model,
wall, keyboard, font, texture, motion and camera, readMark and the free
function), Misc, mission bin, mission data and the init/check/get functions of
People.

The front part (0x2D080-0x2E170) has no EH frame, so no EH block ties it to
the Mark loaders; it is in this object because the file types follow each other
in table order (default, press or tex, Mark) and the earlier FileManager code
(readMarkFontOrDefault 0x2C040, readGarage 0x2C360) is of other types.

Every function here is a FileManager method (the callers pass the manager in
ecx), as are the loaders 0x2E740-0x2EC50 and 0x2F6B0/0x2F7F0. The slots of the five FileManager function tables (init
0x1EC068, read 0x1EC0F0, check 0x1EC178, get 0x1EC200, free 0x1EC288; 33
entries each, indexed by eFILETYPE) name the others: Mark (19) read 0x2ED30
and free 0x2F420, Misc (11) 0x2F5A0/30120/2F5F0/2F600/30230, mission bin (0)
0x30490/304F0/30630/30660/307A0, mission data (29) 0x30690/30850/30720/30750/
30B30, People (12) init 0x30D00, check 0x30D20, get 0x30D40.

Not matching: ReadCustomTagFile, readMarkPressOrTex and BuildPeople (see there).

g_combinedImage (the combined graffiti image) is a static of this object: no other
unit uses it, and CopyTagToImage only matches when VC7 knows its stores cannot
alias it. g_customTagPixels (the custom tag pixels) is static for the same reason:
the copy loop of ReadCustomTagFile keeps it in a register only then.
*/

#include <string.h>
#include "FileManager.hpp"
#include "../Graffiti/CGraffitiMenu.hpp"
#include "../Player/CPlayer.hpp" // CameraBlock
#include "../Core/CTextureSlots.hpp"
#include "Language.hpp"

extern char * g_peopleFileNames[2]; // the People file names, indexed by id
extern DWORD playerTagIDsPerChapter[11][4][5];
// Address: 0x00230D98
// Layout: stand-in (four bytes of the original's .bss that no code reads, between CEventPlayer's word and this
// object's first; whose they are is not known)
DWORD g_spareWordA_MAYBE = 0;
// Address: 0x00230D9C
unsigned short g_graffitiSaveName[16] = {0};
// Address: 0x00230DBC
static DWORD * g_combinedImage = 0;
// Address: 0x00230DC0
static DWORD * g_customTagPixels = 0;
// Address: 0x00230DC4
void * g_customTagFileBuf = 0;
extern char * g_combinedImageFileNames[4];
extern char * g_chapterPressFileNames[11];
extern char * g_chapterPressAltFileNames_MAYBE[11];
extern UINT g_defaultTagIds[4][5];
extern char * g_MarkPressTextFilenames[150];
extern char * g_tagTextureFileNames[4];
extern char * g_tagSaveFileName;
extern UINT g_tagFileLayouts[5][4];
extern UINT g_tagDwordCounts[5];
extern UINT g_tagRects[5][4];
void FormatGraffitiName(int index);

// Address: 0x0002D240
// Status: matching
BOOL FileManager::initMarkPressOrTex(UINT id) {
	this->tagReadState = 4;
	this->tagGangOrPlayer = 0;
	this->tagSize = 0;
	this->tagGangCount = 4;
	this->tagFallbackUsed = 0;
	this->returnChapterNo = g_SaveData.GetReturnChapterNo();
	switch (id) {
	case 3:
	case 5:
	case 6:
		this->returnChapterNo = 10;
		this->multiplayer = TRUE;
		this->tagReadState = 0;
		for (UINT gang = 0; gang < this->tagGangCount; gang++) {
			for (UINT tag = 0; tag < 5; tag++) {
				g_SaveData.SetSelectedTag(gang, (eTAGTYPE)tag, playerTagIDsPerChapter[this->returnChapterNo][gang][tag], TRUE);
				g_SaveData.SetCustomTagSelected(gang, (eTAGTYPE)tag, FALSE, TRUE);
			}
		}
		break;
	case 1:
	case 2:
	case 4:
		this->multiplayer = FALSE;
		this->tagReadState = 4;
		g_customTagPixels = (DWORD *)operator new(0x100000);
		for (UINT gang = 1; gang < this->tagGangCount; gang++) {
			for (UINT tag = 0; tag < 5; tag++) {
				g_SaveData.SetSelectedTag(gang, (eTAGTYPE)tag, playerTagIDsPerChapter[this->returnChapterNo][gang][tag], FALSE);
				g_SaveData.SetCustomTagSelected(gang, (eTAGTYPE)tag, FALSE, FALSE);
			}
		}
		break;
	case 7:
		this->multiplayer = TRUE;
		this->tagReadState = 4;
		this->tagGangCount = 4;
		g_customTagPixels = (DWORD *)operator new(0x100000);
		break;
	default:
		this->multiplayer = FALSE;
		this->tagReadState = 0;
		for (UINT gang = 0; gang < this->tagGangCount; gang++) {
			for (UINT tag = 0; tag < 5; tag++) {
				g_SaveData.SetSelectedTag(gang, (eTAGTYPE)tag, playerTagIDsPerChapter[this->returnChapterNo][gang][tag], FALSE);
				g_SaveData.SetCustomTagSelected(gang, (eTAGTYPE)tag, FALSE, FALSE);
			}
		}
	}
	void * buffer = operator new(0x100000);
	this->tagDone = 0;
	g_combinedImage = (DWORD *)buffer;
	return TRUE;
}

// Address: 0x0002D460
// Status: matching
UINT FileManager::checkMarkPressOrTex(UINT id) {
	return this->tagDone;
}

// Address: 0x0002D470
// Status: matching
void * FileManager::getMarkPressOrTex(UINT id, UINT y, UINT z) {
	return &this->tagFile;
}

// Address: 0x0002D480
// Status: matching
// The digits are 16-bit (wide characters). The tens digit divides number - number /
// 100 * 100 rather than reusing the 16-bit hundreds digit: the original computes
// hundreds * 100 once as an int for tens and again for ones (where it sums
// tens * 0xFFF6 - hundreds * 100 + number). The wide string GRAFFITI000 (the name of the
// custom graffiti save, "GRAFFITI" and the three digits of index + 1) is built in
// g_graffitiSaveName; the digit for numbers below ten is masked with 0xF as in the
// original (`and ecx, 0xf`).
void FormatGraffitiName(int index) {
	int number = index + 1;
	unsigned short hundreds;
	unsigned short tens;
	unsigned short ones;
	if (number >= 100) {
		hundreds = number / 100;
		tens = (number - number / 100 * 100) / 10;
		ones = number - number / 100 * 100 - tens * 10;
	} else {
		hundreds = 0;
		if (number >= 10) {
			tens = number / 10;
			ones = number - tens * 10;
		} else {
			tens = 0;
			ones = number & 0xF;
		}
	}
	g_graffitiSaveName[0] = 'G';
	g_graffitiSaveName[1] = 'R';
	g_graffitiSaveName[2] = 'A';
	g_graffitiSaveName[3] = 'F';
	g_graffitiSaveName[4] = 'F';
	g_graffitiSaveName[5] = 'I';
	g_graffitiSaveName[6] = 'T';
	g_graffitiSaveName[7] = 'I';
	g_graffitiSaveName[8] = hundreds + '0';
	g_graffitiSaveName[9] = tens + '0';
	g_graffitiSaveName[10] = ones + '0';
	g_graffitiSaveName[11] = 0;
}

// Address: 0x0002D570
// Status: matching
// Quality: stand-in (a loop of one pass around the strcpy, for the form of its destination)
// The header is memset to spaces (the dword stores interleave with the pushes of
// ReadFile only that way). The file name is appended in a one-iteration loop: VC7
// removes the loop but forms the strcpy destination as (length - src) + path only
// in a loop body (docs/compiler.md); without the loop it is lea then sub.
// The source is read in the call: a `name` local is loaded before the loop.
// Every failure is an early return, and the two size tests and the kind test are
// separate ifs, each with its own `CloseHandle(hFile); return FALSE;`. VC7 merges
// those copies late, so the plain `return FALSE` exits share the epilogue of the
// last return in the source (the wrong-magic delete, at the end of the function),
// the delete of the failed pixel read and of the second signature failures joins
// that block at its call, and ebx, ebp and esi are pushed after the strcpy. Joined
// with `||`, the close-and-return block becomes the target of the plain exits and
// ebp is pushed at entry; written as nested ifs that fall out to one close at the
// end, the plain exits share that block's epilogue.
// Reads the custom graffiti save U:\<GRAFFITIxxx>\save.dat for tag index id,
// checks both signatures and the JSRF magic, and copies the pixels to
// g_customTagPixels. Returns TRUE if the save is good. A failed header read, seek or
// signature start leaks the file handle (and the pixel buffer after it is
// allocated), as the original.
BOOL FileManager::ReadCustomTagFile(UINT id) {
	char drive[] = "X:\\";
	drive[0] = 'U';
	FormatGraffitiName(id);
	char path[304];
	if (XCreateSaveGame(drive, g_graffitiSaveName, OPEN_EXISTING, 0, path, 0x104) != ERROR_SUCCESS) {
		return FALSE;
	}
	for (int i = 0; i < 1; i++) {
		strcpy(path + strlen(path), g_tagSaveFileName);
	}
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	DWORD sizeHigh;
	DWORD size = GetFileSize(hFile, &sizeHigh);
	if (sizeHigh > 0) {
		CloseHandle(hFile);
		return FALSE;
	}
	if (size < 0x10) {
		CloseHandle(hFile);
		return FALSE;
	}
	DWORD header[4];
	memset(header, ' ', sizeof header);
	DWORD read;
	if (!ReadFile(hFile, header, 0x10, &read, NULL)) {
		return FALSE;
	}
	UINT kind = *(BYTE *)header;
	if (size != g_tagFileLayouts[kind][1] + g_tagFileLayouts[kind][3] + g_tagFileLayouts[kind][2] + 0x37C + g_tagFileLayouts[kind][0]) {
		CloseHandle(hFile);
		return FALSE;
	}
	if (kind != this->tagSize) {
		CloseHandle(hFile);
		return FALSE;
	}
	LARGE_INTEGER distance;
	DWORD signatures[7][5];
	memset(signatures, 0, sizeof signatures);
	for (UINT i = 0; i < 7; i++) {
		if (!ReadFile(hFile, signatures[i], 0x14, &read, NULL)) {
			CloseHandle(hFile);
			return FALSE;
		}
	}
	distance.QuadPart = g_tagFileLayouts[kind][0];
	if (!SetFilePointerEx(hFile, distance, NULL, FILE_CURRENT)) {
		return FALSE;
	}
	distance.QuadPart = g_tagFileLayouts[kind][2];
	if (!SetFilePointerEx(hFile, distance, NULL, FILE_CURRENT)) {
		return FALSE;
	}
	distance.QuadPart = g_tagFileLayouts[kind][1];
	if (!SetFilePointerEx(hFile, distance, NULL, FILE_CURRENT)) {
		return FALSE;
	}
	g_customTagFileBuf = operator new(g_tagDwordCounts[kind] << 2);
	if (!ReadFile(hFile, g_customTagFileBuf, g_tagFileLayouts[kind][3], &read, NULL)) {
		operator delete(g_customTagFileBuf);
		return FALSE;
	}
	HANDLE hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	DWORD computed[5];
	if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)header, 0x10) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		CloseHandle(hFile);
		return FALSE;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
	if (memcmp(signatures[0], computed, sizeof computed) != 0) {
		CloseHandle(hFile);
		return FALSE;
	}
	hCalcSig = XCalculateSignatureBegin(0);
	if (hCalcSig == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	if (XCalculateSignatureUpdate(hCalcSig, (BYTE *)g_customTagFileBuf, g_tagFileLayouts[kind][3]) != ERROR_SUCCESS) {
		XCalculateSignatureEnd(hCalcSig, NULL);
		CloseHandle(hFile);
		operator delete(g_customTagFileBuf);
		return FALSE;
	}
	XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
	if (memcmp(signatures[4], computed, sizeof computed) != 0) {
		CloseHandle(hFile);
		operator delete(g_customTagFileBuf);
		return FALSE;
	}
	CloseHandle(hFile);
	if (((char *)header)[4] == 'J' && ((char *)header)[5] == 'S' && ((char *)header)[6] == 'R' && ((char *)header)[7] == 'F') {
		for (UINT i = 0; i < g_tagDwordCounts[kind]; i++) {
			g_customTagPixels[i] = ((DWORD *)g_customTagFileBuf)[i];
		}
		operator delete(g_customTagFileBuf);
		return TRUE;
	}
	operator delete(g_customTagFileBuf);
	return FALSE;
}

// Address: 0x0002D8D0
// Status: matching
BOOL FileManager::WriteCombinedImage0() {
	HANDLE hFile;
	if (this->multiplayer == 0) {
		hFile = CreateFile(g_combinedImageFileNames[0], GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	} else {
		hFile = CreateFile(g_combinedImageFileNames[1], GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	}
	if (hFile == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	DWORD written;
	WriteFile(hFile, g_combinedImage, 0x100000, &written, NULL);
	CloseHandle(hFile);
	VirtualFree(this->tagFile, 0, MEM_RELEASE);
	this->tagFile = NULL;
	return TRUE;
}

// Address: 0x0002D950
// Status: matching
BOOL FileManager::WriteCombinedImage1() {
	HANDLE hFile;
	if (this->multiplayer == 0) {
		hFile = CreateFile(g_combinedImageFileNames[2], GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	} else {
		hFile = CreateFile(g_combinedImageFileNames[3], GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	}
	if (hFile == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	DWORD written;
	WriteFile(hFile, g_combinedImage, 0x100000, &written, NULL);
	CloseHandle(hFile);
	VirtualFree(this->tagFile, 0, MEM_RELEASE);
	this->tagFile = NULL;
	return TRUE;
}

// Address: 0x0002D9D0
// Status: matching
BOOL FileManager::WriteTagTexture(UINT index) {
	char path[256];
	wsprintf(path, g_tagTextureFileNames[index]);
	HANDLE hFile = CreateFile(path, GENERIC_WRITE, FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return FALSE;
	}
	DWORD written;
	WriteFile(hFile, this->tagFile, 0x100000, &written, NULL);
	CloseHandle(hFile);
	VirtualFree(this->tagFile, 0, MEM_RELEASE);
	this->tagFile = NULL;
	return TRUE;
}

// Address: 0x0002DA70
// Status: matching
// Plain column loops (VC7 makes the count/pointer do-while itself); g_combinedImage
// is a static of this object, so the stores cannot alias it and its load stays
// out of the inner loop. Copies the pixels of one
// tag size (x, y, width, height from g_tagRects, in blocks of 128 x 32) of the
// gang or player into the 1024-wide image at g_combinedImage.
void FileManager::CopyTagToImage(UINT size, UINT gang) {
	DWORD * file = (DWORD *)this->tagFile;
	UINT y = g_tagRects[size][1] + gang * 2;
	UINT w = g_tagRects[size][2];
	UINT h = g_tagRects[size][3];
	UINT x = g_tagRects[size][0];
	UINT n = 0;
	if (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {
		for (UINT row = y * 32; row < (y + h) * 32; row++) {
			for (UINT col = x * 128; col < (x + w) * 128; col++) {
				g_combinedImage[row * 1024 + col] = file[n];
				n++;
			}
		}
		VirtualFree(this->tagFile, 0, MEM_RELEASE);
		this->tagFile = NULL;
		return;
	}
	for (UINT row = y * 32; row < (y + h) * 32; row++) {
		for (UINT col = x * 128; col < (x + w) * 128; col++) {
			g_combinedImage[row * 1024 + col] = g_customTagPixels[n];
			n++;
		}
	}
}

// Cases 5 and 8 of readMarkPressOrTex: copy the tag just read into the combined image and step to the next size or gang.
// They are inlined in both arms of the custom-tag test; see the note on readMarkPressOrTex.
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes, and the body written out in both arms takes the helper's copy out of the fold)
static __forceinline void copyTagStepSize(FileManager * self) {
	self->CopyTagToImage(self->tagSize, self->tagGangOrPlayer);
	self->tagReadState = 4;
	self->tagSize++;
	if (self->tagSize >= 4) {
		self->tagSize = 0;
		self->tagGangOrPlayer++;
		if (self->tagGangOrPlayer >= 4) {
			self->tagGangOrPlayer = 0;
			self->tagSize = 4;
			self->tagReadState = 6;
		}
	}
}
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes, and the body written out in both arms takes the helper's copy out of the fold)
static __forceinline void copyTagStepGang(FileManager * self) {
	self->CopyTagToImage(self->tagSize, self->tagGangOrPlayer);
	self->tagReadState = 7;
	self->tagGangOrPlayer++;
	if (self->tagGangOrPlayer >= 4) {
		self->tagReadState = 9;
	}
}
// Address: 0x0002DBE0
// Status: matching
// Quality: stand-in (the copy-and-step called in both arms of the custom-tag test, and a goto from case 4 into the failure block of case 7)
// The copy-and-step of cases 5 and 8 is an inlined helper called in both arms of the custom-tag test. That gives the
// original layout: the standard arm keeps the code, and the custom arm is a stub after the case that jumps back into it;
// written once, the zero stores are too few for ebp. Written out in each arm, the function matches, but the helpers'
// copies leave the object and the fold of the whole image moves. The failure block is written out in cases 0 and 2 (the
// compiler merges the copies); in case 4 it is `goto fail`, which gives `je fail; jmp state5`, where the block written
// out there gives `jne state5; jmp fail`.
// Reads the graffiti press (or tex) images: for each tag size and gang or
// player it reads either the standard tag file or the custom one
// (ReadCustomTagFile), falling back to the default tag (and flagging the failure) when
// the custom one is bad, then copies it into the combined image and finally
// writes the images (WriteCombinedImage0/d950).
BOOL FileManager::readMarkPressOrTex() {
	char path[256];
	switch (this->tagReadState) {
	case 0:
		wsprintf(path, g_chapterPressFileNames[this->returnChapterNo]);
		if (!this->BeginReadFromPath(path, &this->tagFile)) {
			this->AbandonRead();
			this->tagDone = TRUE;
			this->tagFallbackUsed = TRUE;
			return TRUE;
		}
		this->tagReadState = 1;
	case 1:
		if (this->CacheHeldFile()) {
			this->WriteTagTexture(this->multiplayer << 1);
			this->tagReadState = 2;
		}
		break;
	case 2:
		wsprintf(path, g_chapterPressAltFileNames_MAYBE[this->returnChapterNo]);
		if (!this->BeginReadFromPath(path, &this->tagFile)) {
			this->AbandonRead();
			this->tagDone = TRUE;
			this->tagFallbackUsed = TRUE;
			return TRUE;
		}
		this->tagReadState = 3;
	case 3:
		if (this->CacheHeldFile()) {
			this->WriteTagTexture(this->multiplayer * 2 + 1);
			this->tagReadState = 10;
			return FALSE;
		}
		break;
	case 4: {
		DWORD tag = g_SaveData.GetSelectedTag(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer);
		if (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {
			wsprintf(path, g_MarkPressTextFilenames[tag]);
			if (!this->BeginReadFromPath(path, &this->tagFile)) {
				this->AbandonRead();
				this->tagDone = TRUE;
				this->tagFallbackUsed = TRUE;
				return TRUE;
			}
		} else if (this->ReadCustomTagFile(tag) != 1) {
			this->tagFallbackUsed = TRUE;
			DWORD fallback = g_defaultTagIds[this->tagGangOrPlayer][this->tagSize];
			g_SaveData.SetSelectedTag(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, fallback, this->multiplayer);
			g_SaveData.SetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, FALSE, this->multiplayer);
			wsprintf(path, g_MarkPressTextFilenames[fallback]);
			if (!this->BeginReadFromPath(path, &this->tagFile)) {
				{ this->AbandonRead(); this->tagDone = TRUE; return TRUE; }
			}
		}
		this->tagReadState = 5;
	}
	case 5:
		if (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {
			if (!this->CacheHeldFile()) {
				return FALSE;
			}
			copyTagStepSize(this);
		} else {
			copyTagStepSize(this);
		}
		break;
	case 6:
		this->WriteCombinedImage0();
		this->tagReadState = 7;
		return FALSE;
	case 7: {
		DWORD tag = g_SaveData.GetSelectedTag(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer);
		if (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {
			wsprintf(path, g_MarkPressTextFilenames[tag]);
			if (!this->BeginReadFromPath(path, &this->tagFile)) {
				this->AbandonRead();
				this->tagDone = TRUE;
				this->tagFallbackUsed = TRUE;
				return TRUE;
			}
		} else if (this->ReadCustomTagFile(tag) != 1) {
			this->tagFallbackUsed = TRUE;
			DWORD fallback = g_defaultTagIds[this->tagGangOrPlayer][this->tagSize];
			g_SaveData.SetSelectedTag(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, fallback, this->multiplayer);
			g_SaveData.SetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, FALSE, this->multiplayer);
			wsprintf(path, g_MarkPressTextFilenames[fallback]);
			if (!this->BeginReadFromPath(path, &this->tagFile)) {
				{ this->AbandonRead(); this->tagDone = TRUE; return TRUE; }
			}
		}
		this->tagReadState = 8;
	}
	case 8:
		if (!g_SaveData.GetCustomTagSelected(this->tagGangOrPlayer, (eTAGTYPE)this->tagSize, this->multiplayer)) {
			if (!this->CacheHeldFile()) {
				return FALSE;
			}
			copyTagStepGang(this);
		} else {
			copyTagStepGang(this);
		}
		break;
	case 9:
		this->WriteCombinedImage1();
		this->tagReadState = 10;
	case 10:
		g_lpActMan->SetGlobal((eGLOBAL)0x1C5, 0);
		if (g_combinedImage != NULL) {
			operator delete(g_combinedImage);
			g_combinedImage = NULL;
		}
		if (g_customTagPixels != NULL) {
			operator delete(g_customTagPixels);
			g_customTagPixels = NULL;
		}
		if (this->tagFallbackUsed != 0) {
			showUnableToLoadGraffiti(-1);
		}
		this->tagDone = TRUE;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x0002E170
// Status: matching
BOOL FileManager::initMark(UINT id) {
	this->markReadState = 0;
	this->markRead = FALSE;
	return TRUE;
}

// Address: 0x0002E190
// Status: matching
BOOL FileManager::checkMark(UINT id) {
	return this->markRead;
}

// Address: 0x0002E1A0
// Status: matching
void * FileManager::getMark(UINT id, UINT y, UINT z) {
	if (this->markRead != 0) {
		return this->markBinHandles_MAYBE;
	}
	return NULL;
}

// Address: 0x0002E1C0
// Status: matching
void FileManager::BuildListProgress(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	UINT i = 0;
	FileSection * section = (FileSection *)file;
	FileSectionEntry * entry = &section->first;
	if (section->count > 0) {
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				FileSection * sub = (FileSection *)(cur->offset + (BYTE *)file);
				FileSectionEntry * data = (FileSectionEntry *)((BYTE *)file + cur->offset + 0x10);
				RelocateModels(sub, data);
				menu->listProgress[i] = new Progress;
				if (i != 0 && i != 2 && i != 3 && i != 4 && i != 5 && i != 6 && (i < 0x19 || i > 0x34)) {
					menu->listProgress[i]->flags &= ~0x40;
					menu->listProgress[i]->flags |= 0x40;
					menu->listProgress[i]->alphaOverride = 1.0f;
				}
				menu->listProgress[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				menu->listProgress[i]->partTextures = menu->listKeys[i];
			} else {
				menu->listProgress[i] = NULL;
			}
			i++;
		} while (i < section->count);
	}
}

// Address: 0x0002E2F0
// Status: matching
void FileManager::SetListBins(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSection * section = (FileSection *)file;
	UINT i = 0;
	FileSectionEntry * entry = &section->first;
	if (section->count > 0) {
		UINT ** out = menu->listKeys;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = (UINT *)((BYTE *)file + cur->offset);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < section->count);
	}
}

// Address: 0x0002E350
// Status: matching
// No section local here: with `FileSection * section = (FileSection *)file` (as
// in 0x2E1C0) the lea of file + cur->offset swaps to [ebx + edx]; casting file at
// each use gives the original [edx + ebx] (docs/smilebit.md).
void FileManager::BuildModelProgress(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSectionEntry * entry = &((FileSection *)file)->first;
	UINT i = 0;
	if (((FileSection *)file)->count > 0) {
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				FileSection * sub = (FileSection *)(cur->offset + (BYTE *)file);
				FileSectionEntry * data = (FileSectionEntry *)(cur->offset + (BYTE *)file + 0x10);
				RelocateModels(sub, data);
				menu->models[i] = new Progress;
				if (i < 0x5E && i != 0x30) {
					menu->models[i]->flags &= ~0x40;
					menu->models[i]->flags |= 0x40;
					menu->models[i]->alphaOverride = 1.0f;
				}
				menu->models[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				menu->models[i]->partTextures = menu->modelKeys[i];
			} else {
				menu->models[i] = NULL;
			}
			i++;
		} while (i < ((FileSection *)file)->count);
	}
}

// Address: 0x0002E460
// Status: matching
void FileManager::SetModelBins(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSection * section = (FileSection *)file;
	UINT i = 0;
	FileSectionEntry * entry = &section->first;
	if (section->count > 0) {
		UINT ** out = menu->modelKeys;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = (UINT *)((BYTE *)file + cur->offset);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < section->count);
	}
}

// Address: 0x0002E4C0
// Status: matching
// No section local here: with `FileSection * section = (FileSection *)file` (as
// in 0x2E1C0) the lea of file + cur->offset swaps to [ebx + edx]; casting file at
// each use gives the original [edx + ebx] (docs/smilebit.md).
void FileManager::BuildWallProgress(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSectionEntry * entry = &((FileSection *)file)->first;
	UINT i = 0;
	if (((FileSection *)file)->count > 0) {
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				FileSection * sub = (FileSection *)(cur->offset + (BYTE *)file);
				FileSectionEntry * data = (FileSectionEntry *)(cur->offset + (BYTE *)file + 0x10);
				RelocateModels(sub, data);
				menu->wallProgress[i] = new Progress;
				if (i == 9 || i == 10 || i == 11) {
					menu->wallProgress[i]->flags &= ~0x40;
					menu->wallProgress[i]->flags |= 0x40;
					menu->wallProgress[i]->alphaOverride = 1.0f;
				}
				menu->wallProgress[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				menu->wallProgress[i]->partTextures = menu->wallKeys[i];
			} else {
				menu->wallProgress[i] = NULL;
			}
			i++;
		} while (i < ((FileSection *)file)->count);
	}
}

// Address: 0x0002E5D0
// Status: matching
void FileManager::SetWallBins(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSection * section = (FileSection *)file;
	UINT i = 0;
	FileSectionEntry * entry = &section->first;
	if (section->count > 0) {
		UINT ** out = menu->wallKeys;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = (UINT *)((BYTE *)file + cur->offset);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < section->count);
	}
}

// Address: 0x0002E630
// Status: matching
void FileManager::BuildKeyboard1Progress(void * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSection * section = (FileSection *)file;
	FileSectionEntry * entry = &section->first;
	UINT i = 0;
	if (section->count > 0) {
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				FileSection * sub = (FileSection *)(cur->offset + (BYTE *)file);
				FileSectionEntry * data = (FileSectionEntry *)((BYTE *)file + cur->offset + 0x10);
				RelocateModels(sub, data);
				menu->keyboard[i] = new Progress;
				menu->keyboard[i]->flags &= ~0x40;
				menu->keyboard[i]->flags |= 0x40;
				menu->keyboard[i]->alphaOverride = 1.0f;
				menu->keyboard[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				menu->keyboard[i]->partTextures = menu->keyboardKeysA[i];
			} else {
				menu->keyboard[i] = NULL;
			}
			i++;
		} while (i < section->count);
	}
}

// Address: 0x0002E740
// Status: matching
void FileManager::SetKeyboard1Bins(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	UINT i = 0;
	FileSectionEntry * entry = &file->first;
	if (file->count > 0) {
		UINT ** out = menu->keyboardKeysA;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = (UINT *)((BYTE *)file + cur->offset);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < file->count);
	}
}

// Address: 0x0002E7A0
// Status: matching
void FileManager::SetKeyboard2Bins(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	UINT i = 0;
	FileSectionEntry * entry = &file->first;
	if (file->count > 0) {
		UINT ** out = menu->keyboardKeysB;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = (UINT *)((BYTE *)file + cur->offset);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < file->count);
	}
}

// Address: 0x0002E800
// Status: matching
void FileManager::BuildFont1Progress(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSectionEntry * entry = &file->first;
	UINT i = 0;
	if (file->count > 0) {
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				FileSection * section = (FileSection *)((BYTE *)file + cur->offset);
				FileSectionEntry * data = (FileSectionEntry *)((BYTE *)file + cur->offset + 0x10);
				RelocateModels(section, data);
				menu->font1Progress[i] = new Progress;
				menu->font1Progress[i]->flags &= ~0x10;
				menu->font1Progress[i]->flags |= 0x10;
				menu->font1Progress[i]->scale = 0.04f;
				menu->font1Progress[i]->height = 0.08f;
				menu->font1Progress[i]->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				menu->font1Progress2[i] = new Progress;
				menu->font1Progress2[i]->flags &= ~0x40;
				menu->font1Progress2[i]->flags |= 0x40;
				menu->font1Progress2[i]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
				menu->font1Progress[i]->partTextures = menu->font1Keys[i];
				menu->font1Progress[i]->flags &= ~1;
			} else {
				menu->font1Progress[i] = NULL;
			}
			i++;
		} while (i < file->count);
	}
}

// Address: 0x0002E970
// Status: matching
void FileManager::SetFont1Models(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	UINT i = 0;
	FileSectionEntry * entry = &file->first;
	if (file->count > 0) {
		UINT ** out = menu->font1Keys;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				*out = (UINT *)((BYTE *)file + cur->offset);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < file->count);
	}
}

// Address: 0x0002E9D0
// Status: matching
// The texture file: the keys of the entries are stored in four single slots
// and three arrays (the entries 0x27-0x76, 0x77-0xC6 and the rest). The
// declaration order of the three array cursors decides which one keeps ebp.
void FileManager::ParseMarkTextures(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	FileSectionEntry * entry = &file->first;
	menu->textures4[3] = -1;
	menu->textures4[0] = -1;
	menu->textures4[1] = -1;
	menu->textures4[2] = -1;
	for (UINT n = 0; n < 80; n++) {
		menu->textures2[n] = -1;
		menu->textures1[n] = -1;
	}
	for (UINT n = 0; n < 14; n++) {
		menu->textures3[n] = -1;
	}
	for (UINT n = 0; n < 80; n++) {
		menu->textures5[n] = -1;
	}
	UINT i = 0;
	if (file->count > 0) {
		UINT * out764 = menu->textures5;
		UINT * out5DC = menu->textures2;
		UINT * out49C = menu->textures1;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			switch (i) {
			case 1:
				if (cur->size > 0) {
					menu->textures4[3] = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
				}
				break;
			case 0x1A:
				if (cur->size > 0) {
					menu->textures4[0] = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
				}
				break;
			case 0xD:
				if (cur->size > 0) {
					menu->textures4[1] = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
				}
				break;
			case 0x25:
				if (cur->size > 0) {
					menu->textures4[2] = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
				}
				break;
			default:
				if (cur->size > 0) {
					if (i >= 0x27 && i <= 0x76) {
						*out5DC = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
						out5DC++;
					} else if (i >= 0x77 && i <= 0xC6) {
						*out49C = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
						out49C++;
					} else {
						*out764 = g_textureSlots.ParseTexture((BYTE *)file + cur->offset);
						out764++;
					}
				}
			}
			i++;
		} while (i < file->count);
	}
}

// Address: 0x0002EBE0
// Status: matching
void FileManager::SetMotionDat(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	UINT i = 0;
	FileSectionEntry * entry = &file->first;
	if (file->count > 0) {
		Motion ** out = menu->motionDat;
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			if (cur->size > 0) {
				Motion * data = (Motion *)((BYTE *)file + cur->offset);
				*out = data;
				RelocateEntries(data);
			} else {
				*out = NULL;
			}
			i++;
			out++;
		} while (i < file->count);
	}
}

// Address: 0x0002EC50
// Status: matching
void FileManager::SetCameraDat(FileSection * file) {
	CGraffitiMenu * menu = (CGraffitiMenu *)g_lpActMan->GetAction(eACTID_GRAFFITIMENU);
	UINT i = 0;
	FileSectionEntry * entry = &file->first;
	if (file->count > 0) {
		do {
			FileSectionEntry * cur = entry;
			entry = (FileSectionEntry *)((BYTE *)file + cur->next);
			switch (i) {
			case 0:
				if (cur->size > 0) {
					menu->cameraDat0 = (CameraBlock *)((BYTE *)file + cur->offset + 8);
					menu->cameraDat0->position.z *= -1.0f;
					menu->cameraDat0->direction.z *= -1.0f;
					menu->cameraDat0->nearZ *= -1.0f;
					menu->cameraDat0->farZ *= -1.0f;
				} else {
					menu->cameraDat0 = NULL;
				}
				break;
			case 1:
				if (cur->size > 0) {
					menu->cameraDat1 = (CameraAnim *)((BYTE *)file + cur->offset + 8);
					RelocateCameraMotion(menu->cameraDat1);
				} else {
					menu->cameraDat1 = NULL;
				}
			}
			i++;
		} while (i < file->count);
	}
}

// Address: 0x0002ED30
// Status: matching
// Reads the files of the graffiti menu (A:\Media\Mark) one step at a time: each
// state starts a read (the paths of the language dependent files are chosen
// with a switch that has no default, as the original), waits for it to be
// complete and hands the file to its loader. The states fall through.
BOOL FileManager::readMark() {
	char path[256];
	switch (this->markReadState) {
	case 0:
		switch (g_Language.Get()) {
		case eLANGUAGE_JA:
			wsprintf(path, "A:\\Media\\Mark\\List_jpn.bin");
			break;
		case eLANGUAGE_EN:
			wsprintf(path, "A:\\Media\\Mark\\List_eng.bin");
			break;
		case eLANGUAGE_FR:
			wsprintf(path, "A:\\Media\\Mark\\List_frn.bin");
			break;
		case eLANGUAGE_DE:
			wsprintf(path, "A:\\Media\\Mark\\List_ger.bin");
			break;
		case eLANGUAGE_ES:
			wsprintf(path, "A:\\Media\\Mark\\List_spa.bin");
			break;
		}
		if (!this->BeginReadFromPath(path, &this->listBin)) {
			return FALSE;
		}
		this->markReadState = 1;
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetListBins(this->listBin);
		this->markReadState = 2;
	case 2:
		switch (g_Language.Get()) {
		case eLANGUAGE_JA:
			wsprintf(path, "A:\\Media\\Mark\\List_jpn.dat");
			break;
		case eLANGUAGE_EN:
			wsprintf(path, "A:\\Media\\Mark\\List_eng.dat");
			break;
		case eLANGUAGE_FR:
			wsprintf(path, "A:\\Media\\Mark\\List_frn.dat");
			break;
		case eLANGUAGE_DE:
			wsprintf(path, "A:\\Media\\Mark\\List_ger.dat");
			break;
		case eLANGUAGE_ES:
			wsprintf(path, "A:\\Media\\Mark\\List_spa.dat");
			break;
		}
		if (!this->BeginReadFromPath(path, &this->listDat)) {
			return FALSE;
		}
		this->markReadState = 3;
	case 3:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildListProgress(this->listDat);
		this->markReadState = 4;
	case 4:
		wsprintf(path, "A:\\Media\\Mark\\model.bin");
		if (!this->BeginReadFromPath(path, &this->modelBin)) {
			return FALSE;
		}
		this->markReadState = 5;
	case 5:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetModelBins(this->modelBin);
		this->markReadState = 6;
	case 6:
		wsprintf(path, "A:\\Media\\Mark\\model.dat");
		if (!this->BeginReadFromPath(path, &this->modelDat)) {
			return FALSE;
		}
		this->markReadState = 7;
	case 7:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildModelProgress(this->modelDat);
		this->markReadState = 8;
	case 8:
		wsprintf(path, "A:\\Media\\Mark\\Wall.bin");
		if (!this->BeginReadFromPath(path, &this->wallBin)) {
			return FALSE;
		}
		this->markReadState = 9;
	case 9:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetWallBins(this->wallBin);
		this->markReadState = 10;
	case 10:
		wsprintf(path, "A:\\Media\\Mark\\Wall.dat");
		if (!this->BeginReadFromPath(path, &this->wallDat)) {
			return FALSE;
		}
		this->markReadState = 11;
	case 11:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildWallProgress(this->wallDat);
		this->markReadState = 12;
	case 12:
		wsprintf(path, "A:\\Media\\Mark\\keyboard1.bin");
		if (!this->BeginReadFromPath(path, &this->keyboard1Bin)) {
			return FALSE;
		}
		this->markReadState = 13;
	case 13:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetKeyboard1Bins((FileSection *)this->keyboard1Bin);
		this->markReadState = 14;
	case 14:
		wsprintf(path, "A:\\Media\\Mark\\keyboard2.bin");
		if (!this->BeginReadFromPath(path, &this->keyboard2Bin)) {
			return FALSE;
		}
		this->markReadState = 15;
	case 15:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetKeyboard2Bins((FileSection *)this->keyboard2Bin);
		this->markReadState = 16;
	case 16:
		wsprintf(path, "A:\\Media\\Mark\\keyboard1.dat");
		if (!this->BeginReadFromPath(path, &this->keyboard1Dat)) {
			return FALSE;
		}
		this->markReadState = 17;
	case 17:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildKeyboard1Progress(this->keyboard1Dat);
		this->markReadState = 18;
	case 18:
		wsprintf(path, "A:\\Media\\Mark\\font1.bin");
		if (!this->BeginReadFromPath(path, &this->font1Bin)) {
			return FALSE;
		}
		this->markReadState = 19;
	case 19:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetFont1Models((FileSection *)this->font1Bin);
		this->markReadState = 20;
	case 20:
		wsprintf(path, "A:\\Media\\Mark\\font1.dat");
		if (!this->BeginReadFromPath(path, &this->font1Dat)) {
			return FALSE;
		}
		this->markReadState = 21;
	case 21:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->BuildFont1Progress((FileSection *)this->font1Dat);
		this->markReadState = 22;
	case 22:
		switch (g_Language.Get()) {
		case eLANGUAGE_JA:
			wsprintf(path, "A:\\Media\\Mark\\tex_jpn.dat");
			break;
		case eLANGUAGE_EN:
			wsprintf(path, "A:\\Media\\Mark\\tex_eng.dat");
			break;
		case eLANGUAGE_FR:
			wsprintf(path, "A:\\Media\\Mark\\tex_frn.dat");
			break;
		case eLANGUAGE_DE:
			wsprintf(path, "A:\\Media\\Mark\\tex_ger.dat");
			break;
		case eLANGUAGE_ES:
			wsprintf(path, "A:\\Media\\Mark\\tex_spa.dat");
			break;
		}
		if (!this->BeginReadFromPath(path, &this->texDat)) {
			return FALSE;
		}
		this->markReadState = 23;
	case 23:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->ParseMarkTextures((FileSection *)this->texDat);
		if (this->texDat != NULL) {
			virtualFree(this->texDat);
			this->texDat = NULL;
		}
		this->markReadState = 24;
	case 24:
		wsprintf(path, "A:\\Media\\Mark\\motion.dat");
		if (!this->BeginReadFromPath(path, &this->motionDat)) {
			return FALSE;
		}
		this->markReadState = 25;
	case 25:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetMotionDat((FileSection *)this->motionDat);
		this->markReadState = 26;
	case 26:
		wsprintf(path, "A:\\Media\\Mark\\camera.dat");
		if (!this->BeginReadFromPath(path, &this->cameraDat)) {
			return FALSE;
		}
		this->markReadState = 27;
	case 27:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetCameraDat((FileSection *)this->cameraDat);
		this->markReadState = 28;
	case 28:
		this->markRead = TRUE;
		return TRUE;
	default:
		return FALSE;
	}
}

// Address: 0x0002F420
// Status: matching
// Frees the Mark files that readMark keeps (texDat was freed by readMark
// itself).
void FileManager::freeMark(UINT id) {
	this->markRead = FALSE;
	if (this->listBin != NULL) {
		VirtualFree(this->listBin, 0, MEM_RELEASE);
		this->listBin = NULL;
	}
	if (this->listDat != NULL) {
		VirtualFree(this->listDat, 0, MEM_RELEASE);
		this->listDat = NULL;
	}
	if (this->modelBin != NULL) {
		VirtualFree(this->modelBin, 0, MEM_RELEASE);
		this->modelBin = NULL;
	}
	if (this->modelDat != NULL) {
		VirtualFree(this->modelDat, 0, MEM_RELEASE);
		this->modelDat = NULL;
	}
	if (this->wallBin != NULL) {
		VirtualFree(this->wallBin, 0, MEM_RELEASE);
		this->wallBin = NULL;
	}
	if (this->wallDat != NULL) {
		VirtualFree(this->wallDat, 0, MEM_RELEASE);
		this->wallDat = NULL;
	}
	if (this->keyboard1Bin != NULL) {
		VirtualFree(this->keyboard1Bin, 0, MEM_RELEASE);
		this->keyboard1Bin = NULL;
	}
	if (this->keyboard2Bin != NULL) {
		VirtualFree(this->keyboard2Bin, 0, MEM_RELEASE);
		this->keyboard2Bin = NULL;
	}
	if (this->keyboard1Dat != NULL) {
		VirtualFree(this->keyboard1Dat, 0, MEM_RELEASE);
		this->keyboard1Dat = NULL;
	}
	if (this->font1Bin != NULL) {
		VirtualFree(this->font1Bin, 0, MEM_RELEASE);
		this->font1Bin = NULL;
	}
	if (this->font1Dat != NULL) {
		VirtualFree(this->font1Dat, 0, MEM_RELEASE);
		this->font1Dat = NULL;
	}
	if (this->motionDat != NULL) {
		VirtualFree(this->motionDat, 0, MEM_RELEASE);
		this->motionDat = NULL;
	}
	if (this->cameraDat != NULL) {
		VirtualFree(this->cameraDat, 0, MEM_RELEASE);
		this->cameraDat = NULL;
	}
}

// Address: 0x0002F5A0
// Status: matching
BOOL FileManager::initMisc(UINT id) {
	if (this->miscFiles != NULL) {
		this->miscReadState = 4;
		return TRUE;
	}
	this->miscFilesLoading = new MiscFiles;
	memset(this->miscFilesLoading, 0, sizeof(MiscFiles));
	this->miscReadState = 0;
	return TRUE;
}

// Address: 0x0002F5F0
// Status: matching
BOOL FileManager::checkMisc(UINT id) {
	return this->miscFiles != NULL;
}

// Address: 0x0002F600
// Status: matching
void * FileManager::getMisc(UINT id, UINT y, UINT z) {
	MiscFiles * misc = this->miscFiles;
	if (misc != NULL) {
		switch (y) {
		case 0:
			switch (z) {
			case 0x100:
				return (void *)0x103;
			case 0x101:
				return (void *)0x102;
			}
			return (void *)misc->textureKeysFirst[z];
		case 1:
			return misc->models[z];
		case 2:
			return misc->section5Models[z];
		case 3:
			return misc->section7Skins[z];
		case 4:
			return misc->entrySections[z];
		case 5:
			return misc->cameraSections[z];
		}
	}
	return NULL;
}

// Address: 0x0002F6B0
// Status: matching
void FileManager::SetMiscFiles(FileSection * file, MiscFiles * misc) {
	FileSectionEntry * entry = &file->first;
	UINT i = 0;
	if (file->count > 0) {
		do {
			switch (i) {
			case 0:
				if (entry->size != 0) {
					FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
					FileSectionEntry * e = &section->first;
					UINT j = 0;
					if (section->count > 0) {
						void ** out = misc->entrySections;
						do {
							if (j >= 9) {
								break;
							}
							if (e->size != 0) {
								void * data = (BYTE *)section + e->offset;
								RelocateEntries(data);
								*out = data;
							}
							e = (FileSectionEntry *)((BYTE *)section + e->next);
							j++;
							out++;
						} while (j < section->count);
					}
				}
				break;
			case 1:
				if (entry->size != 0) {
					FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
					FileSectionEntry * e = &section->first;
					UINT j = 0;
					if (section->count > 0) {
						void ** out = misc->cameraSections;
						do {
							if (j >= 5) {
								break;
							}
							if (e->size != 0) {
								void * data = (BYTE *)section + e->offset + 8;
								RelocateCameraMotion(data);
								*out = data;
							}
							e = (FileSectionEntry *)((BYTE *)section + e->next);
							j++;
							out++;
						} while (j < section->count);
					}
				}
			}
			entry = (FileSectionEntry *)((BYTE *)file + entry->next);
			i++;
		} while (i < file->count);
	}
}

// Address: 0x0002F7F0
// Status: matching
// Quality: stand-in (identical cases written apart and a switch of one case, for the jump table; single members indexed as arrays through (&member)[j])
// Reads Misc.dat into the table being built (misc, this->miscFilesLoading): each
// top level section holds a kind of data. The loops stop after the number of
// entries the table has room for; the sections 4 to 7 take one entry.
// Source forms the bytes depend on: the model switch of case 3 is a direct
// jump table in the original (one entry per j), which VC7 builds only with
// twelve or more distinct case bodies; with fewer it adds a byte index table.
// Cases 0 and 1, 5 and 0x10, and 0xB and 0xC-0xE are therefore written as
// separate identical copies (twelve bodies), which VC7 merges again after
// choosing the table; in this source order the merges and the register
// rotation come out as in the original. j is one function-scope counter (its stack slot comes
// before the case cursors), and the texture keys of cases 0 and 1 take their
// data pointer in a local (eax for the argument). The
// `switch (j) { case 0: }` in cases 5 and 7 keeps j in the table index (an
// `if (j == 0)` lets VC7 fold it to 0), which gives the original length.
void FileManager::ReadMisc(FileSection * file, MiscFiles * misc) {
	UINT j;
	FileSectionEntry * entry = &file->first;
	for (UINT i = 0; i < file->count; i++) {
		switch (i) {
		case 0:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 3) {
						break;
					}
					if (e->size != 0) {
						void * data = (BYTE *)section + e->offset;
						misc->textureKeysFirst[j] = g_textureSlots.ParseTexture(data);
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 1:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 10) {
						break;
					}
					if (e->size != 0) {
						void * data = (BYTE *)section + e->offset;
						misc->textures[j] = g_textureSlots.ParseTexture(data);
					}
					misc->textureCount++;
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 2:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 18) {
						break;
					}
					if (e->size != 0) {
						misc->sectionCopies[j] = operator new(e->size);
						memcpy(misc->sectionCopies[j], (BYTE *)section + e->offset, e->size);
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 3:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 18) {
						break;
					}
					if (e->size != 0) {
						FileSection * sub = (FileSection *)((BYTE *)section + e->offset);
						void * data = &sub->first;
						RelocateModels(sub, data);
						this->miscFilesLoading->models[j] = new Progress;
						this->miscFilesLoading->models[j]->flags &= ~8;
						this->miscFilesLoading->models[j]->flags |= 8;
						this->miscFilesLoading->models[j]->stage1Key = TextureKeyForKind(0);
						this->miscFilesLoading->models[j]->partTextures = (UINT *)this->miscFilesLoading->sectionCopies[j];
						switch (j) {
						case 0:
							this->miscFilesLoading->models[j]->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 2;
							break;
						case 1:
							this->miscFilesLoading->models[j]->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 2;
							break;
						case 3:
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 2;
							break;
						case 4:
							this->miscFilesLoading->models[j]->flags &= ~2;
							this->miscFilesLoading->models[j]->flags |= 2;
							this->miscFilesLoading->models[j]->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 5;
							break;
						case 5:
							this->miscFilesLoading->models[j]->flags &= ~2;
							this->miscFilesLoading->models[j]->flags |= 2;
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 5;
							break;
						case 6:
						case 7:
						case 8:
						case 9:
						case 10:
							this->miscFilesLoading->models[j]->flags &= ~2;
							this->miscFilesLoading->models[j]->flags |= 2;
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 5;
							break;
						case 0xB:
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 2;
							break;
						case 0xC:
						case 0xD:
						case 0xE:
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 2;
							break;
						case 0x10:
							this->miscFilesLoading->models[j]->flags &= ~2;
							this->miscFilesLoading->models[j]->flags |= 2;
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 5;
							break;
						case 0x11:
							this->miscFilesLoading->models[j]->flags &= ~0x40;
							this->miscFilesLoading->models[j]->flags |= 0x40;
						case 0xF:
							this->miscFilesLoading->models[j]->CreateWithSecondBuffer(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->models[j]->drawMode = 2;
							break;
						case 2:
						default:
							this->miscFilesLoading->models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							break;
						}
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 4:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 1) {
						break;
					}
					if (e->size != 0) {
						(&misc->section5Copy)[j] = operator new(e->size);
						memcpy((&misc->section5Copy)[j], (BYTE *)section + e->offset, e->size);
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 5:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 1) {
						break;
					}
					if (e->size != 0) {
						FileSection * sub = (FileSection *)((BYTE *)section + e->offset);
						void * data = &sub->first;
						RelocateModels(sub, data);
						this->miscFilesLoading->section5Models[j] = new CGizaProgress_MAYBE;
						this->miscFilesLoading->models[j]->flags &= ~8;
						this->miscFilesLoading->models[j]->flags |= 8;
						switch (j) {
						case 0:
							this->miscFilesLoading->section5Models[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->section5Models[j]->partTextures = (UINT *)this->miscFilesLoading->section5Copy;
							this->miscFilesLoading->section5Models[j]->stage1Key = TextureKeyForKind(j);
						}
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 6:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 1) {
						break;
					}
					if (e->size != 0) {
						(&misc->section7Copy)[j] = operator new(e->size);
						memcpy((&misc->section7Copy)[j], (BYTE *)section + e->offset, e->size);
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
			break;
		case 7:
			if (entry->size != 0) {
				FileSection * section = (FileSection *)((BYTE *)file + entry->offset);
				FileSectionEntry * e = &section->first;
				for (j = 0; j < section->count; j++) {
					if (j >= 1) {
						break;
					}
					if (e->size != 0) {
						FileSection * sub = (FileSection *)((BYTE *)section + e->offset);
						void * data = &sub->first;
						RelocateModels(sub, data);
						this->miscFilesLoading->section7Skins[j] = new CSkinProgress;
						this->miscFilesLoading->models[j]->flags &= ~8;
						this->miscFilesLoading->models[j]->flags |= 8;
						switch (j) {
						case 0:
							this->miscFilesLoading->section7Skins[j]->flags &= ~2;
							this->miscFilesLoading->section7Skins[j]->flags |= 2;
							this->miscFilesLoading->section7Skins[j]->Create(g_pMGameGLInterface, g_drawFactory, (ProgressNode *)data);
							this->miscFilesLoading->section7Skins[j]->partTextures = (UINT *)misc->section7Copy;
						}
					}
					e = (FileSectionEntry *)((BYTE *)section + e->next);
				}
			}
		}
		entry = (FileSectionEntry *)((BYTE *)file + entry->next);
	}
}

// Address: 0x00030120
// Status: matching
// Reads D:\Media\Misc\Misc.bin into the table being built, relocates it,
// reads Misc.dat, fills the table from it and makes it the table in use.
BOOL FileManager::readMisc() {
	switch (this->miscReadState) {
	case 0:
		if (!this->BeginReadFromPath("D:\\Media\\Misc\\Misc.bin",&this->miscFilesLoading->fileBuf)) {
			return FALSE;
		}
		this->miscReadState = 1;
	case 1:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->SetMiscFiles((FileSection *)this->miscFilesLoading->fileBuf, this->miscFilesLoading);
		this->miscReadState = 2;
	case 2:
		if (!this->BeginReadFromPath("D:\\Media\\Misc\\Misc.dat",&this->miscDat)) {
			return FALSE;
		}
		this->miscReadState = 3;
	case 3:
		if (!this->CacheHeldFile()) {
			return FALSE;
		}
		this->ReadMisc((FileSection *)this->miscDat, this->miscFilesLoading);
		VirtualFree(this->miscDat, 0, MEM_RELEASE);
		this->miscDat = NULL;
		this->miscFiles = this->miscFilesLoading;
		this->miscFilesLoading = NULL;
		this->miscReadState = 4;
	case 4:
		return TRUE;
	default:
		return FALSE;
	}
}

// Address: 0x00030230
// Status: matching
// Quality: stand-in (the texture keys walked by a byte offset over the array)
// Frees the Misc table being built (miscFilesLoading) and the one in use
// (miscFiles): the textures, the copies of the data, the models, Misc.bin
// and the table itself, and Misc.dat. The first loop over the texture keys
// of the table in use steps a byte offset over the array (the other loops index); written
// with an index it addresses the keys with the registers swapped.
void FileManager::freeMisc(UINT id) {
	if (this->miscFilesLoading != NULL) {
		for (UINT k = 0; k < 3; k++) {
			if (this->miscFilesLoading->textureKeysFirst[k] != 0) {
				g_textureSlots.ReleaseTexture(this->miscFilesLoading->textureKeysFirst[k]);
			}
		}
		for (UINT k = 0; k < this->miscFilesLoading->textureCount; k++) {
			if (this->miscFilesLoading->textures[k] != 0) {
				g_textureSlots.ReleaseTexture(this->miscFilesLoading->textures[k]);
			}
		}
		this->miscFilesLoading->textureCount = 0;
		for (UINT k = 0; k < 18; k++) {
			if (this->miscFilesLoading->sectionCopies[k] != NULL) {
				operator delete(this->miscFilesLoading->sectionCopies[k]);
			}
			if (this->miscFilesLoading->models[k] != NULL) {
				delete this->miscFilesLoading->models[k];
			}
		}
		if (this->miscFilesLoading->fileBuf != NULL) {
			VirtualFree(this->miscFilesLoading->fileBuf, 0, MEM_RELEASE);
		}
		operator delete(this->miscFilesLoading);
		this->miscFilesLoading = NULL;
	}
	if (this->miscDat != NULL) {
		VirtualFree(this->miscDat, 0, MEM_RELEASE);
		this->miscDat = NULL;
	}
	if (this->miscFiles != NULL) {
		for (UINT k = 0; k < sizeof(this->miscFiles->textureKeysFirst); k += sizeof(DWORD)) {
			if (*(DWORD *)((BYTE *)this->miscFiles->textureKeysFirst + k) != 0) {
				g_textureSlots.ReleaseTexture(*(DWORD *)((BYTE *)this->miscFiles->textureKeysFirst + k));
			}
		}
		for (UINT k = 0; k < this->miscFiles->textureCount; k++) {
			if (this->miscFiles->textures[k] != 0) {
				g_textureSlots.ReleaseTexture(this->miscFiles->textures[k]);
			}
		}
		this->miscFiles->textureCount = 0;
		for (UINT k = 0; k < 18; k++) {
			if (this->miscFiles->sectionCopies[k] != NULL) {
				operator delete(this->miscFiles->sectionCopies[k]);
			}
			if (this->miscFiles->models[k] != NULL) {
				delete this->miscFiles->models[k];
			}
		}
		if (this->miscFiles->section5Copy != NULL) {
			operator delete(this->miscFiles->section5Copy);
		}
		if (this->miscFiles->section5Models[0] != NULL) {
			delete this->miscFiles->section5Models[0];
		}
		if (this->miscFiles->section7Copy != NULL) {
			operator delete(this->miscFiles->section7Copy);
		}
		if (this->miscFiles->section7Skins[0] != NULL) {
			delete this->miscFiles->section7Skins[0];
		}
		if (this->miscFiles->fileBuf != NULL) {
			VirtualFree(this->miscFiles->fileBuf, 0, MEM_RELEASE);
		}
		operator delete(this->miscFiles);
		this->miscFiles = NULL;
	}
}

// Address: 0x00030490
// Status: matching
BOOL FileManager::initMissionBin(UINT id) {
	LoadedMissionBin * mission = this->missionBins;
	while (mission != NULL) {
		if (mission->id == id) {
			return FALSE;
		}
		mission = mission->next;
	}
	this->nextMissionBinReadSwitch = 0;
	this->missionId = id;
	mission = (LoadedMissionBin *)operator new(sizeof(LoadedMissionBin));
	this->pendingMissionBin = mission;
	memset(mission, 0, sizeof(LoadedMissionBin));
	return TRUE;
}

// Address: 0x000304F0
// Status: matching
// Reads the mission file D:\Media\Mission\mssnCCNN.bin (chapter and mission
// number as four digits), relocates it and appends it to the list.
BOOL FileManager::readMissionBin() {
	BOOL readOk;
	char missionBinPath[260];
	switch (this->nextMissionBinReadSwitch) {
	case 0:
		wsprintf(missionBinPath, "D:\\Media\\Mission\\mssn%1d%1d%1d%1d.bin", ((this->missionId >> 16) / 10) % 10, (this->missionId >> 16) % 10, ((this->missionId & 0xFFFF) / 10) % 10, (this->missionId & 0xFFFF) % 10);
		readOk = this->BeginReadFromPath(missionBinPath, (void **)&this->pendingMissionBin->buf);
		if (!readOk) {
			return FALSE;
		}
		this->nextMissionBinReadSwitch = 1;
	case 1:
		readOk = this->CacheHeldFile();
		if (!readOk) {
			return FALSE;
		}
		resolveMissionBinPtrs(this->pendingMissionBin->buf);
		this->nextMissionBinReadSwitch = 2;
	case 2:
		this->pendingMissionBin->ptrToNextOfPrev = this->ptrToNextOfLastMissionBin;
		*this->ptrToNextOfLastMissionBin = this->pendingMissionBin;
		this->ptrToNextOfLastMissionBin = &this->pendingMissionBin->next;
		this->pendingMissionBin->id = this->missionId;
		this->pendingMissionBin = NULL;
		this->nextMissionBinReadSwitch = 3;
	case 3:
		return TRUE;
	default:
		return FALSE;
	}
}

// Address: 0x00030630
// Status: matching
BOOL FileManager::checkMissionBin(UINT missionId) {
	for (LoadedMissionBin * mission = this->missionBins; mission != NULL; mission = mission->next) {
		if (mission->id == missionId) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x00030660
// Status: matching
MissionBin * FileManager::getMissionBin(UINT id, int y, int z) {
	for (LoadedMissionBin * mission = this->missionBins; mission != NULL; mission = mission->next) {
		if (mission->id == id && y == 0) {
			return mission->buf;
		}
	}
	return NULL;
}

// Address: 0x00030690
// Status: matching
BOOL FileManager::initMissionDat(UINT id) {
	for (LoadedMissionDat * dat = this->missionDats; dat != NULL; dat = dat->next) {
		if (dat->id == id) {
			return FALSE;
		}
	}
	this->missionDatState = 0;
	this->missionDatId = id;
	this->missionDatFile = NULL;
	this->missionDatReading = (LoadedMissionDat *)operator new(sizeof(LoadedMissionDat));
	memset(this->missionDatReading, 0, sizeof(LoadedMissionDat));
	MissionBin * bin = (MissionBin *)FileGet(eFILETYPE_MISSIONBIN, id, 0, 0);
	if (bin != NULL) {
		this->missionDatReading->count = bin->totalTags;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00030720
// Status: matching
BOOL FileManager::checkMissionDat(UINT id) {
	for (LoadedMissionDat * dat = this->missionDats; dat != NULL; dat = dat->next) {
		if (dat->id == id) {
			return TRUE;
		}
	}
	return FALSE;
}

// Address: 0x00030750
// Status: matching
void * FileManager::getMissionDat(UINT id, UINT y, UINT z) {
	for (LoadedMissionDat * dat = this->missionDats; dat != NULL; dat = dat->next) {
		if (dat->id == id) {
			switch (y) {
			case 0:
				return dat->tableA[z];
			case 1:
				return dat->tableB[z];
			}
		}
	}
	return NULL;
}

// Address: 0x000307A0
// Status: matching
void FileManager::freeMissionBin(UINT fileId) {
	if (this->pendingMissionBin != NULL) {
		if (this->pendingMissionBin->buf != NULL) {
			VirtualFree(this->pendingMissionBin->buf, 0, MEM_RELEASE);
		}
		operator delete(this->pendingMissionBin);
		this->pendingMissionBin = NULL;
	}
	LoadedMissionBin * mission;
	for (mission = this->missionBins; mission != NULL; mission = mission->next) {
		if (mission->id == fileId) break;
	}
	if (mission != NULL) {
		if (mission->buf != NULL) {
			VirtualFree(mission->buf, 0, MEM_RELEASE);
		}
		*mission->ptrToNextOfPrev = mission->next;
		if (mission->next != NULL) {
			mission->next->ptrToNextOfPrev = mission->ptrToNextOfPrev;
		} else {
			this->ptrToNextOfLastMissionBin = mission->ptrToNextOfPrev;
		}
		operator delete(mission);
	}
}

// Address: 0x00030850
// Status: matching
// Quality: stand-in (the file pointer copied to a local, and the record held in two locals, for the registers)
// Reads the mission data file D:\Media\Mission\mssnCCNN.dat: one record per
// mission part, copied (0x50 bytes) into tableA and with a drawing record
// built from the mesh behind it in tableB.
// The file buffer is read into a local before the record cast: without it the
// two table stores (tableA[index] =, tableB[index] =) swap ecx and edx (the
// local renumbers VC7's temporaries).
BOOL FileManager::readMissionDat() {
	BOOL readOk;
	char path[260];
	switch (this->missionDatState) {
	case 0:
		wsprintf(path, "D:\\Media\\Mission\\mssn%1d%1d%1d%1d.dat", ((this->missionDatId >> 16) / 10) % 10, (this->missionDatId >> 16) % 10, ((this->missionDatId & 0xFFFF) / 10) % 10, (this->missionDatId & 0xFFFF) % 10);
		readOk = this->BeginReadFromPath(path, &this->missionDatFile);
		if (!readOk) {
			return FALSE;
		}
		this->missionDatState = 1;
	case 1:
		readOk = this->CacheHeldFile();
		if (!readOk) {
			return FALSE;
		}
		this->missionDatReading->tableA = (MissionDatRecordHead **)operator new(this->missionDatReading->count * 4);
		memset(this->missionDatReading->tableA, 0, this->missionDatReading->count * 4);
		this->missionDatReading->tableB = (BatchDrawRecord **)operator new(this->missionDatReading->count * 4);
		memset(this->missionDatReading->tableB, 0, this->missionDatReading->count * 4);
		{
			void * file = this->missionDatFile;
			MissionDatRecord * record = (MissionDatRecord *)file;
			HRESULT hr = g_batchBuffer.AllocBuffers();
			if (hr >= 0) {
				int index;
				do {
					MissionDatRecord * cur = record;
					if (cur->index >= 0 && record->index < (int)this->missionDatReading->count) {
						this->missionDatReading->tableA[record->index] = new MissionDatRecordHead;
						*this->missionDatReading->tableA[record->index] = *record;
						FileSection * mesh = &record->mesh;
						RelocateModels(mesh, &mesh->first);
						this->missionDatReading->tableB[record->index] = new BatchDrawRecord;
						AppendBatchMesh(this->missionDatReading->tableB[record->index], record->index, g_pMGameGLInterface, g_drawFactory, (MeshDescription **)&mesh->first);
					}
					index = cur->index;
					record = (MissionDatRecord *)((BYTE *)record + record->size);
				} while (index >= 0);
				g_batchBuffer.CreateMeshHandle();
			}
		}
		VirtualFree(this->missionDatFile, 0, MEM_RELEASE);
		this->missionDatFile = NULL;
		this->missionDatState = 2;
	case 2:
		this->missionDatReading->ptrToNextOfPrev = this->missionDatsTail;
		*this->missionDatsTail = this->missionDatReading;
		this->missionDatsTail = &this->missionDatReading->next;
		this->missionDatReading->id = this->missionId;
		this->missionDatReading = NULL;
		this->missionDatState = 3;
	case 3:
		return TRUE;
	}
	return FALSE;
}

// Address: 0x00030B30
// Status: matching
// Frees the mission data being read, then the one of the id.
void FileManager::freeMissionDat(UINT id) {
	g_batchBuffer.ReleaseMesh();
	if (this->missionDatReading != NULL) {
		if (this->missionDatReading->tableA != NULL) {
			for (UINT k = 0; k < this->missionDatReading->count; k++) {
				if (this->missionDatReading->tableA[k] != NULL) {
					delete this->missionDatReading->tableA[k];
				}
			}
			operator delete(this->missionDatReading->tableA);
		}
		if (this->missionDatReading->tableB != NULL) {
			for (UINT k = 0; k < this->missionDatReading->count; k++) {
				if (this->missionDatReading->tableB[k] != NULL) {
					delete this->missionDatReading->tableB[k];
				}
			}
			operator delete(this->missionDatReading->tableB);
		}
		if (this->missionDatFile != NULL) {
			VirtualFree(this->missionDatFile, 0, MEM_RELEASE);
			this->missionDatFile = NULL;
		}
		operator delete(this->missionDatReading);
		this->missionDatReading = NULL;
	}
	LoadedMissionDat * dat;
	for (dat = this->missionDats; dat != NULL; dat = dat->next) {
		if (dat->id == id) break;
	}
	if (dat != NULL) {
		if (dat->tableA != NULL) {
			for (UINT k = 0; k < dat->count; k++) {
				if (dat->tableA[k] != NULL) {
					delete dat->tableA[k];
				}
			}
			operator delete(dat->tableA);
		}
		if (dat->tableB != NULL) {
			for (UINT k = 0; k < dat->count; k++) {
				if (dat->tableB[k] != NULL) {
					delete dat->tableB[k];
				}
			}
			operator delete(dat->tableB);
		}
		*dat->ptrToNextOfPrev = dat->next;
		if (dat->next != NULL) {
			dat->next->ptrToNextOfPrev = dat->ptrToNextOfPrev;
		} else {
			this->missionDatsTail = dat->ptrToNextOfPrev;
		}
		operator delete(dat);
	}
}

// Address: 0x001EDE50
DWORD playerTagIDsPerChapter[11][4][5] = { { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 1, 0x1d, 0x39, 0x55, 0x71 }, { 2, 0x1e, 0x3a, 0x56, 0x72 }, { 3, 0x1f, 0x3b, 0x57, 0x73 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x8c, 0x8d, 0x8e, 0x8f, 0x90 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 3, 0x1f, 0x3b, 0x57, 0x73 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x8c, 0x8d, 0x8e, 0x8f, 0x90 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 3, 0x1f, 0x3b, 0x57, 0x73 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x8c, 0x8d, 0x8e, 0x8f, 0x90 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 3, 0x1f, 0x3b, 0x57, 0x73 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x8c, 0x8d, 0x8e, 0x8f, 0x90 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 0xd, 0x20, 0x41, 0x58, 0x75 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 1, 0x1d, 0x39, 0x55, 0x71 }, { 2, 0x1e, 0x3a, 0x56, 0x72 }, { 3, 0x1f, 0x3b, 0x57, 0x73 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x91, 0x92, 0x93, 0x94, 0x95 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 0xd, 0x20, 0x41, 0x58, 0x75 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x91, 0x92, 0x93, 0x94, 0x95 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 0xd, 0x20, 0x41, 0x58, 0x75 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x13, 0x2f, 0x4a, 0x59, 0x77 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 0xd, 0x20, 0x41, 0x58, 0x75 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 0x91, 0x92, 0x93, 0x94, 0x95 }, { 0x18, 0x34, 0x4d, 0x5a, 0x7c }, { 0xd, 0x20, 0x41, 0x58, 0x75 } }, { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 1, 0x1d, 0x39, 0x55, 0x71 }, { 2, 0x1e, 0x3a, 0x56, 0x72 }, { 3, 0x1f, 0x3b, 0x57, 0x73 } } };

// Address: 0x001EE1C0
char * g_chapterPressFileNames[11] = {
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_0.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_1.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_2.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_3.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_4.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_5.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_6.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_7.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_8.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_9.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXS_M.JTX"
};

// Address: 0x001EE1EC
char * g_chapterPressAltFileNames_MAYBE[11] = {
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx0.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx1.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx2.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx3.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx4.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx5.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx6.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx7.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx8.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSx9.JTX",
	"D:\\Media\\Mark\\PRESS\\JSRF_TEXSxM.JTX"
};

// Address: 0x001EE218
char * g_MarkPressTextFilenames[150] = {
	"A:\\Media\\Mark\\TEX\\grf_0_01.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_02.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_03.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_04.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_05.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_06.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_07.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_08.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_09.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_10.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_11.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_12.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_13.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_14.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_15.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_16.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_17.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_18.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_19.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_20.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_21.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_22.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_23.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_24.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_25.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_26.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_27.prs",
	"A:\\Media\\Mark\\TEX\\grf_0_28.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_01.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_02.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_03.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_04.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_05.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_06.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_07.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_08.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_09.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_10.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_11.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_12.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_13.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_14.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_15.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_16.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_17.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_18.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_19.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_20.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_21.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_22.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_23.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_24.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_25.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_26.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_27.prs",
	"A:\\Media\\Mark\\TEX\\grf_1_28.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_01.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_02.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_03.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_04.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_05.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_06.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_07.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_08.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_09.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_10.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_11.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_12.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_13.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_14.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_15.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_16.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_17.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_18.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_19.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_20.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_21.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_22.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_23.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_24.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_25.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_26.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_27.prs",
	"A:\\Media\\Mark\\TEX\\grf_2_28.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_01.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_02.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_03.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_04.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_05.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_06.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_07.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_08.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_09.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_10.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_11.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_12.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_13.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_14.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_15.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_16.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_17.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_18.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_19.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_20.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_21.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_22.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_23.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_24.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_25.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_26.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_27.prs",
	"A:\\Media\\Mark\\TEX\\grf_3_28.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_01.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_02.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_03.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_04.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_05.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_06.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_07.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_08.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_09.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_10.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_11.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_12.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_13.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_14.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_15.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_16.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_17.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_18.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_19.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_20.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_21.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_22.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_23.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_24.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_25.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_26.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_27.prs",
	"A:\\Media\\Mark\\TEX\\grf_4_28.prs",
	"A:\\Media\\Mark\\TEX\\rpolice_00_31.prs",
	"A:\\Media\\Mark\\TEX\\rpolice_01_31.prs",
	"A:\\Media\\Mark\\TEX\\rpolice_02_31.prs",
	"A:\\Media\\Mark\\TEX\\rpolice_03_31.prs",
	"A:\\Media\\Mark\\TEX\\rpolice_04_31.prs",
	"A:\\Media\\Mark\\TEX\\sai_00_00.prs",
	"A:\\Media\\Mark\\TEX\\sai_01_00.prs",
	"A:\\Media\\Mark\\TEX\\sai_02_00.prs",
	"A:\\Media\\Mark\\TEX\\sai_03_00.prs",
	"A:\\Media\\Mark\\TEX\\sai_04_00.prs"
};

// Address: 0x001EE470
UINT g_defaultTagIds[4][5] = { { 0, 0x1c, 0x38, 0x54, 0x70 }, { 1, 0x1d, 0x39, 0x55, 0x71 }, { 2, 0x1e, 0x3a, 0x56, 0x72 }, { 3, 0x1f, 0x3b, 0x57, 0x73 } };

// The width and height of each tag size, then a position (x, y) for each; no code reads it
struct TagLayout_MAYBE {
	UINT  sizes[5][2];
	float positions[5][2];
};
// Address: 0x001EE4C0
TagLayout_MAYBE g_tagLayout_MAYBE = {
	{ { 0x80, 0x80 }, { 0x80, 0x80 }, { 0x180, 0x100 }, { 0x200, 0x100 }, { 0x400, 0x100 } },
	{ { 896.0f, 0.0f }, { 896.0f, 128.0f }, { 512.0f, 0.0f } }
};

// Address: 0x001EE510
char * g_combinedImageFileNames[4] = {
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS0.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXM0.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS1.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXM1.JTX"
};

// Address: 0x001EE520
char * g_tagTextureFileNames[4] = {
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS0.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXS1.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXM0.JTX",
	"Z:\\Media\\Mark\\DEFAULT\\JSRF_TEXM1.JTX"
};

// Address: 0x001EE530
char * g_tagSaveFileName = "\\save.dat";

// Address: 0x001EE538
UINT g_tagFileLayouts[5][4] = { { 0x800, 0x10000, 0x8000, 0x4000 }, { 0x800, 0x10000, 0x8000, 0x4000 }, { 0xc00, 0x80000, 0x40000, 0x20000 }, { 0x1000, 0x80000, 0x40000, 0x20000 }, { 0x2000, 0x100000, 0x80000, 0x40000 } };

// Address: 0x001EE588
UINT g_tagDwordCounts[5] = { 0x4000, 0x4000, 0x18000, 0x20000, 0x40000 };

// Address: 0x001EE5A0
UINT g_tagRects[5][4] = { { 7, 0, 1, 1 }, { 7, 1, 1, 1 }, { 4, 0, 3, 2 }, { 0, 0, 4, 2 }, { 0, 0, 8, 2 } };
