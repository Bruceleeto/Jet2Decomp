/* JSRF Decompilation: JSRF/Menu/VersusTagSaves.cpp
CVersusTagSelect, 0x00135310-0x00136270.
*/

#include <string.h>
#include "CVersusTagCamera.hpp"
#include "../Input/PadHost.hpp"

// Address: 0x00135310
// Status: matching
// Draws the number of the tag a player has picked on the player's row: "No." and the number in
// three digits without the leading zeros, or dashes when there is none. The digits are split as the
// save names split them (WriteSaveName), the ones of a number below ten masked with 0xF. The row is computed in two
// statements (the add of 100 then follows the test of the soul, as in the original), and the tens are
// drawn after a hundreds digit through a flag set by that draw.
void CVersusTagSelect::DrawTagNumber(int player) {
	float y = (float)player * 102.0f;
	y += 100.0f;
	if (this->players[player].soul < 0) {
		drawTextEx(360.0f, y, 5.0f, 0xFFB40000, 0.8f, 0.8f, "-----------");
		return;
	}
	int number = this->players[player].soul + 1;
	int hundreds;
	int tens;
	int ones;
	if (number >= 100) {
		hundreds = number / 100;
		tens = (number - hundreds * 100) / 10;
		ones = number - hundreds * 100 - tens * 10;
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
	drawTextEx(360.0f, y, 5.0f, 0xFFB40000, 0.8f, 0.8f, "\202m\202n.");
	BOOL leading = FALSE;
	if (hundreds > 0) {
		drawTextEx(426.0f, y, 5.0f, 0xFFB40000, 0.8f, 0.8f, g_fullWidthDigits[hundreds]);
		leading = TRUE;
	}
	if (tens > 0 || leading) {

		drawTextEx(446.0f, y, 5.0f, 0xFFB40000, 0.8f, 0.8f, g_fullWidthDigits[tens]);
	}
	drawTextEx(466.0f, y, 5.0f, 0xFFB40000, 0.8f, 0.8f, g_fullWidthDigits[ones]);
}

// Address: 0x001354A0
// Status: matching
// 0 when the global 0x1B6 is 3, else -1. Declared inline: under /Ob1 the compiler then expands it into
// ReadKindRowInput, as the original does, and still emits this body.
int CVersusTagSelect::TagSetOffset_MAYBE() {
	return (g_lpActMan->GetGlobal((eGLOBAL)0x1B6) != 3) - 1;
}

// Address: 0x001354C0
// Status: matching
// The row of the table (set + 1, 0 or 1) is set in each arm, where the tail reads it: the original keeps it in the
// index (`lea edx, [ebp + ebp*4 + 5]`) against the table's own address, where a row computed in the index itself has
// its ten entries folded into the displacement. The tail stays written in both arms (once behind them, set loses ebp).
// The input of a player in state 2, who moves through the ten entries of the kind row: down and up
// move the entry (and set the kind of tag of the entry, with no tag picked), right goes to state 4
// (the lists of tags) and left to state 1, each with the sound 3. A button held for 26 frames repeats.
void CVersusTagSelect::ReadKindRowInput(int player) {
	int set = this->TagSetOffset_MAYBE();
	int entry = this->players[player].kindColumn;
	VsPlayer * p = &this->players[player];
	int row;
	UINT mask = g_inputs[g_playerControllers[player]].pressedButtonMask;
	if ((mask & 0x2000) == 0 && this->repeat[player].down <= 0x19) {
		if ((mask & 0x1000) == 0 && this->repeat[player].up <= 0x19) {
			if (!(mask & 0x8000) && this->repeat[player].right <= 0x19) {
				if ((mask & 0x4000) == 0 && this->repeat[player].left <= 0x19) {
					return;
				}
				if (this->repeat[player].left > 0x19) {
					this->repeat[player].left = 0x14;
				}
				p->state = 1;
				this->PlayMenuSound(3);
				return;
			}
			if (this->repeat[player].right > 0x19) {
				this->repeat[player].right = 0x14;
			}
			this->PlayMenuSound(3);
			p->state = 4;
			return;
		}
		if (this->repeat[player].up > 0x19) {
			this->repeat[player].up = 0x14;
		}
		this->PlayMenuSound(3);
		row = set + 1;
		entry++;
		if (entry > 9) {
			entry = 0;
		}
		p->kindColumn = entry;
		p->type = g_kindRowTypes[entry + row * 10];
		p->soul = -1;
	} else {
		if (this->repeat[player].down > 0x19) {
			this->repeat[player].down = 0x14;
		}
		this->PlayMenuSound(3);
		row = set + 1;
		entry--;
		if (entry < 0) {
			entry = 9;
		}
		p->kindColumn = entry;
		p->type = g_kindRowTypes[entry + row * 10];
		p->soul = -1;
	}
}

// Address: 0x00135640
// Status: matching
// The input of a player in state 1 (the first menu): A or start moves on (state 6, sound 0);
// left goes to state 4 and right to state 2, each with the sound 3.
void CVersusTagSelect::ReadFirstMenuInput(int player) {
	UINT mask = g_inputs[g_playerControllers[player]].pressedButtonMask;
	if ((mask & 5) == 0) {
		if (!(mask & 0x8000) && this->repeat[player].right <= 0x19) {
			if ((mask & 0x4000) == 0 && this->repeat[player].left <= 0x19) {
				return;
			}
			if (this->repeat[player].left > 0x19) {
				this->repeat[player].left = 0x14;
			}
			this->players[player].state = 4;
			this->PlayMenuSound(3);
		} else {
			if (this->repeat[player].right > 0x19) {
				this->repeat[player].right = 0x14;
			}
			this->players[player].state = 2;
			this->PlayMenuSound(3);
		}
	} else {
		this->players[player].state = 6;
		this->PlayMenuSound(0);
	}
}

// Address: 0x00135710
// Status: matching
// Whether the tag (`soul` is -1 for a soul tag of the player's kind, else the marker of a custom tag) with
// this number is free: 0 when another player has taken it, else 1.
int CVersusTagSelect::IsTagFree(int soul, int number, int player) {
	for (int other = 0; other < 4; other++) {
		for (int j = 0; j < 5; j++) {
			if (this->tags[other].custom[j] == soul &&
				(soul >= 0 || j == this->players[player].type) &&
				this->tags[other].selected[j] == number &&
				other != player) {
				return 0;
			}
		}
	}
	return 1;
}

// Address: 0x001357A0
// Status: matching
// Draws the name of the kind of tag a player is on, and its number, on the player's row.
void CVersusTagSelect::DrawPlayerRow(int player) {
	// The row is computed into a local first: the original adds 100.0 before it reserves the
	// stack slot of the argument.
	float y = 100.0f + ((float)player * 102.0f);
	drawTextEx(230.0f, y, 5.0f, 0xFFB40000, 0.8f, 0.8f, g_tagTypeNames[this->players[player].type]);
	this->DrawTagNumber(player);
}

// Address: 0x00135800
// Status: matching
// Searches the table of the tags that were read, from the entry after `from` (before it, if `backwards`),
// round the 0x118 entries, for one that is free (IsTagFree) and has the size `kind` (-1: any);
// returns its number, or -1.
int CVersusTagSelect::FindFreeTag(int soul, UINT kind, int from, int backwards, int player) {
	int position = from;
	if (backwards == 0) {
		position++;
		if (position >= 0x118) {
			position = 0;
		}
	} else {
		position--;
		if (position < 0) {
			position = 0x117;
		}
	}
	for (int n = 0; n < 0x118; n++) {
		if (this->loaded[position]) {
			if (this->IsTagFree(soul, position, player) == 1 && (kind == 0xFFFFFFFF || this->kind[position] == kind)) {
				return position;
			}
		}
		if (backwards == 0) {
			position++;
			if (position >= 0x118) {
				position = 0;
			}
		} else {
			position--;
			if (position < 0) {
				position = 0x117;
			}
		}
	}
	return -1;
}

// Address: 0x001358B0
// Status: matching
// The input of a player in state 4 (the lists of tags): up and down move through the tags of the
// kind (the graffiti tags 0 to 4 and the custom tags of the memory units), right goes to state 1 and
// left to state 2, each with the sound 3. A pick is stored in tags, with the kind marker pickKind
// for a custom tag and -1 for a graffiti tag.
void CVersusTagSelect::ReadTagListInput(int player) {
	int pickKind = this->players[player].pickKind;
	int soul = this->players[player].soul;
	VsPlayer * p = &this->players[player];
	UINT mask = g_inputs[g_playerControllers[player]].pressedButtonMask;
	int direction = 0;
	if ((mask & 0x2000) || this->repeat[player].down > 0x19) {
		if (this->repeat[player].down > 0x19) {
			this->repeat[player].down = 0x14;
		}
		direction = 1;
		this->PlayMenuSound(3);
	} else if ((mask & 0x1000) || this->repeat[player].up > 0x19) {
		if (this->repeat[player].up > 0x19) {
			this->repeat[player].up = 0x14;
		}
		direction = 2;
		this->PlayMenuSound(3);
	}
	if (direction != 0) {
		UINT type = p->type;
		if (type >= 5) {
			int kind;
			if (g_lpActMan->GetGlobal((eGLOBAL)0x1B6) != 3) {
				kind = 0;
			} else {
				kind = p->type - 5;
			}
			int position;
			if (direction == 1) {
				position = this->FindFreeTag(pickKind, kind, soul, 1, player);
			} else {
				position = this->FindFreeTag(pickKind, kind, soul, 0, player);
			}
			if (position < 0) {
				return;
			}
			UINT positionKind = this->kind[position];
			p->pickedSize = positionKind;
			this->players[player].picked[positionKind] = position;
			p->soul = position;
			this->CopyTagToSurface(player, pickKind, position);
			this->tags[player].selected[positionKind] = position;
			this->tags[player].custom[positionKind] = pickKind;
		} else {
			DWORD number = this->tags[player].selected[type];
			for (int tries = 0; tries < 0x1C; tries++) {
				if (direction == 1) {
					number--;
					if ((int)number < 0) {
						number = 0x1B;
					}
				} else {
					number++;
					if ((int)number > 0x1B) {
						number = 0;
					}
				}
				if (g_SaveData.GetSoulCollectedByType((eTAGTYPE)type, number) == 1 && this->IsTagFree(-1, number, player) == 1) {
					this->players[player].picked[type] = number;
					p->soul = number;
					this->tags[player].selected[type] = number;
					this->tags[player].custom[type] = -1;
					return;
				}
			}
		}
	} else {
		if (!(mask & 0x8000) && this->repeat[player].right <= 0x19) {
			if ((mask & 0x4000) == 0 && this->repeat[player].left <= 0x19) {
				return;
			}
			if (this->repeat[player].left > 0x19) {
				this->repeat[player].left = 0x14;
			}
			this->PlayMenuSound(3);
			p->state = 2;
			return;
		}
		if (this->repeat[player].right > 0x19) {
			this->repeat[player].right = 0x14;
		}
		p->state = 1;
		this->PlayMenuSound(3);
	}
}

// Address: 0x00135B40
// Status: matching
// One step of a player: counts the frames the four directions are held (for a player in the game),
// then runs the step of the state of the player (0 start, 1 the first menu, 2 the kind row, 4 the
// lists of tags; 3 and above 4 do nothing). The start state puts the player in state 2, or 5 when
// the player is not in the game, and clears the picks.
void CVersusTagSelect::StepPlayer(int player) {
	int colour = this->players[player].colour;
	if (colour >= 0) {
		if (g_inputs[g_playerControllers[player]].heldButtonMask & 0x1000) {
			this->repeat[player].up++;
		} else {
			this->repeat[player].up = 0;
		}
		if (g_inputs[g_playerControllers[player]].heldButtonMask & 0x2000) {
			this->repeat[player].down++;
		} else {
			this->repeat[player].down = 0;
		}
		if (g_inputs[g_playerControllers[player]].heldButtonMask & 0x4000) {
			this->repeat[player].left++;
		} else {
			this->repeat[player].left = 0;
		}
		if (g_inputs[g_playerControllers[player]].heldButtonMask & 0x8000) {
			this->repeat[player].right++;
		} else {
			this->repeat[player].right = 0;
		}
	}
	switch (this->players[player].state) {
	case 0:
		this->players[player].state = colour < 0 ? 5 : 2;
		this->players[player].startKind_MAYBE = 8;
		this->players[player].picked[4] = -1;
		this->players[player].pickKind = 8;
		this->players[player].type = 0;
		this->players[player].pickedSize = 0;
		this->players[player].kindColumn = 0;
		this->players[player].soul = -1;
		this->players[player].picked[0] = -1;
		this->players[player].picked[1] = -1;
		this->players[player].picked[2] = -1;
		this->players[player].picked[3] = -1;
		for (int j = 0; j < 5; j++) {
			this->tags[player].custom[j] = -1;
			this->tags[player].selected[j] = g_defaultSelected[player * 5 + j];
			if (this->players[player].colour <= 0) {
				this->tags[player].selected[j] = -1;
			}
		}
		return;
	case 1:
		this->ReadFirstMenuInput(player);
		return;
	case 2:
		this->ReadKindRowInput(player);
		return;
	case 4:
		this->ReadTagListInput(player);
	}
}

// Address: 0x00135D00
// Status: matching
// Names the save game of the tag in `slot`: GRAFFITI and the number slot + 1 in three digits (the WCHAR name
// g_vsSaveGameName that XCreateSaveGame takes). The same text as FormatGraffitiName (FileManager) and
// CGraffitiMenu::MakeSaveName (GraffitiTagSave). The first argument is not used.
void CVersusTagSelect::WriteSaveName(BOOL large, int slot) {
	int number = slot + 1;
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
	g_vsSaveGameName[0] = 'G';
	g_vsSaveGameName[1] = 'R';
	g_vsSaveGameName[2] = 'A';
	g_vsSaveGameName[3] = 'F';
	g_vsSaveGameName[4] = 'F';
	g_vsSaveGameName[5] = 'I';
	g_vsSaveGameName[6] = 'T';
	g_vsSaveGameName[7] = 'I';
	g_vsSaveGameName[8] = hundreds + '0';
	g_vsSaveGameName[9] = tens + '0';
	g_vsSaveGameName[10] = ones + '0';
	g_vsSaveGameName[11] = 0;
}

// Address: 0x00135DF0
// Status: matching
// Quality: stand-in (the file name is appended in a loop of one pass)
// The file name is appended inside a counted loop of one iteration: VC7 removes the loop but forms the
// strcpy destination as (length - src) + path (sub, sub, lea) only in a loop body; written plainly it is
// (path + length) - src (lea, sub). What the loop ran over is not known (docs/compiler.md).
// Reads the tag in `slot` from the save game of the drive `drive` (the hard disk or a memory unit): the
// header, seven signatures and the pixels, checking the signature of the header and of the pixels and the
// magic 'JSRF'. On success the slot is marked loaded and takes the size of the tag. The signatures
// 2-6 are read and not checked.
int CVersusTagSelect::ReadTagFile(char drive, int index, int slot) {
	this->loaded[slot] = 0;
	char root[] = "X:\\";
	root[0] = drive;
	if (index < 8) {
		this->WriteSaveName(0, slot);
	} else {
		this->WriteSaveName(1, slot);
	}
	char path[304];
	if (XCreateSaveGame(root, g_vsSaveGameName, OPEN_EXISTING, 0, path, 0x104) != ERROR_SUCCESS) {
		return 0;
	}
	for (int i = 0; i < 1; i++) {
		strcpy(path + strlen(path), g_versusSaveFileName);
	}
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return 0;
	}
	DWORD sizeHigh;
	DWORD size = GetFileSize(hFile, &sizeHigh);
	if (sizeHigh <= 0 && size >= 0x10) {
		DWORD read;
		memset(g_vsTagHeader, 0x20, 0x10);
		if (!ReadFile(hFile, g_vsTagHeader, 0x10, &read, NULL)) {
			return 0;
		}
		DWORD signatures[7][5];
		memset(signatures, 0, sizeof signatures);
		for (UINT i = 0; i < 7; i++) {
			if (!ReadFile(hFile, signatures[i], 0x14, &read, NULL)) {
				goto close;
			}
		}
		if (!ReadFile(hFile, g_tagPixels, g_tagPixelBytes[g_vsTagHeader[0]], &read, NULL)) {
			return 0;
		}
		HANDLE hCalcSig = XCalculateSignatureBegin(0);
		if (hCalcSig == INVALID_HANDLE_VALUE) {
			return 0;
		}
		DWORD computed[5];
		if (XCalculateSignatureUpdate(hCalcSig, g_vsTagHeader, 0x10) != ERROR_SUCCESS) {
			goto unsigned_;
		}
		XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
		if (memcmp(signatures[0], computed, sizeof computed) != 0) {
			goto close;
		}
		hCalcSig = XCalculateSignatureBegin(0);
		if (hCalcSig == INVALID_HANDLE_VALUE) {
			return 0;
		}
		if (XCalculateSignatureUpdate(hCalcSig, g_tagPixels, g_tagPixelBytes[g_vsTagHeader[0]]) != ERROR_SUCCESS) {
unsigned_:
			XCalculateSignatureEnd(hCalcSig, NULL);
			goto close;
		}
		XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
		if (memcmp(signatures[1], computed, sizeof computed) == 0) {
			CloseHandle(hFile);
			if (g_vsTagHeader[4] != 'J') {
				return 0;
			}
			if (g_vsTagHeader[5] != 'S') {
				return 0;
			}
			if (g_vsTagHeader[6] != 'R') {
				return 0;
			}
			if (g_vsTagHeader[7] != 'F') {
				return 0;
			}
			this->loaded[slot] = 1;
			this->kind[slot] = g_vsTagHeader[0];
			return 1;
		}
		CloseHandle(hFile);
		return 0;
	}
close:
	CloseHandle(hFile);
	return 0;
}

