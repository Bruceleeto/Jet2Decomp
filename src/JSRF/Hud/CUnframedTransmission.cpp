/* JSRF Decompilation: JSRF/Hud/CUnframedTransmission.cpp
The object 0x000FB300-0x000FBFCF: the action CUnframedTransmission (vtable 0x001D1B20,
17 slots, 0xE4 bytes), a transmission window without a frame.

The table of the language (DJKTransmissionInfo) is kept in g_transmissionRows, a
static of this object.
*/

#include <string.h>
#include "CUnframedTransmission.hpp"
#include "../Effect/CLensFlare.hpp" // LightStack
#include "../Files/Files.hpp"
#include "../Files/Language.hpp"
#include "../Sound/TrtSoundXbox.hpp"

// The length of a string, as the original inlines it (the end is formed from the start + 1)
// The place of the message box
// Address: 0x0021FD78
static float g_unframedBoxPosition[2] = { 150.0f, 346.0f };

// Address: 0x0021FD80
float g_unusedBoxPlaces[10] = {
	110.0f, 60.0f, 190.0f, 170.0f, 110.0f, 45.0f,
	110.0f, 386.0f, 110.0f, 386.0f
};

// Address: 0x0025889C
static DJKTransmissionInfo * g_transmissionRows = 0;

// Address: 0x000FB870
// Status: matching
// row is the row of the transmission table, characterIndex the number of the character
// (ePLAYERCHARID by someCharIdMapping) and secondRow the row of the second text of a
// type 3.
CUnframedTransmission::CUnframedTransmission(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag, int kind, int row, int characterIndex, UINT secondRow)
	: CMessageWindow(lpParent, ActID, ActFlag, kind, characterIndex, 0, "test$r", NULL, NULL) {
	StopThirdADXTrack();
	this->row = row;
	DJKTransmissionInfo * rows = g_djkTransmissionInfo[g_Language.Get()];
	this->state = 0;
	this->character = someCharIdMapping[characterIndex];
	this->secondRow = secondRow;
	this->sprite = NULL;
	g_transmissionRows = rows;
	this->priority = rows[this->row].field;
	this->position.x = g_defaultPosition_MAYBE.x;
	this->position.y = g_defaultPosition_MAYBE.y;
	this->position.z = g_defaultPosition_MAYBE.z;
	this->text = NULL;
	if (rows[this->row].text != NULL) {
		this->CopyRowText(this->character);
	}
	this->namePosition = this->NamePosition(this->row);
	this->counter = 0;
	this->sound = -1;
	this->sprite = (Progress *)FileGet(eFILETYPE_SPRNORM, 0, 1, 0);
	if (this->sprite != NULL) {
		this->sprite->flags &= ~1;
		this->sprite->flags |= 1;
		this->sprite->flags &= ~8;
	}
	this->messageBox = (eACTID)-1;
}

// Address: 0x000FB300
// Status: matching
CUnframedTransmission::~CUnframedTransmission() {
	StopThirdADXTrack();
	PauseThirdADXTrack(0);
	if (this->text != NULL) {
		delete this->text;
		this->text = NULL;
	}
}

// Address: 0x000FB380
// Status: matching
// Passes 0, 3, 5 and 8 draw the sprite, once the window has started and its message
// box exists; passes 2 and 7 sort it in front.
void CUnframedTransmission::DrawListDefault(unsigned phase) {
	if (this->state == 0 || this->state == 1) {
		return;
	}
	switch (phase) {
	case 0:
	case 3:
	case 5:
	case 8:
		if (this->sprite != NULL && this->text != NULL && g_lpActMan->GetAction(this->messageBox) != NULL) {
			g_pMGameGLInterface->SetDepthBias(-25.0f);
			BOOL blend = g_alphaBlendEnabled;
			if (g_alphaBlendEnabled != TRUE) {
				g_alphaBlendEnabled = TRUE;
				g_pMGameGLInterface->setAlphaBlendEnabled(TRUE);
			}
			PushMatrix();
			IdentityMatrix();
			SetTranslateTransformedCoord(&this->position.x);
			LightSettings light = *g_lightStack.ptrIntoArray1;
			light.lightDirection1.x = 0.0f;
			light.lightDirection1.y = 0.0f;
			light.lightDirection1.z = 1.0f;
			light.fogEnable = FALSE;
			light.lightColour = 0xFFFFFF;
			light.ambient = 0;
			g_lightStack.PushPart();
			g_lightStack.SetPart(&light);
			g_lightStack.ApplyPartLights(FALSE);
			TranslateY(1.0f);
			this->sprite->Draw(NULL, 0.0f);
			g_lightStack.PopPart();
			PopMatrix();
			if (g_alphaBlendEnabled != blend) {
				g_alphaBlendEnabled = blend;
				g_pMGameGLInterface->setAlphaBlendEnabled(blend);
			}
			g_pMGameGLInterface->SetDepthBias(0.0f);
		}
		break;
	case 2:
	case 7:
		this->m_fZ = 0.5f;
		break;
	}
}

