/* JSRF Decompilation: MUSASHI/CStreamSound.hpp
Declarations for CStreamSound.cpp (MUSASHI, 0x0016FD10-0x0017300F): the stream sound object
CStreamSound (vtable 0x001E3C08, 30 slots), the sibling of the sound object CSoundBuffer
(CSoundBuffer.hpp) for sources that are streamed into a buffer two regions at a time, then
the position notifier CPositionNotifier (vtable 0x001E3C80) and the class factory CStreamSoundFactory
(vtable 0x001E3CD8).
*/

#ifndef CSTREAMSOUND_HPP
#define CSTREAMSOUND_HPP

#include "CSoundBuffer.hpp"

#pragma intrinsic(_InterlockedIncrement)

extern LONG g_streamSoundLockCount;          // [.data] the number of locks of the class factory CStreamSoundFactory
extern const IID IID_SoundObject;     // the interface id the sound objects answer for besides IID_IUnknown
extern const IID IID_CPositionNotifier;     // the interface id of CPositionNotifier
extern const IID IID_CWave;     // the interface id of CWave
extern const IID CLSID_SoundLibrary;     // the class id of the library (DllGetClassObject)
extern const IID IID_CRiffFile;     // the interface id of CRiffFile

// ---- the position notifier CPositionNotifier (the inner object of CStreamSound) ----

struct CStreamSound;
// What the notifier watches for (0x18 bytes): the flags (0x10 the end, 0x20 the loop start,
// 0x40 and 0x80 the same a little before, 1 the time at +0x08; 2 signals the event, 4 calls
// the callback with the object, the flags that fired and the context).
struct NotifyDescription {
	DWORD  size;        // 0x00 0x18
	DWORD  flags;       // 0x04
	DWORD  time;        // 0x08 milliseconds, or bytes with the sign bit of the flags
	HANDLE event;       // 0x0C
	void (__stdcall * callback)(CStreamSound * object, DWORD fired, void * context);   // 0x10
	void * context;     // 0x14
};

#pragma pack(push, 4)
struct CPositionNotifier {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00172B50
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release() {
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall SetWatchedObject(CStreamSound * object);            // 0x00172820
	virtual HRESULT __stdcall CheckPoints();                                 // 0x00172870
	virtual HRESULT __stdcall ClearLastPosition();                                 // 0x00172850
	virtual HRESULT __stdcall SetDescription(const NotifyDescription * description);   // 0x00172AD0
	virtual HRESULT __stdcall GetDescription(NotifyDescription * description);      // 0x00172B20
	virtual ~CPositionNotifier();                                                  // 0x00172C30 scalar deleting destructor

	CPositionNotifier(IUnknown * owner);                                           // 0x00172BE0

	IUnknown *   owner;             // 0x04
	ULONG        refCnt;            // 0x08
	CStreamSound * object;          // 0x0C the stream object it watches
	NotifyDescription description;     // 0x10
	unsigned __int64 last;          // 0x28 the position in bytes at the last check
};
#pragma pack(pop)

// ---- the stream sound object CStreamSound ----

// The record slot 4 fills (0x10 bytes).
struct SoundCaps {
	DWORD size;     // 0x00 0x10
	DWORD flags_MAYBE;
	DWORD bufferMemoryBytes; // the size of the buffer
	DWORD reserved_MAYBE;
};

// One of the two regions of the buffer (0x18 bytes): the stream position range it holds
// (64 bit positions on 4 byte boundaries: the object is 4 byte aligned).
#pragma pack(push, 4)
struct LockRegion {
	unsigned __int64 start;
	unsigned __int64 end;
	DWORD filled;
	WaveStream * stream;
};
#pragma pack(pop)

struct CStreamSound {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // slot 0 QueryInterface (also slot 0 of CSoundBuffer)
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }   // slot 1, the shared body 0x00177FE0
	virtual ULONG __stdcall Release();                                   // slot 2: 0x0016FCE0, CSoundBuffer's folds into it
	virtual HRESULT __stdcall Open(const SoundDesc * desc);   // slot 3
	virtual HRESULT __stdcall GetCaps(SoundCaps * caps);      // slot 4
	virtual HRESULT __stdcall MakeCopy(DWORD a) { return E_NOTIMPL; }   // slot 5, shared body 0x001504B0
	virtual HRESULT __stdcall GetParameters(SoundParameters * params);  // slot 6
	virtual HRESULT __stdcall SetParameters(const SoundParameters * params);   // slot 7
	virtual HRESULT __stdcall Update();                          // slot 8
	virtual HRESULT __stdcall GetStateFlags(DWORD * flags);             // slot 9
	virtual HRESULT __stdcall Start(DWORD flags);               // slot 10
	virtual HRESULT __stdcall StopPlayback(DWORD a);                   // slot 11
	virtual HRESULT __stdcall SetPlayPosition(int ms, int origin);        // slot 12
	virtual HRESULT __stdcall SetVolumeRange(int minVolume, int maxVolume);   // slot 13
	virtual HRESULT __stdcall CreateNotifiedBuffer();                          // slot 14
	virtual HRESULT __stdcall Reset();                          // slot 15
	virtual HRESULT __stdcall SetFormat(DWORD a) { return E_NOTIMPL; }  // slot 16, shared body 0x001504B0
	virtual HRESULT __stdcall GetFormat(WAVEFORMATEX * * format);   // slot 17
	virtual HRESULT __stdcall GetPlaying_MAYBE(DWORD a) { return E_NOTIMPL; }  // slot 18, shared body 0x001504B0
	virtual HRESULT __stdcall SetPlaying(DWORD a);                   // slot 19
	virtual HRESULT __stdcall GetPlayPosition(LONGLONG * position, DWORD flags);   // slot 20
	virtual HRESULT __stdcall AppendBlock(const SoundDesc * desc);   // slot 21
	virtual HRESULT __stdcall AddEntry(int offset, DWORD flags);   // slot 22
	virtual HRESULT __stdcall GoToNextEntry(DWORD flags);               // slot 23
	virtual HRESULT __stdcall GetNextBlockIndex(UINT * out);                // slot 24
	virtual HRESULT __stdcall SetNextBlock(UINT index);                // slot 25
	virtual HRESULT __stdcall SetNotifyDescription(const NotifyDescription * description);   // slot 26 forwards to the notifier
	virtual HRESULT __stdcall GetNotifyDescription(NotifyDescription * description);   // slot 27 forwards to the notifier
	virtual HRESULT __stdcall GetLength(LONGLONG * length, BYTE flags);   // slot 28
	virtual ~CStreamSound();                                           // slot 29: 0x001722D0 scalar deleting destructor

