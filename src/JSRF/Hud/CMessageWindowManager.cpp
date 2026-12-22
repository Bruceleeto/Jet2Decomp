/* JSRF Decompilation: JSRF/Hud/CMessageWindowManager.cpp
The object 0x000FDF30-0x000FEA7F: the action
CMessageWindowManager (vtable 0x001D1BF0, id 0x1165) and the functions of
the mission scripts that use it.

The object ends with ShowKindMessage at 0x000FEA7D: the wrappers from 0x000FEA80
(setShowText, ...) are their own object (MessageWindowCalls).
*/

#include "CMessageWindowManager.hpp"
#include "../Effect/CLensFlare.hpp" // LightStack
#include "../Menu/CChoiceBox.hpp" // CChoiceBox
#include "CUnframedTransmission.hpp" // CUnframedTransmission, CFramedTransmission and CMessageWindow
#include "../Files/Language.hpp"

// Slot 3: the full screen, then the children. The original has this method, but the linker
// kept the identical body of CMissionOverlay::DrawListDefault (0x000FEDC0,
// MissionOverlay) for both vtables, so it is defined inline here.
// Layout: stand-in (inline on a virtual defined in the source file, where the original has a plain method)
inline void CMessageWindowManager::DrawListDefault(unsigned phase) {
	D3DRECT viewport = { 0, 0, 640, 480 };
	g_pMGameGLInterface->setViewport(&viewport);
	g_pMGameGLInterface->SetProjection(0x222, 1.0f, 4000.0f);
	g_lpActMan->DrawChildren();
}

// Address: 0x000FE740
// Status: matching
CMessageWindowManager::CMessageWindowManager(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag)
	: CDrawBase(lpParent, ActID, ActFlag) {
	this->counter_MAYBE = 0;
	this->flags_MAYBE = 0;
	this->mode_MAYBE = 0;
	this->m_dwZSort = 0x14;
	for (int i = 0; i < 7; i++) {
		this->windows[i] = (eACTID)-1;
		this->pending[i] = -1;
		this->entries[i].text = NULL;
	}
	for (int i = 0; i < 16; i++) {
		this->missionTable[0][i] = 0;
		this->missionTable[1][i] = 0;
		this->missionTable[2][i] = 0;
		this->missionTable[3][i] = 0;
		this->missionTable[4][i] = 0;
	}
	LightSettings light;
	g_lightStack.CopyDefaultPart(&light);
	light.lightDirection1.x = 0.0f;
	light.lightDirection1.y = 0.0f;
	light.lightDirection1.z = 1.0f;
	light.fogEnable = FALSE;
	light.lightColour = 0xFFFFFF;
	light.ambient = 0;
	g_lightStack.SetBasePart(&light);
	g_lightStack.SetPart(&light);
	g_lightStack.ApplyPartLights(FALSE);
}

// Address: 0x000FDF30
// Status: matching
CMessageWindowManager::~CMessageWindowManager() {
	for (int i = 0; i < 7; i++) {
		if (this->entries[i].text != NULL) {
			delete this->entries[i].text;
			this->entries[i].text = NULL;
		}
	}
}

// Address: 0x000FDFB0
// Status: matching
// Shows the row row of the transmission table, spoken by the character character: makes
// the transmission window (id 6) when there is none, or, when the window shows a shorter
// row, asks it for the new one. notInStory chooses the window with a frame
// (CFramedTransmission) or the one without (CUnframedTransmission).
void CMessageWindowManager::ShowTransmission(int row, int character, UINT secondRow, BOOL notInStory) {
	if (this->windows[6] == (eACTID)-1) {
		this->windows[6] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
		if (notInStory == 1) {
			new CFramedTransmission(this, this->windows[6], (eACTFLAG)0x100, 6, row, character, secondRow);
		} else {
			new CUnframedTransmission(this, this->windows[6], (eACTFLAG)0x100, 6, row, character, secondRow);
		}
	} else {
		DJKTransmissionInfo * rows = g_djkTransmissionInfo[g_Language.Get()];
		if (notInStory == 1) {
			CFramedTransmission * window = (CFramedTransmission *)g_lpActMan->GetAction(this->windows[6]);
			if (rows[row].field > window->GetField()) {
				window->RequestRow(row, character, secondRow);
			}
		} else {
			CUnframedTransmission * window = (CUnframedTransmission *)g_lpActMan->GetAction(this->windows[6]);
			if (rows[row].field > window->GetField()) {
				StopThirdADXTrack();
				window->RequestRow(row, character, secondRow);
			}
		}
	}
}

