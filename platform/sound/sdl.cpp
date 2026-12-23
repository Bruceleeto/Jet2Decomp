// DirectSound as the Xbox has it, mixed in software and played by SDL.
// Levels are the console's: volumes and headroom in hundredths of a decibel, and what each mix bin gives a pair of
// speakers was measured on the game's effects program (dsstdfx.bin). Directions are a level at each ear, not a filter.
// JSRF_WAV=file keeps what is played.
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <algorithm>
#include <vector>
#include <SDL2/SDL.h>
#include <xtl.h>
#include "../platform.h"

const bool g_soundReadsSamples = true;

namespace {
const int RATE = 48000, CHUNK = 64;   // levels move over a chunk
const DWORD CTRL3D = 0x10;
const DWORD MODE_HEAD_RELATIVE = 1, MODE_DISABLE = 2;

struct Buffer {
	LONG references;
	BYTE * data;
	DWORD bytes;
	bool own;                     // the memory is the buffer's, not the game's (SetBufferData)
	bool adpcm, spatial;
	DWORD channels, bits, block;  // block: bytes of a frame, or of 64 frames of ADPCM
	DWORD rate, frequency;
	LONG volume, headroom;
	float bins[2][2];             // from the left and right of the sound to the left and right speakers
	DS3DBUFFER at;
	bool playing, looping;
	DWORD loopStart, loopBytes;   // loopBytes 0: the whole buffer

