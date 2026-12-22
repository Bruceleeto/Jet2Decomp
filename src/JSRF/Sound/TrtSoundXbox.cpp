/* JSRF Decompilation: JSRF/Sound/TrtSoundXbox.cpp
Object 0x00117BA0-0x0011969F: the bank record WavInfo (constructor and destructor) and
the sound manager CTrtSoundXbox (action id 4, vtable 0x001D7B20; the exception handlers
0x00189F58 serve its constructor and destructor and 0x00189F7B serves AddWavInfo), with
the global functions that find the manager and call it.

The manager keeps up to 256 bank records (WavInfo, by file id) and 400 voice objects.
The record's tables hold, per sound of the file, the sizes and the format taken from the
file, the volume with its target and step for fades, and the loop points. The sound device
(g_soundCOM_MAYBE) is called by slot number throughout.
*/

#include "TrtSoundXbox.hpp"
#include "../Files/FileManager.hpp"
#include "../Files/Language.hpp"
#include "../Mission/CMission.hpp"

// A sound of the bank file is a RIFF WAVE file: its head up to the size of the
// format chunk, the format chunk with the id of the data chunk behind it, then
// the data chunk's size, the samples, and a 'smpl' chunk when the sound loops.
struct WavFileHead {
	DWORD riff;
	DWORD riffSize;
	DWORD wave;
	DWORD fmt;
	DWORD fmtSize;
};
struct WavFormatChunk {
	WORD  formatTag;
	WORD  channels;
	DWORD samplesPerSec;
	DWORD avgBytesPerSec;
	WORD  blockAlign;
	WORD  bitsPerSample;
	DWORD data;
};
struct WavSampleLoop {
	DWORD id;
	DWORD type;
	DWORD start; // in samples
	DWORD end;
	DWORD fraction;
	DWORD playCount;
};
struct WavSampleChunk {
	char          id[4];
	DWORD         size;
	DWORD         manufacturer;
	DWORD         product;
	DWORD         samplePeriod;
	DWORD         unityNote;
	DWORD         pitchFraction;
	DWORD         smpteFormat;
	DWORD         smpteOffset;
	DWORD         loopCount;     // 0x24
	DWORD         samplerData;
	WavSampleLoop loops[1];      // 0x2C
};

// Address: 0x00117BA0
// Status: matching
// Quality: stand-in (a count local before one memset for the operand order)
// The count local before the fifth memset and the section local renumber VC7's
// temporaries (docs/compiler.md, commutative operand order): both are needed
// for the original base/index order of `lea ebp, [eax + edx + 4]`, the pointer
// to the 'smpl' chunk. One cursor steps over the entry and the chunks, which
// keeps the `add eax, 0x14` of each step.
// Reads the bank records of a sound file (a section, one entry per sound): the data
// size, the WAVE file, and when the format is PCM (1) and the data is followed by a
// 'smpl' chunk with loops, the loop start and end, converted from samples to
// milliseconds at 22050 Hz.
WavInfo::WavInfo(UINT id, void * fileBuf, UINT copies) {
	FileSection * section = (FileSection *)fileBuf;
	memset(this, 0, sizeof(WavInfo));
	this->id = id;
	this->count = section->count;
	this->copies = copies;
	if (id >= 100) {
		this->entries = g_highBankRecords;
	} else {
		this->entries = id < 57 ? g_bankRecordTables[id] : g_highBankRecords;
	}
	this->dataSizes = (UINT *)operator new(this->count * sizeof(UINT));
	memset(this->dataSizes, 0, this->count * sizeof(UINT));
	this->formats = (BYTE * *)operator new(this->count * sizeof(BYTE *));
	memset(this->formats, 0, this->count * sizeof(BYTE *));
	this->playModes_MAYBE = (DWORD *)operator new(this->count * sizeof(DWORD));
	memset(this->playModes_MAYBE, 0, this->count * sizeof(DWORD));
	this->loopStarts = (int *)operator new(this->count * sizeof(int));
	memset(this->loopStarts, 0, this->count * sizeof(int));
	this->loopEnds = (int *)operator new(this->count * sizeof(int));
	UINT count = this->count;
	memset(this->loopEnds, 0, count * sizeof(int));
	this->target = (float *)operator new(this->count * sizeof(float));
	this->step = (float *)operator new(this->count * sizeof(float));
	memset(this->step, 0, this->count * sizeof(float));
	this->fadeEnds = (int *)operator new(this->count * sizeof(int));
	memset(this->fadeEnds, 0, this->count * sizeof(int));
	this->volume = (float *)operator new(this->count * sizeof(float));
	for (int i = 0; i < (int)this->count; i++) {
		this->volume[i] = 1.0f;
		this->target[i] = 1.0f;
	}
	BYTE * p = (BYTE *)&section->first;
	for (int i = 0; i < (int)this->count; i++) {
		FileSectionEntry * entry = (FileSectionEntry *)p;
		this->dataSizes[i] = entry->size;
		p += sizeof(FileSectionEntry);
		this->formats[i] = p;
		p += sizeof(WavFileHead);
		if (((WavFormatChunk *)p)->formatTag == WAVE_FORMAT_PCM) {
			p += sizeof(WavFormatChunk);
			const BYTE * after = p + sizeof(DWORD) + *(DWORD *)p;
			WavSampleChunk chunk;   // copied: sound data of an odd length puts it at an odd address
			if (memcmp(after, "smpl", 4) == 0 && (memcpy(&chunk, after, sizeof chunk), chunk.loopCount != 0)) {
				this->loopStarts[i] = (int)((float)chunk.loops[0].start * (1000.0f / 22050.0f));
				this->loopEnds[i] = (int)((float)chunk.loops[0].end * (1000.0f / 22050.0f));
			}
		}
		p = (BYTE *)fileBuf + entry->next;
		this->playModes_MAYBE[i] = this->entries[i].playMode_MAYBE;
	}
}

