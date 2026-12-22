/* JSRF Decompilation: JSRF/Sound/SoundBankPlay.cpp
CTrtSoundXbox, 0x00118BA0-0x00119670.
*/

#include "../../MUSASHI/MMath.hpp"
#include "TrtSoundXbox.hpp"


// Address: 0x00118BA0
// Status: matching
// Two separate guards: a combined `||` moves the failure return after the call.
BOOL ReleaseWavInfo(UINT id) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (id >= 400) {
		return FALSE;
	}
	if (sndMgr == NULL) {
		return FALSE;
	}
	return sndMgr->ReleaseWavInfo(id, 0);
}

// Address: 0x00118BD0
// Status: matching
BOOL SetSoundPosition3D(int handle, D3DVECTOR * position) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return FALSE;
	}
	return sndMgr->StartPosition3D(handle, position);
}

// Address: 0x00118C00
// Status: matching
// Makes the sound manager: clears its fields, has the sound device describe itself into
// 0x6A0, and loads the standard effects file.
CTrtSoundXbox::CTrtSoundXbox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag) :
	CActBase(lpParent, ActID, ActFlag) {
	memset(&this->reserved_MAYBE, 0, sizeof(CTrtSoundXbox) - sizeof(CActBase));
	g_soundCOM_MAYBE->GetCaps(&this->caps);
	this->effectsLocReverb = 0;
	this->effectsLocCrosstalk = 1;
	LoadEffectsImage((DWORD *)g_soundCOM_MAYBE, "D:\\Media\\Sounds\\dsstdfx.bin", &this->effectsLocReverb);
	this->enabled_MAYBE = 1;
	this->echo_MAYBE = -1;
}

// Address: 0x00119570
// Status: matching
// CTrtSoundXbox::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00119590
// Status: matching
// Quality: stand-in (a dead new keeps the unwind state the original has)
// The original's unwind map has two entries: state 0 with no action and state 1 deleting the
// record, which it stores. A `new` the compiler removes as dead keeps its state number and loses
// its cleanup, which gives that map; `if (0)`, `while (0)` and code after a return all do, so the
// spelling of the dead code is not known. A local with an empty destructor gets no state at all.
// Adds the bank record of a sound file read by the file manager (at most 256 banks, one per id).
UINT CTrtSoundXbox::AddWavInfo(UINT id, void * fileBuf) {
	if (this->wavInfoArrCount >= 0x100) {
		return 0;
	}
	if (this->FindWavInfo(id) >= 0) {
		return 0;
	}
	if (0) {
		new WavInfo(id, fileBuf, 0);
	}
	this->wavInfoArrs[this->wavInfoArrCount] = new WavInfo(id, fileBuf, 1);
	this->DescribeBank(this->wavInfoArrCount);
	this->wavInfoArrCount++;
	return 1;
}

// Address: 0x00119670
// Status: matching
UINT AddWavInfo(UINT id, void * fileBuf) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return 0;
	}
	return sndMgr->AddWavInfo(id, fileBuf);
}

// Address: 0x00118CB0
// Status: matching
// Releases every voice object and every bank.
CTrtSoundXbox::~CTrtSoundXbox() {
	for (UINT i = 0; i < 400; i++) {
		if (this->voices[i] != NULL) {
			this->voices[i]->Release();
			this->voices[i] = NULL;
			g_soundCOM_MAYBE->RemoveManager(i);
		}
	}
	for (UINT i = 0; i < this->wavInfoArrCount; i++) {
		if (this->wavInfoArrs[i] != NULL) {
			this->ReleaseWavInfo(this->wavInfoArrs[i]->id, 1);
		}
	}
}

