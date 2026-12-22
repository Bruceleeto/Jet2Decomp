/* JSRF Decompilation: MUSASHI/CSoundBuffer.hpp
Declarations for CSoundBuffer.cpp (MUSASHI, 0x0016B720-0x0016FD0F): the sound object CSoundBuffer of
the sound library (vtable 0x001E3B90, 30 slots), the DirectSound buffer wrapper that the sound
manager CSoundManager (SoundSystemFactory.hpp) keeps in its vector.

The object is COM style: the methods are __stdcall members (the object is the first stack
argument). It wraps one IDirectSoundBuffer (+0x10) made with the IDirectSound (+0x0C) of the
manager: volume, frequency, the position in bytes (the public positions are milliseconds and
go through the average byte rate of the format at +0x248) and a copy of every parameter block
that the object hands out piecemeal by flag masks (the 3D buffer blocks at +0x15C and
+0x19C, the blocks at +0x1E8 and +0x218, the effect data at +0x50C and up). The vtable is
emitted by the object that defines the constructor (0x0016F020, in SoundBufferPlayback.cpp), so the
class declares all 30 slots in order and this file defines the ones it holds.
+0x4E4 is a Dinkumware vector of 0x254 byte blocks, +0x960 an inner object that most
transport calls forward to.
*/

#ifndef CSOUNDBUFFER_HPP
#define CSOUNDBUFFER_HPP

#include <string.h>
#include "ClassFactory.hpp"
#include "Controller.hpp"
#include "Controller.hpp"
#include "SoundSystemFactory.hpp"

extern "C" __int64 __cdecl _allmul(__int64, __int64);
extern "C" __int64 __cdecl _alldiv(__int64, __int64);

struct WaveStream;
extern "C" HRESULT __stdcall OpenWave(DWORD a, void * b, void * c, DWORD d, DWORD e, WaveStream * * f, IUnknown * g);
#pragma intrinsic(_InterlockedIncrement)
extern LONG g_libraryObjectCount;              // [.data] the number of the library's objects alive
#pragma intrinsic(_InterlockedDecrement)
extern DSMIXBINVOLUMEPAIR g_mixBinVolumePairs[4]; // [.data] the mix bin volume pairs that the object hands to DirectSound

// The description of the buffer to make, kept at +0x1C
#include <xtl.h>

// The stream a block reads from (a DirectSound media object: the slots called here).
struct WaveStream;
// Layout: stand-in (a hand-made vtable with padded slots where the stream's interface class belongs)
struct WaveStreamVtbl {
	void * unused_0x00;
	ULONG   (__stdcall * AddRef)(WaveStream * self);
	ULONG   (__stdcall * Release)(WaveStream * self);
	void * unused_0x0C;
	HRESULT (__stdcall * Read)(WaveStream * self, void * dest, DWORD bytes, DWORD * done, DWORD flags);
	HRESULT (__stdcall * Seek)(WaveStream * self, DWORD a, DWORD b);
	HRESULT (__stdcall * GetPosition)(WaveStream * self, unsigned __int64 * out);
	HRESULT (__stdcall * GetLength)(WaveStream * self, unsigned __int64 * out);
	void (__stdcall * unusedSlot_0x20)(WaveStream * self);
	HRESULT (__stdcall * unusedSlot_0x24)(WaveStream * self, DWORD * out);
	HRESULT (__stdcall * SetParams)(WaveStream * self, void * request);   // sets what the request holds
	HRESULT (__stdcall * GetParams)(WaveStream * self, void * request);   // fills the request
	void * pad_0x30[2];
	HRESULT (__stdcall * GetStatus)(WaveStream * self, DWORD * out);
	HRESULT (__stdcall * Poll)(WaveStream * self, DWORD a);
	HRESULT (__stdcall * Finish)(WaveStream * self);
	void * pad_0x44[4];
	HRESULT (__stdcall * GetFormat)(WaveStream * self, WAVEFORMATEX * * a, DWORD * b, DWORD * c);
};
struct WaveStream {
	const WaveStreamVtbl * vtbl;
};

struct CSoundBuffer;