// Address: 0x00117E10
// Status: matching
// Frees the nine arrays of the record, in the reverse order of the constructor.
WavInfo::~WavInfo() {
	if (this->volume != NULL) {
		operator delete(this->volume);
	}
	if (this->fadeEnds != NULL) {
		operator delete(this->fadeEnds);
	}
	if (this->step != NULL) {
		operator delete(this->step);
	}
	if (this->target != NULL) {
		operator delete(this->target);
	}
	if (this->loopEnds != NULL) {
		operator delete(this->loopEnds);
	}
	if (this->loopStarts != NULL) {
		operator delete(this->loopStarts);
	}
	if (this->playModes_MAYBE != NULL) {
		operator delete(this->playModes_MAYBE);
	}
	if (this->formats != NULL) {
		operator delete(this->formats);
	}
	if (this->dataSizes != NULL) {
		operator delete(this->dataSizes);
	}
}

// Address: 0x00117EB0
// Status: matching
// Tells whether the sound `index` of the bank `id` is playing (or paused): any of the bits
// 0x80000001 of the device status. The status is written over the argument `id`'s stack slot.
BOOL CTrtSoundXbox::IsBankSoundPlaying(UINT id, UINT index) {
	int bank = this->FindWavInfo(id);
	if (bank < 0) {
		return FALSE;
	}
	WavInfo * wav = this->wavInfoArrs[bank];
	if (wav->copies * wav->count <= index) {
		return FALSE;
	}
	DWORD status;
	g_soundCOM_MAYBE->GetSoundState(id, index + 1, &status);
	return (status & 0x80000001) != 0;
}

// Address: 0x00117F40
// Status: matching
// Stops the sound `index` of the bank `id`; TRUE when the device accepted it.
BOOL CTrtSoundXbox::StopBankSound(UINT id, UINT index) {
	int bank = this->FindWavInfo(id);
	if (bank < 0) {
		return FALSE;
	}
	WavInfo * wav = this->wavInfoArrs[bank];
	if (wav->copies * wav->count <= index) {
		return FALSE;
	}
	return g_soundCOM_MAYBE->StopSoundItem(id, index + 1, 0) >= 0;
}