// Address: 0x00118D70
// Status: matching
// Quality: stand-in (the entries through a local in the first loop only, a block around the listener and one shared copy counter, for registers and stack slots)
// Describes the sounds of the bank `bank` to the sound device: one 0x38-byte description per
// sound (and per copy of it) after a list head that names the format, then the reverb and
// listener settings of the bank, then the 3D distances of each sound that is positioned.
// The entry tests are `entries[j]` (VC7 makes the 0x14 stride its own induction variable);
// the first loop reads the array through a local, which gives the original's base register.
// The listener and the 3D buffer share one stack block, so the reverb and listener are in a
// block of their own; one `copy` counter serves both copy loops (stack slot order).
void CTrtSoundXbox::DescribeBank(int bank) {
	DWORD global = g_lpActMan->GetGlobal((eGLOBAL)0x1B8);
	WavInfo * wav = this->wavInfoArrs[bank];
	UINT total = wav->count * wav->copies;
	UINT copy;
	BOOL streamed = FALSE;
	UINT size = (total + 1) * sizeof(SoundCreationEntry);
	SoundCreationEntry * descs = (SoundCreationEntry *)operator new(size);
	memset(descs, 0, size);
	descs[0].size = sizeof(SoundCreationEntry);
	descs[0].flags = 0x2003;
	descs[0].bufferFlags = 0x111;
	descs[0].headFormat_MAYBE = (DWORD)&g_pcmStereo22050_16;
	this->echo_MAYBE = -1;
	if (wav->count > 0) {
		for (UINT j = 0; j < wav->count; j++) {
			SoundCreationEntry * desc = &descs[1 + j];
			desc->size = sizeof(SoundCreationEntry);
			desc->flags = 0x18503;
			SoundBankRecord * entries = wav->entries;
			if ((entries[j].flags & 0x10000) == 0 && global <= 1) {
				desc->bufferFlags = 0x40110;
				streamed = TRUE;
			} else {
				desc->bufferFlags = 0x40000;
			}
			desc->group = 0;
			desc->index = j + 1;
			desc->soundFormat_MAYBE = (DWORD)wav->formats[j];
			desc->dataSize_MAYBE = wav->dataSizes[j];
			desc->playFlags_MAYBE = 1;
			if (wav->id >= 100) {
				if ((UINT)wav->loopEnds[j] > 0) {
					desc->playFlags_MAYBE = 3;
				}
			} else if (wav->playModes_MAYBE[j] == 0) {
				desc->playFlags_MAYBE = 3;
			}
		}
	}
	if (!streamed) {
		wav->flags |= 1;
	}
	for (copy = 1; copy < wav->copies; copy++) {
		if (wav->count > 0) {
			for (UINT j = 0; j < wav->count; j++) {
				SoundCreationEntry * desc = &descs[wav->count * copy + 1 + j];
				desc->size = sizeof(SoundCreationEntry);
				desc->flags = 0x18007;
				if ((wav->entries[j].flags & 0x10000) == 0 && global <= 1) {
					desc->bufferFlags = 0x40110;
				} else {
					desc->bufferFlags = 0x40000;
				}
				desc->group = 0;
				desc->index = wav->count * copy + 1 + j;
				desc->source = j + 1;
				desc->playFlags_MAYBE = 1;
				if (wav->id >= 100) {
					if ((UINT)wav->loopEnds[j] > 0) {
						desc->playFlags_MAYBE = 3;
					}
				} else if (wav->playModes_MAYBE[j] == 0) {
					desc->playFlags_MAYBE = 3;
				}
			}
		}
	}
	struct {
		DWORD size;
		UINT count;
		SoundCreationEntry * descs;
	} list = { 0xC, total + 1, descs };
	g_soundCOM_MAYBE->CreateManager(wav->id, &list, (CSoundManager * *)&this->voices[wav->id]);
	SoundParameters settings;
	memset(&settings, 0, sizeof(settings));
	{
		DSI3DL2LISTENER reverb = { -10000, -10000, 0.0f, 1.0f, 1.0f, -10000, 0.0f, -10000, 0.0f, 0.0f, 0.0f, 5000.0f };
		Listener3DBlock listener;
		memset(&listener, 0, sizeof(listener));
		listener.size = sizeof(listener);
		listener.orientFront.z = 1.0f;
		listener.orientTop.y = 1.0f;
		listener.distanceFactor = 0.1f;
		listener.rolloffFactor = 0.2f;
		settings.size = sizeof(settings);
		settings.flags = 0x100E0;
		settings.blockKind = 3;
		settings.blockMask = 0x40000FFF;
		settings.block = (DWORD *)&reverb;
		settings.block3D = &listener;
		g_soundCOM_MAYBE->ApplySoundParams(wav->id, 0, &settings);
	}
	if ((wav->flags & 1) == 0) {
		for (copy = 0; copy < wav->copies; copy++) {
			for (UINT j = 0; j < wav->count; j++) {
				if ((wav->entries[j].flags & 0x10000) == 0) {
					Buffer3DBlock buffer;
					memset(&buffer, 0, sizeof(buffer));
					buffer.size = sizeof(buffer);
					buffer.minDistance = wav->entries[j].minDistance;
					buffer.maxDistance = wav->entries[j].range;
					settings.flags = 0x300;
					settings.block3D = &buffer;
					g_soundCOM_MAYBE->ApplySoundParams(wav->id, wav->count * copy + 1 + j, &settings);
				}
			}
		}
	}
	operator delete(descs);
}