// Address: 0x00136070
// Status: matching
// Quality: stand-in (the file name is appended in a loop of one pass)
// The file name is appended in a one-iteration loop, as in ReadTagFile.
// Reads only the header and the first signature of the tag in `slot` (no pixels), as ReadTagFile does
// for the hard disk. On success the slot is marked loaded and takes the size of the tag.
int CVersusTagSelect::ReadTagHeader(char drive, int index, int slot) {
	this->loaded[slot] = 0;
	char root[] = "X:\\";
	root[0] = drive;
	if (index < 8) {
		this->WriteSaveName(0, slot);
	} else {
		this->WriteSaveName(1, slot);
	}
	char path[304];
	if (XCreateSaveGame(root, g_vsSaveGameName, OPEN_EXISTING, 0, path, 0x104) != ERROR_SUCCESS) {
		return 0;
	}
	for (int i = 0; i < 1; i++) {
		strcpy(path + strlen(path), g_versusSaveFileName);
	}
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile != INVALID_HANDLE_VALUE) {
		DWORD sizeHigh;
		DWORD size = GetFileSize(hFile, &sizeHigh);
		if (sizeHigh <= 0 && size >= 0x10) {
			DWORD read;
			memset(g_vsTagHeader, 0x20, 0x10);
			if (!ReadFile(hFile, g_vsTagHeader, 0x10, &read, NULL)) {
				return 0;
			}
			DWORD signatures[7][5];
			memset(signatures, 0, sizeof signatures);
			for (UINT i = 0; i < 1; i++) {
				if (!ReadFile(hFile, signatures[i], 0x14, &read, NULL)) {
					goto close;
				}
			}
			HANDLE hCalcSig = XCalculateSignatureBegin(0);
			if (hCalcSig == INVALID_HANDLE_VALUE) {
				return 0;
			}
			DWORD computed[5];
			if (XCalculateSignatureUpdate(hCalcSig, g_vsTagHeader, 0x10) != ERROR_SUCCESS) {
				XCalculateSignatureEnd(hCalcSig, NULL);
				goto close;
			}
			XCalculateSignatureEnd(hCalcSig, (XCALCSIG_SIGNATURE *)computed);
			if (memcmp(signatures[0], computed, sizeof computed) == 0) {
				CloseHandle(hFile);
				if (g_vsTagHeader[4] != 'J') {
					return 0;
				}
				if (g_vsTagHeader[5] != 'S') {
					return 0;
				}
				if (g_vsTagHeader[6] != 'R') {
					return 0;
				}
				if (g_vsTagHeader[7] != 'F') {
					return 0;
				}
				this->loaded[slot] = 1;
				this->kind[slot] = g_vsTagHeader[0];
				return 1;
			}
			CloseHandle(hFile);
			return 0;
		}
close:
		CloseHandle(hFile);
	}
	return 0;
}