// Address: 0x000FE160
// Status: matching
// Asks the window of the kind kind to end (slot 16).
void CMessageWindowManager::EndWindowOfKind(int kind) {
	eACTID id = this->windows[kind];
	if (id != (eACTID)-1) {
		CMessageWindow * window = (CMessageWindow *)g_lpActMan->GetAction(id);
		if (window != NULL) {
			window->RequestEnd();
		}
	}
}

// Address: 0x000FE190
// Status: matching
// Deletes every window and drops the entries that wait.
void CMessageWindowManager::DeleteWindows() {
	for (int i = 0; i < 7; i++) {
		if (this->windows[i] != (eACTID)-1) {
			CActBase * window = g_lpActMan->GetAction(this->windows[i]);
			if (window != NULL) {
				window->SetDelete(window);
				window->SetDeleteChild(window->m_lpChild);
			}
			this->windows[i] = (eACTID)-1;
		}
		if (this->pending[i] != -1) {
			if (this->entries[i].text != NULL) {
				delete this->entries[i].text;
				this->entries[i].text = NULL;
			}
			this->pending[i] = -1;
		}
	}
}

// Address: 0x000FE210
// Status: matching
// Ends the window of the kind 0 if it was made with the value iconCharacter, or drops the
// entry that waits with that value; otherwise makes the window of the entry that waits.
void CMessageWindowManager::UpdateFirstWindow(int iconCharacter) {
	if (this->windows[0] != (eACTID)-1) {
		CMessageWindow * window = (CMessageWindow *)g_lpActMan->GetAction(this->windows[0]);
		if (window != NULL && window->iconCharacter == iconCharacter) {
			window->SetDelete(window);
			window->SetDeleteChild(window->m_lpChild);
			this->windows[0] = (eACTID)-1;
		}
	}
	if (this->pending[0] != -1) {
		if (this->entries[0].iconCharacter == iconCharacter) {
			if (this->entries[0].text != NULL) {
				delete this->entries[0].text;
				this->entries[0].text = NULL;
			}
			this->pending[0] = -1;
			return;
		}
		this->windows[0] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
		new CMessageWindow(this, this->windows[0], (eACTFLAG)0x100, 0, this->entries[0].iconCharacter, this->entries[0].charDelay, this->entries[0].text, this->entries[0].canSkip, this->entries[0].choices);
		this->pending[0] = -1;
		if (this->entries[0].text != NULL) {
			delete this->entries[0].text;
			this->entries[0].text = NULL;
		}
	}
}

// Address: 0x000FE370
// Status: matching
// A window of the kind kind has ended: makes the one that waits, if there is one.
void CMessageWindowManager::WindowEnded(int kind) {
	if (this->pending[kind] == -1) {
		this->windows[kind] = (eACTID)-1;
		return;
	}
	this->windows[kind] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
	new CMessageWindow(this, this->windows[kind], (eACTFLAG)0x100, kind, this->entries[kind].iconCharacter, this->entries[kind].charDelay, this->entries[kind].text, this->entries[kind].canSkip, this->entries[kind].choices);
	this->pending[kind] = -1;
	if (this->entries[kind].text != NULL) {
		delete this->entries[kind].text;
		this->entries[kind].text = NULL;
	}
}

// Address: 0x000FE480
// Status: matching
// How the window of the kind kind stands: 0 none, 2 running, 1 or 3 ended
// (0x2000000 set in its flags; 3 when 0x1000000 is set too).
UINT CMessageWindowManager::WindowState(int kind) {
	eACTID id = this->windows[kind];
	if (id != (eACTID)-1) {
		CMessageWindow * window = (CMessageWindow *)g_lpActMan->GetAction(id);
		if (window != NULL) {
			if (window->flags & 0x2000000) {
				return ((window->flags & 0x1000000) | 0x800000) >> 0x17;
			}
			return 2;
		}
		this->windows[kind] = (eACTID)-1;
	}
	return 0;
}

// Address: 0x000FE4E0
// Status: matching
// Shows a clip of the transmission table; three clip numbers are redirected.
void playProfKClip(UINT clipID, UINT charID_MAYBE, UINT secondRow) {
	BOOL notInStory = g_lpActMan->GetGlobal(eGLOBAL_CHAPTER) >= 0x14;
	if (clipID == 0xA6) {
		clipID = 0x5E;
	} else if (clipID == 0xA7) {
		clipID = 0x5F;
	} else if (clipID == 0xAC) {
		clipID = 0x60;
	}
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		manager->ShowTransmission(clipID, charID_MAYBE, secondRow, notInStory);
	}
}

// Address: 0x000FE550
// Status: matching
// Asks the window of the kind kind to end.
void EndWindow(int kind) {
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL && manager->windows[kind] != (eACTID)-1) {
		CMessageWindow * window = (CMessageWindow *)g_lpActMan->GetAction(manager->windows[kind]);
		if (window != NULL) {
			window->RequestEnd();
		}
	}
}

