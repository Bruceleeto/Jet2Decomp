// DirectSound without a sound: buffers have their memory, and play as long as they would be heard, by the clock.
// The game waits for sounds to end, and CRI's music fills a buffer behind the play position.
#include <math.h>
#include <pthread.h>
#include <stdlib.h>
#include <xtl.h>
#include "../platform.h"

const bool g_soundReadsSamples = false;

namespace {
struct Buffer {
	LONG references;
	BYTE * data;
	DWORD bytes;
	bool own;             // the memory is the buffer's, not the game's (SetBufferData)
	double samplesPerByte;
	DWORD block, frequency;
	bool playing, looping;
	DWORD loopStart, loopBytes;   // loopBytes 0: the whole buffer
	double from;          // bytes played when it was at `since`
	double since;
};
LONG s_references = 1;
int s_sound;
pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
struct Locked {
	Locked() { pthread_mutex_lock(&s_lock); }
	~Locked() { pthread_mutex_unlock(&s_lock); }
};
Buffer * Of(LPDIRECTSOUNDBUFFER buffer) { return (Buffer *)buffer; }

void Rebase(Buffer * b, double position) {
	b->from = position;
	b->since = PlatformSeconds();
}
// Where it plays now; a buffer that does not loop stops at its end
double Position(Buffer * b) {
	if (!b->playing || !b->bytes) return b->from;
	double at = b->from + (PlatformSeconds() - b->since) * b->frequency / b->samplesPerByte;
	if (b->looping) {
		double start = b->loopBytes ? b->loopStart : 0, length = b->loopBytes ? b->loopBytes : b->bytes;
		if (at >= start + length) at = start + fmod(at - start, length);
	} else if (at >= b->bytes) {
		b->playing = false;
		Rebase(b, at = 0);
	}
	return at;
}
void SetFormat(Buffer * b, const WAVEFORMATEX * format) {
	b->block = 4;
	b->samplesPerByte = 0.25;
	b->frequency = 48000;
	if (!format || !format->nBlockAlign) return;
	b->block = format->nBlockAlign;
	b->frequency = format->nSamplesPerSec;
	b->samplesPerByte = (format->wFormatTag == WAVE_FORMAT_XBOX_ADPCM ? 64.0 : 1.0) / format->nBlockAlign;
}
}  // namespace