// Address: 0x001191D0
// Status: matching
// The parentheses around the attenuation are load-bearing: without them the sound number
// (`lea ebp, [ecx + ebx + 1]`) is scheduled after the compare with 1.0 instead of before it.
// Starts the copy `copy` of the sound `index` of the bank `id` (bank is its position in
// wavInfoArrs): full volume, the 3D position, then play. Returns the handle or -1.
UINT CTrtSoundXbox::StartSoundCopy(UINT id, UINT index, int copy, D3DVECTOR * position, int wavInfoIndex) {
	this->wavInfoArrs[wavInfoIndex]->volume[index] = 1.0f;
	UINT sound = this->wavInfoArrs[wavInfoIndex]->count * copy + index + 1;
	float attenuation = (1.0f - this->volume);
	int volume;
	if (attenuation == 1.0f) {
		volume = -9999;
	} else {
		volume = (int)(attenuation * attenuation * -2500.0f);
	}
	g_soundCOM_MAYBE->SetSoundVolumeRange(id, sound, -10000, volume);
	if (id < 100) {
		if (((id < 57 ? g_bankRecordTables[id] : g_highBankRecords)[index].flags & 0x10000) == 0) {
			this->StartPosition3D(id << 16 | index, position);
		}
	} else {
		this->StartPosition3D(id << 16 | index, position);
	}
	DWORD status;
	g_soundCOM_MAYBE->GetSoundState(id, sound, &status);
	if (status & 0x80000001) {
		g_soundCOM_MAYBE->StopSoundItem(id, sound, 0);
	}
	if (g_soundCOM_MAYBE->StartSound(id, sound, 0x20) >= 0) {
		return id << 16 | index;
	}
	return -1;
}

// Address: 0x001192E0
// Status: matching
// Quality: stand-in (a bare block around the rest of the function, and wav read again from the array where it has not changed)
// Plays the sound `soundID_MAYBE` of the bank `bank`: -1 when it is refused (a demo, the
// character select, or a position too far from the listener), 0 when the sound does not exist,
// else the handle of the copy that was started. The sounds 3 and 4 of the bank 10 use one
// of the alternative sounds of g_bank10AltSoundIds that is free, by the number of players.
int CTrtSoundXbox::PlaySound(UINT bank, UINT soundID_MAYBE, D3DVECTOR * position) {
	CActBase * demoInitializer = g_lpActMan->GetAction(eACTID_DEMOINITIALIZER);
	CActBase * charSelect = g_lpActMan->GetAction(eACTID_CHARACTERSELECT);
	DWORD status;
	int i = this->FindWavInfo(bank);
	if (i < 0) {
		return -1;
	}
	WavInfo * wav = this->wavInfoArrs[i];
	if (wav->copies * wav->count <= soundID_MAYBE) {
		return 0;
	}
	if ((demoInitializer != NULL || this->menuOpen != 0) && (wav->entries[soundID_MAYBE].flags & 1) != 0) {
		return -1;
	}
	if (charSelect != NULL && (wav->entries[soundID_MAYBE].flags & 2) != 0) {
		return -1;
	}
	{
		if (position != NULL && (wav->flags & 1) == 0) {
			float range = wav->entries[soundID_MAYBE].range * 10.0f;
			if (range * range < vDistSquared(&this->listener, position)) {
				return -1;
			}
		}
		if (bank == 10 && (soundID_MAYBE == 3 || soundID_MAYBE == 4)) {
			int players = 1;
			for (eACTID id = eACTID_SOMEPLAYERSTATE_MIN; id <= eACTID_SOMEPLAYERSTATE_MAX; id = (eACTID)(id + 1)) {
				if (g_lpActMan->GetAction(id) != NULL) {
					players++;
				}
			}
			if (players > 4) {
				players = 4;
			}
			for (int k = 0; k < players; k++) {
				g_soundCOM_MAYBE->GetSoundState(10, g_bank10AltSoundIds[soundID_MAYBE - 3][k] + 1, &status);
				if ((status & 0x80000001) == 0) {
					soundID_MAYBE = g_bank10AltSoundIds[soundID_MAYBE - 3][k];
					break;
				}
			}
		}
		wav = this->wavInfoArrs[i];
		int copy = 0;
		for (int j = 0; j < (int)wav->copies; j++) {
			g_soundCOM_MAYBE->GetSoundState(bank, wav->count * j + 1 + soundID_MAYBE, &status);
			if ((status & 0x80000001) == 0) {
				copy = j;
				break;
			}
			wav = this->wavInfoArrs[i];
		}
		return this->StartSoundCopy(bank, soundID_MAYBE, copy, position, i);
	}
}

// Address: 0x00119540
// Status: matching
// Plays a sound (the bank, the sound and optionally the place it is heard at) with the sound
// manager, if there is one.
int __cdecl playSound(UINT bank, UINT soundID_MAYBE, D3DVECTOR * position) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return 0;
	}
	return sndMgr->PlaySound(bank, soundID_MAYBE, position);
}

extern UINT g_bank10AltSoundIds[2][4];