// Address: 0x000FB530
// Status: matching
// Asks the window to end (unless it already ends).
void CUnframedTransmission::RequestEnd() {
	if (this->state != 8) {
		this->flags |= 0x8000000;
	}
}

// Address: 0x000FB550
// Status: matching
// Asks for another row: the window fades out (state 6) and then shows it.
void CUnframedTransmission::RequestRow(int index, int character, UINT secondRow) {
	this->nextIndex = index;
	this->nextCharacter = character;
	this->nextSecondRow = secondRow;
	this->nextPriority = g_transmissionRows[index].field;
	this->state = 6;
	StopSoundOfBank(0xB, 1);
	playVoiceLine(0x39);
	PauseThirdADXTrack(0);
}

// Address: 0x000FB5B0
// Status: matching
UINT CUnframedTransmission::GetField() {
	return this->priority;
}

// Address: 0x000FB5C0
// Status: matching
// The same function as CFramedTransmission::NamePosition (CFramedTransmission): the strlen intrinsic,
// result and name set before the row is formed.
// Where the player's name ("$p") stands in the text of a row of type 2 or 3, once the other
// codes are dropped: 0 without one, 1 in the first half of the text, 2 after it.
int CUnframedTransmission::NamePosition(int index) {
	char buffer[0x100];
	int result = 0;
	int name = -1;
	DJKTransmissionInfo * row = &g_transmissionRows[index];
	if (row->text != NULL && (row->type == 2 || row->type == 3)) {
		char * src = row->text;
		char * dst = buffer;
		char c = *src;
		if (c != 0) {
			int n = 0;
			do {
				if (c == '$') {
					c = src[1];
					if (c == 'p' || c == 'P') {
						memcpy(dst, src, 2);
						name = n;
						dst += 2;
						n += 2;
						src += 2;
					} else {
						src += 2;
					}
				} else {
					*dst = c;
					dst++;
					n++;
					src++;
				}
				c = *src;
			} while (c != 0);
		}
		*dst = 0;
		int length = strlen(buffer);
		result = name >= 0 ? (name >= length / 2) + 1 : 0;
	}
	return result;
}