// Address: 0x00136270
// Status: matching
// Reads the tag in `slot` from the memory unit `index` (0-7, mounted for the call, drive letter in mountedDrive)
// or, for the numbers from 8 on, from the hard disk U:. Returns whether it was read.
BOOL CVersusTagSelect::ReadTag(int index, int slot) {
	int read;
	if (index < 8) {
		this->WriteSaveName(0, slot);
		DWORD result;
		int port = g_memoryUnitPorts[index].port;
		int unitSlot = g_memoryUnitPorts[index].slot;
		if (this->MountMemoryUnit(port, unitSlot, &result) != 1) {
			return FALSE;
		}
		read = this->ReadTagFile(this->mountedDrive, index, slot);
		this->UnmountMemoryUnit();
	} else {
		this->WriteSaveName(1, slot);
		read = this->ReadTagFile('U', index, slot);
	}
	return read != 0;
}

// Address: 0x0022C718
int g_defaultSelected[20] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3 };

// Address: 0x0022C768
char * g_tagTypeNames[10] = {
	"\201@\202r\202r",
	" \201@\202r",
	" \201@\202l",
	" \201@\202k",
	"\201@\202w\202k",
	"EDIT-SS",
	"EDIT-\202r",
	"EDIT-\202l",
	"EDIT-\202k",
	"EDIT-XL"
};