	CStreamSound(IUnknown * owner);                                    // 0x001722F0

	HRESULT __stdcall ApplyPendingSettings();
	HRESULT __stdcall ReadVolumeFraction(int * out);
	HRESULT __stdcall GetFrequency(DWORD * out);
	HRESULT __stdcall SetVolumeFraction(int fraction);
	HRESULT __stdcall SetFrequency(DWORD frequency);
	HRESULT __stdcall FinishRegion();
	HRESULT __stdcall CreateBuffer();
	HRESULT __stdcall FillRegion(DWORD index);

	IUnknown *       owner;             // 0x04 asked for the interfaces this object does not have
	ULONG            refCnt;            // 0x08
	LPDIRECTSOUND       directSound;       // 0x0C
	LPDIRECTSOUNDBUFFER directSoundBuffer; // 0x10
	LPDIRECTSOUNDBUFFER buffer3D;          // 0x14 a second buffer
	DSBUFFERDESC     bufferDesc;          // 0x18 the description of the buffer
	SoundParameters  pendingParams;          // 0x30 the parameters kept before the buffer existed
	Buffer3DBlock      block3D;          // 0x78
	DSI3DL2BUFFER    i3dl2Source;          // 0xC4
	int              volume;            // 0xE8
	DWORD            frequency;         // 0xEC
	DWORD            pausedState;          // the state set by slot 19
	WAVEFORMATEX *   format;            // 0xF4
	DWORD            startFlags;
	DWORD            stopFlags;
	DWORD            queueFlags;
	int              fadeLevel;         // the volume level (1/10000) kept by slot 10
	int              minVolume;         // 0x108
	int              maxVolume;         // 0x10C
	int              fadeStep;         // the step of a fade (signed, as the level)
	DWORD            fadeTarget_MAYBE;
	DWORD            playStart_MAYBE;
	DWORD            playEnd_MAYBE;
	DWORD            regionSize;         // the size of a region
	BYTE *           lockedData;         // the locked pointer
	DWORD            lockedSize;         // the locked size
	WaveStream * stream;           // 0x12C the stream played
	DWORD            lockedOffset_MAYBE;
	SoundDesc    description;       // 0x134 (0x23C bytes)
	DWORD            lastCursor;
	DWORD            lastRegion_MAYBE;
	DWORD            lastTickCount;         // the tick count of the last start or stop
	DWORD            stopTick_MAYBE;
	DWORD            state;             // 0x380
	DWORD            unused_0x384;
	LockRegion   regions[2];        // 0x388
	DWORD            region;            // 0x3B8
	SoundBlockVector    blocks;            // 0x3BC
	int              cursor;            // 0x3CC the entry of the list being played, -1 for none
	QueueList     entries;           // 0x3D0 the entries to play (the block index, flags)
	DWORD            bytesToRead;
	DWORD            bytesRead;
	DWORD            effectHeader[3];      // 0x3E4
	DSMIXBINS        mixBins;         // the mix bins of the buffer (count, pairs at +0x738)
	DWORD            effect1Params[2];      // 0x3F8 (the fields from here to 0x738 are those of CSoundBuffer from 0x520 to 0x860)
	DWORD            effect2Params[2];
	DWORD            effect4Params[11];
	DWORD            effect8Value;
	DWORD            effect10Value;
	DWORD            effect20Params[2];
	DWORD            effect40Params[2];
	DWORD            effect80Params[30];
	DWORD            effect100Params[94];
	Vec3         effect200Vec;
	DWORD            effect400Params[5];
	DWORD            effect800Params[5];
	DWORD            effect1000Params[13];
	DWORD            effect2000Params[9];
	DWORD            effect4000Params[6];
	DWORD            lfo[6];
	DWORD            envelope[10];
	DWORD            filter[6];
	DSMIXBINVOLUMEPAIR mixBinPairs[32];   // 0x738
	CPositionNotifier *   inner;             // 0x838 the position notifier
	DSMIXBINS        defaultMixBins_MAYBE;         // the mix bins of the buffer (flag 0x10000 of +0x844)
	DWORD            mixBinFlags_MAYBE;
};