// What a sound object is made from (0x23C bytes): kept at +0x28C of CSoundBuffer (+0x134 of
// the stream object CStreamSound, CStreamSound.hpp) and as the first part of every block of
// their vectors. The words from 0x10 are read one way by the sound objects and another by the
// streams, which open their source by the kind of the block.
struct SoundDesc {
	DWORD          size;         // 0x000 0x23C
	DWORD          flags;        // 0x004 the flags the object was made with; a block's: 0xC memory, 0x1E0 and the rest by kind
	LPDIRECTSOUND  directSound;  // 0x008
	DWORD          bufferOrFlags_MAYBE;   // 0x00C a buffer (flag 0x2000) or the flags of the DSBUFFERDESC (flag 2)
	union {
		struct {
			CSoundBuffer * object;          // 0x010 the object it is made from (flag 0x8000)
			DWORD          startOrSize_MAYBE;   // 0x014 the start (flag 0x10000) or the size of the buffer (flag 0x400)
			DWORD          endPosition;     // 0x018 the end (flag 0x20000)
		};
		struct {
			DWORD          source;          // 0x010 a file name, a memory pointer or a start, by kind
			DWORD          sourceStart_MAYBE;   // 0x014
			DWORD          sourceEnd_MAYBE;     // 0x018
			WORD           sourceFlags_MAYBE;   // 0x01C
		};
	};
	BYTE           pad_0x20[0xF4];
	BYTE           secondName_MAYBE[0x104];   // 0x114
	DWORD          regionLength; // 0x218 the length of a region of a stream object, in milliseconds
	DWORD          region_MAYBE[4];   // 0x21C
	WAVEFORMATEX * format;       // 0x22C
	DWORD          unused_0x230;
	DWORD          defaultStartFlags; // 0x234 the flags that slot 10 adds for its flag 0x20
	DWORD          mediaCount;   // 0x238 the number of media objects the object makes
};

// A block of the vector at +0x4E4 (0x254 bytes): one source of the sound, a copy of its description, with its stream.
struct SoundBlock : SoundDesc {
	WaveStream *     stream;                   // 0x23C
	DWORD            startPosition;            // 0x240
	DWORD            endPosition;              // 0x244
	DWORD            loopStart;                // 0x248
	DWORD            loopEnd;                  // 0x24C
	WAVEFORMATEX *   format;                   // 0x250
	// Layout: stand-in (placement new of the record's own: the vector's helpers that construct records then wait for
	// it as they do in the original, where the list's node asks for the global one first; the code is the same)
	template<class T> void * operator new(size_t, T * where) { return where; }
	template<class T> void operator delete(void *, T *) {}
};

// A 3D vector of the effect block.
struct Vec3 {
	float x;
	float y;
	float z;
};

#include "SoundParameters.hpp"