extern "C" {

HRESULT __stdcall DirectSoundCreate(LPVOID, LPDIRECTSOUND * out, LPUNKNOWN) {
	*out = (LPDIRECTSOUND)&s_sound;
	return S_OK;
}
void __stdcall DirectSoundDoWork(void) {}
void __stdcall DirectSoundUseFullHRTF(void) {}
ULONG __stdcall IDirectSound_AddRef(LPDIRECTSOUND) { return __sync_add_and_fetch(&s_references, 1); }
ULONG __stdcall IDirectSound_Release(LPDIRECTSOUND) { return __sync_sub_and_fetch(&s_references, 1); }
HRESULT __stdcall IDirectSound_GetCaps(LPDIRECTSOUND, LPDSCAPS caps) {
	caps->dwFree2DBuffers = 256;
	caps->dwFree3DBuffers = 64;
	caps->dwFreeBufferSGEs = 2047;
	caps->dwMemoryAllocated = 0;
	return S_OK;
}
HRESULT __stdcall IDirectSound_GetSpeakerConfig(LPDIRECTSOUND, LPDWORD config) {
	*config = 0;   // stereo
	return S_OK;
}
HRESULT __stdcall IDirectSound_DownloadEffectsImage(LPDIRECTSOUND, LPCVOID, DWORD, LPCDSEFFECTIMAGELOC, LPDSEFFECTIMAGEDESC * out) {
	static DSEFFECTIMAGEDESC none;
	if (out) *out = &none;
	return S_OK;
}
HRESULT __stdcall IDirectSound_GetEffectData(LPDIRECTSOUND, DWORD, DWORD, LPVOID data, DWORD bytes) {
	memset(data, 0, bytes);
	return S_OK;
}
HRESULT __stdcall IDirectSound_SetCooperativeLevel(LPDIRECTSOUND, HANDLE, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_CommitDeferredSettings(LPDIRECTSOUND) { return S_OK; }
HRESULT __stdcall IDirectSound_Compact(LPDIRECTSOUND) { return S_OK; }
HRESULT __stdcall IDirectSound_SetAllParameters(LPDIRECTSOUND, LPCDS3DLISTENER, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetDistanceFactor(LPDIRECTSOUND, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetDopplerFactor(LPDIRECTSOUND, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetRolloffFactor(LPDIRECTSOUND, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetEffectData(LPDIRECTSOUND, DWORD, DWORD, LPCVOID, DWORD, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetI3DL2Listener(LPDIRECTSOUND, LPCDSI3DL2LISTENER, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetOrientation(LPDIRECTSOUND, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetPosition(LPDIRECTSOUND, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetVelocity(LPDIRECTSOUND, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }

HRESULT __stdcall IDirectSound_CreateSoundBuffer(LPDIRECTSOUND, LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER * out, LPUNKNOWN) {
	Buffer * b = (Buffer *)calloc(1, sizeof *b);
	b->references = 1;
	SetFormat(b, desc->lpwfxFormat);
	if (desc->dwBufferBytes) {
		b->data = (BYTE *)calloc(1, desc->dwBufferBytes);
		b->bytes = desc->dwBufferBytes;
		b->own = true;
	}
	*out = (LPDIRECTSOUNDBUFFER)b;
	return S_OK;
}
ULONG __stdcall IDirectSoundBuffer_AddRef(LPDIRECTSOUNDBUFFER buffer) { return __sync_add_and_fetch(&Of(buffer)->references, 1); }
ULONG __stdcall IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER buffer) {
	Buffer * b = Of(buffer);
	LONG left = __sync_sub_and_fetch(&b->references, 1);
	if (!left) {
		if (b->own) free(b->data);
		free(b);
	}
	return left;
}
HRESULT __stdcall IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER buffer, LPVOID data, DWORD bytes) {
	Locked locked;
	Buffer * b = Of(buffer);
	if (b->own) free(b->data);
	b->own = false;
	b->data = (BYTE *)data;
	b->bytes = bytes;
	b->loopStart = b->loopBytes = 0;
	b->playing = false;
	Rebase(b, 0);
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_Lock(LPDIRECTSOUNDBUFFER buffer, DWORD offset, DWORD bytes, LPVOID * one, LPDWORD oneBytes,
                                          LPVOID * two, LPDWORD twoBytes, DWORD flags) {
	Locked locked;
	Buffer * b = Of(buffer);
	if (flags & 1) offset = (DWORD)Position(b);   // DSBLOCK_FROMWRITECURSOR
	if (flags & 2) bytes = b->bytes;              // DSBLOCK_ENTIREBUFFER
	if (offset >= b->bytes || bytes > b->bytes) return E_INVALIDARG;
	DWORD first = bytes < b->bytes - offset ? bytes : b->bytes - offset;
	*one = b->data + offset;
	*oneBytes = first;
	if (two) *two = bytes > first ? b->data : NULL;
	if (twoBytes) *twoBytes = bytes - first;
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_Unlock(LPDIRECTSOUNDBUFFER, LPVOID, DWORD, LPVOID, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER buffer, DWORD, DWORD, DWORD flags) {
	Locked locked;
	Buffer * b = Of(buffer);
	double at = flags & 2 ? 0 : Position(b);   // DSBPLAY_FROMSTART
	b->playing = true;
	b->looping = flags & 1;
	Rebase(b, at);
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_Stop(LPDIRECTSOUNDBUFFER buffer) {
	Locked locked;
	Buffer * b = Of(buffer);
	double at = Position(b);
	b->playing = false;
	Rebase(b, at);
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER buffer, LPDWORD status) {
	Locked locked;
	Buffer * b = Of(buffer);
	Position(b);
	*status = b->playing ? 1 | (b->looping ? 4 : 0) : 0;   // DSBSTATUS_PLAYING, _LOOPING
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER buffer, LPDWORD play, LPDWORD write) {
	Locked locked;
	Buffer * b = Of(buffer);
	DWORD at = (DWORD)Position(b) / b->block * b->block;
	if (play) *play = at;
	if (write) *write = at;
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER buffer, DWORD position) {
	Locked locked;
	Rebase(Of(buffer), position);
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_SetFrequency(LPDIRECTSOUNDBUFFER buffer, DWORD frequency) {
	Locked locked;
	Buffer * b = Of(buffer);
	double at = Position(b);
	Rebase(b, at);
	b->frequency = frequency;
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER buffer, DWORD start, DWORD bytes) {
	Locked locked;
	Of(buffer)->loopStart = start;
	Of(buffer)->loopBytes = bytes;
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_SetAllParameters(LPDIRECTSOUNDBUFFER, LPCDS3DBUFFER, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetConeAngles(LPDIRECTSOUNDBUFFER, DWORD, DWORD, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetConeOrientation(LPDIRECTSOUNDBUFFER, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetConeOutsideVolume(LPDIRECTSOUNDBUFFER, LONG, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetDistanceFactor(LPDIRECTSOUNDBUFFER, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetDopplerFactor(LPDIRECTSOUNDBUFFER, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetRolloffFactor(LPDIRECTSOUNDBUFFER, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetEG(LPDIRECTSOUNDBUFFER, LPCDSENVELOPEDESC) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetLFO(LPDIRECTSOUNDBUFFER, LPCDSLFODESC) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetFilter(LPDIRECTSOUNDBUFFER, LPCDSFILTERDESC) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetHeadroom(LPDIRECTSOUNDBUFFER, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetI3DL2Source(LPDIRECTSOUNDBUFFER, LPCDSI3DL2BUFFER, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetMaxDistance(LPDIRECTSOUNDBUFFER, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetMinDistance(LPDIRECTSOUNDBUFFER, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetMixBins(LPDIRECTSOUNDBUFFER, LPCDSMIXBINS) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetMode(LPDIRECTSOUNDBUFFER, DWORD, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetPosition(LPDIRECTSOUNDBUFFER, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetVelocity(LPDIRECTSOUNDBUFFER, FLOAT, FLOAT, FLOAT, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER, LONG) { return S_OK; }

}  // extern "C"