// Address: 0x0022C790
char * g_fullWidthDigits[10] = {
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

// Address: 0x0022C7B8
UINT g_kindRowTypes[20] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 5, 0, 5, 0, 5, 0, 5, 0, 5 };

// Address: 0x0022C808
MemoryUnitPort g_memoryUnitPorts[8] = {
	{ 0, 0 },
	{ 0, 1 },
	{ 1, 0 },
	{ 1, 1 },
	{ 2, 0 },
	{ 2, 1 },
	{ 3, 0 },
	{ 3, 1 }
};

// Address: 0x0022C848
DWORD g_tagBits_MAYBE[20] = {
	0x800, 0x10000, 0x8000, 0x4000, 0x800, 0x10000, 0x8000, 0x4000,
	0xc00, 0x80000, 0x40000, 0x20000, 0x1000, 0x80000, 0x40000, 0x20000,
	0x2000, 0x100000, 0x80000, 0x40000
};

// Address: 0x0022C898
UINT g_tagSurfaceWidths[5] = { 0x20, 0x20, 0x40, 0x40, 0x80 };

// Address: 0x0022C8AC
TagDimensions g_tagDimensions[5] = {
	{ 0x20, 0x20 },
	{ 0x20, 0x20 },
	{ 0x30, 0x20 },
	{ 0x40, 0x20 },
	{ 0x80, 0x20 }
};