// The SDK's inline wrappers of the 3D calls, expanded here (docs/compiler.md).
// Quality: stand-in (forced inline; the SDK's own wrappers are __inline)
__forceinline HRESULT SetBufferPosition(LPDIRECTSOUNDBUFFER buffer, float x, float y, float z, DWORD apply) { return IDirectSoundBuffer_SetPosition(buffer, x, y, z, apply); }
__forceinline HRESULT SetBufferVelocity(LPDIRECTSOUNDBUFFER buffer, float x, float y, float z, DWORD apply) { return IDirectSoundBuffer_SetVelocity(buffer, x, y, z, apply); }
__forceinline HRESULT SetBufferConeOrientation(LPDIRECTSOUNDBUFFER buffer, float x, float y, float z, DWORD apply) { return IDirectSoundBuffer_SetConeOrientation(buffer, x, y, z, apply); }
__forceinline HRESULT SetBufferMinDistance(LPDIRECTSOUNDBUFFER buffer, float distance, DWORD apply) { return IDirectSoundBuffer_SetMinDistance(buffer, distance, apply); }
__forceinline HRESULT SetBufferMaxDistance(LPDIRECTSOUNDBUFFER buffer, float distance, DWORD apply) { return IDirectSoundBuffer_SetMaxDistance(buffer, distance, apply); }
__forceinline HRESULT SetBufferDistanceFactor(LPDIRECTSOUNDBUFFER buffer, float factor, DWORD apply) { return IDirectSoundBuffer_SetDistanceFactor(buffer, factor, apply); }
__forceinline HRESULT SetBufferRolloffFactor(LPDIRECTSOUNDBUFFER buffer, float factor, DWORD apply) { return IDirectSoundBuffer_SetRolloffFactor(buffer, factor, apply); }
__forceinline HRESULT SetBufferDopplerFactor(LPDIRECTSOUNDBUFFER buffer, float factor, DWORD apply) { return IDirectSoundBuffer_SetDopplerFactor(buffer, factor, apply); }
// Quality: stand-in (forced inline; the SDK's own wrappers are __inline)
__forceinline HRESULT SetListenerPosition(LPDIRECTSOUND dsound, float x, float y, float z, DWORD apply) { return IDirectSound_SetPosition(dsound, x, y, z, apply); }
__forceinline HRESULT SetListenerVelocity(LPDIRECTSOUND dsound, float x, float y, float z, DWORD apply) { return IDirectSound_SetVelocity(dsound, x, y, z, apply); }
__forceinline HRESULT SetListenerOrientation(LPDIRECTSOUND dsound, float xFront, float yFront, float zFront, float xTop, float yTop, float zTop, DWORD apply) { return IDirectSound_SetOrientation(dsound, xFront, yFront, zFront, xTop, yTop, zTop, apply); }
__forceinline HRESULT SetListenerDistanceFactor(LPDIRECTSOUND dsound, float factor, DWORD apply) { return IDirectSound_SetDistanceFactor(dsound, factor, apply); }
__forceinline HRESULT SetListenerRolloffFactor(LPDIRECTSOUND dsound, float factor, DWORD apply) { return IDirectSound_SetRolloffFactor(dsound, factor, apply); }
__forceinline HRESULT SetListenerDopplerFactor(LPDIRECTSOUND dsound, float factor, DWORD apply) { return IDirectSound_SetDopplerFactor(dsound, factor, apply); }

// Quality: stand-in (forced inline; the SDK's own wrapper is __inline)
__forceinline HRESULT SetBufferConeAngles(LPDIRECTSOUNDBUFFER buffer, DWORD inside, DWORD outside, DWORD apply) { return IDirectSoundBuffer_SetConeAngles(buffer, inside, outside, apply); }

// The effect block of the request (0x354 bytes). The data are read and written by the offsets
// of DirectSound's GetEffectData and SetEffectData (the offsets are in the names' comments).
struct EffectBlock {
	DWORD    size;          // 0x000 0x354
	DWORD    flags;         // 0x004
	DWORD    effectIndex;   // 0x008 the effect index of the DirectSound
	DSMIXBINS mixBins;      // 0x00C
	DWORD    effectParams1_MAYBE[2];    // 0x014 (offset 0x20, 8 bytes)
	DWORD    effectParams2_MAYBE[2];    // 0x01C (offset 0x28, 8 bytes)
	DWORD    effectParams4_MAYBE[11];   // 0x024 (offset 0x1C, 0x2C bytes)
	DWORD    effectParams8_MAYBE;       // 0x050 (offset 0x1C, 4 bytes)
	DWORD    effectParams10_MAYBE;      // 0x054 (offset 0x24, 4 bytes)
	DWORD    effectParams20_MAYBE[2];   // 0x058 (offset 0x20, 8 bytes)
	DWORD    effectParams40_MAYBE[2];   // 0x060 (offset 0x28, 8 bytes)
	DWORD    effectParams80_MAYBE[30];  // 0x068 (offset 0x48, 0x78 bytes)
	DWORD    effectParams100_MAYBE[94]; // 0x0E0 (offset 0xA8, 0x178 bytes)
	Vec3  effectVector_MAYBE;        // 0x258 (offset 0x1C, 0xC bytes)
	DWORD    effectParams400_MAYBE[5];  // 0x264 (offset 0x1C, 0x14 bytes)
	DWORD    effectParams800_MAYBE[5];  // 0x278 (offset 0x24, 0x14 bytes)
	DWORD    effectParams1000_MAYBE[13]; // 0x28C (offset 0x30, 0x34 bytes)
	DWORD    effectParams2000_MAYBE[9];  // 0x2C0 (offset 0x38, 0x24 bytes)
	DWORD    effectParams4000_MAYBE[6];  // 0x2E4 (offset 0x1C, 0x18 bytes)
	DWORD    lfoDesc[6];                 // 0x2FC the LFO of the buffer (SetLFO)
	DWORD    envelopeDesc[10];           // 0x314 the envelope of the buffer (SetEG)
	DWORD    filterDesc[6];              // 0x33C the filter of the buffer (SetFilter)
};