	DWORD cursor, ahead;          // the frame heard, and the next one to read
	double fraction;
	float history[4][2];          // the frames around the cursor, which is the second
	bool primed, leveled;
	float levels[2][2], send;     // as last mixed
	DWORD decodedBlock;
	SHORT decoded[64][2];
};

LONG s_references = 1;
int s_sound;
bool s_started;
float s_speed = 1;
std::vector<Buffer *> s_buffers;
DS3DLISTENER s_listener;
DSI3DL2LISTENER s_room = { -10000, -10000, 0, 1, 1, -10000, 0, -10000, 0, 0, 0, 5000 };
FILE * s_wav;
DWORD s_wavBytes;

pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
struct Locked {
	Locked() { pthread_mutex_lock(&s_lock); }
	~Locked() { pthread_mutex_unlock(&s_lock); }
};
Buffer * Of(LPDIRECTSOUNDBUFFER buffer) { return (Buffer *)buffer; }

float Gain(float hundredths) { return hundredths <= -10000 ? 0 : powf(10, std::min(hundredths, 0.0f) / 2000); }

/* ---- a buffer's samples ---- */

DWORD FrameOf(const Buffer * b, DWORD byte) { return byte / b->block * (b->adpcm ? 64 : 1); }
DWORD ByteOf(const Buffer * b, DWORD frame) { return (b->adpcm ? frame / 64 : frame) * b->block; }

// 36 bytes a channel: a first sample and a step, then four bytes of each channel in turn
void DecodeBlock(Buffer * b, DWORD block) {
	static const int steps[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
		73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658,
		724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
		4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385,
		24623, 27086, 29794, 32767 };
	static const int moves[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
	const BYTE * source = b->data + block * b->block;
	for (DWORD c = 0; c < b->channels; c++) {
		const BYTE * header = source + 4 * c;
		int value = (SHORT)(header[0] | header[1] << 8), index = std::min<int>(header[2], 88);
		b->decoded[0][c] = value;
		for (int i = 0; i < 63; i++) {
			const BYTE * word = source + 4 * b->channels * (1 + i / 8) + 4 * c;
			int code = word[i % 8 / 2] >> (i % 2 * 4) & 15, step = steps[index];
			int delta = (step >> 3) + (code & 4 ? step : 0) + (code & 2 ? step >> 1 : 0) + (code & 1 ? step >> 2 : 0);
			value = std::clamp(code & 8 ? value - delta : value + delta, -32768, 32767);
			index = std::clamp(index + moves[code & 7], 0, 88);
			b->decoded[i + 1][c] = value;
		}
	}
	b->decodedBlock = block;
}

struct Region { DWORD start, end; bool looping; };
Region RegionOf(const Buffer * b) {
	Region r = { 0, FrameOf(b, b->bytes), b->looping };
	if (b->looping && b->loopBytes) {
		DWORD start = FrameOf(b, b->loopStart), end = start + FrameOf(b, b->loopBytes);
		if (start < std::min(end, r.end)) r.start = start, r.end = std::min(end, r.end);
	}
	return r;
}

void Read(Buffer * b, const Region & r) {
	float * to = b->history[3];
	memmove(b->history[0], b->history[1], sizeof b->history[0] * 3);
	if (r.looping && b->ahead >= r.end) b->ahead = r.start;
	DWORD frame = b->ahead++;
	to[0] = to[1] = 0;
	if (frame >= r.end) return;   // past the end of a sound that does not loop
	for (DWORD c = 0; c < b->channels; c++) {
		if (b->adpcm) {
			if (frame / 64 != b->decodedBlock) DecodeBlock(b, frame / 64);
			to[c] = b->decoded[frame % 64][c] / 32768.0f;
		} else if (b->bits == 16) {
			to[c] = ((const SHORT *)(b->data + frame * b->block))[c] / 32768.0f;
		} else {
			to[c] = (b->data[frame * b->block + c] - 128) / 128.0f;
		}
	}
	if (b->channels == 1) to[1] = to[0];
}

void Seek(Buffer * b, DWORD frame) {
	b->cursor = frame;
	b->fraction = 0;
	b->primed = false;
}

/* ---- levels ---- */

// What the speakers get of a mix bin: the front pair, the centre, the bass (left out), the rear pair, the ears of a 3D
// sound (whose direction is Direction's here), the reverb
const float SPEAKERS[11][2] = { { 0.53f, 0 }, { 0, 0.53f }, { 0.354f, 0.354f }, { 0, 0 }, { 0.354f, 0 }, { 0, 0.354f },
	{ 0.427f, 0.177f }, { 0.177f, 0.427f }, { 0, 0 }, { 0, 0 }, { 0, 0 } };

void SetBins(Buffer * b, const DSMIXBINS * list) {
	static DSMIXBINVOLUMEPAIR front[2] = { { 0, 0 }, { 1, 0 } };
	static const DSMIXBINS both = { 2, front };
	if (!list || !list->dwMixBinCount || !list->lpMixBinVolumePairs) list = &both;
	memset(b->bins, 0, sizeof b->bins);
	for (DWORD i = 0; i < std::min<DWORD>(list->dwMixBinCount, 8); i++) {
		const DSMIXBINVOLUMEPAIR & pair = list->lpMixBinVolumePairs[i];
		if (pair.dwMixBin >= 11) continue;
		for (int side = 0; side < 2; side++) b->bins[i & 1][side] += SPEAKERS[pair.dwMixBin][side] * Gain(pair.lVolume);
	}
}

// The levels at the ear towards a sound and at the other, every 15 degrees from the front to behind: those of the
// console's filters from 250 Hz to 2 kHz
const float NEAR[14] = { 0.233f, 0.359f, 0.419f, 0.466f, 0.494f, 0.510f, 0.477f, 0.505f, 0.487f, 0.447f, 0.417f, 0.412f, 0.433f, 0.433f };
const float FAR[14] = { 0.233f, 0.187f, 0.245f, 0.267f, 0.239f, 0.242f, 0.172f, 0.270f, 0.244f, 0.348f, 0.468f, 0.456f, 0.433f, 0.433f };

float Dot(const D3DVECTOR & a, const D3DVECTOR & b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// Fills in the levels; the answer is how much faster it is heard, by Doppler's effect
float Levels(const Buffer * b, float levels[2][2], float * send) {
	float volume = b->volume - b->headroom;
	*send = 0;
	if (!b->spatial || b->at.dwMode == MODE_DISABLE) {
		float gain = Gain(volume);
		for (int i = 0; i < 4; i++) levels[i / 2][i % 2] = (b->spatial ? NEAR[0] * 0.604f * (i / 2 == i % 2) : b->bins[i / 2][i % 2]) * gain;
		return 1;
	}
	const DS3DBUFFER & s = b->at;
	const DS3DLISTENER & l = s_listener;
	D3DVECTOR to = s.vPosition, front = l.vOrientFront, top = l.vOrientTop;
	if (s.dwMode != MODE_HEAD_RELATIVE) to.x -= l.vPosition.x, to.y -= l.vPosition.y, to.z -= l.vPosition.z;
	D3DVECTOR right = { front.z * top.y - front.y * top.z, front.x * top.z - front.z * top.x, front.y * top.x - front.x * top.y };
	float distance = sqrtf(Dot(to, to)), rolloff = l.flRolloffFactor * s.flRolloffFactor;
	if (distance > s.flMinDistance && rolloff > 0 && s.flMinDistance > 0) {
		float times = distance >= s.flMaxDistance ? (s.flMaxDistance / s.flMinDistance - 1) * rolloff + 1 : distance / s.flMinDistance * rolloff;
		if (times > 1) volume -= 2000 * log10f(times);
	}
	float gain = Gain(volume);
	float ahead = Dot(to, front), aside = Dot(to, right);
	float place = ahead || aside ? atan2f(fabsf(aside), ahead) * float(12 / M_PI) : 0;
	int step = std::clamp((int)place, 0, 12);
	float near = NEAR[step] + (NEAR[step + 1] - NEAR[step]) * (place - step), far = FAR[step] + (FAR[step + 1] - FAR[step]) * (place - step);
	float ears[2] = { (aside < 0 ? near : far) * gain, (aside < 0 ? far : near) * gain };
	for (int side = 0; side < 2; side++) {
		// a 3D sound is mono; each side takes a half of it for the sum to be the same if it is not
		float level = (ears[0] * SPEAKERS[6][side] + ears[1] * SPEAKERS[7][side]) / 2;
		levels[0][side] = levels[1][side] = level;
	}
	*send = gain / 2;
	if (!distance) return 1;
	D3DVECTOR speed = { s.vVelocity.x - l.vVelocity.x, s.vVelocity.y - l.vVelocity.y, s.vVelocity.z - l.vVelocity.z };
	float away = Dot(speed, to) / distance * s.flDopplerFactor * l.flDopplerFactor * s.flDistanceFactor * l.flDistanceFactor;
	return std::clamp(1 - away / 342, 0.1f, 2.0f);
}

/* ---- the reverb: the sewers have one ---- */

// Fitted, band by band, to what the console's effects program makes of that room: it rings longer than the decay time
// it is given, and is darker
const float REVERB_LEVEL = 0.3f, REVERB_LONGER = 3.3f, REVERB_BRIGHTER = 1.4f, REVERB_INPUT = 0.178f;   // a low pass at 1.5 kHz

struct Reverb {
	struct Line { std::vector<float> data; size_t at = 0; float low = 0, feedback = 0, damp = 0; } combs[2][4], alls[2][2];
	float decay = 0, ratio = 0, input = 0;
	void Tune(float seconds, float hfRatio) {
		static const int lengths[4] = { 1613, 1777, 1931, 2089 }, diffusers[2] = { 605, 241 };
		if (seconds == decay && hfRatio == ratio) return;
		decay = seconds;
		ratio = hfRatio;
		seconds *= REVERB_LONGER;
		hfRatio *= REVERB_BRIGHTER;
		for (int side = 0; side < 2; side++) {
			for (int i = 0; i < 4; i++) {
				Line & c = combs[side][i];
				c.data.assign(lengths[i] + side * 37, 0);
				// gone by 60 dB after `seconds`, at 5 kHz after hfRatio of them: a one pole filter's damping for the difference
				float time = c.data.size() / (float)RATE;
				c.feedback = powf(10, -3 * time / seconds);
				float high = powf(10, -3 * time / (seconds * hfRatio)) / c.feedback, cosine = cosf(float(2 * M_PI) * 5000 / RATE);
				float square = std::min(high * high, 0.999f), half = (1 - square * cosine) / (1 - square);
				c.damp = half - sqrtf(std::max(half * half - 1, 0.0f));
				c.low = 0;
			}
			for (int i = 0; i < 2; i++) alls[side][i].data.assign(diffusers[i] + side * 23, 0);
		}
	}
	float Next(int side, float in) {
		float out = 0;
		for (Line & c : combs[side]) {
			float & slot = c.data[c.at], was = slot;
			out += was;
			c.low = was + (c.low - was) * c.damp;
			slot = in + c.low * c.feedback + 1e-20f;
			if (++c.at == c.data.size()) c.at = 0;
		}
		for (Line & a : alls[side]) {
			float & slot = a.data[a.at], was = slot;
			slot = out + was * 0.5f;
			out = was - slot * 0.5f;
			if (++a.at == a.data.size()) a.at = 0;
		}
		return out;
	}
} s_reverb;

/* ---- the mix ---- */

void MixBuffer(Buffer * b, float (*out)[2], float * send, int count) {
	Region r = RegionOf(b);
	if (!r.end) return;
	float target[2][2], sendTarget;
	double step = Levels(b, target, &sendTarget) * (double)b->frequency / RATE;
	step = std::min(step, 4.0) * s_speed;
	if (!b->leveled) {
		memcpy(b->levels, target, sizeof target);
		b->send = sendTarget;
		b->leveled = true;
	}
	b->decodedBlock = ~0u;   // the game may have written there since
	if (r.looping && b->cursor >= r.end) Seek(b, r.start);
	if (!b->primed) {
		memset(b->history, 0, sizeof b->history);
		b->ahead = b->cursor;
		for (int i = 0; i < 3; i++) Read(b, r);
		b->primed = true;
	}
	float change[2][2], sendChange = (sendTarget - b->send) / count;
	for (int i = 0; i < 4; i++) change[i / 2][i % 2] = (target[i / 2][i % 2] - b->levels[i / 2][i % 2]) / count;
	for (int i = 0; i < count; i++) {
		// a cubic through the four frames
		float t = b->fraction, value[2];
		for (int c = 0; c < 2; c++) {
			float p = b->history[0][c], q = b->history[1][c], u = b->history[2][c], v = b->history[3][c];
			value[c] = q + 0.5f * t * (u - p + t * (2 * p - 5 * q + 4 * u - v + t * (3 * (q - u) + v - p)));
		}
		for (int side = 0; side < 2; side++) out[i][side] += value[0] * b->levels[0][side] + value[1] * b->levels[1][side];
		send[i] += value[0] * b->send;
		for (int c = 0; c < 4; c++) b->levels[c / 2][c % 2] += change[c / 2][c % 2];
		b->send += sendChange;
		for (b->fraction += step; b->fraction >= 1; b->fraction--) {
			Read(b, r);
			if (++b->cursor < r.end) continue;
			if (!r.looping) {
				b->playing = false;
				Seek(b, 0);
				return;
			}
			b->cursor = r.start;
		}
	}
	memcpy(b->levels, target, sizeof target);
	b->send = sendTarget;
}

void Mix(float (*out)[2], int frames) {
	static float limit = 1;
	memset(out, 0, frames * sizeof *out);
	Locked locked;
	for (int done = 0; done < frames; done += CHUNK) {
		int count = std::min(CHUNK, frames - done);
		float send[CHUNK] = {};
		for (Buffer * b : s_buffers)
			if (b->playing && b->data) MixBuffer(b, out + done, send, count);
		float wet = s_room.lRoom > -10000 ? Gain(s_room.lRoom + s_room.lReverb) * REVERB_LEVEL : 0;
		if (wet > 0) {
			s_reverb.Tune(s_room.flDecayTime, s_room.flDecayHFRatio);
			for (int i = 0; i < count; i++) {
				s_reverb.input += (send[i] - s_reverb.input) * REVERB_INPUT;
				for (int side = 0; side < 2; side++) out[done + i][side] += s_reverb.Next(side, s_reverb.input) * wet;
			}
		} else {
			s_reverb.decay = 0;   // empty when it is next heard
		}
	}
	// a moment too loud is turned down, and comes back over a tenth of a second or so
	for (int i = 0; i < frames; i++) {
		float peak = std::max(fabsf(out[i][0]), fabsf(out[i][1])) * limit;
		if (peak > 0.98f) limit *= 0.98f / peak;
		out[i][0] *= limit;
		out[i][1] *= limit;
		limit += (1 - limit) * 0.0002f;
	}
}

void WavHeader() {
	const DWORD header[11] = { 0x46464952, 36 + s_wavBytes, 0x45564157, 0x20746D66, 16, 2 << 16 | 1, RATE, RATE * 4, 16 << 16 | 4, 0x61746164, s_wavBytes };
	fseek(s_wav, 0, SEEK_SET);
	fwrite(header, sizeof header, 1, s_wav);
	fseek(s_wav, 0, SEEK_END);
	fflush(s_wav);
}

void SDLCALL Callback(void *, Uint8 * stream, int bytes) {
	static int sinceHeader;
	int frames = bytes / 8;
	float (*out)[2] = (float (*)[2])stream;
	Mix(out, frames);
	if (!s_wav) return;
	for (int i = 0; i < frames; i++) {
		SHORT pair[2] = { (SHORT)(out[i][0] * 32767), (SHORT)(out[i][1] * 32767) };
		fwrite(pair, sizeof pair, 1, s_wav);
	}
	s_wavBytes += frames * 4;
	if ((sinceHeader += frames) >= RATE) WavHeader(), sinceHeader = 0;
}

// Without a device the sounds still have to pass
void * NoDevice(void *) {
	static float out[480][2];
	double done = PlatformSeconds() / s_speed;
	for (;;) {
		usleep(5000);
		double now = PlatformSeconds() / s_speed;
		if (now - done > 0.2) done = now - 0.2;
		for (; now - done >= 0.01; done += 0.01) Callback(NULL, (Uint8 *)out, sizeof out);
	}
	return NULL;
}

void Start() {
	if (s_started) return;
	s_started = true;
	s_speed = PlatformSpeed();
	if (const char * path = getenv("JSRF_WAV"))
		if ((s_wav = fopen(path, "wb"))) WavHeader();
	SDL_AudioSpec want = {}, have;
	want.freq = RATE;
	want.format = AUDIO_F32SYS;
	want.channels = 2;
	want.samples = 512;
	want.callback = Callback;
	SDL_AudioDeviceID device = SDL_InitSubSystem(SDL_INIT_AUDIO) ? 0 : SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
	if (device) {
		SDL_PauseAudioDevice(device, 0);
		return;
	}
	PlatformLog("no sound device: %s", SDL_GetError());
	pthread_t thread;
	if (!pthread_create(&thread, NULL, NoDevice, NULL)) pthread_detach(thread);
}
}  // namespace

extern "C" {

HRESULT __stdcall DirectSoundCreate(LPVOID, LPDIRECTSOUND * out, LPUNKNOWN) {
	{
		Locked locked;
		if (!s_started) {
			s_listener.dwSize = sizeof s_listener;
			s_listener.vOrientFront.z = s_listener.vOrientTop.y = 1;
			s_listener.flDistanceFactor = s_listener.flRolloffFactor = s_listener.flDopplerFactor = 1;
		}
	}
	Start();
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
// The effects are a program for the console's sound chip: of them the reverb is made here
HRESULT __stdcall IDirectSound_DownloadEffectsImage(LPDIRECTSOUND, LPCVOID, DWORD, LPCDSEFFECTIMAGELOC, LPDSEFFECTIMAGEDESC * out) {
	static DSEFFECTIMAGEDESC none;
	if (out) *out = &none;
	return S_OK;
}
HRESULT __stdcall IDirectSound_GetEffectData(LPDIRECTSOUND, DWORD, DWORD, LPVOID data, DWORD bytes) {
	memset(data, 0, bytes);
	return S_OK;
}
HRESULT __stdcall IDirectSound_SetEffectData(LPDIRECTSOUND, DWORD, DWORD, LPCVOID, DWORD, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_SetCooperativeLevel(LPDIRECTSOUND, HANDLE, DWORD) { return S_OK; }
HRESULT __stdcall IDirectSound_Compact(LPDIRECTSOUND) { return S_OK; }
// Settings take effect at once, whether deferred or not: a chunk is too short to hear the difference
HRESULT __stdcall IDirectSound_CommitDeferredSettings(LPDIRECTSOUND) { return S_OK; }
HRESULT __stdcall IDirectSound_SetAllParameters(LPDIRECTSOUND, LPCDS3DLISTENER listener, DWORD) {
	if (!listener) return E_INVALIDARG;
	Locked locked;
	s_listener = *listener;
	return S_OK;
}
HRESULT __stdcall IDirectSound_SetI3DL2Listener(LPDIRECTSOUND, LPCDSI3DL2LISTENER listener, DWORD) {
	if (!listener) return E_INVALIDARG;
	Locked locked;
	s_room = *listener;
	return S_OK;
}

#define LISTENER(name, parameters, ...) \
	HRESULT __stdcall IDirectSound_##name parameters { Locked locked; DS3DLISTENER & l = s_listener; __VA_ARGS__; return S_OK; }
LISTENER(SetDistanceFactor, (LPDIRECTSOUND, FLOAT factor, DWORD), l.flDistanceFactor = factor)
LISTENER(SetDopplerFactor, (LPDIRECTSOUND, FLOAT factor, DWORD), l.flDopplerFactor = factor)
LISTENER(SetRolloffFactor, (LPDIRECTSOUND, FLOAT factor, DWORD), l.flRolloffFactor = factor)
LISTENER(SetPosition, (LPDIRECTSOUND, FLOAT x, FLOAT y, FLOAT z, DWORD), l.vPosition.x = x, l.vPosition.y = y, l.vPosition.z = z)
LISTENER(SetVelocity, (LPDIRECTSOUND, FLOAT x, FLOAT y, FLOAT z, DWORD), l.vVelocity.x = x, l.vVelocity.y = y, l.vVelocity.z = z)
LISTENER(SetOrientation, (LPDIRECTSOUND, FLOAT x, FLOAT y, FLOAT z, FLOAT u, FLOAT v, FLOAT w, DWORD),
	l.vOrientFront.x = x, l.vOrientFront.y = y, l.vOrientFront.z = z, l.vOrientTop.x = u, l.vOrientTop.y = v, l.vOrientTop.z = w)

HRESULT __stdcall IDirectSound_CreateSoundBuffer(LPDIRECTSOUND, LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER * out, LPUNKNOWN) {
	Buffer * b = (Buffer *)calloc(1, sizeof *b);
	const WAVEFORMATEX * format = desc->lpwfxFormat;
	b->references = 1;
	b->spatial = desc->dwFlags & CTRL3D;
	b->channels = format ? std::clamp<int>(format->nChannels, 1, 2) : 2;
	b->adpcm = format && format->wFormatTag == WAVE_FORMAT_XBOX_ADPCM;
	b->bits = format && !b->adpcm ? format->wBitsPerSample : 16;
	b->block = b->adpcm ? 36 * b->channels : b->channels * b->bits / 8;
	b->rate = b->frequency = format && format->nSamplesPerSec ? format->nSamplesPerSec : RATE;
	b->headroom = b->spatial ? 0 : 600;
	SetBins(b, desc->lpMixBins);
	b->at.vConeOrientation.z = 1;
	b->at.flMinDistance = 1;
	b->at.flMaxDistance = 1e9f;
	b->at.flDistanceFactor = b->at.flRolloffFactor = b->at.flDopplerFactor = 1;
	if (desc->dwBufferBytes) {
		b->data = (BYTE *)calloc(1, desc->dwBufferBytes);
		b->bytes = desc->dwBufferBytes;
		b->own = true;
	}
	Locked locked;
	s_buffers.push_back(b);
	*out = (LPDIRECTSOUNDBUFFER)b;
	return S_OK;
}
ULONG __stdcall IDirectSoundBuffer_AddRef(LPDIRECTSOUNDBUFFER buffer) { return __sync_add_and_fetch(&Of(buffer)->references, 1); }
ULONG __stdcall IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER buffer) {
	Buffer * b = Of(buffer);
	LONG left = __sync_sub_and_fetch(&b->references, 1);
	if (!left) {
		Locked locked;
		s_buffers.erase(std::remove(s_buffers.begin(), s_buffers.end(), b), s_buffers.end());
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
	b->bytes = data ? bytes : 0;
	b->loopStart = b->loopBytes = 0;
	b->playing = false;
	Seek(b, 0);
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_Lock(LPDIRECTSOUNDBUFFER buffer, DWORD offset, DWORD bytes, LPVOID * one, LPDWORD oneBytes,
                                          LPVOID * two, LPDWORD twoBytes, DWORD flags) {
	Locked locked;
	Buffer * b = Of(buffer);
	if (flags & 1) offset = ByteOf(b, b->cursor);   // DSBLOCK_FROMWRITECURSOR
	if (flags & 2) bytes = b->bytes;                // DSBLOCK_ENTIREBUFFER
	if (offset >= b->bytes || bytes > b->bytes) return E_INVALIDARG;
	DWORD first = std::min(bytes, b->bytes - offset);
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
	if (flags & 2) Seek(b, 0);   // DSBPLAY_FROMSTART
	if (!b->playing) b->leveled = b->primed = false;
	b->playing = true;
	b->looping = flags & 1;
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_Stop(LPDIRECTSOUNDBUFFER buffer) {
	Locked locked;
	Of(buffer)->playing = false;
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER buffer, LPDWORD status) {
	Locked locked;
	Buffer * b = Of(buffer);
	*status = b->playing ? 1 | (b->looping ? 4 : 0) : 0;   // DSBSTATUS_PLAYING, _LOOPING
	return S_OK;
}
HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER buffer, LPDWORD play, LPDWORD write) {
	Locked locked;
	DWORD at = ByteOf(Of(buffer), Of(buffer)->cursor);
	if (play) *play = at;
	if (write) *write = at;
	return S_OK;
}

#define BUFFER(name, parameters, ...) \
	HRESULT __stdcall IDirectSoundBuffer_##name parameters { Locked locked; Buffer * b = Of(buffer); __VA_ARGS__; return S_OK; }
BUFFER(SetCurrentPosition, (LPDIRECTSOUNDBUFFER buffer, DWORD position), Seek(b, FrameOf(b, position)))
BUFFER(SetFrequency, (LPDIRECTSOUNDBUFFER buffer, DWORD frequency), b->frequency = frequency ? frequency : b->rate)
BUFFER(SetLoopRegion, (LPDIRECTSOUNDBUFFER buffer, DWORD start, DWORD bytes), b->loopStart = start, b->loopBytes = bytes)
BUFFER(SetVolume, (LPDIRECTSOUNDBUFFER buffer, LONG volume), b->volume = volume)
BUFFER(SetHeadroom, (LPDIRECTSOUNDBUFFER buffer, DWORD headroom), b->headroom = headroom)
BUFFER(SetMixBins, (LPDIRECTSOUNDBUFFER buffer, LPCDSMIXBINS bins), SetBins(b, bins))
BUFFER(SetAllParameters, (LPDIRECTSOUNDBUFFER buffer, LPCDS3DBUFFER at, DWORD), b->at = *at)
BUFFER(SetDistanceFactor, (LPDIRECTSOUNDBUFFER buffer, FLOAT factor, DWORD), b->at.flDistanceFactor = factor)
BUFFER(SetDopplerFactor, (LPDIRECTSOUNDBUFFER buffer, FLOAT factor, DWORD), b->at.flDopplerFactor = factor)
BUFFER(SetRolloffFactor, (LPDIRECTSOUNDBUFFER buffer, FLOAT factor, DWORD), b->at.flRolloffFactor = factor)
BUFFER(SetMaxDistance, (LPDIRECTSOUNDBUFFER buffer, FLOAT distance, DWORD), b->at.flMaxDistance = distance)
BUFFER(SetMinDistance, (LPDIRECTSOUNDBUFFER buffer, FLOAT distance, DWORD), b->at.flMinDistance = distance)
BUFFER(SetMode, (LPDIRECTSOUNDBUFFER buffer, DWORD mode, DWORD), b->at.dwMode = mode)
BUFFER(SetPosition, (LPDIRECTSOUNDBUFFER buffer, FLOAT x, FLOAT y, FLOAT z, DWORD), b->at.vPosition.x = x, b->at.vPosition.y = y, b->at.vPosition.z = z)
BUFFER(SetVelocity, (LPDIRECTSOUNDBUFFER buffer, FLOAT x, FLOAT y, FLOAT z, DWORD), b->at.vVelocity.x = x, b->at.vVelocity.y = y, b->at.vVelocity.z = z)

// Not made: they are said once if the game ever asks for them
#define NOT_MADE(name, parameters) HRESULT __stdcall IDirectSoundBuffer_##name parameters { \
	static bool said; if (!said) PlatformLog("sound: " #name " does nothing"); said = true; return S_OK; }
NOT_MADE(SetConeAngles, (LPDIRECTSOUNDBUFFER, DWORD, DWORD, DWORD))
NOT_MADE(SetConeOrientation, (LPDIRECTSOUNDBUFFER, FLOAT, FLOAT, FLOAT, DWORD))
NOT_MADE(SetConeOutsideVolume, (LPDIRECTSOUNDBUFFER, LONG, DWORD))
NOT_MADE(SetEG, (LPDIRECTSOUNDBUFFER, LPCDSENVELOPEDESC))
NOT_MADE(SetLFO, (LPDIRECTSOUNDBUFFER, LPCDSLFODESC))
NOT_MADE(SetFilter, (LPDIRECTSOUNDBUFFER, LPCDSFILTERDESC))
NOT_MADE(SetI3DL2Source, (LPDIRECTSOUNDBUFFER, LPCDSI3DL2BUFFER, DWORD))

}  // extern "C"