// Address: 0x00117FC0
// Status: matching
// Sets up the listener from the player camera (action id 0x4C): the position, and the front
// as the normalized difference of the target and the position (0, 0, 1 when the camera does
// not exist or the vectors coincide).
void CTrtSoundXbox::SetListenerFromCamera() {
	CDrawBase * camera = (CDrawBase *)g_lpActMan->GetAction(eACTID_PLAYERCAMERA_MIN);
	D3DVECTOR diff;
	memset(&this->listener3D, 0, sizeof(this->listener3D));
	this->listener3D.size = sizeof(this->listener3D);
	if (camera != NULL) {
		this->listener3D.position.x = camera->cameraPosition[0];
		this->listener3D.position.y = camera->cameraPosition[1];
		this->listener3D.position.z = camera->cameraPosition[2];
		vDiff(&diff, (D3DVECTOR *)camera->cameraTarget, (D3DVECTOR *)camera->cameraPosition);
		if (vNormalizedEx(&diff, &diff) > 0.0f) {
			this->listener3D.orientFront = diff;
		} else {
			this->listener3D.orientFront.z = 1.0f;
		}
	} else {
		this->listener3D.orientFront.z = 1.0f;
	}
	this->listener3D.orientTop.y = 1.0f;
	this->listener.x = this->listener3D.position.x;
	this->listener.y = this->listener3D.position.y;
	this->listener.z = this->listener3D.position.z;
}

// Address: 0x00118090
// Status: matching
// SetListenerFromCamera for the camera of the event (action id 0x1DDC).
void CTrtSoundXbox::SetListenerFromEvent() {
	CDrawBase * camera = (CDrawBase *)g_lpActMan->GetAction(eACTID_EVENTCHILD1);
	D3DVECTOR diff;
	memset(&this->listener3D, 0, sizeof(this->listener3D));
	this->listener3D.size = sizeof(this->listener3D);
	if (camera != NULL) {
		this->listener3D.position.x = camera->cameraPosition[0];
		this->listener3D.position.y = camera->cameraPosition[1];
		this->listener3D.position.z = camera->cameraPosition[2];
		vDiff(&diff, (D3DVECTOR *)camera->cameraTarget, (D3DVECTOR *)camera->cameraPosition);
		if (vNormalizedEx(&diff, &diff) > 0.0f) {
			this->listener3D.orientFront = diff;
		} else {
			this->listener3D.orientFront.z = 1.0f;
		}
	} else {
		this->listener3D.orientFront.z = 1.0f;
	}
	this->listener3D.orientTop.y = 1.0f;
	this->listener.x = this->listener3D.position.x;
	this->listener.y = this->listener3D.position.y;
	this->listener.z = this->listener3D.position.z;
}

// Address: 0x00118170
// Status: matching
// Quality: stand-in (the test of major as a one-case switch, for registers)
// Switches the reverb of every bank between none and the sewer pipe preset (the I3DL2
// presets NOREVERB and SEWERPIPE) when the mission stage is the sewers (major 2, minor 1
// or 3), and gives the listener to the sound device.
// settings.listener is written in both arms. Its lea is hoisted over the jump, which only happens when both arms
// give it the same register, and that takes the store after reverb in the second arm; written once before the
// if, this has one use less and moves out of esi. The test of major is a switch for `sub eax, 2; jne`.
void CTrtSoundXbox::SwitchReverb() {
	DSI3DL2LISTENER presets[2] = {
		{ -10000, -10000, 0.0f, 1.0f, 1.0f, -10000, 0.0f, -10000, 0.0f, 0.0f, 0.0f, 5000.0f },
		{ -1000, -1000, 0.0f, 2.81f, 0.14f, 429, 0.014f, 648, 0.021f, 80.0f, 60.0f, 5000.0f }
	};
	UINT minor = 0;
	BOOL isSewers = FALSE;
	int major = 0;
	CActBase * mission = g_lpActMan->GetAction(eACTID_MISSION);
	SoundParameters settings;
	memset(&settings, 0, sizeof(settings));
	settings.size = sizeof(settings);
	if (mission != NULL) {
		minor = ((CMission *)mission)->stageId & 0xFFFF;
		major = (((CMission *)mission)->stageId >> 16) & 0xFFFF;
	}
	switch (major) {
	case 2:
		if (minor == 1 || minor == 3) {
			isSewers = TRUE;
		}
	}
	if (this->echo_MAYBE == isSewers) {
		settings.block3D = &this->listener3D;
		settings.flags = 0x38;
	} else {
		settings.flags = 0x10000;
		settings.blockKind = 3;
		settings.blockMask = 0x40000FFF;
		settings.block = (DWORD *)&presets[isSewers];
		settings.block3D = &this->listener3D;
		this->echo_MAYBE = isSewers;
	}
	for (UINT i = 0; i < this->wavInfoArrCount; i++) {
		g_soundCOM_MAYBE->ApplySoundParams(this->wavInfoArrs[i]->id, 0, &settings);
	}
}