typedef char check2_0x30[MEMBER_OFFSET(CStreamSound, pendingParams) == 0x30 ? 1 : -1];
typedef char check2_0xE8[MEMBER_OFFSET(CStreamSound, volume) == 0xE8 ? 1 : -1];
typedef char check2_0x12C[MEMBER_OFFSET(CStreamSound, stream) == 0x12C ? 1 : -1];
typedef char check2_0x380[MEMBER_OFFSET(CStreamSound, state) == 0x380 ? 1 : -1];
#ifdef _MSC_VER   // past the first vector or list, whose size is the library's own
typedef char check2_0x3D0[MEMBER_OFFSET(CStreamSound, entries) == 0x3D0 ? 1 : -1];
typedef char check2_0x720[MEMBER_OFFSET(CStreamSound, filter) == 0x720 ? 1 : -1];
typedef char check2_0x838[MEMBER_OFFSET(CStreamSound, inner) == 0x838 ? 1 : -1];
#endif
typedef char check2_Desc[sizeof(SoundDesc) == 0x23C ? 1 : -1];

// ---- the class factory CStreamSoundFactory ----

struct CStreamSoundFactory {
	virtual HRESULT __stdcall QueryInterface(const IID * riid, void * * ppvObject);   // 0x00179350, not defined here
	virtual ULONG __stdcall AddRef() { return _InterlockedIncrement((long *)&refCnt); }
	virtual ULONG __stdcall Release() {                                         // 0x001664D0, the one body of every class factory
		if (_InterlockedDecrement((long *)&refCnt) == 0) {
			delete this;
			return 0;
		}
		return refCnt;
	}
	virtual HRESULT __stdcall CreateInstance(IUnknown * outer, const IID * riid, void * * out);   // CreateInstance
	virtual HRESULT __stdcall LockServer(BOOL lock);                          // LockServer
	virtual ~CStreamSoundFactory();                                                 // 0x00172C70 scalar deleting destructor

	CStreamSoundFactory();

	DWORD reserved_MAYBE;
	ULONG refCnt;
};

// The two classes the factory makes (constructors in the next objects)
#include "CWave.hpp"

HRESULT __stdcall CreateFileReader(IUnknown * outer, IUnknown * * out);
HRESULT __stdcall CreateWave(IUnknown * outer, IUnknown * * out);

#endif