// Address: 0x0022C8D4
char * g_versusSaveFileName = "\\save.dat";

// Address: 0x0022C8D8
UINT g_tagPixelBytes[6] = { 0x800, 0x800, 0xc00, 0x1000, 0x2000, 0 };

// Address: 0x0022C8F0
UINT g_tagLevelBytes_MAYBE[5][4] = {
	{ 0x800, 0x10000, 0x8000, 0x4000 },
	{ 0x800, 0x10000, 0x8000, 0x4000 },
	{ 0xc00, 0x80000, 0x40000, 0x20000 },
	{ 0x1000, 0x80000, 0x40000, 0x20000 },
	{ 0x2000, 0x100000, 0x80000, 0x40000 }
};

// Address: 0x0022C940
TagSaveFile_MAYBE g_tagSaveFile_MAYBE = { "\\save.dat", 0, INVALID_HANDLE_VALUE };

// Address: 0x0022C94C
UINT g_tagTextureSizes[5] = { 0x20, 0x20, 0x40, 0x40, 0x80 };

extern VsRect g_vsTagRects[5];
// Address: 0x0022C960
VsRect g_vsTagRects[5] = {
	{ 55.0f, 42.0f, 64.0f, 51.0f },
	{ 135.0f, 42.0f, 144.0f, 51.0f },
	{ 216.0f, 42.0f, 224.0f, 51.0f },
	{ 310.0f, 42.0f, 319.0f, 51.0f },
	{ 421.0f, 42.0f, 430.0f, 51.0f }
};

// Address: 0x0022C9B0
VsRect g_vsTagRectsCopy_MAYBE[5] = {
	{ 55.0f, 42.0f, 64.0f, 51.0f },
	{ 135.0f, 42.0f, 144.0f, 51.0f },
	{ 216.0f, 42.0f, 224.0f, 51.0f },
	{ 310.0f, 42.0f, 319.0f, 51.0f },
	{ 421.0f, 42.0f, 430.0f, 51.0f }
};

// Address: 0x0025C328
BYTE g_tagPixels[8192] = { 0 };

// Address: 0x0025E328
BYTE g_vsTagHeader[16] = { 0 };

// Address: 0x0025E338
WCHAR g_vsSaveGameName[16] = { 0 };