// Address: 0x00118330
// Status: matching
// Quality: stand-in (the count read through a pointer taken early, and wav read again from the array where it has not changed)
// Finds a copy of the sound `index` of the bank `id` that is not playing and returns its handle
// (id << 16 | index of the copy, the first copy when all play), or -1.
UINT CTrtSoundXbox::FindFreeCopy(UINT id, UINT index) {
	int bank = this->FindWavInfo(id);
	if (bank < 0) {
		return -1;
	}
	WavInfo * wav = this->wavInfoArrs[bank];
	UINT * count = &wav->count;
	if (wav->copies * wav->count <= index) {
		return -1;
	}
	int copy = 0;
	for (int j = 0; j < (int)wav->copies; j++) {
		DWORD status;
		g_soundCOM_MAYBE->GetSoundState(id, wav->count * j + 1 + index, &status);
		if ((status & 0x80000001) == 0) {
			copy = j;
			break;
		}
		wav = this->wavInfoArrs[bank];
	}
	return *count * copy + index | id << 16;
}

// Address: 0x00118410
// Status: matching
// Moves the volume of every sound of the banks that are not finished loading towards its
// target by the step of the sound; on arrival the sound is stopped (mode 1) or paused (mode 2).
// The volume is sent to the device as -2500 * (1 - v * gain * v), or -10000 when that is 1.
void CTrtSoundXbox::FadeVolumes() {
	for (int i = 0; i < (int)this->wavInfoArrCount; i++) {
		WavInfo * wav = this->wavInfoArrs[i];
		if (wav->fading_MAYBE != 0) {
			for (int j = 0; j < (int)wav->count; j++) {
				if (wav->volume[j] != wav->target[j]) {
					if (wav->volume[j] > wav->target[j]) {
						wav->volume[j] -= wav->step[j];
						if (wav->volume[j] <= wav->target[j]) {
							wav->volume[j] = wav->target[j];
							switch (wav->fadeEnds[j]) {
							case 1: {
								int handle = wav->id << 16 | j;
								this->StopBankSound(handle >> 16 & 0xFFFF, handle & 0xFFFF);
								break;
							}
							case 2: {
								int handle = wav->id << 16 | j;
								if (handle >= 0) {
									g_soundCOM_MAYBE->PauseSound(handle >> 16 & 0xFFFF, handle & 0xFFFF, 1);
								}
								break;
							}
							}
						}
					} else {
						wav->volume[j] = wav->step[j] + wav->volume[j];
						if (wav->volume[j] >= wav->target[j]) {
							wav->volume[j] = wav->target[j];
							switch (wav->fadeEnds[j]) {
							case 1: {
								int handle = wav->id << 16 | j;
								this->StopBankSound(handle >> 16 & 0xFFFF, handle & 0xFFFF);
								break;
							}
							case 2: {
								int handle = wav->id << 16 | j;
								if (handle >= 0) {
									g_soundCOM_MAYBE->PauseSound(handle >> 16 & 0xFFFF, handle & 0xFFFF, 1);
								}
								break;
							}
							}
						}
					}
					float attenuation = 1.0f - wav->volume[j] * this->volume * wav->volume[j];
					int volume;
					if (attenuation == 1.0f) {
						volume = -10000;
					} else {
						volume = (int)(attenuation * -2500.0f);
					}
					g_soundCOM_MAYBE->SetSoundVolumeRange(wav->id, j + 1, volume, volume);
				}
			}
		}
	}
}

// Address: 0x001185B0
// Status: matching
// Updates the sound device and fades the volumes, once per frame.
void CTrtSoundXbox::UpdateDevice() {
	this->menuOpen = 0;
	g_soundCOM_MAYBE->UpdateManagers();
	if (this->wavInfoArrCount != 0) {
		float music;
		float sfx;
		g_SaveData.GetVolumeSettings(&music, &sfx);
		this->volume = sfx;
		this->FadeVolumes();
		this->execCount++;
	}
}