// The vector of blocks (Dinkumware's std::vector with an empty allocator at +0), the instance
// local to this object.
typedef std::vector<SoundBlock> SoundBlockVector;

// The position notifier at +0x960 and what it is told (CStreamSound.hpp).
struct CPositionNotifier;
struct NotifyDescription;

// The list of streams at +0x4C8.
struct CSoundBuffer;
typedef std::list<CSoundBuffer *> StreamList;
typedef StreamList::iterator StreamIterator;

// An entry of the queue at +0x4F8 (the list of the sources to play): the index of the block
// and its flags (0x40 marks a restart point, the sign bit the last of a run).
struct QueueEntry {
	DWORD index;
	DWORD flags;
};
// The queue here and the list of entries at +0x3D0 of the stream object CStreamSound.
typedef std::list<QueueEntry> QueueList;

struct CSoundBuffer;

extern const IID IID_SoundObject;   // the interface id of the sound objects

// What slot 4 fills (0x10 bytes).
struct BufferInfo {
	DWORD size;              // 0x00 0x10
	DWORD reserved1_MAYBE;   // 0x04
	DWORD bufferBytes;       // 0x08
	DWORD reserved2_MAYBE;   // 0x0C
};

struct CSoundBuffer {
	// Slot 0 QueryInterface: one body for both sound objects (the same code as CStreamSound's
	// 0x00170170, defined in CStreamSound.cpp), written inline here.
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject) {
		HRESULT hr;
		if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_SoundObject)) {
			*ppvObject = this;
			this->AddRef();
			hr = S_OK;
		} else if (this->owner != NULL) {
			hr = this->owner->QueryInterface(*riid, ppvObject);
		} else {
			*ppvObject = NULL;
			hr = E_NOINTERFACE;
		}
		return hr;
	}
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCount); }   // slot 1, the shared body 0x00177FE0
	virtual ULONG __stdcall Release();                            // slot 2
	virtual HRESULT __stdcall InitFromDesc(SoundDesc * desc);      // slot 3
	virtual HRESULT __stdcall GetBufferInfo(BufferInfo * info);              // slot 4
	virtual HRESULT __stdcall MakeCopy(CSoundBuffer * * out);      // slot 5
	virtual HRESULT __stdcall FillParams(SoundParameters * params);  // slot 6
	virtual HRESULT __stdcall ApplyParams(SoundParameters * params);               // slot 7
	virtual HRESULT __stdcall UpdatePlayback();                          // slot 8
	virtual HRESULT __stdcall GetStateFlags(DWORD * flags);             // slot 9
	virtual HRESULT __stdcall StartPlaying(DWORD a);                   // slot 10
	virtual HRESULT __stdcall StopPlayback(DWORD a);                   // slot 11
	virtual HRESULT __stdcall SetPosition(int ms, int origin);        // slot 12
	virtual HRESULT __stdcall SetVolumeRange(int minVolume, int maxVolume);   // slot 13
	virtual HRESULT __stdcall CreateParts();                          // slot 14
	virtual HRESULT __stdcall Reset();                          // slot 15
	virtual HRESULT __stdcall SetFormat(const WAVEFORMATEX * format);   // slot 16
	virtual HRESULT __stdcall GetFormat(WAVEFORMATEX * * format);   // slot 17
	virtual HRESULT __stdcall NotImplemented(DWORD a) { return E_NOTIMPL; }  // slot 18, shared body 0x001504B0
	virtual HRESULT __stdcall SetPaused(DWORD a);                   // slot 19
	virtual HRESULT __stdcall GetPosition(LONGLONG * position, BYTE flags);   // slot 20
	virtual HRESULT __stdcall AddBlock(SoundDesc * desc);                  // slot 21
	virtual HRESULT __stdcall AddQueueEntry(int offset, DWORD flags);          // slot 22
	virtual HRESULT __stdcall StartQueueEntry(DWORD a);                   // slot 23
	virtual HRESULT __stdcall GetCurrentBlock(UINT * out);                // slot 24
	virtual HRESULT __stdcall SetCurrentBlock(UINT index);                // slot 25
	virtual HRESULT __stdcall SetNotifyDescription(const NotifyDescription * description);                   // slot 26 forwards to the inner object
	virtual HRESULT __stdcall GetNotifyDescription(NotifyDescription * description);                   // slot 27 forwards to the inner object
	virtual HRESULT __stdcall GetLength(LONGLONG * length, BYTE flags);   // slot 28
	virtual ~CSoundBuffer();                                           // slot 29: 0x0016EB70 scalar deleting destructor
	CSoundBuffer(IUnknown * owner);                                    // 0x0016F020

	HRESULT __stdcall ApplySettings();
	HRESULT __stdcall CreateBuffer();
	HRESULT __stdcall GetVolumeFraction(int * out);
	// The body of GetVolumeFraction as 0x0016E3C0 expands it (same defect: no result on success).
	// Quality: stand-in (a second copy of GetVolumeFraction's body, made to be expanded in the one function that calls it)
	// Layout: stand-in (a made-up inline copy of slot 9 for the caller that expands it)
	inline HRESULT GetVolumeFractionInline(int * out) {
		HRESULT hr = S_OK;
		if (this->directSoundBuffer != NULL) {
			int fraction;
			int level = this->volume;
			int low = this->minVolume;
			if (level <= low) {
				fraction = 0;
			} else {
				int high = this->maxVolume;
				if (level >= high) {
					fraction = 10000;
				} else {
					fraction = (level - low) * 10000 / (high - low);
				}
			}
			if (out != NULL) {
				*out = fraction;
			}
		} else {
			hr = CO_E_NOTINITIALIZED;
		}
		return hr;
	}
	HRESULT __stdcall GetFrequency(DWORD * out);
	HRESULT __stdcall TakeSourceReference();
	HRESULT __stdcall SetVolumeFraction(int volume);
	HRESULT __stdcall SetFrequency(DWORD frequency);

	IUnknown *       owner;             // 0x04 the owner, asked for the interfaces this object does not have
	DWORD            refCount;          // 0x08
	LPDIRECTSOUND       directSound;       // 0x0C
	LPDIRECTSOUNDBUFFER directSoundBuffer; // 0x10
	LPDIRECTSOUND       listener;          // 0x14 the listener, kept with a reference for its 3D block
	LPDIRECTSOUNDBUFFER buffer3D;          // 0x18 the buffer, kept with a reference for its 3D block
	DSBUFFERDESC     bufferDesc;        // 0x1C
	// The copy of the last request (its flags' sign bit: only kept); its block and 3D block point at the
	// copies below, and its mask gathers the I3DL2 entries received.
	SoundParameters  deferred;          // 0x34
	Listener3DBlock  listenerCopy;     // 0x7C copy of the 3D block of the listener
	Buffer3DBlock    buffer3DCopy;     // 0xBC copy of the 3D block of a buffer
	DSI3DL2LISTENER  i3dl2ListenerCopy;   // 0x108
	DSI3DL2BUFFER   i3dl2SourceCopy;      // 0x138
	Listener3DBlock  listenerBlock;     // 0x15C
	Buffer3DBlock    buffer3DBlock;     // 0x19C
	DSI3DL2LISTENER  i3dl2Listener;     // 0x1E8 the listener's I3DL2 settings
	DSI3DL2BUFFER    i3dl2Source;       // 0x218 the source's I3DL2 settings
	int              volume;            // 0x23C
	DWORD            frequency;         // 0x240
	DWORD            pausedState;        // 0x244 the state flags at the pause, 1 when it paused a playing buffer
	WAVEFORMATEX *   format;            // 0x248
	DWORD            startFlags;         // 0x24C the argument of slot 10 (sign bit: still to apply)
	DWORD            stopFlags;          // 0x250 the argument of slot 11
	DWORD            queueFlags;         // 0x254 the argument of slot 23
	int              fadeLevel;          // 0x258 the volume as a level of 10000 kept while fading
	int              minVolume;         // 0x25C
	int              maxVolume;         // 0x260
	int              fadeStep;           // 0x264 the level a fade moves by each update
	DWORD            loopCount;         // 0x268 how often the sound plays, -1 for ever
	DWORD            loopStart;         // 0x26C
	DWORD            loopEnd;           // 0x270
	DWORD            loopsPlayed;       // 0x274 how often the loop has played
	DWORD            startPosition;     // 0x278 the start of the data in the buffer, in bytes
	DWORD            endPosition;       // 0x27C the end
	DWORD            reserved_MAYBE;    // 0x280 cleared with the state and never read
	DWORD            stateFlags;          // 0x284 bits 1, 4 and 8 are the ones slot 9 reports
	DWORD            lastPosition;      // 0x288 the last position set
	SoundDesc        creation;          // 0x28C the description the object was made from
	StreamList       streams;           // 0x4C8 the list of streams
	SoundObjectVector media;             // 0x4D4 the vector of media objects (the sound objects made by slot 5)
	SoundBlockVector blocks;            // 0x4E4
	DWORD            queuePosition;     // 0x4F4 the position in the queue (-1 for none)
	QueueList        queue;             // 0x4F8 the queue of entries
	DSMIXBINS        descMixBins;       // 0x504 the mix bins of the buffer description
	EffectBlock      effects;           // 0x50C the effect block kept (0x354 bytes)
	DSMIXBINVOLUMEPAIR mixBinVolumePairs[32];   // 0x860
	CPositionNotifier * inner;          // 0x960
	void *           bufferData;        // 0x964 the data of the buffer
	DWORD            bufferBytes;       // 0x968 its size
	DWORD            options_MAYBE;     // 0x96C flags of the object (0x10000 uses the mix bins)
};