// Address: 0x000FE590
// Status: matching
void ClearWindows() {
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		manager->DeleteWindows();
	}
}

// Address: 0x000FE5B0
// Status: matching
void ReleaseSpeakerWindow(int iconCharacter) {
	CActBase * manager = g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		((CMessageWindowManager *)manager)->UpdateFirstWindow(iconCharacter);
	}
}

// Address: 0x000FE5E0
// Status: matching
void TurnPage(int kind) {
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL && manager->windows[kind] != (eACTID)-1) {
		CMessageWindow * window = (CMessageWindow *)g_lpActMan->GetAction(manager->windows[kind]);
		if (window != NULL) {
			window->RequestNextLine();
		}
	}
}

// Layout: stand-in (inline on a virtual defined between the global functions)
inline void CMessageWindowManager::DrawListFreezeCam(unsigned phase) {
	DrawListDefault(phase);
}

// Address: 0x000FE620
// Status: matching
int GetWindowState(int kind) {
	int result = 0;
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		result = manager->WindowState(kind);
	}
	return result;
}

// Address: 0x000FE650
// Status: matching
// A word of the table at 0x184 of the action: the row is (row << 4) + index.
int ReadMissionTable(int row, int index) {
	int result = 0;
	CMessageWindowManager * manager = (CMessageWindowManager *)g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165);
	if (manager != NULL) {
		result = manager->missionTable[row][index];
	}
	return result;
}

// Address: 0x000FE8A0
// Status: matching
// Shows a message of the kind kind (iconCharacter and the strings' delay are those of the
// window): makes the window if the kind has none, or keeps the message until the window
// of the kind ends and asks it to end. A message of another kind than 6 removes the
// transmission window.
void CMessageWindowManager::ShowKindMessage(int kind, int iconCharacter, UINT charDelay, char * str, BOOL canSkip, int * choices) {
	if (kind != 6) {
		if (this->windows[6] != (eACTID)-1) {
			CActBase * window = g_lpActMan->GetAction(this->windows[6]);
			if (window != NULL) {
				StopThirdADXTrack();
				window->SetDelete(window);
				window->SetDeleteChild(window->m_lpChild);
			}
			this->windows[6] = (eACTID)-1;
		}
		if (this->pending[6] != -1) {
			if (this->entries[6].text != NULL) {
				delete this->entries[6].text;
				this->entries[6].text = NULL;
			}
			this->pending[6] = -1;
		}
	}
	if (this->windows[kind] == (eACTID)-1) {
		this->windows[kind] = (eACTID)g_lpActMan->GetFreeActionID(eACTID_MISSIONOVERLAYCHILD_MIN, eACTID_MISSIONOVERLAYCHILD_MAX);
		new CMessageWindow(this, this->windows[kind], (eACTFLAG)0x100, kind, iconCharacter, charDelay, str, canSkip, choices);
	} else {
		this->pending[kind] = kind;
		this->entries[kind].iconCharacter = iconCharacter;
		this->entries[kind].charDelay = charDelay;
		if (this->entries[kind].text != NULL) {
			delete this->entries[kind].text;
			this->entries[kind].text = NULL;
		}
		UINT length = printableStrLen(str);
		char * copy = (char *)operator new(length);
		this->entries[kind].text = copy;
		memcpy(copy, str, length);
		this->entries[kind].canSkip = canSkip;
		this->entries[kind].choices = choices;
		eACTID id = this->windows[kind];
		if (id != (eACTID)-1) {
			CMessageWindow * window = (CMessageWindow *)g_lpActMan->GetAction(id);
			if (window != NULL) {
				window->RequestEnd();
			}
		}
	}
}

// Address: 0x000FE690
// Status: matching
// Quality: stand-in (inline on a function the header declares plain and other objects call)
// The length of a text with its end code ("$r" and a zero), which the copies keep.
UINT printableStrLen(char * text) {
	UINT i = 0;
	for (;;) {
		if (text[i++] != '$') {
			continue;
		}
		if (text[i++] != 'r') {
			continue;
		}
		if (text[i++] == 0) {
			break;
		}
	}
	return i;
}

// Address: 0x000FE6C0
// Status: matching
// Makes the box of two choices (CChoiceBox) as a child of the action.
void MakeChoiceBox(int * answer, int * choice) {
	new CChoiceBox(g_lpActMan->GetAction(eACTID_MISSIONMANAGERCHILD_0x1165), (eACTID)-1, (eACTFLAG)0x100, answer, choice, 0, NULL, 0);
}

// Address: 0x000FE880
// Status: matching
// CMessageWindowManager::`scalar_deleting_destructor', generated with the vtable.