// Address: 0x00118610
// Status: matching
void CTrtSoundXbox::Exec0Default() {
	this->SetListenerFromCamera();
	this->SwitchReverb();
	this->UpdateDevice();
}

// Address: 0x00118630
// Status: matching
void CTrtSoundXbox::Exec0Event() {
	this->SetListenerFromEvent();
	this->SwitchReverb();
	this->UpdateDevice();
}

// Address: 0x00118650
// Status: matching
// The path of a sound effect file: the directory and the file name of the language (the
// Japanese names come second in the table).
char * makeSoundEffectFilepath(int id) {
	UINT language = 0;
	if (g_Language.Get() == eLANGUAGE_JA) {
		language = 1;
	}
	wsprintf(g_soundEffectFilepathBuf, "%s%s", g_soundEffectDir, g_pczSoundEffectFilenames[language][id]);
	return g_soundEffectFilepathBuf;
}

// Address: 0x001186A0
// Status: matching
BOOL StopSoundOfBank(UINT id, UINT index) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return FALSE;
	}
	return sndMgr->StopBankSound(id, index);
}

// Address: 0x001186D0
// Status: matching
// Stops a sound by its handle (id << 16 | index).
BOOL StopSound(int handle) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return FALSE;
	}
	return sndMgr->StopBankSound(handle >> 16 & 0xFFFF, handle & 0xFFFF);
}

// Address: 0x00118710
// Status: matching
// Tells whether the sound of a handle is playing.
BOOL IsSoundPlaying(int handle) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return FALSE;
	}
	return sndMgr->IsBankSoundPlaying(handle >> 16 & 0xFFFF, handle & 0xFFFF);
}

// Address: 0x00118750
// Status: matching
BOOL IsSoundOfBankPlaying(UINT id, UINT index) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return FALSE;
	}
	return sndMgr->IsBankSoundPlaying(id, index);
}

// Address: 0x00118780
// Status: matching
// Quality: stand-in (a volatile cast forces the second load of wavInfoArrs[i] for the id)
// The original reloads wavInfoArrs[i] for the id, though the loop test has just read it. The volatile cast is a stand-in
// for whatever stopped the reuse; with no id local the temporaries rotate. Two paths to the slot give the reload too
// (`WavInfo ** wav = &sndMgr->wavInfoArrs[i];` in the outer loop, the count read through it), but the call's scratch
// registers then start one later (edx where the original has ecx), with or without an id local.
// Pauses or resumes every sound of every bank: PauseSound of the device (slot 0x60) with the argument.
BOOL PauseAllSounds(int paused) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr == NULL) {
		return FALSE;
	}
	for (UINT i = 0; i < sndMgr->wavInfoArrCount; i++) {
		for (UINT j = 0; j < sndMgr->wavInfoArrs[i]->count; j++) {
			int id = (*(WavInfo * volatile *)&sndMgr->wavInfoArrs[i])->id;
			g_soundCOM_MAYBE->PauseSound(id, j, paused);
		}
	}
	return TRUE;
}

// Address: 0x00118800
// Status: matching
// Stops every sound of every bank.
void StopAllSounds() {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr != NULL) {
		for (UINT i = 0; i < sndMgr->wavInfoArrCount; i++) {
			for (UINT j = 0; j < sndMgr->wavInfoArrs[i]->count; j++) {
				sndMgr->StopBankSound(sndMgr->wavInfoArrs[i]->id, j);
			}
		}
	}
}

// Address: 0x00118870
// Status: matching
void SetMenuOpen(UINT val) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr != NULL) {
		sndMgr->menuOpen = val;
	}
}

// Address: 0x00118890
// Status: matching
UINT FindFreeSoundCopy(UINT id, UINT index) {
	CTrtSoundXbox * sndMgr = (CTrtSoundXbox *)g_lpActMan->GetAction(eACTID_SOUNDMANAGER);
	if (sndMgr != NULL) {
		return sndMgr->FindFreeCopy(id, index);
	}
	return -1;
}