void __cdecl _Uninit_fill_n(SoundBlock * dest, UINT count, const SoundBlock * value, void * alloc, PtrCategory category);

// The helpers of the vector of blocks.
void __cdecl fill(PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, const SoundBlock & value);
PtrIt<SoundBlock> __cdecl _Copy_backward_opt(PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, PtrIt<SoundBlock> dest, PtrCategory category);
SoundBlock * __cdecl copy(PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, SoundBlock * dest);
PtrIt<SoundBlock> __cdecl copy_backward(PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, PtrIt<SoundBlock> dest);
SoundBlock * __cdecl _Uninit_copy(PtrIt<SoundBlock> first, PtrIt<SoundBlock> last, SoundBlock * dest, void * alloc, PtrCategory category);

#define MEMBER_OFFSET(type, member) ((int)&((type *)0)->member)
typedef char check_0x0C[MEMBER_OFFSET(CSoundBuffer, directSound) == 0x0C ? 1 : -1];
typedef char check_0x15C[MEMBER_OFFSET(CSoundBuffer, listenerBlock) == 0x15C ? 1 : -1];
typedef char check_0x1E8[MEMBER_OFFSET(CSoundBuffer, i3dl2Listener) == 0x1E8 ? 1 : -1];
typedef char check_0x23C[MEMBER_OFFSET(CSoundBuffer, volume) == 0x23C ? 1 : -1];
typedef char check_0x288[MEMBER_OFFSET(CSoundBuffer, lastPosition) == 0x288 ? 1 : -1];
#ifdef _MSC_VER   // past the first vector or list, whose size is the library's own
typedef char check_0x4E4[MEMBER_OFFSET(CSoundBuffer, blocks) == 0x4E4 ? 1 : -1];
typedef char check_0x50C[MEMBER_OFFSET(CSoundBuffer, effects) == 0x50C ? 1 : -1];
typedef char check_0x860[MEMBER_OFFSET(CSoundBuffer, mixBinVolumePairs) == 0x860 ? 1 : -1];
typedef char check_0x960[MEMBER_OFFSET(CSoundBuffer, inner) == 0x960 ? 1 : -1];
#endif
typedef char check_Params[sizeof(SoundParameters) == 0x48 ? 1 : -1];
typedef char check_Effect[sizeof(EffectBlock) == 0x354 ? 1 : -1];

#endif