// Address: 0x000FB9F0
// Status: matching
// In state 5 the branch for a counter above 0xB4 stores the flag before clearing the counter:
// in the other order VC7 merges it with the identical tail of state 3 (0x000FBCD3), which the
// original does only for the branch r == 1.
// State 0 starts the voice line, 2 plays the sound and makes the message box, 3 and 4
// wait for them, 5 waits for the creator, 6 asks the creator to close its window, 7 takes
// the next row, 8 tells the creator and deletes the action.
void CUnframedTransmission::Exec0Default() {
	switch (this->state) {
	case 0:
		if (g_transmissionRows[this->row].type != 1) {
			PauseThirdADXTrack(1);
			playVoiceLine(g_transmissionRows[this->row].index);
			this->state = 1;
			return;
		}
		this->state = 2;
		break;
	case 1:
		if (GetVoiceLine1State() == 2) {
			this->state = 2;
		}
		break;
	case 2: {
		DJKTransmissionInfo * row = &g_transmissionRows[this->row];
		this->counter = 0;
		this->state = 3;
		switch (row->type) {
		case 0:
			PauseThirdADXTrack(0);
			break;
		case 1:
			this->sound = playSound(row->soundBank, row->index, NULL);
			break;
		case 2:
			if (this->namePosition == 1) {
				this->sound = playSound(CharacterSoundFile(this->character), CharacterSoundIndex(this->character), NULL);
			} else if (this->namePosition == 2) {
				PauseThirdADXTrack(0);
			}
			break;
		case 3:
			this->sound = playSound(CharacterSoundFile(this->character), CharacterSoundIndex(this->character), NULL);
			break;
		}
		if (this->text != NULL) {
			this->flags |= 0x20000000;
			this->messageBox = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
			new CTextBox(this, this->messageBox, (eACTFLAG)4, g_unframedBoxPosition[0], g_unframedBoxPosition[1], 0xFFFFFF, this->text, 2, 0, 0, 0x20000000);
			new CCharacterIcon(this, (eACTID)-1, (eACTFLAG)0x100, 0x13);
		}
		break;
	}
	case 3: {
		this->counter++;
		int done;
		switch (g_transmissionRows[this->row].type) {
		case 0:
			done = GetVoiceLine1State();
			if (done == 0) {
				this->state = 5;
			}
			break;
		case 1:
			done = IsSoundPlaying(this->sound);
			if (done == 0) {
				this->state = 5;
			}
			break;
		case 2:
			if (this->namePosition == 1) {
				if (IsSoundPlaying(this->sound) == 0) {
					PauseThirdADXTrack(0);
					this->state = 4;
				}
			} else if (this->namePosition == 2 && GetVoiceLine1State() == 0) {
				this->sound = playSound(CharacterSoundFile(this->character), CharacterSecondSoundIndex(this->character), NULL);
				this->state = 4;
			}
			break;
		case 3:
			if (IsSoundPlaying(this->sound) == 0) {
				PauseThirdADXTrack(0);
				this->state = 4;
			}
			break;
		}
		if (this->flags & 0x10000000) {
			this->flags |= 0x20000000;
		}
		break;
	}
	case 4: {
		this->counter++;
		UINT type = g_transmissionRows[this->row].type;
		if (type == 2) {
			if (this->namePosition == 1) {
				if (GetVoiceLine1State() == 0) {
					this->state = 5;
				}
			} else if (this->namePosition == 2) {
				if (IsSoundPlaying(this->sound) == 0) {
					this->state = 5;
				}
			}
		} else if (type == 3) {
			if (GetVoiceLine1State() == 0) {
				playVoiceLine(VoiceLineFor(this->secondRow));
				this->counter = 0x48;
				this->state = 5;
			}
		}
		if (this->flags & 0x10000000) {
			this->flags |= 0x20000000;
		}
		break;
	}
	case 5: {
		CActBase * box = g_lpActMan->GetAction(this->messageBox);
		CActBase * parent = this->getParentAction();
		this->counter++;
		if (box == NULL || parent == NULL) {
			this->state = 8;
			return;
		}
		UINT r = ((CMessageWindowManager *)parent)->WindowState(6);
		if (r == 3) {
			if (this->counter > 0x78 && GetVoiceLine1State() == 0) {
				this->counter = 0;
				this->state = 8;
			}
		} else if (r == 1) {
			this->counter = 0;
			this->flags |= 0x20000000;
		} else if (this->counter > 0xB4) {
			if (this->flags & 0x10000000) {
				this->flags |= 0x20000000;
				this->counter = 0;
			}
		}
		break;
	}
	case 6: {
		CActBase * parent = this->getParentAction();
		if (parent != NULL) {
			((CMessageWindowManager *)parent)->EndWindowOfKind(6);
			this->state = 7;
		}
		break;
	}
	case 7:
		if (g_lpActMan->GetAction(this->messageBox) == NULL && GetVoiceLine1State() == 0) {
			this->row = this->nextIndex;
			this->character = someCharIdMapping[this->nextCharacter];
			this->secondRow = this->nextSecondRow;
			this->priority = this->nextPriority;
			this->text = NULL;
			if (g_transmissionRows[this->row].text != NULL) {
				this->CopyRowText(this->character);
			}
			this->namePosition = this->NamePosition(this->row);
			this->state = 0;
			this->flags &= 0x77FFFFFF;
		}
		break;
	case 8: {
		CMessageWindowManager * parent = (CMessageWindowManager *)this->getParentAction();
		parent->WindowEnded(6);
		SetDelete(this);
		SetDeleteChild(this->m_lpChild);
		break;
	}
	}
}

// Address: 0x000FB680
// Status: matching
// Copies the text of the row into a buffer, with the codes dropped and "$p" replaced by
// the name of the character (a code that is none of the known ones is not skipped: the
// original loops on it), adds the text of the row for a type 3 and keeps the copy in the
// window when it is shorter than 0x100.
// The name case stands ahead of the two-byte codes, whose copy VC7 then merges into the one of the double
// byte letters; the text is read from the table at both uses.
void CUnframedTransmission::CopyRowText(int characterIndex) {
	char buffer[0x100];
	if (g_transmissionRows[this->row].text != NULL) {
		memset(buffer, 0, sizeof(buffer));
		char * dst = buffer;
		char * src = g_transmissionRows[this->row].text;
		char c = *src;
		while (c != 0) {
			WORD ch = c & 0xFF;
			if (ch >= 0x80 && ch < 0xA0) {
				memcpy(dst, src, 2);
				dst += 2;
				src += 2;
			} else if (ch == '$') {
				switch (src[1]) {
				case 'P':
				case 'p': {
					int length = strlen(charNames[g_Language.Get()][someCharIdArray[characterIndex]]);
					memcpy(dst, charNames[g_Language.Get()][someCharIdArray[characterIndex]], length);
					dst += length;
					src += 2;
					break;
				}
				case 'E':
				case 'N':
				case 'R':
				case 'a':
				case 'e':
				case 'n':
				case 'r':
					memcpy(dst, src, 2);
					dst += 2;
					src += 2;
					break;
				}
			} else {
				*dst = c;
				dst++;
				src++;
			}
			c = *src;
		}
		if (g_transmissionRows[this->row].type == 3) {
			strcpy(dst, g_transmissionRows[VoiceLineFor(this->secondRow)].text);
		}
		int length = strlen(buffer);
		if ((UINT)length < 0x100 && this->text == NULL) {
			this->text = (char *)operator new(length + 1);
			strcpy(this->text, buffer);
		}
	}
}

// Address: 0x000FB9D0
// Status: matching
// CUnframedTransmission::`scalar_deleting_destructor', generated with the vtable.