// Address: 0x001188C0
// Status: matching
// Releases a use of the bank `id` (copy 0: one of its copies, else the bank): when the last
// copy goes, the voice object and the device's bank are freed and the record is removed from
// the list of banks.
BOOL CTrtSoundXbox::ReleaseWavInfo(UINT id, int copy) {
	if (this->wavInfoArrCount <= 0) {
		return FALSE;
	}
	int i = this->FindWavInfo(id);
	if (i >= 0) {
		if (copy == 0) {
			this->wavInfoArrs[i]->copies--;
			if ((int)this->wavInfoArrs[i]->copies > 0) {
				return TRUE;
			}
		}
		if (this->voices[id] == NULL) {
			return FALSE;
		}
		this->voices[id]->Release();
		this->voices[id] = NULL;
		g_soundCOM_MAYBE->RemoveManager(id);
		WavInfo * wav = this->wavInfoArrs[i];
		WavInfo ** slot = &this->wavInfoArrs[i];
		if (wav != NULL) {
			delete wav;
		}
		*slot = NULL;
		if (i < (int)this->wavInfoArrCount - 1) {
			memcpy(slot, &this->wavInfoArrs[i + 1], (this->wavInfoArrCount - i) * 4 - 4);
			this->wavInfoArrs[this->wavInfoArrCount - 1] = NULL;
		}
		this->wavInfoArrCount--;
		return TRUE;
	}
	return FALSE;
}

// Address: 0x002227D0
char * g_pczSoundEffectFilenames[2][57] = {
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	"se_sys.dat",
	"se_djk.dat",
	"p_cmn.dat",
	"pv_beat.dat",
	"pv_gum.dat",
	"pv_corn.dat",
	"pv_combo.dat",
	"pv_boog.dat",
	"pv_garam.dat",
	"pv_rhyth.dat",
	"pv_cube.dat",
	"pv_yoyo.dat",
	"pv_soda.dat",
	"pv_clut.dat",
	"pv_jazz.dat",
	"pv_p_jam.dat",
	"pv_rapid.dat",
	"pv_immo.dat",
	"pv_noise.dat",
	"pv_shock.dat",
	"pv_doom.dat",
	"pv_zbeat.dat",
	"pv_roboy.dat",
	"pv_pots.dat",
	"pv_gouji.dat",
	"pv_akumu.dat",
	"e_cmn.dat",
	"e_police.dat",
	"e_search.dat",
	"e_haya_g.dat",
	"e_haya_b.dat",
	"e_army.dat",
	"e_car.dat",
	"e_heli.dat",
	"e_harri.dat",
	"e_tank.dat",
	"e_robo.dat",
	"e_noise.dat",
	"e_fire_k.dat",
	"e_arm_k.dat",
	"e_train.dat",
	"e_boss.dat",
	"se_pple.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_grg.dat",
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	0,
	"se_sys.dat",
	"se_djk.dat",
	"p_cmn.dat",
	"pv_beat.dat",
	"pv_gum.dat",
	"pv_corn.dat",
	"pv_combo.dat",
	"pv_boog.dat",
	"pv_garam.dat",
	"pv_rhyth.dat",
	"pv_cube.dat",
	"pv_yoyo.dat",
	"pv_soda.dat",
	"pv_clut.dat",
	"pv_jazz.dat",
	"pv_p_jam.dat",
	"pv_rapid.dat",
	"pv_immo.dat",
	"pv_noise.dat",
	"pv_shock.dat",
	"pv_doom.dat",
	"pv_zbeat.dat",
	"pv_roboy.dat",
	"pv_pots.dat",
	"pv_gou_j.dat",
	"pv_aku_j.dat",
	"e_cmn.dat",
	"e_poli_j.dat",
	"e_srch_j.dat",
	"e_hysg_j.dat",
	"e_hysb_j.dat",
	"e_army.dat",
	"e_car.dat",
	"e_heli.dat",
	"e_harri.dat",
	"e_tank_j.dat",
	"e_robo.dat",
	"e_noise.dat",
	"e_fire_k.dat",
	"e_arm_k.dat",
	"e_train.dat",
	"e_boss_j.dat",
	"se_ppl_j.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_stg01.dat",
	"se_grg_j.dat"
};

// Address: 0x00222998
SoundBankRecord g_bankRecords8[16] = {
	{ 0xFFFF, 0x10000, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10000, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10000, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10000, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 }
};

// Address: 0x00222AD8
SoundBankRecord g_bankRecords9[11] = {
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10001, 1.0f, 0, 0 }
};

