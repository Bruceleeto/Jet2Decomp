/* The ADX stream manager CTrtADXStreamManagerXbox (action eACTID_ADXSTREAMMANAGER, CharacterPortraits): the
streams of CRI ADX that play the music, the voice lines and the effects. */
#ifndef CTRTADXSTREAMMANAGERXBOX_HPP
#define CTRTADXSTREAMMANAGERXBOX_HPP

#include "../Event/Action.hpp"

// A stream of CRI ADX (cri_adxt.h)
struct ADX_TALK;
typedef ADX_TALK * ADXT;

// Kinds of ADX stream of CTrtADXStreamManagerXbox
enum AdxType : int {
	ADXTYPE_MUSIC      = 1,
	ADXTYPE_VOICELINE1 = 2,
	ADXTYPE_EFFECT     = 3,
	ADXTYPE_VOICELINE2 = 4,
	ADXTYPE_UNKNOWN    = 5
};

// The streams of the sound: two music streams (crossfaded), two voice-line streams and the effects stream
// (handles 0 and 1 music, 1 also voice line 2, 2 voice line 1, 3 effects)
struct CTrtADXStreamManagerXbox : CActBase {
	DWORD reserved_MAYBE;
	char * workAreas[4];            // 0x48
	float  volumeMusic;             // 0x58
	float  volumeSfx;               // 0x5C
	int    errorCode;               // 0x60
	DWORD  unused_0x64;
	ADXT   handles[4];              // 0x68
	int    musicAdxType;            // 0x78, the playing music stream (0 or 1)
	UINT   streamState[4]; // 0x7C
	float  streamVolumes[4]; // 0x8C, volume of each stream
	int    currentSongId;           // 0x9C
	int    effectId;               // 0xA0
	int    otherMusicStarting;      // 1 while a switch of music waits for the other stream to buffer
	DWORD  streamFades[2];          // 0xA8, a stream that fades in and out
	DWORD  pad_0xB0[2];
	int    nextSongId;              // the song that the other music stream plays
	UINT musicState;                // state of the music stream: 1 buffering, 2 playing
	UINT voiceLine1State;           // state of voice line 1 (handle 2), as musicState
	UINT voiceLine2State;           // state of voice line 2 (handle 1), as musicState
	UINT effectState;               // state of the effects stream (handle 3), as musicState
	UINT jingleState;               // state of the jingle on handle 1, as musicState
	float  fadeStep[4];             // 0xD0, volume step per frame of the fade
	float  fadeTarget[4];             // 0xE0, target volume of the fade
	UINT   streamFading[4]; // 0xF0, fading
	UINT   fadeEnd;               // what ends a fade: 1 stops the stream, 2 pauses it
	int    sameSongAllowed_MAYBE;   // 0 makes setMusic skip the song that already plays
	int    altSongFlag_MAYBE;       // nonzero: stages play their alternative song (UpdateSongFlag)
	DWORD  stageSong_MAYBE;         // set when setMusic picks a stage song
	DWORD  musicDucked_MAYBE;       // set while a jingle lowers the music; Exec0Default fades it back

	CTrtADXStreamManagerXbox(CActBase * lpParent, eACTID ActID, eACTFLAG ActFlag);
	virtual ~CTrtADXStreamManagerXbox();
	virtual void Exec0Default();
	void Exec0Event()          { Exec0Default(); }
	void Exec0CoveredPause()   { Exec0Default(); }
	void Exec0FreezeCam()      { Exec0Default(); }
	void Exec0UncoveredPause() { Exec0Default(); }

	int    getAdxIndex(AdxType type, int id);
	char * getVoiceLinePath(int mappingIndex);
	void   Stop(UINT handle);
	void   SetPause(AdxType type, BOOL val);
	void   SetWaitPlayStart(AdxType type, BOOL val);
	void   SetVolumes();
	void   StepMusicFades();
	void   Play(AdxType type, int id);
	void   UpdateStreamStates();
	void   UpdateSongFlag(int number);   // ignores this and finds the manager itself
};

void FadeOutMusic(UINT seconds);

#endif
