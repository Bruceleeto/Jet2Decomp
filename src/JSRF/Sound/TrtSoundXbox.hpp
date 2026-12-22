/* JSRF Decompilation: JSRF/Sound/TrtSoundXbox.hpp
Types of the object at 0x00117BA0-0x0011969F: the bank record WavInfo and the sound
manager CTrtSoundXbox (action id 4, vtable 0x001D7B20) with the global wrappers that
find it and call it.

The sound manager and the bank record are in CTrtSoundXbox.hpp. The helpers are called with
ecx = the sound manager or a bank record and are members.
*/

#ifndef TRTSOUNDXBOX_HPP
#define TRTSOUNDXBOX_HPP

#include <string.h>
#include "../Event/Action.hpp"
#include "../Files/SaveData.hpp"
#include <xtl.h>

// MUSASHI vector helpers
void  __fastcall vDiff(D3DVECTOR * out, D3DVECTOR * u, D3DVECTOR * v);
float __fastcall vNormalizedEx(D3DVECTOR * out, D3DVECTOR * v);
float __fastcall vDistSquared(D3DVECTOR * u, D3DVECTOR * v);

// One record of the sound tables: 0x14 bytes per sound of a bank (the tables are
// g_bankRecordTables[id] for the banks below 100 and g_highBankRecords for the others)
struct SoundBankRecord {
	DWORD playMode_MAYBE;   // copied to WavInfo::playModes_MAYBE
	DWORD flags;      // 0x04, bit 0: not with the demo initializer, bit 1: not in the character select, bit 16: no distance check
	float unused_0x08;
	float minDistance;   // 0x0C, sent to the sound device
	float range;      // 0x10, a tenth of the distance beyond which the sound is not started
};
extern SoundBankRecord * g_bankRecordTables[57];
extern SoundBankRecord * g_highBankRecords;
extern UINT g_bank10AltSoundIds[2][4];   // alternative sound ids for the sounds 3 and 4 of bank 10, one per player
extern char * g_soundEffectDir;       // directory of the sound effect files

// The sound device (g_soundCOM_MAYBE): a COM style interface, the vtable is the first
// field. Only the slots this object calls are named.
#include "../../MUSASHI/CSoundManager.hpp"
extern ISoundSystem * g_soundCOM_MAYBE;
int __stdcall LoadEffectsImage(DWORD * soundCOM_MAYBE, char * fpath, UINT * location);

// The descriptions of the sounds of a bank, made by DescribeBank
#include "../../MUSASHI/SoundCreationEntry.hpp"
extern const struct tWAVEFORMATEX g_pcmStereo22050_16;   // PCM, 2 channels, 22050 Hz, 16 bits: one of the sound system's formats

#include "../../MUSASHI/SoundParameters.hpp"


#include "CTrtSoundXbox.hpp"

// Global wrappers: find the sound manager (action id 4) and call it
extern char g_soundEffectFilepathBuf[];
extern char * g_pczSoundEffectFilenames[2][57];   // one row per language, the Japanese one second
char * makeSoundEffectFilepath(int id);
BOOL   StopSoundOfBank(UINT id, UINT index);
BOOL   StopSound(int handle);
BOOL   IsSoundPlaying(int handle);
BOOL   IsSoundOfBankPlaying(UINT id, UINT index);
BOOL   PauseAllSounds(int paused);
void   StopAllSounds();
void   SetMenuOpen(UINT val);
UINT   FindFreeSoundCopy(UINT id, UINT index);
BOOL ReleaseWavInfo(UINT id);
BOOL SetSoundPosition3D(int handle, D3DVECTOR * position);

// Sound files, by index into g_pczSoundEffectFilenames.
enum eSFXFILE : int {
	eSFXFILE_SYS = 8,
	eSFXFILE_DJK = 9,
	eSFXFILE_P_CMN = 10,
	eSFXFILE_PV_BEAT = 11,
	eSFXFILE_PV_GUM = 12,
	eSFXFILE_PV_CORN = 13,
	eSFXFILE_PV_COMBO = 14,
	eSFXFILE_PV_BOOG = 15,
	eSFXFILE_PV_GARAM = 16,
	eSFXFILE_PV_RHYTH = 17,
	eSFXFILE_PV_CUBE = 18,
	eSFXFILE_PV_YOYO = 19,
	eSFXFILE_PV_SODA = 20,
	eSFXFILE_PV_CLUT = 21,
	eSFXFILE_PV_JAZZ = 22,
	eSFXFILE_PV_P_JAM = 23,
	eSFXFILE_PV_RAPID = 24,
	eSFXFILE_PV_IMMO = 25,
	eSFXFILE_PV_NOISE = 26,
	eSFXFILE_PV_SHOCK = 27,
	eSFXFILE_PV_DOOM = 28,
	eSFXFILE_PV_ZBEAT = 29,
	eSFXFILE_PV_ROBOY = 30,
	eSFXFILE_PV_POTS = 31,
	eSFXFILE_PV_GOUJI = 32,
	eSFXFILE_PV_AKUMU = 33,
	eSFXFILE_E_CMN = 34,
	eSFXFILE_E_POLICE = 35,
	eSFXFILE_E_SEARCH = 36,
	eSFXFILE_E_HAYA_G = 37,
	eSFXFILE_E_HAYA_B = 38,
	eSFXFILE_E_ARMY = 39,
	eSFXFILE_E_CAR = 40,
	eSFXFILE_E_HELI = 41,
	eSFXFILE_E_HARRI = 42,
	eSFXFILE_E_TANK = 43,
	eSFXFILE_E_ROBO = 44,
	eSFXFILE_E_NOISE = 45,
	eSFXFILE_E_FIRE_K = 46,
	eSFXFILE_E_ARM_K = 47,
	eSFXFILE_E_TRAIN = 48,
	eSFXFILE_E_BOSS = 49,
	eSFXFILE_SE_PPLE = 50,
	eSFXFILE_SE_STG01_1 = 51,
	eSFXFILE_SE_STG01_2 = 52,
	eSFXFILE_SE_STG01_3 = 53,
	eSFXFILE_SE_STG01_4 = 54,
	eSFXFILE_SE_STG01_5 = 55,
	eSFXFILE_SE_GRG = 56,
	eSFXFILE_NON = -1
};

int    __cdecl playSound(UINT bank, UINT soundID_MAYBE, D3DVECTOR * position);
UINT AddWavInfo(UINT id, void * fileBuf);

#endif