// Address: 0x00222BB8
SoundBankRecord g_bankRecords0[36] = {
	{ 0xFFFF, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 0, 0 },
	{ 0, 0x10003, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00222E88
SoundBankRecord g_bankRecords4[26] = {
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10001, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10001, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 0, 0 },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 0, 0 },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 3, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 0x10003, 1.0f, 0, 0 },
	{ 0xFFFF, 0x10003, 1.0f, 0, 0 }
};

// Address: 0x00223090
SoundBankRecord g_bankRecords34[11] = {
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223170
SoundBankRecord g_bankRecords35[31] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x002233E0
SoundBankRecord g_bankRecords36[16] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223520
SoundBankRecord g_bankRecords37[21] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x002236C8
SoundBankRecord g_bankRecords38[21] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223870
SoundBankRecord g_bankRecords39[26] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223A78
SoundBankRecord g_bankRecords40[11] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223B58
SoundBankRecord g_bankRecords41[6] = {
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223BD0
SoundBankRecord g_bankRecords42[6] = {
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f }
};

// Address: 0x00223C48
SoundBankRecord g_bankRecords43[11] = {
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223D28
SoundBankRecord g_bankRecords44[10] = {
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223DF0
SoundBankRecord g_bankRecords45[10] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223EB8
SoundBankRecord g_bankRecords46[15] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00223FE8
SoundBankRecord g_bankRecords47[15] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00224118
SoundBankRecord g_bankRecords48[11] = {
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f }
};

// Address: 0x002241F8
SoundBankRecord g_bankRecords49[15] = {
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f },
	{ 0xFFFF, 1, 1.0f, 20.0f, 500.0f }
};

// Address: 0x00224328
SoundBankRecord g_bankRecords56[44] = {
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 0x10001, 1.0f, 5.0f, 80.0f }
};

// Address: 0x00224698
SoundBankRecord g_bankRecords50[31] = {
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f }
};

// Address: 0x00224908
SoundBankRecord g_bankRecords51[41] = {
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0, 1, 1.0f, 5.0f, 80.0f },
	{ 0, 1, 1.0f, 5.0f, 80.0f },
	{ 0, 1, 1.0f, 5.0f, 80.0f },
	{ 0, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f },
	{ 0xFFFF, 1, 1.0f, 5.0f, 80.0f }
};

// Address: 0x00224C40
SoundBankRecord g_fallbackBankRecords[33] = {
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f },
	{ 0xFFFF, 1, 1.0f, 100.0f, 1000.0f }
};

extern UINT g_bank10AltSoundIds[2][4];
// Address: 0x00224ED8
SoundBankRecord * g_bankRecordTables[57] = {
	g_bankRecords0,
	g_bankRecords0,
	g_bankRecords0,
	g_bankRecords0,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords8,
	g_bankRecords9,
	g_bankRecords0,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords4,
	g_bankRecords34,
	g_bankRecords35,
	g_bankRecords36,
	g_bankRecords37,
	g_bankRecords38,
	g_bankRecords39,
	g_bankRecords40,
	g_bankRecords41,
	g_bankRecords42,
	g_bankRecords43,
	g_bankRecords44,
	g_bankRecords45,
	g_bankRecords46,
	g_bankRecords47,
	g_bankRecords48,
	g_bankRecords49,
	g_bankRecords50,
	g_bankRecords51,
	g_bankRecords51,
	g_bankRecords51,
	g_bankRecords51,
	g_bankRecords51,
	g_bankRecords56
};

extern SoundBankRecord g_fallbackBankRecords[33];
// Address: 0x00224FBC
SoundBankRecord * g_highBankRecords = g_fallbackBankRecords;

// Address: 0x00224FC0
UINT g_bank10AltSoundIds[2][4] = { { 3, 0x1e, 0x1f, 0x20 }, { 4, 0x21, 0x22, 0x23 } };

// Address: 0x00224FE0
char * g_soundEffectDir = "D:\\Media\\Sounds\\SE\\";

// Address: 0x00224FE4
char * g_soundEffectDirTable_MAYBE[5] = {
	"D:\\Media\\Sounds\\SE\\", "D:\\Media\\Sounds\\SE\\", "D:\\Media\\Sounds\\SE\\", "D:\\Media\\Sounds\\SE\\", "D:\\Media\\Sounds\\SE\\"
};

// Address: 0x002589F8
char g_soundEffectFilepathBuf[264] = { 0 };
