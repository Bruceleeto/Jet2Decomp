/* JSRF Decompilation: MUSASHI/SoundBufferPlayback.cpp
MUSASHI, object 0x0016BAA0-0x0016FD0F: the rest of the sound object CSoundBuffer of the sound
library (vtable 0x001E3B90, 30 slots); its first members and the start edge are CSoundBuffer, which
ends with the vector's size() at 0x0016BA70, see there. The stream sound object CStreamSound that
follows (vtable 0x001E3C08) is CStreamSound.

The object continues past 0x0016D2FF: 0x0016C6A0 is the function that makes the buffer
(not an _Insert_n), 0x0016CF30-0x0016CFB0 the copy, the
copy_backward forwarder and the uninitialized copy of the vector of 0x254 byte blocks at +0x4E4
(called from 0x0016EB90, 0x0016EEF0 and 0x0016E580, where its _Insert_n and _Xlen are to be
found; 0x0016C620 and 0x0016C650 are its fill and copy_backward), 0x0016CFF0 the slot 8, up to
the slots to 0x00170170 and the constructor 0x0016E7E0. 0x0016EB6B is not an edge of the object: the code after it is the same object (the vector of
blocks helpers 0x0016EB90 and 0x0016EEF0, the list helper 0x0016EEB0, the constructor 0x0016F020
and the slots to 0x00170170). What ends at 0x0016EB6B is the run of STL helpers that this part
writes (0x0016E2C0-0x0016E5DD and the length guards 0x0016E990-0x0016EB6A, for the three
containers of the object: the list of streams, the vector of blocks and the queue). End edge: 0x0016FD10, see CStreamSound.cpp. The last functions of this
object are its slots 3, 5, 10, 14, 21 and 22, the constructor 0x0016F020, the vector helpers
0x0016EB90-0x0016F860 (the insert, resize and push_back that CStreamSound calls too). The Release
0x0016FCE0 behind them is CStreamSound's, which the linker kept for both sound classes, and its
slot 0 0x00170170 is the same for QueryInterface.

The stream list at +0x4C8 and the queue at +0x4F8 are std::list instances; the erase 0x0016E2C0 is
the one body the linker kept for every list (the queue's copy: it stands where that one is emitted). Open here: the frame of 0x0016C6A0, the merge of the seek tails of 0x0016C310, a jump target of 0x0016E130 and the registers of 0x0016CFF0. Not written: the _Insert_n 0x0016EB90 (with an
exception frame), the constructor 0x0016F020 and slot 5 0x0016F390 (their unwind states need
the list at +0x4C8, the vectors at +0x4D4 and +0x4E4 and the queue at +0x4F8 as real members
with destructors, QueueList for the queue), and slots 14, 21 and 22 (0x0016F8F0, 0x0016FBF0,
0x0016F760; 0x0016FBF0 and 0x0016F760 are the counterparts of CStreamSound's 0x001726F0
and 0x00172540).

Conventions. The methods are __stdcall members (the object is the first stack argument), 13 of
them the slots of the vtable (declared in order in the header, so that the object defining the
constructor emits the vtable). Every function of the class that returns an HRESULT has a single
result variable and one return in the original: written that way the early exits, the
shrink-wrapped register pushes and the order of the blocks of 0x0016B720, 0x0016B7B0, 0x0016BAE0
and 0x0016C550 come out as in the original. 0x0016B840 and 0x0016B8A0 leave that variable unset on success (the original
returns the stale argument slot, a non-negative pointer; the callers only test the sign).
*/

#include "fold_SoundBufferPlayback.h"
#include "CSoundBuffer.hpp"
#include "CStreamSound.hpp"

// Address: 0x0016F020
// Status: matching
// The constructor (takes the owner, which it keeps with a reference at +0x04). The members with
// constructors are the list of streams (+0x4C8), the vector of media objects (+0x4D4), the
// vector of blocks (+0x4E4) and the queue (+0x4F8): the unwind states 0..3 of the frame.
// The 3D blocks are set to their defaults field by field after being cleared, as in the
// constructor of CStreamSound (0x001722F0), and the I3DL2 listener defaults are copied from a
// local table.
CSoundBuffer::CSoundBuffer(IUnknown * owner)
 : owner(owner), refCount(1), directSound(NULL), directSoundBuffer(NULL), listener(NULL), buffer3D(NULL),
   volume(0), frequency(0), pausedState(0), format(NULL), startFlags(0), stopFlags(0), queueFlags(0),
   fadeLevel(0), minVolume(-10000), maxVolume(0), fadeStep(0xA6), loopCount(-1), loopStart(0),
   loopEnd(0), loopsPlayed(0), startPosition(0), endPosition(0), reserved_MAYBE(0), stateFlags(0), lastPosition(0),
   queuePosition(0), inner(NULL), bufferData(NULL), bufferBytes(0), options_MAYBE(0) {
	if (this->owner != NULL) {
		this->owner->AddRef();
	}
	memset(&this->creation, 0, sizeof(this->creation));
	memset(&this->bufferDesc, 0, sizeof(this->bufferDesc));
	memset(&this->deferred, 0, sizeof(this->deferred));
	memset(&this->listenerBlock, 0, sizeof(this->listenerBlock));
	this->listenerBlock.size = sizeof(Listener3DBlock);
	this->listenerBlock.orientFront.z = 1.0f;
	this->listenerBlock.orientTop.y = 1.0f;
	this->listenerBlock.distanceFactor = 1.0f;
	this->listenerBlock.rolloffFactor = 1.0f;
	this->listenerBlock.dopplerFactor = 1.0f;
	this->listenerBlock.position.x = 0;
	this->listenerBlock.position.y = 0;
	this->listenerBlock.position.z = 0;
	this->listenerBlock.velocity.x = 0;
	this->listenerBlock.velocity.y = 0;
	this->listenerBlock.velocity.z = 0;
	this->listenerBlock.orientFront.x = 0;
	this->listenerBlock.orientFront.y = 0;
	this->listenerBlock.orientTop.x = 0;
	this->listenerBlock.orientTop.z = 0;
	memset(&this->buffer3DBlock, 0, sizeof(this->buffer3DBlock));
	this->buffer3DBlock.size = sizeof(Buffer3DBlock);
	this->buffer3DBlock.position.x = 0;
	this->buffer3DBlock.position.y = 0;
	this->buffer3DBlock.position.z = 0;
	this->buffer3DBlock.velocity.x = 0;
	this->buffer3DBlock.velocity.y = 0;
	this->buffer3DBlock.velocity.z = 0;
	this->buffer3DBlock.insideConeAngle = 0x168;
	this->buffer3DBlock.outsideConeAngle = 0x168;
	this->buffer3DBlock.coneOrientation.x = 0;
	this->buffer3DBlock.coneOrientation.y = 0;
	this->buffer3DBlock.coneOrientation.z = 1.0f;
	this->buffer3DBlock.maxDistance = 1000000000.0f;
	this->buffer3DBlock.coneOutsideVolume = 0;
	this->buffer3DBlock.minDistance = 1.0f;
	this->buffer3DBlock.mode = 0;
	this->buffer3DBlock.distanceFactor = 1.0f;
	this->buffer3DBlock.rolloffFactor = 1.0f;
	this->buffer3DBlock.dopplerFactor = 1.0f;
	DSI3DL2LISTENER listener = { -1000, -100, 0.0f, 1.49f, 0.83f, -2602, 0.007f, 200, 0.011f, 100.0f, 100.0f, 5000.0f };
	this->i3dl2Listener = listener;
	memset(&this->i3dl2Source, 0, sizeof(this->i3dl2Source));
	this->i3dl2Source.lDirect = 0;
	this->i3dl2Source.lDirectHF = 0;
	this->i3dl2Source.lRoom = 0;
	this->i3dl2Source.lRoomHF = 0;
	this->i3dl2Source.flRoomRolloffFactor = 0;
	this->i3dl2Source.Obstruction.lHFLevel = 0;
	this->i3dl2Source.Obstruction.flLFRatio = 0;
	this->i3dl2Source.Occlusion.lHFLevel = 0;
	this->i3dl2Source.Occlusion.flLFRatio = 0.25f;
	memset(&this->effects, 0, sizeof(EffectBlock));
	DSMIXBINS * bins = &this->effects.mixBins;
	bins->dwMixBinCount = 0;
	bins->lpMixBinVolumePairs = this->mixBinVolumePairs;
	memset(this->mixBinVolumePairs, 0, sizeof(this->mixBinVolumePairs));
	_InterlockedIncrement(&g_libraryObjectCount);
}

// Address: 0x0016E7E0
// Status: matching
// The destructor body (the scalar deleting destructor 0x0016EB70 calls it): the object goes back
// to its empty state (slot 15), then the objects it still holds are released (the buffer of flag
// 0x2000, the source object of flag 0x8000, the DirectSound object, the copy of the format, the
// owner at +0x04), the count of sound objects drops, and the members are destroyed in reverse:
// the queue, the vector of blocks, the vector of media objects and the list of streams.
CSoundBuffer::~CSoundBuffer() {
	this->CSoundBuffer::Reset();
	if ((this->creation.flags & 0x2000) != 0 && this->creation.bufferOrFlags_MAYBE != 0) {
		IDirectSoundBuffer_Release((LPDIRECTSOUNDBUFFER)this->creation.bufferOrFlags_MAYBE);
		this->creation.bufferOrFlags_MAYBE = 0;
	}
	if ((this->creation.flags & 0x8000) != 0 && this->creation.object != NULL) {
		this->creation.object->Release();
		this->creation.object = NULL;
	}
	if (this->directSound != NULL) {
		IDirectSound_Release(this->directSound);
		this->directSound = NULL;
	}
	if (this->format != NULL) {
		HeapFree(GetProcessHeap(), 0, this->format);
		this->format = NULL;
	}
	this->blocks.clear();
	if (this->owner != NULL) {
		this->owner->Release();
		this->owner = NULL;
	}
	_InterlockedDecrement(&g_libraryObjectCount);
}

// Address: 0x0016BAA0
// Status: matching
// Takes a reference on what the object was made with (the IDirectSound for the flag 1,
// else its buffer) and keeps it at +0x14 or +0x18.
HRESULT __stdcall CSoundBuffer::TakeSourceReference() {
	if ((this->bufferDesc.dwFlags & 0x10) != 0) {
		if ((this->bufferDesc.dwFlags & 1) != 0) {
			IDirectSound_AddRef(this->directSound);
			this->listener = this->directSound;
			return S_OK;
		}
		IDirectSoundBuffer_AddRef(this->directSoundBuffer);
		this->buffer3D = this->directSoundBuffer;
	}
	return S_OK;
}

// Address: 0x0016BAE0
// Status: matching
// Slot 6: fills a request (0x48 bytes) from the state of the object; the flags of the request
// select the parts: 2 the volume, 4 the frequency, 0x7F8 the 3D block it points to (+0x44: the
// 0x40 byte one when the object keeps +0x14, the 0x4C byte one when it keeps +0x18, each
// either whole or by the entries flagged), 0x1000-0x1000000 the positions (milliseconds
// unless 0x2000000 asks for bytes), 0x10000 the block at +0x3C by the mask at +0x38, and
// 0x20000 the effect block (+0x40, 0x354 bytes: the effect data are read from the
// DirectSound). Flag 1 is not implemented. A block of the wrong size gives E_INVALIDARG,
// but the rest of the request is still filled.
HRESULT __stdcall CSoundBuffer::FillParams(SoundParameters * params) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (params != NULL && params->size == sizeof(SoundParameters)) {
			hr = S_OK;
			if ((params->flags & 1) != 0) {
				hr = E_NOTIMPL;
			}
			if ((params->flags & 2) != 0) {
				hr = this->GetVolumeFraction(&params->volume);
			}
			if ((params->flags & 4) != 0) {
				hr = this->GetFrequency(&params->frequency);
			}
			DWORD flags = params->flags;
			if ((flags & 0x7F8) != 0) {
				if (this->listener != NULL) {
					Listener3DBlock * block = (Listener3DBlock *)params->block3D;
					if ((flags & 0x1F8) == 0x1F8) {
						*block = this->listenerBlock;
					} else if (block != NULL && block->size == sizeof(Listener3DBlock)) {
						if ((flags & 8) != 0) {
							block->position = this->listenerBlock.position;
						}
						if ((params->flags & 0x10) != 0) {
							block->velocity = this->listenerBlock.velocity;
						}
						if ((params->flags & 0x20) != 0) {
							block->orientFront = this->listenerBlock.orientFront;
							block->orientTop = this->listenerBlock.orientTop;
						}
						if ((params->flags & 0x40) != 0) {
							block->distanceFactor = this->listenerBlock.distanceFactor;
						}
						if ((params->flags & 0x80) != 0) {
							block->rolloffFactor = this->listenerBlock.rolloffFactor;
						}
						if ((params->flags & 0x100) != 0) {
							block->dopplerFactor = this->listenerBlock.dopplerFactor;
						}
					} else {
						hr = E_INVALIDARG;
					}
				} else if (this->buffer3D != NULL) {
					Buffer3DBlock * block = (Buffer3DBlock *)params->block3D;
					if ((flags & 0x7F8) == 0x7F8) {
						*block = this->buffer3DBlock;
					} else if (block != NULL && block->size == sizeof(Buffer3DBlock)) {
						if ((flags & 8) != 0) {
							block->position = this->buffer3DBlock.position;
						}
						if ((params->flags & 0x10) != 0) {
							block->velocity = this->buffer3DBlock.velocity;
						}
						if ((params->flags & 0x20) != 0) {
							block->insideConeAngle = this->buffer3DBlock.insideConeAngle;
							block->outsideConeAngle = this->buffer3DBlock.outsideConeAngle;
						}
						if ((params->flags & 0x40) != 0) {
							block->coneOrientation = this->buffer3DBlock.coneOrientation;
						}
						if ((params->flags & 0x80) != 0) {
							block->coneOutsideVolume = this->buffer3DBlock.coneOutsideVolume;
						}
						if ((params->flags & 0x100) != 0) {
							block->minDistance = this->buffer3DBlock.minDistance;
						}
						if ((params->flags & 0x200) != 0) {
							block->maxDistance = this->buffer3DBlock.maxDistance;
						}
						if ((params->flags & 0x400) != 0) {
							block->mode = this->buffer3DBlock.mode;
						}
						if ((params->flags & 0x40) != 0) {
							block->distanceFactor = this->buffer3DBlock.distanceFactor;
						}
						if ((params->flags & 0x80) != 0) {
							block->rolloffFactor = this->buffer3DBlock.rolloffFactor;
						}
						if ((params->flags & 0x100) != 0) {
							block->dopplerFactor = this->buffer3DBlock.dopplerFactor;
						}
					} else {
						hr = E_INVALIDARG;
					}
				}
			}
			flags = params->flags;
			if ((flags & 0x1000) != 0) {
				params->fadeStep = this->fadeStep;
			}
			if ((flags & 0x2000) != 0) {
				params->loopCount = this->loopCount;
			}
			if ((flags & 0x4000) != 0) {
				if ((flags & 0x2000000) != 0) {
					params->loopStart = this->loopStart;
				} else {
					params->loopStart = (DWORD)((LONGLONG)((ULONGLONG)this->loopStart * 1000) / (LONGLONG)this->format->nAvgBytesPerSec);
				}
			}
			if ((flags & 0x8000) != 0) {
				if ((flags & 0x2000000) != 0) {
					params->loopEnd = this->loopEnd;
				} else {
					params->loopEnd = (DWORD)((LONGLONG)((ULONGLONG)this->loopEnd * 1000) / (LONGLONG)this->format->nAvgBytesPerSec);
				}
			}
			if ((flags & 0x400000) != 0) {
				params->loopsPlayed = this->loopsPlayed;
			}
			if ((flags & 0x1000000) != 0) {
				if ((flags & 0x2000000) != 0) {
					params->startPosition = this->startPosition;
				} else {
					params->startPosition = (DWORD)((LONGLONG)((ULONGLONG)this->startPosition * 1000) / (LONGLONG)this->format->nAvgBytesPerSec);
				}
			}
			if ((flags & 0x800000) != 0) {
				if ((flags & 0x2000000) != 0) {
					params->endPosition = this->endPosition;
				} else {
					params->endPosition = (DWORD)((LONGLONG)((ULONGLONG)this->endPosition * 1000) / (LONGLONG)this->format->nAvgBytesPerSec);
				}
			}
			if ((flags & 0x800) != 0) {
				params->playbackKind_MAYBE = 3;
			}
			if ((flags & 0x10000) != 0 && params->blockKind == 3) {
				DWORD mask;
				void * dest;
				if ((mask = params->blockMask) != 0 && (dest = params->block) != NULL) {
					if ((mask & 0x40000000) != 0) {
						if ((mask & 0x40000FFF) == 0x40000FFF) {
							memcpy(dest, &this->i3dl2Listener, sizeof(this->i3dl2Listener));
						} else {
							DSI3DL2LISTENER * listener = (DSI3DL2LISTENER *)dest;
							mask &= ~0x40000000;
							if ((mask & 0x40000001) != 0) {
								listener->lRoom = this->i3dl2Listener.lRoom;
							}
							if ((mask & 0x40000002) != 0) {
								listener->lRoomHF = this->i3dl2Listener.lRoomHF;
							}
							if ((mask & 0x40000004) != 0) {
								listener->flRoomRolloffFactor = this->i3dl2Listener.flRoomRolloffFactor;
							}
							if ((mask & 0x40000008) != 0) {
								listener->flDecayTime = this->i3dl2Listener.flDecayTime;
							}
							if ((mask & 0x40000010) != 0) {
								listener->flDecayHFRatio = this->i3dl2Listener.flDecayHFRatio;
							}
							if ((mask & 0x40000020) != 0) {
								listener->lReflections = this->i3dl2Listener.lReflections;
							}
							if ((mask & 0x40000040) != 0) {
								listener->flReflectionsDelay = this->i3dl2Listener.flReflectionsDelay;
							}
							if ((mask & 0x40000080) != 0) {
								listener->lReverb = this->i3dl2Listener.lReverb;
							}
							if ((mask & 0x40000100) != 0) {
								listener->flReverbDelay = this->i3dl2Listener.flReverbDelay;
							}
							if ((mask & 0x40000200) != 0) {
								listener->flDiffusion = this->i3dl2Listener.flDiffusion;
							}
							if ((mask & 0x40000400) != 0) {
								listener->flDensity = this->i3dl2Listener.flDensity;
							}
							if ((mask & 0x40000800) != 0) {
								listener->flHFReference = this->i3dl2Listener.flHFReference;
							}
						}
					} else if ((mask & 0x1FF) == 0x1FF) {
						memcpy(dest, &this->i3dl2Source, sizeof(this->i3dl2Source));
					} else {
						DSI3DL2BUFFER * source = (DSI3DL2BUFFER *)dest;
						if ((mask & 1) != 0) {
							source->lDirect = this->i3dl2Source.lDirect;
						}
						if ((params->blockMask & 2) != 0) {
							source->lDirectHF = this->i3dl2Source.lDirectHF;
						}
						if ((params->blockMask & 4) != 0) {
							source->lRoom = this->i3dl2Source.lRoom;
						}
						if ((params->blockMask & 8) != 0) {
							source->lRoomHF = this->i3dl2Source.lRoomHF;
						}
						if ((params->blockMask & 0x10) != 0) {
							source->flRoomRolloffFactor = this->i3dl2Source.flRoomRolloffFactor;
						}
						mask = params->blockMask;
						if ((mask & 0x60) != 0) {
							source->Obstruction = this->i3dl2Source.Obstruction;
						} else if ((mask & 0x20) != 0) {
							source->Obstruction.lHFLevel = this->i3dl2Source.Obstruction.lHFLevel;
						} else if ((mask & 0x40) != 0) {
							source->Obstruction.flLFRatio = this->i3dl2Source.Obstruction.flLFRatio;
						}
						mask = params->blockMask;
						if ((mask & 0x180) != 0) {
							source->Occlusion = this->i3dl2Source.Occlusion;
						} else if ((mask & 0x80) != 0) {
							source->Occlusion.lHFLevel = this->i3dl2Source.Occlusion.lHFLevel;
						} else if ((mask & 0x100) != 0) {
							source->Occlusion.flLFRatio = this->i3dl2Source.Occlusion.flLFRatio;
						}
					}
				}
			}
			if ((params->flags & 0x20000) != 0) {
				EffectBlock * effects = params->effects;
				if (effects != NULL && effects->size == sizeof(EffectBlock)) {
					effects->mixBins.dwMixBinCount = this->effects.mixBins.dwMixBinCount;
					effects->mixBins.lpMixBinVolumePairs = this->effects.mixBins.lpMixBinVolumePairs;
					if ((effects->flags & 0x80000000) != 0) {
						effects->flags = this->effects.flags;
					}
					if ((effects->flags & 1) != 0) {
						DWORD * data = this->effects.effectParams1_MAYBE;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x20, data, 8);
						effects->effectParams1_MAYBE[0] = data[0];
						effects->effectParams1_MAYBE[1] = data[1];
					}
					if ((effects->flags & 2) != 0) {
						DWORD * data = this->effects.effectParams2_MAYBE;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x28, data, 8);
						effects->effectParams2_MAYBE[0] = data[0];
						effects->effectParams2_MAYBE[1] = data[1];
					}
					if ((effects->flags & 4) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x1C, this->effects.effectParams4_MAYBE, 0x2C);
						memcpy(effects->effectParams4_MAYBE, this->effects.effectParams4_MAYBE, sizeof(this->effects.effectParams4_MAYBE));
					}
					if ((effects->flags & 8) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x1C, &this->effects.effectParams8_MAYBE, 4);
						effects->effectParams8_MAYBE = this->effects.effectParams8_MAYBE;
					}
					if ((effects->flags & 0x10) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x24, &this->effects.effectParams10_MAYBE, 4);
						effects->effectParams10_MAYBE = this->effects.effectParams10_MAYBE;
					}
					if ((effects->flags & 0x20) != 0) {
						DWORD * data = this->effects.effectParams20_MAYBE;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x20, data, 8);
						effects->effectParams20_MAYBE[0] = data[0];
						effects->effectParams20_MAYBE[1] = data[1];
					}
					if ((effects->flags & 0x40) != 0) {
						DWORD * data = this->effects.effectParams40_MAYBE;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x28, data, 8);
						effects->effectParams40_MAYBE[0] = data[0];
						effects->effectParams40_MAYBE[1] = data[1];
					}
					if ((effects->flags & 0x80) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x48, this->effects.effectParams80_MAYBE, 0x78);
						memcpy(effects->effectParams80_MAYBE, this->effects.effectParams80_MAYBE, sizeof(this->effects.effectParams80_MAYBE));
					}
					if ((effects->flags & 0x100) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0xA8, this->effects.effectParams100_MAYBE, 0x178);
						memcpy(effects->effectParams100_MAYBE, this->effects.effectParams100_MAYBE, sizeof(this->effects.effectParams100_MAYBE));
					}
					if ((effects->flags & 0x200) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x1C, &this->effects.effectVector_MAYBE, 0xC);
						effects->effectVector_MAYBE = this->effects.effectVector_MAYBE;
					}
					if ((effects->flags & 0x8000) != 0) {
						memcpy(effects->lfoDesc, this->effects.lfoDesc, sizeof(this->effects.lfoDesc));
					}
					if ((effects->flags & 0x10000) != 0) {
						memcpy(effects->envelopeDesc, this->effects.envelopeDesc, sizeof(this->effects.envelopeDesc));
					}
					if ((effects->flags & 0x20000) != 0) {
						memcpy(effects->filterDesc, this->effects.filterDesc, sizeof(this->effects.filterDesc));
					}
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// The tail of slot 12 (0x0016C310): rounds the target down to a block of the format (at least
// 0x40 bytes), keeps it before the end and moves the play position there. The object keeps an
// out-of-line copy of it, which the fold counts: the same code written out in the three arms
// matches SetPosition but moves the fold's keepers.
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes)
static __forceinline HRESULT SeekTo(CSoundBuffer * sound, DWORD offset) {
	UINT align = (sound->format->nBlockAlign > 0x40) ? sound->format->nBlockAlign : 0x40;
	DWORD target = offset / align * align;
	if (target >= sound->endPosition) {
		target = sound->endPosition - align;
	}
	sound->lastPosition = target;
	return sound->directSoundBuffer->SetCurrentPosition(target);
}

// Address: 0x0016C310
// Status: matching
// Slot 12: moves the play position. origin 0: from the start of the data, 1: from the
// current position (0 ms: back to the position set last), 2: from the end. The target is
// rounded down to a block of the format (at least 0x40 bytes) and kept before the end.
HRESULT __stdcall CSoundBuffer::SetPosition(int ms, int origin) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		int bytes = (int)((LONGLONG)this->format->nAvgBytesPerSec * ms / 1000);
		if (this->inner != NULL) {
			this->inner->ClearLastPosition();
		}
		this->loopsPlayed = 0;
		if (origin == 0) {
			hr = SeekTo(this, this->startPosition + bytes);
		} else if (origin == 1) {
			if (ms != 0) {
				DWORD position;
				hr = this->directSoundBuffer->GetCurrentPosition(&position, NULL);
				if (hr >= 0) {
					hr = SeekTo(this, position - this->startPosition + bytes);
				}
			} else {
				hr = this->directSoundBuffer->SetCurrentPosition(this->lastPosition);
			}
		} else if (origin == 2) {
			hr = SeekTo(this, this->endPosition + bytes);
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016C440
// Status: matching
// Slot 20: the play position relative to the start of the data, in bytes (flag 1) or
// milliseconds.
HRESULT __stdcall CSoundBuffer::GetPosition(LONGLONG * position, BYTE flags) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (position != NULL) {
			*position = 0;
			DWORD playCursor;
			LPDIRECTSOUNDBUFFER buffer = this->directSoundBuffer;
			hr = IDirectSoundBuffer_GetCurrentPosition(buffer, &playCursor, NULL);
			if (hr >= 0) {
				if ((flags & 1) != 0) {
					*position = playCursor - this->startPosition;
				} else {
					*position = (LONGLONG)((ULONGLONG)(playCursor - this->startPosition) * 1000) / (LONGLONG)this->format->nAvgBytesPerSec;
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016C4F0
// Status: matching
// Sets the volume from a fraction (1/10000) of the range [minVolume, maxVolume].
HRESULT __stdcall CSoundBuffer::SetVolumeFraction(int fraction) {
	if (this->directSoundBuffer != NULL) {
		return IDirectSoundBuffer_SetVolume(this->directSoundBuffer, this->volume = this->minVolume + (this->maxVolume - this->minVolume) * fraction / 10000);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016C550
// Status: matching
HRESULT __stdcall CSoundBuffer::SetFrequency(DWORD frequency) {
	HRESULT hr;
	LPDIRECTSOUNDBUFFER buffer = this->directSoundBuffer;
	if (buffer != NULL) {
		this->frequency = frequency;
		hr = IDirectSoundBuffer_SetFrequency(buffer, frequency);
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016C580
// Status: matching
// Slot 13: sets the range of the volume and applies the fraction the volume had.
HRESULT __stdcall CSoundBuffer::SetVolumeRange(int minVolume, int maxVolume) {
	if (this->directSoundBuffer != NULL) {
		int fraction;
		HRESULT hr = GetVolumeFraction(&fraction);
		if (hr < 0) {
			return hr;
		}
		this->minVolume = minVolume;
		this->maxVolume = maxVolume;
		return SetVolumeFraction(fraction);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016C5D0
// Status: matching
// Slot 25: selects a block of the vector (counted from 1; the index kept is one less).
HRESULT __stdcall CSoundBuffer::SetCurrentBlock(UINT index) {
	if (index < this->blocks.size()) {
		this->queuePosition = index - 1;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x0016C620
// Status: matching
// Symbol: ?fill@std@@YAXV?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@1@0ABUSoundBlock@@@Z

// Address: 0x0016C650
// Status: matching
// Symbol: ?_Copy_backward_opt@std@@YA?AV?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@1@V21@00U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016C6A0
// Status: matching
// Stream slot 7 returns a 64-bit length (forwarded at 0x1773E0 to the
// two-word store in the file object's 0x178E00).
// This caller compares only its low DWORD with the request's 32-bit end offset;
// the unused high DWORD accounts for the apparent gap in the original frame.
// The creation calls go through an inline IDirectSound::CreateSoundBuffer
// (the face in dsound.h; direct C calls swap eax/ecx around them), the
// 0x7EC loop leaves the result unset before its first iteration (an original defect: with no
// blocks it is never set; VC7 then reads it from the slot of the total, which holds 0), the data pointer is read back from +0x964 after the
// HeapAlloc stores, and the loop start is read back once into a local for SetLoopRegion.
// The start and end are stored by if/else (the original rereads them for +0x26C
// and +0x270; that gave the zero register) and the source object is read once into a local
// (hoists its load above the test).
// Makes the IDirectSoundBuffer of the object from what it was made with (the flags at +0x290):
// 0x2000 shares the buffer at +0x298, 0x8000 copies the buffer of the object at +0x29C (0x40000000
// shares its data, else the data are copied through Lock), 0x7EC reads the blocks of the vector
// (a stream each) into one memory buffer, and the rest makes an empty buffer from the
// description (0x2 the DirectSound flags, 0x400 the size, 0x800 the format). The buffer is
// released again when a step after its creation fails.
extern const bool g_soundReadsSamples;   // platform/platform.h
HRESULT __stdcall CSoundBuffer::CreateBuffer() {
	HRESULT hr;
	if ((this->creation.flags & 0x2000) != 0) {
		((IDirectSoundBuffer *)this->creation.bufferOrFlags_MAYBE)->AddRef();
		this->directSoundBuffer = (LPDIRECTSOUNDBUFFER)this->creation.bufferOrFlags_MAYBE;
		hr = S_OK;
	} else if ((this->creation.flags & 0x8000) != 0) {
		WAVEFORMATEX * format;
		hr = this->creation.object->GetFormat(&format);
		if (hr >= 0) {
			CSoundBuffer * source = this->creation.object;
			if ((this->creation.flags & 0x40000000) != 0) {
				this->bufferData = source->bufferData;
				this->bufferBytes = source->bufferBytes;
				memset(&this->bufferDesc, 0, sizeof(DSBUFFERDESC));
				this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);
				this->bufferDesc.dwBufferBytes = 0;
				this->bufferDesc.lpwfxFormat = format;
				if ((this->creation.flags & 2) != 0) {
					this->bufferDesc.dwFlags = this->creation.bufferOrFlags_MAYBE;
				}
				if ((this->options_MAYBE & 0x10000) != 0 && (this->bufferDesc.dwFlags & 0x10) == 0) {
					this->descMixBins.dwMixBinCount = 2;
					this->descMixBins.lpMixBinVolumePairs = g_mixBinVolumePairs;
					this->bufferDesc.lpMixBins = &this->descMixBins;
				}
				hr = this->directSound->CreateSoundBuffer(&this->bufferDesc, &this->directSoundBuffer, NULL);
				if (hr >= 0) {
					this->SetFormat(format);
					hr = this->directSoundBuffer->SetBufferData(this->bufferData, this->bufferBytes);
					if (hr >= 0) {
						if ((this->creation.flags & 0x10000) != 0) {
							this->startPosition = this->creation.startOrSize_MAYBE;
						} else {
							this->startPosition = 0;
						}
						if ((this->creation.flags & 0x20000) != 0) {
							this->endPosition = this->creation.endPosition;
						} else {
							this->endPosition = this->bufferBytes;
						}
						this->loopStart = this->startPosition;
						this->loopEnd = this->endPosition;
						NotifyDescription info;
						memset(&info, 0, sizeof(info));
						info.size = sizeof(info);
						this->creation.object->GetNotifyDescription(&info);
						this->inner->SetDescription(&info);
						hr = this->directSoundBuffer->SetCurrentPosition(this->startPosition);
					}
					if (hr < 0 && this->directSoundBuffer != NULL) {
						this->directSoundBuffer->Release();
						this->directSoundBuffer = NULL;
					}
				}
			} else {
				LPDIRECTSOUNDBUFFER sourceBuffer = this->creation.object->directSoundBuffer;
				void * sourceData;
				DWORD sourceBytes;
				hr = sourceBuffer->Lock(0, 0, &sourceData, &sourceBytes, NULL, NULL, 2);
				if (hr >= 0) {
					memset(&this->bufferDesc, 0, sizeof(DSBUFFERDESC));
					this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);
					this->bufferDesc.dwBufferBytes = sourceBytes;
					this->bufferDesc.lpwfxFormat = format;
					if ((this->creation.flags & 2) != 0) {
						this->bufferDesc.dwFlags = this->creation.bufferOrFlags_MAYBE;
					}
					if ((this->options_MAYBE & 0x10000) != 0 && (this->bufferDesc.dwFlags & 0x10) == 0) {
						this->descMixBins.dwMixBinCount = 2;
						this->descMixBins.lpMixBinVolumePairs = g_mixBinVolumePairs;
						this->bufferDesc.lpMixBins = &this->descMixBins;
					}
					if (this->directSound->CreateSoundBuffer(&this->bufferDesc, &this->directSoundBuffer, NULL) >= 0) {
						this->SetFormat(format);
						void * destData;
						DWORD destBytes;
						HRESULT result = this->directSoundBuffer->Lock(0, 0, &destData, &destBytes, NULL, NULL, 2);
						if (result >= 0) {
							DWORD bytes = sourceBytes < destBytes ? sourceBytes : destBytes;
							memcpy(destData, sourceData, bytes);
							result = this->directSoundBuffer->Unlock(destData, destBytes, NULL, 0);
							if (result >= 0) {
								if ((this->creation.flags & 0x10000) != 0) {
									this->startPosition = this->creation.startOrSize_MAYBE;
								} else {
									this->startPosition = 0;
								}
								if ((this->creation.flags & 0x20000) != 0) {
									this->endPosition = this->creation.endPosition;
								} else {
									this->endPosition = sourceBytes;
								}
								this->loopStart = this->startPosition;
								this->loopEnd = this->endPosition;
								NotifyDescription info;
								memset(&info, 0, sizeof(info));
								info.size = sizeof(info);
								this->creation.object->GetNotifyDescription(&info);
								this->inner->SetDescription(&info);
								result = this->directSoundBuffer->SetCurrentPosition(this->startPosition);
							}
						}
						if (result < 0 && this->directSoundBuffer != NULL) {
							this->directSoundBuffer->Release();
							this->directSoundBuffer = NULL;
						}
					}
					hr = sourceBuffer->Unlock(sourceData, sourceBytes, NULL, 0);
				}
			}
		}
	} else if ((this->creation.flags & 0x7EC) != 0) {
		UINT total = 0;
		SoundBlockVector::iterator block;
		for (block = this->blocks.begin(); block != this->blocks.end(); ++block) {
			if ((block->flags & 0xC) != 0) {
				hr = OpenWave(0, &block->source, &block->secondName_MAYBE, 0, 4, &block->stream, 0);
			} else if ((block->flags & 0x1E0) != 0) {
				hr = OpenWave(block->source, (void *)block->sourceStart_MAYBE, (void *)block->sourceEnd_MAYBE, block->sourceFlags_MAYBE, 1, &block->stream, 0);
			} else {
				hr = OpenWave(0, NULL, (void *)block->source, block->sourceStart_MAYBE, 2, &block->stream, 0);
			}
			if (hr < 0) {
				break;
			}
			WAVEFORMATEX * blockFormat;
			DWORD start;
			DWORD length;
			hr = block->stream->vtbl->GetFormat(block->stream, &blockFormat, &start, &length);
			if (hr < 0) {
				break;
			}
			block->format = blockFormat;
			block->endPosition = length + total;
			block->loopEnd = length + total;
			block->startPosition = total;
			block->loopStart = total;
			unsigned __int64 size;
			hr = block->stream->vtbl->GetLength(block->stream, &size);
			if (hr < 0) {
				break;
			}
			ExtStreamParams request;
			memset(&request, 0, sizeof(request));
			request.size = sizeof(request);
			request.flags = 0x18;
			if (block->stream->vtbl->GetParams(block->stream, &request) >= 0) {
				if (request.loopStart != 0 || request.loopEnd != (DWORD)size) {
					block->loopStart = request.loopStart - start;
					if (request.loopEnd != (DWORD)size) {
						block->loopEnd = request.loopEnd - start;
					}
				}
			}
			hr = block->stream->vtbl->Seek(block->stream, start, 0);
			if (hr < 0) {
				break;
			}
			total += (block->format->nAvgBytesPerSec / (block->format->nBlockAlign * 30)) * block->format->nBlockAlign + length;
		}
		if (hr >= 0) {
			SoundBlockVector::iterator first = this->blocks.begin();
			this->queuePosition = 0;
			UINT chunk = (first->format->nAvgBytesPerSec / (first->format->nBlockAlign * 30)) * first->format->nBlockAlign;
			this->bufferData = g_soundReadsSamples ? HeapAlloc(GetProcessHeap(), 0, total) : NULL;   // Port: no samples for a silent build
			this->bufferBytes = total;
			BYTE * dest = (BYTE *)this->bufferData;
			for (block = this->blocks.begin(); g_soundReadsSamples && block != this->blocks.end(); ++block) {
				DWORD done;
				block->stream->vtbl->Read(block->stream, dest, block->endPosition - block->startPosition + chunk, &done, 0x12);
				dest += done;
			}
			memset(&this->bufferDesc, 0, sizeof(DSBUFFERDESC));
			this->bufferDesc.dwBufferBytes = 0;
			this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);
			this->bufferDesc.lpwfxFormat = first->format;
			if ((this->creation.flags & 2) != 0) {
				this->bufferDesc.dwFlags = this->creation.bufferOrFlags_MAYBE;
			}
			if ((this->options_MAYBE & 0x10000) != 0 && (this->bufferDesc.dwFlags & 0x10) == 0) {
				this->descMixBins.dwMixBinCount = 2;
				this->descMixBins.lpMixBinVolumePairs = g_mixBinVolumePairs;
				this->bufferDesc.lpMixBins = &this->descMixBins;
			}
			hr = this->directSound->CreateSoundBuffer(&this->bufferDesc, &this->directSoundBuffer, NULL);
			if (hr >= 0) {
				hr = this->SetFormat(this->bufferDesc.lpwfxFormat);
				if (hr >= 0) {
					hr = this->directSoundBuffer->SetBufferData(this->bufferData, this->bufferBytes);
					if (hr >= 0) {
						this->startPosition = first->startPosition;
						this->endPosition = first->endPosition;
						this->loopStart = first->loopStart;
						this->loopEnd = first->loopEnd;
						DWORD loopStart = this->loopStart;
						this->directSoundBuffer->SetLoopRegion(loopStart, this->loopEnd - loopStart);
						hr = this->directSoundBuffer->SetCurrentPosition(this->startPosition);
					}
				}
				if (hr < 0 && this->directSoundBuffer != NULL) {
					this->directSoundBuffer->Release();
					this->directSoundBuffer = NULL;
				}
			}
		}
		for (block = this->blocks.begin(); block != this->blocks.end(); ++block) {
			if (block->stream != NULL) {
				block->stream->vtbl->Release(block->stream);
				block->stream = NULL;
			}
		}
	} else if ((this->creation.flags & 2) != 0 && (this->creation.bufferOrFlags_MAYBE & 1) != 0) {
		hr = S_OK;
		this->bufferDesc.dwFlags = this->creation.bufferOrFlags_MAYBE;
		if ((this->creation.flags & 0x800) != 0) {
			hr = this->SetFormat(this->creation.format);
		}
	} else if ((this->creation.flags & 0xC02) != 0) {
		memset(&this->bufferDesc, 0, sizeof(DSBUFFERDESC));
		this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);
		if ((this->creation.flags & 2) != 0) {
			this->bufferDesc.dwFlags = this->creation.bufferOrFlags_MAYBE;
		}
		if ((this->creation.flags & 0x400) != 0) {
			this->bufferDesc.dwBufferBytes = this->creation.startOrSize_MAYBE;
		}
		if ((this->creation.flags & 0x800) != 0) {
			this->bufferDesc.lpwfxFormat = this->creation.format;
		}
		if ((this->options_MAYBE & 0x10000) != 0 && (this->bufferDesc.dwFlags & 0x10) == 0) {
			this->descMixBins.dwMixBinCount = 2;
			this->descMixBins.lpMixBinVolumePairs = g_mixBinVolumePairs;
			this->bufferDesc.lpMixBins = &this->descMixBins;
		}
		hr = this->directSound->CreateSoundBuffer(&this->bufferDesc, &this->directSoundBuffer, NULL);
		if (hr >= 0) {
			hr = this->SetFormat(this->bufferDesc.lpwfxFormat);
			if (hr >= 0) {
				this->startPosition = 0;
				this->loopStart = 0;
				this->endPosition = this->bufferDesc.dwBufferBytes;
				this->loopEnd = this->bufferDesc.dwBufferBytes;
			} else if (this->directSoundBuffer != NULL) {
				this->directSoundBuffer->Release();
				this->directSoundBuffer = NULL;
			}
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x0016CFF0
// Status: matching
// The erase is written in both arms of the stream loop, the kept stream stepped in the other: written once behind them,
// the unlink of the list loads the next node ahead of the previous one.
// Every member is read where it is used, with no local for the buffer, the flags, the loop flag, the last
// position or the limit (the last position as a local cost six lines); `outside = 1` stands ahead of the position in
// the arm that does not loop; the second GetCurrentPosition and the restart go through the methods of
// IDirectSoundBuffer, the first through the C wrapper; the list loop starts from streams.begin(); the status
// test is a bit test, which gives js for jl; the fade-in sum reads both members, which gives the lea.
// Slot 8: the periodic update. Applies the settings (0x0016B720), then runs the fade kept at
// +0x24C-+0x264 (flag 1 of +0x250 and flag 0x10 of +0x254 fade out, flag 4 of +0x24C fades in
// while the play cursor is inside the range), follows the play cursor (counts the loops at
// +0x274 and stops or restarts the buffer when it leaves the range), then drops the finished
// entries of the list at +0x4C8 and updates the media objects of the vector at +0x4D4.
HRESULT __stdcall CSoundBuffer::UpdatePlayback() {
	HRESULT hr = this->ApplySettings();
	if (hr >= 0 && this->directSoundBuffer != NULL && (this->stateFlags & 1) != 0 && (this->startFlags & 0x80000000) == 0) {
		int volume;
		DWORD position;
		if ((this->stopFlags & 1) != 0) {
			volume = this->fadeLevel - this->fadeStep;
			if (volume > 0) {
				this->fadeLevel = volume;
				hr = this->SetVolumeFraction(volume);
			} else {
				hr = this->StopPlayback(this->stopFlags & ~1);
			}
		} else if ((this->queueFlags & 0x10) != 0) {
			volume = this->fadeLevel - this->fadeStep;
			if (volume > 0) {
				this->fadeLevel = volume;
				hr = this->SetVolumeFraction(volume);
			} else {
				this->StartQueueEntry(this->queueFlags & ~0x10);
				this->startFlags |= 4;
			}
		} else if ((this->startFlags & 4) != 0) {
			IDirectSoundBuffer_GetCurrentPosition(this->directSoundBuffer, &position, NULL);
			if (position >= this->startPosition && position < this->endPosition) {
				if (this->fadeStep + this->fadeLevel >= 10000) {
					this->fadeLevel = 10000;
					this->startFlags &= ~4;
				} else {
					this->fadeLevel = this->fadeStep + this->fadeLevel;
				}
				hr = this->SetVolumeFraction(this->fadeLevel);
			}
		}
		if ((this->stateFlags & 8) == 0) {
			hr = this->directSoundBuffer->GetCurrentPosition(&position, NULL);
			if (hr >= 0) {
				int outside = 0;
				if (this->inner != NULL) {
					this->inner->CheckPoints();
				}
				if ((this->stateFlags & 4) != 0) {
					if (position < this->lastPosition || position >= this->loopEnd || position >= this->endPosition) {
						position = this->loopEnd;
						outside = 1;
					}
				} else if (position < this->lastPosition || position >= this->endPosition) {
					outside = 1;
					position = this->endPosition;
				}
				this->lastPosition = position;
				if (outside != 0) {
					if (this->queue.size() != 0) {
						this->StartQueueEntry(0);
					} else if ((this->stateFlags & 4) != 0) {
						if (this->loopCount == 0xFFFFFFFF || ++this->loopsPlayed < this->loopCount) {
							this->directSoundBuffer->Stop();
							DWORD align = this->format->nBlockAlign;
							hr = this->directSoundBuffer->SetCurrentPosition(this->loopStart / align * align);
							if (hr >= 0) {
								hr = this->directSoundBuffer->Play(0, 0, 1);
							}
							this->lastPosition = this->loopStart;
						} else {
							this->StopPlayback(0);
						}
					} else {
						this->StopPlayback(0);
					}
				}
			}
		}
	}
	if (this->streams.size() != 0) {
		StreamIterator it = this->streams.begin();
		while (it != this->streams.end()) {
			CSoundBuffer * object = *it;
			if (object != NULL) {
				object->UpdatePlayback();
				DWORD status;
				if (object->GetStateFlags(&status) >= 0 && ((status & 0x80000000) != 0 || (status & 1) != 0)) {
					++it;
				} else {
					if (*it != NULL) {
						(*it)->Release();
						*it = NULL;
					}
					it = this->streams.erase(it);
				}
			} else {
				it = this->streams.erase(it);
			}
		}
	}
	for (std::vector<CSoundBuffer *>::iterator it = this->media.begin(); it != this->media.end(); ++it) {
		(*it)->UpdatePlayback();
	}
	return hr;
}

// Address: 0x0016CF30
// Status: matching
// Symbol: ?copy@std@@YAPAUSoundBlock@@V?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@1@0PAU2@@Z

// Address: 0x0016CF70
// Status: matching
// Symbol: ?copy_backward@std@@YA?AV?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@1@V21@00@Z

// Address: 0x0016CFB0
// Status: matching
// Symbol: ?_Uninit_copy@std@@YAPAUSoundBlock@@V?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@1@0PAU2@AAV?$allocator@USoundBlock@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016D300
// Status: matching
// Slot 7: applies a request of 0x48 bytes (SoundParameters). With the sign bit of the flags the
// request is only kept (a copy at +0x34, the I3DL2 entries and the 3D block it carries at
// +0x108/+0x138 and +0x7C/+0xBC); otherwise every part that the flags select is applied: volume
// (0x0016C4F0), frequency (0x0016C550), the 3D block of the listener (+0x14) or of a buffer
// (+0x18), the positions in the buffer (milliseconds unless flag 0x2000000, through the average
// byte rate of the format), the I3DL2 entries of the listener or of the source, and the effect
// block (mix bins, the effect data in DirectSound, LFO, envelope and filter). The streams and
// media objects get the request in their slot +0x1C at the end. The result is the one of the
// last call made.
// The positions in bytes: start (flag 0x1000000) and end (0x800000, 0 means the size of the
// buffer description), the loop start (0x4000) and end (0x8000, 0 meaning the end of the data).
// The cone outside volume, mode and I3DL2 source calls go through the
// IDirectSoundBuffer methods (as in CStreamSound's slot 7, 0x001710E0); with those the rolloff
// and doppler floats come out through the result's stack slot and the buffer loads of the
// distance and mode calls schedule as in the original. The result is set before the flags of the kept copy are
// cleared, and the start position (flag 0x1000000) is an if/else, not a conditional expression.
// Shape: one result variable with a single return gives the push placement; the 3D calls go
// through the SDK's inline wrappers (CSoundBuffer.hpp) whose float parameters are the stack
// temporaries; the I3DL2 listener flags carry the mask bit 0x40000000; the two-DWORD effect
// parameters are memcpy'd (a DWORD * view keeps the DirectSound load after the stores); the
// stream walk uses the list's inline begin() (the first test reloads the head).
HRESULT __stdcall CSoundBuffer::ApplyParams(SoundParameters * params) {
	HRESULT hr;
	if (this->directSound != NULL) {
		if (params != NULL && params->size == sizeof(SoundParameters)) {
			if ((params->flags & 0x80000000) != 0) {
				this->deferred = *params;
				this->deferred.flags &= 0x7FFFFFFF;
				if ((params->flags & 0x10000) != 0) {
					if ((params->blockMask & 0x40000000) != 0) {
						memcpy(&this->i3dl2ListenerCopy, params->block, sizeof(this->i3dl2ListenerCopy));
						this->deferred.block = &this->i3dl2ListenerCopy;
					} else {
						memcpy(&this->i3dl2SourceCopy, params->block, sizeof(this->i3dl2SourceCopy));
						this->deferred.block = &this->i3dl2SourceCopy;
					}
				}
				if ((params->flags & 0x7F8) != 0) {
					if (this->listener != NULL) {
						memcpy(&this->listenerCopy, params->block3D, sizeof(this->listenerCopy));
						this->deferred.block3D = &this->listenerCopy;
					} else if (this->buffer3D != NULL) {
						memcpy(&this->buffer3DCopy, params->block3D, sizeof(this->buffer3DCopy));
						this->deferred.block3D = &this->buffer3DCopy;
					}
				}
				hr = S_OK;
			} else {
				hr = S_OK;
				this->deferred.flags = 0;
				if ((params->flags & 1) != 0) {
					hr = E_NOTIMPL;
				}
				if ((params->flags & 2) != 0) {
					hr = this->SetVolumeFraction(params->volume);
				}
				if ((params->flags & 4) != 0) {
					hr = this->SetFrequency(params->frequency);
				}
				DWORD flags = params->flags;
				if ((flags & 0x7F8) != 0) {
					if (this->listener != NULL) {
						// The 3D block of the listener (0x40 bytes).
						Listener3DBlock * block = (Listener3DBlock *)params->block3D;
						if ((flags & 0x1F8) == 0x1F8) {
							this->listenerBlock = *block;
							hr = IDirectSound_SetAllParameters(this->listener, (LPCDS3DLISTENER)block, 1);
						} else if (block == NULL || block->size != 0x40) {
							hr = E_INVALIDARG;
						} else {
							if ((flags & 8) != 0) {
								this->listenerBlock.position = block->position;
								hr = SetListenerPosition(this->listener, block->position.x, block->position.y, block->position.z, 1);
							}
							if ((params->flags & 0x10) != 0) {
								this->listenerBlock.velocity = block->velocity;
								hr = SetListenerVelocity(this->listener, block->velocity.x, block->velocity.y, block->velocity.z, 1);
							}
							if ((params->flags & 0x20) != 0) {
								this->listenerBlock.orientFront = block->orientFront;
								hr = SetListenerOrientation(this->listener, block->orientFront.x, block->orientFront.y, block->orientFront.z, block->orientTop.x, block->orientTop.y, block->orientTop.z, 1);
							}
							if ((params->flags & 0x40) != 0) {
								this->listenerBlock.distanceFactor = block->distanceFactor;
								hr = SetListenerDistanceFactor(this->listener, block->distanceFactor, 1);
							}
							if ((params->flags & 0x80) != 0) {
								this->listenerBlock.rolloffFactor = block->rolloffFactor;
								hr = SetListenerRolloffFactor(this->listener, block->rolloffFactor, 1);
							}
							if ((params->flags & 0x100) != 0) {
								this->listenerBlock.dopplerFactor = block->dopplerFactor;
								hr = SetListenerDopplerFactor(this->listener, block->dopplerFactor, 1);
							}
						}
					} else if (this->buffer3D != NULL) {
						// The 3D block of a buffer (0x4C bytes).
						Buffer3DBlock * block = (Buffer3DBlock *)params->block3D;
						if ((flags & 0x7F8) == 0x7F8) {
							this->buffer3DBlock = *block;
							hr = IDirectSoundBuffer_SetAllParameters(this->buffer3D, (LPCDS3DBUFFER)block, 1);
						} else if (block == NULL || block->size != sizeof(Buffer3DBlock)) {
							hr = E_INVALIDARG;
						} else {
							if ((flags & 8) != 0) {
								this->buffer3DBlock.position = block->position;
								hr = SetBufferPosition(this->buffer3D, block->position.x, block->position.y, block->position.z, 1);
							}
							if ((params->flags & 0x10) != 0) {
								this->buffer3DBlock.velocity = block->velocity;
								hr = SetBufferVelocity(this->buffer3D, block->velocity.x, block->velocity.y, block->velocity.z, 1);
							}
							if ((params->flags & 0x20) != 0) {
								this->buffer3DBlock.insideConeAngle = block->insideConeAngle;
								this->buffer3DBlock.outsideConeAngle = block->outsideConeAngle;
								hr = SetBufferConeAngles(this->buffer3D, block->insideConeAngle, block->outsideConeAngle, 1);
							}
							if ((params->flags & 0x40) != 0) {
								this->buffer3DBlock.coneOrientation = block->coneOrientation;
								hr = SetBufferConeOrientation(this->buffer3D, block->coneOrientation.x, block->coneOrientation.y, block->coneOrientation.z, 1);
							}
							if ((params->flags & 0x80) != 0) {
								this->buffer3DBlock.coneOutsideVolume = block->coneOutsideVolume;
								hr = this->buffer3D->SetConeOutsideVolume(block->coneOutsideVolume, 1);
							}
							if ((params->flags & 0x100) != 0) {
								this->buffer3DBlock.minDistance = block->minDistance;
								hr = SetBufferMinDistance(this->buffer3D, block->minDistance, 1);
							}
							if ((params->flags & 0x200) != 0) {
								this->buffer3DBlock.maxDistance = block->maxDistance;
								hr = SetBufferMaxDistance(this->buffer3D, block->maxDistance, 1);
							}
							if ((params->flags & 0x400) != 0) {
								this->buffer3DBlock.mode = block->mode;
								hr = this->buffer3D->SetMode(block->mode, 1);
							}
							if ((params->flags & 0x40) != 0) {
								this->buffer3DBlock.distanceFactor = block->distanceFactor;
								hr = SetBufferDistanceFactor(this->buffer3D, block->distanceFactor, 1);
							}
							if ((params->flags & 0x80) != 0) {
								this->buffer3DBlock.rolloffFactor = block->rolloffFactor;
								hr = SetBufferRolloffFactor(this->buffer3D, block->rolloffFactor, 1);
							}
							if ((params->flags & 0x100) != 0) {
								this->buffer3DBlock.dopplerFactor = block->dopplerFactor;
								hr = SetBufferDopplerFactor(this->buffer3D, block->dopplerFactor, 1);
							}
						}
					}
				}
				if ((params->flags & 0x1000) != 0) {
					this->fadeStep = params->fadeStep;
				}
				if ((params->flags & 0x1000000) != 0) {
					if ((params->flags & 0x2000000) != 0) {
						this->startPosition = params->startPosition;
					} else {
						this->startPosition = (DWORD)((LONGLONG)((ULONGLONG)this->format->nAvgBytesPerSec * params->startPosition) / 1000);
					}
				}
				if ((params->flags & 0x800000) != 0) {
					if (params->endPosition != 0) {
						if ((params->flags & 0x2000000) != 0) {
							this->endPosition = params->endPosition;
						} else {
							this->endPosition = (DWORD)((LONGLONG)((ULONGLONG)this->format->nAvgBytesPerSec * params->endPosition) / 1000);
						}
					} else {
						this->endPosition = this->bufferDesc.dwBufferBytes;
					}
				}
				if ((params->flags & 0x400000) != 0) {
					this->loopsPlayed = params->loopsPlayed;
				}
				if ((params->flags & 0x2000) != 0) {
					this->loopCount = params->loopCount;
				}
				if ((params->flags & 0x4000) != 0) {
					if ((params->flags & 0x2000000) != 0) {
						this->loopStart = params->loopStart;
					} else {
						this->loopStart = this->format->nAvgBytesPerSec * params->loopStart / 1000;
					}
				}
				if ((params->flags & 0x8000) != 0) {
					if (params->loopEnd != 0) {
						if ((params->flags & 0x2000000) == 0) {
							this->loopEnd = this->format->nAvgBytesPerSec * params->loopEnd / 1000;
						} else {
							this->loopEnd = params->loopEnd;
						}
					} else {
						this->loopEnd = this->endPosition;
					}
				}
				// The I3DL2 entries (flag 0x10000 with the kind 3 and an entry block): the listener
				// settings (mask bit 0x40000000, at +0x1E8) or the source settings (at +0x218).
				if ((params->flags & 0x10000) != 0 && params->blockKind == 3 && params->blockMask != 0 && params->block != NULL && (this->bufferDesc.dwFlags & 0x10) != 0) {
					this->deferred.blockMask |= params->blockMask;
					DWORD mask = params->blockMask;
					void * src = params->block;
					if ((mask & 0x40000000) != 0) {
						if ((mask & 0x40000FFF) == 0x40000FFF) {
							memcpy(&this->i3dl2Listener, src, sizeof(this->i3dl2Listener));
						} else {
							DSI3DL2LISTENER * listener = (DSI3DL2LISTENER *)src;
							// The listener flags carry the mask bit 0x40000000 themselves.
							mask &= ~0x40000000;
							if ((mask & 0x40000001) != 0) {
								this->i3dl2Listener.lRoom = listener->lRoom;
							}
							if ((mask & 0x40000002) != 0) {
								this->i3dl2Listener.lRoomHF = listener->lRoomHF;
							}
							if ((mask & 0x40000004) != 0) {
								this->i3dl2Listener.flRoomRolloffFactor = listener->flRoomRolloffFactor;
							}
							if ((mask & 0x40000008) != 0) {
								this->i3dl2Listener.flDecayTime = listener->flDecayTime;
							}
							if ((mask & 0x40000010) != 0) {
								this->i3dl2Listener.flDecayHFRatio = listener->flDecayHFRatio;
							}
							if ((mask & 0x40000020) != 0) {
								this->i3dl2Listener.lReflections = listener->lReflections;
							}
							if ((mask & 0x40000040) != 0) {
								this->i3dl2Listener.flReflectionsDelay = listener->flReflectionsDelay;
							}
							if ((mask & 0x40000080) != 0) {
								this->i3dl2Listener.lReverb = listener->lReverb;
							}
							if ((mask & 0x40000100) != 0) {
								this->i3dl2Listener.flReverbDelay = listener->flReverbDelay;
							}
							if ((mask & 0x40000200) != 0) {
								this->i3dl2Listener.flDiffusion = listener->flDiffusion;
							}
							if ((mask & 0x40000400) != 0) {
								this->i3dl2Listener.flDensity = listener->flDensity;
							}
							if ((mask & 0x40000800) != 0) {
								this->i3dl2Listener.flHFReference = listener->flHFReference;
							}
						}
						IDirectSound_SetI3DL2Listener(this->directSound, &this->i3dl2Listener, 1);
					} else {
						if ((mask & 0x1FF) == 0x1FF) {
							memcpy(&this->i3dl2Source, src, sizeof(this->i3dl2Source));
						} else {
							DSI3DL2BUFFER * source = (DSI3DL2BUFFER *)src;
							if ((mask & 1) != 0) {
								this->i3dl2Source.lDirect = source->lDirect;
							}
							if ((params->blockMask & 2) != 0) {
								this->i3dl2Source.lDirectHF = source->lDirectHF;
							}
							if ((params->blockMask & 4) != 0) {
								this->i3dl2Source.lRoom = source->lRoom;
							}
							if ((params->blockMask & 8) != 0) {
								this->i3dl2Source.lRoomHF = source->lRoomHF;
							}
							if ((params->blockMask & 0x10) != 0) {
								this->i3dl2Source.flRoomRolloffFactor = source->flRoomRolloffFactor;
							}
							mask = params->blockMask;
							if ((mask & 0x60) != 0) {
								this->i3dl2Source.Obstruction = source->Obstruction;
							} else if ((mask & 0x20) != 0) {
								this->i3dl2Source.Obstruction.lHFLevel = source->Obstruction.lHFLevel;
							} else if ((mask & 0x40) != 0) {
								this->i3dl2Source.Obstruction.flLFRatio = source->Obstruction.flLFRatio;
							}
							mask = params->blockMask;
							if ((mask & 0x180) != 0) {
								this->i3dl2Source.Occlusion = source->Occlusion;
							} else if ((mask & 0x80) != 0) {
								this->i3dl2Source.Occlusion.lHFLevel = source->Occlusion.lHFLevel;
							} else if ((mask & 0x100) != 0) {
								this->i3dl2Source.Occlusion.flLFRatio = source->Occlusion.flLFRatio;
							}
						}
						hr = this->directSoundBuffer->SetI3DL2Source(&this->i3dl2Source, 1);
					}
				}
				// The effect block (0x354 bytes).
				if ((params->flags & 0x20000) != 0) {
					EffectBlock * fx = params->effects;
					if (fx != NULL && fx->size == sizeof(EffectBlock)) {
						if (this->directSoundBuffer != NULL && fx->mixBins.dwMixBinCount != 0) {
							DSMIXBINS * bins = &this->effects.mixBins;
							bins->dwMixBinCount = fx->mixBins.dwMixBinCount;
							for (UINT n = 0; n < fx->mixBins.dwMixBinCount; n++) {
								((DSMIXBINVOLUMEPAIR *)this->effects.mixBins.lpMixBinVolumePairs)[n] = fx->mixBins.lpMixBinVolumePairs[n];
							}
							IDirectSoundBuffer_SetMixBins(this->directSoundBuffer, bins);
						}
						this->effects.flags |= fx->flags;
						if ((fx->flags & 1) != 0) {
							memcpy(this->effects.effectParams1_MAYBE, &fx->effectParams1_MAYBE[0], sizeof(this->effects.effectParams1_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x20, this->effects.effectParams1_MAYBE, 8, 0);
						}
						if ((fx->flags & 2) != 0) {
							memcpy(this->effects.effectParams2_MAYBE, &fx->effectParams2_MAYBE[0], sizeof(this->effects.effectParams2_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x28, this->effects.effectParams2_MAYBE, 8, 0);
						}
						if ((fx->flags & 4) != 0) {
							memcpy(this->effects.effectParams4_MAYBE, fx->effectParams4_MAYBE, sizeof(this->effects.effectParams4_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x1C, this->effects.effectParams4_MAYBE, 0x2C, 0);
						}
						if ((fx->flags & 8) != 0) {
							this->effects.effectParams8_MAYBE = fx->effectParams8_MAYBE;
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x1C, &this->effects.effectParams8_MAYBE, 4, 0);
						}
						if ((fx->flags & 0x10) != 0) {
							this->effects.effectParams10_MAYBE = fx->effectParams10_MAYBE;
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x24, &this->effects.effectParams10_MAYBE, 4, 0);
						}
						if ((fx->flags & 0x20) != 0) {
							memcpy(this->effects.effectParams20_MAYBE, &fx->effectParams20_MAYBE[0], sizeof(this->effects.effectParams20_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x20, this->effects.effectParams20_MAYBE, 8, 0);
						}
						if ((fx->flags & 0x40) != 0) {
							memcpy(this->effects.effectParams40_MAYBE, &fx->effectParams40_MAYBE[0], sizeof(this->effects.effectParams40_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x28, this->effects.effectParams40_MAYBE, 8, 0);
						}
						if ((fx->flags & 0x80) != 0) {
							memcpy(this->effects.effectParams80_MAYBE, fx->effectParams80_MAYBE, sizeof(this->effects.effectParams80_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x48, this->effects.effectParams80_MAYBE, 0x78, 0);
						}
						if ((fx->flags & 0x100) != 0) {
							memcpy(this->effects.effectParams100_MAYBE, fx->effectParams100_MAYBE, sizeof(this->effects.effectParams100_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0xA8, this->effects.effectParams100_MAYBE, 0x178, 0);
						}
						if ((fx->flags & 0x200) != 0) {
							this->effects.effectVector_MAYBE = fx->effectVector_MAYBE;
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x1C, &this->effects.effectVector_MAYBE, 0xC, 0);
						}
						if ((fx->flags & 0x400) != 0) {
							memcpy(this->effects.effectParams400_MAYBE, fx->effectParams400_MAYBE, sizeof(this->effects.effectParams400_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x1C, this->effects.effectParams400_MAYBE, 0x14, 0);
						}
						if ((fx->flags & 0x800) != 0) {
							memcpy(this->effects.effectParams800_MAYBE, fx->effectParams800_MAYBE, sizeof(this->effects.effectParams800_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x24, this->effects.effectParams800_MAYBE, 0x14, 0);
						}
						if ((fx->flags & 0x1000) != 0) {
							memcpy(this->effects.effectParams1000_MAYBE, fx->effectParams1000_MAYBE, sizeof(this->effects.effectParams1000_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x30, this->effects.effectParams1000_MAYBE, 0x34, 0);
						}
						if ((fx->flags & 0x2000) != 0) {
							memcpy(this->effects.effectParams2000_MAYBE, fx->effectParams2000_MAYBE, sizeof(this->effects.effectParams2000_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x38, this->effects.effectParams2000_MAYBE, 0x24, 0);
						}
						if ((fx->flags & 0x4000) != 0) {
							memcpy(this->effects.effectParams4000_MAYBE, fx->effectParams4000_MAYBE, sizeof(this->effects.effectParams4000_MAYBE));
							IDirectSound_SetEffectData(this->directSound, fx->effectIndex, 0x1C, this->effects.effectParams4000_MAYBE, 0x18, 0);
						}
						if ((fx->flags & 0x8000) != 0) {
							memcpy(this->effects.lfoDesc, fx->lfoDesc, sizeof(this->effects.lfoDesc));
							IDirectSoundBuffer_SetLFO(this->directSoundBuffer, (LPCDSLFODESC)this->effects.lfoDesc);
						}
						if ((fx->flags & 0x10000) != 0) {
							memcpy(this->effects.envelopeDesc, fx->envelopeDesc, sizeof(this->effects.envelopeDesc));
							IDirectSoundBuffer_SetEG(this->directSoundBuffer, (LPCDSENVELOPEDESC)this->effects.envelopeDesc);
						}
						if ((fx->flags & 0x20000) != 0) {
							memcpy(this->effects.filterDesc, fx->filterDesc, sizeof(this->effects.filterDesc));
							IDirectSoundBuffer_SetFilter(this->directSoundBuffer, (LPCDSFILTERDESC)this->effects.filterDesc);
						}
					}
				}
			}
			// The streams and the media objects take the request too.
			for (StreamIterator it = this->streams.begin(); it != this->streams.end(); ++it) {
				if (*it != NULL) {
					(*it)->ApplyParams(params);
				}
			}
			for (std::vector<CSoundBuffer *>::iterator it = this->media.begin(); it != this->media.end(); ++it) {
				if (*it != NULL) {
					(*it)->ApplyParams(params);
				}
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016E040
// Status: matching
// Slot 19: pauses (a = 0) or resumes (a != 0) the sources. The state word at +0x244 keeps the
// flags that the buffer had when it was paused (1 playing, 4 looping); the stream objects of
// the list and of the vector of media objects get the argument in their slot 19 (+0x4C).
HRESULT __stdcall CSoundBuffer::SetPaused(DWORD a) {
	if (this->directSoundBuffer != NULL) {
		DWORD status;
		this->GetStateFlags(&status);
		if (a != 0) {
			if ((this->pausedState & 1) == 0 && (status & 1) != 0) {
				this->StopPlayback(2);
				this->pausedState = status;
			}
		} else if ((this->pausedState & 1) != 0) {
			if ((this->pausedState & 4) != 0) {
				this->StartPlaying(2);
			} else {
				this->StartPlaying(0);
			}
			this->pausedState = 0;
		}
		for (StreamIterator it = this->streams.begin(); it != this->streams.end(); ++it) {
			if (*it != NULL) {
				(*it)->SetPaused(a);
			}
		}
		for (std::vector<CSoundBuffer *>::iterator mo = this->media.begin(); mo != this->media.end(); ++mo) {
			if (*mo != NULL) {
				(*mo)->SetPaused(a);
			}
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016E130
// Status: matching
// The run end is tested as `(flags & 0x80) != 0` (the `(char)flags < 0` test kept a zero
// register). The search leaves `entry` NULL when the position is not in the queue and one NULL
// test after it fails: VC7 threads the loop's exits to that failure and duplicates it, as the
// original's two copies (a failure written in the loop and again after it sends the empty-list
// test to the wrong copy).
// The queue loop takes its first node through the list view, so the end is read again at the
// first comparison as in the original (see 0x0016E040).
// Slot 23: the queue of sources. Flag 0x100 forgets the position in it (+0x4F4 = -1); flags
// 0x80000020 only store the word at +0x254. Otherwise the entry at the position (or a zero
// one for none) is started: from the saved position of the buffer when the object has flag 1
// and the argument 0x10, from the start of its block otherwise. The position then moves on
// (to the last restart point, 0x40, seen when the entry ends a run).
HRESULT __stdcall CSoundBuffer::StartQueueEntry(DWORD a) {
	if (this->directSoundBuffer != NULL) {
		if ((a & 0x100) != 0) {
			this->queuePosition = -1;
		}
		if ((a & 0x80000020) != 0) {
			this->queueFlags = a;
			return S_OK;
		}
		QueueEntry none;
		none.index = 0;
		none.flags = 0;
		int restart = -1;
		QueueEntry * entry = NULL;
		if (this->queuePosition == -1) {
			entry = &none;
		} else {
			int n = 0;
			for (QueueList::iterator it = this->queue.begin(); it != this->queue.end(); ++it, n++) {
				if ((it->flags & 0x40) != 0) {
					restart = n;
				}
				if (n == this->queuePosition) {
					entry = &*it;
					break;
				}
			}
		}
		if (entry == NULL) {
			HRESULT hr = this->StopPlayback(0);
			this->queueFlags = 0;
			return hr;
		}
		HRESULT hr;
		if ((this->stateFlags & 1) != 0 && (a & 0x10) != 0) {
			this->queueFlags = a;
			hr = this->GetVolumeFraction(&this->fadeLevel);
		} else {
			this->queueFlags = 0;
			SoundBlock * block = &this->blocks[entry->index];
			this->loopsPlayed = 0;
			this->startPosition = block->startPosition;
			this->endPosition = block->endPosition;
			this->loopStart = block->loopStart;
			this->loopEnd = block->loopEnd;
			this->lastPosition = this->startPosition;
			hr = this->directSoundBuffer->SetCurrentPosition(this->startPosition);
		}
		if ((entry->flags & 0x80) != 0) {
			this->queuePosition = restart;
		} else {
			this->queuePosition++;
		}
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016E2C0
// Status: matching
// Symbol: ?erase@?$list@UQueueEntry@@V?$allocator@UQueueEntry@@@std@@@std@@QAE?AViterator@12@V312@0@Z

// Address: 0x0016E310
// Status: matching
// Symbol: ?_Buynode@?$list@UQueueEntry@@V?$allocator@UQueueEntry@@@std@@@std@@IAEPAU_Node@?$_List_nod@UQueueEntry@@V?$allocator@UQueueEntry@@@std@@@2@XZ

// Address: 0x0016E330
// Status: matching
// Symbol: ?_Buynode@?$list@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IAEPAU_Node@?$_List_nod@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@2@PAU342@0ABQAUCSoundBuffer@@@Z

// Address: 0x0016E360
// Status: matching
// Symbol: ?_Buynode@?$list@UQueueEntry@@V?$allocator@UQueueEntry@@@std@@@std@@IAEPAU_Node@?$_List_nod@UQueueEntry@@V?$allocator@UQueueEntry@@@std@@@2@PAU342@0ABUQueueEntry@@@Z

// Address: 0x0016E5B0
// Status: matching
// Symbol: ?_Ufill@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@IAEPAUSoundBlock@@PAU3@IABU3@@Z

// Address: 0x0016E390
// Status: matching
// Symbol: ?_Uninit_fill_n@std@@YAXPAUSoundBlock@@IABU2@AAV?$allocator@USoundBlock@@@1@U_Nonscalar_ptr_iterator_tag@1@@Z

// Address: 0x0016E3C0
// Status: matching
// Quality: stand-in (slot 9 is expanded through a made-up inline copy of it)
// The stop path tests bit 1 of the argument again (a test of hr there keeps the masked value in
// a register across the loops) and the result of Stop with the success arm first. The bit 0
// path expands slot 9 0x0016B840 inline (GetVolumeFractionInline; it is not called).
// Slot 11: stop (bit 0) or pause (bit 1) of the sources, or just the stored word (sign bit).
// The streams get the argument without bit 1 in their slot 11; with bit 0 the volume is
// kept as a level of 10000, otherwise the buffer is stopped and bit 1 also drops the streams.
// The bit 0 path returns what the inline copy of 0x0016B840 leaves in its result variable,
// which is never set on success (the original defect): VC7 gives it the slot of hr, so the
// function returns the masked bit 1 (0 or 2).
HRESULT __stdcall CSoundBuffer::StopPlayback(DWORD a) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if ((a & 0x80000000) != 0) {
			this->stopFlags = a;
			hr = S_OK;
		} else {
			hr = a & 2;
			if (hr != 0) {
				for (StreamIterator it = this->streams.begin(); it != this->streams.end(); ++it) {
					(*it)->StopPlayback(a & ~2);
				}
				for (std::vector<CSoundBuffer *>::iterator mo = this->media.begin(); mo != this->media.end(); ++mo) {
					(*mo)->StopPlayback(a & ~2);
				}
			}
			if ((a & 1) != 0) {
				this->startFlags &= ~4;
				this->stopFlags = a;
				hr = this->GetVolumeFractionInline(&this->fadeLevel);
			} else {
				if ((a & 2) != 0) {
					for (StreamIterator it = this->streams.begin(); it != this->streams.end(); ++it) {
						if (*it != NULL) {
							(*it)->Release();
							*it = NULL;
						}
					}
					this->streams.clear();
				}
				this->stopFlags = 0;
				hr = IDirectSoundBuffer_Stop(this->directSoundBuffer);
				if (hr >= 0) {
					this->stateFlags &= ~1;
				} else {
					this->stopFlags = 0x80000000;
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016E580
// Status: matching
// Symbol: ?_Ucopy@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@IAEPAUSoundBlock@@V?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@2@0PAU3@@Z

// Address: 0x0016E990
// Status: matching
// Symbol: ?_Incsize@?$list@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@IAEXI@Z

// Address: 0x0016EA40
// Status: matching
// Symbol: ?_Xlen@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@IBEXXZ

// Address: 0x0016EAC0
// Status: matching
// Symbol: ?_Incsize@?$list@UQueueEntry@@V?$allocator@UQueueEntry@@@std@@@std@@IAEXI@Z

// Address: 0x0016E5E0
// Status: matching
// The loop over the streams is written as in 0x0016E040 (the end read again from memory).
// Slot 15: puts the object back to its empty state. The deferred settings are committed, the
// streams, the media objects, the inner object and the DirectSound objects are released, the
// parameter blocks cleared (the volume range goes back to -10000..0), the queue emptied and
// the data of the buffer freed unless it belongs to someone else (flag 0x40000000).
HRESULT __stdcall CSoundBuffer::Reset() {
	if (this->directSound != NULL) {
		IDirectSound_CommitDeferredSettings(this->directSound);
		for (StreamIterator it = this->streams.begin(); it != this->streams.end(); ++it) {
			if (*it != NULL) {
				(*it)->Release();
				*it = NULL;
			}
		}
		this->streams.clear();
		for (std::vector<CSoundBuffer *>::iterator mo = this->media.begin(); mo != this->media.end(); ++mo) {
			if (*mo != NULL) {
				(*mo)->Release();
				*mo = NULL;
			}
		}
		this->media.clear();
		if (this->directSoundBuffer != NULL) {
			IDirectSoundBuffer_Stop(this->directSoundBuffer);
		}
		if (this->inner != NULL) {
			this->inner->Release();
			this->inner = NULL;
		}
		if (this->buffer3D != NULL) {
			IDirectSoundBuffer_Release(this->buffer3D);
			this->buffer3D = NULL;
		}
		if (this->listener != NULL) {
			IDirectSound_Release(this->listener);
			this->listener = NULL;
		}
		if (this->directSoundBuffer != NULL) {
			IDirectSoundBuffer_Release(this->directSoundBuffer);
			this->directSoundBuffer = NULL;
		}
		memset(&this->deferred, 0, sizeof(this->deferred));
		memset(&this->bufferDesc, 0, sizeof(DSBUFFERDESC));
		this->startFlags = 0;
		this->stopFlags = 0;
		this->queueFlags = 0;
		this->fadeLevel = 0;
		this->minVolume = -10000;
		this->maxVolume = 0;
		this->fadeStep = 0xA6;
		this->loopCount = 0xFFFFFFFF;
		this->loopsPlayed = 0;
		this->loopStart = 0;
		this->loopEnd = 0;
		this->reserved_MAYBE = 0;
		this->stateFlags = 0;
		this->endPosition = 0;
		this->lastPosition = 0;
		this->queue.clear();
		this->queuePosition = 0;
		if ((this->creation.flags & 0x40000000) == 0) {
			if (this->bufferData != NULL) {
				HeapFree(GetProcessHeap(), 0, this->bufferData);
				this->bufferData = NULL;
			}
		} else {
			this->bufferData = NULL;
		}
		this->bufferBytes = 0;
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016EB70
// Status: matching
// CSoundBuffer::`scalar_deleting_destructor' (slot 29), generated with the vtable by the
// constructor 0x0016F020.

// Address: 0x0016EB90
// Status: matching
// Symbol: ?_Insert_n@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@IAEXV?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@2@IABUSoundBlock@@@Z

// Address: 0x0016EEB0
// Status: matching
// Symbol: ?push_back@?$list@PAUCSoundBuffer@@V?$allocator@PAUCSoundBuffer@@@std@@@std@@QAEXABQAUCSoundBuffer@@@Z

// Address: 0x0016EEF0
// Status: matching
// Symbol: ?resize@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@QAEXIUSoundBlock@@@Z

// Address: 0x0016EFB0
// Status: matching
// Symbol: ?insert@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@QAE?AV?$_Ptrit@USoundBlock@@HPAU1@AAU1@PAU1@AAU1@@2@V32@ABUSoundBlock@@@Z

// Address: 0x0016F390
// Status: matching
// The size and flags of the description are set first; the fields are copied in this order
// (VC7 pairs the loads, so the original's load order +0x298, +0xC, +0x278, +0x4C0, +0x27C comes
// from this statement order, not from the load order written out).
// Slot 5: makes a copy of the object: a new object (through the constructor, without an owner)
// is made from a description of this one (the DirectSound object, the buffer +0x298, this
// object as the source, the start and end +0x278 and +0x27C and the flags +0x4C0) through slot 3,
// slot 14 makes its buffer and the caller gets it with a reference. The reference made by the
// constructor is dropped at the end, also when nothing was made.
HRESULT __stdcall CSoundBuffer::MakeCopy(CSoundBuffer * * out) {
	if (out != NULL) {
		CSoundBuffer * object = new CSoundBuffer(NULL);
		SoundDesc desc;
		memset(&desc, 0, sizeof(desc));
		desc.size = sizeof desc;
		desc.flags = 0xC0038003;
		desc.directSound = this->directSound;
		desc.bufferOrFlags_MAYBE = this->creation.bufferOrFlags_MAYBE;
		desc.defaultStartFlags = this->creation.defaultStartFlags;
		desc.startOrSize_MAYBE = this->startPosition;
		desc.object = this;
		desc.endPosition = this->endPosition;
		HRESULT hr = object->InitFromDesc(&desc);
		if (hr >= 0) {
			hr = object->CreateParts();
			object->AddRef();
			*out = object;
		}
		object->Release();
		return hr;
	}
	return E_INVALIDARG;
}

// Address: 0x0016F4B0
// Status: matching
// The buffer calls go through the inline methods of IDirectSoundBuffer (direct C calls
// load the buffer for Play into edx instead of eax). The playing state is an if/else of
// constants: VC7 turns it into "movzx edx, bl; and edx, 2; shl edx, 1; or edx, 1", where
// "(a & 2) << 1 | 1" copies the register instead.
// The results of the media-object calls and of slot 12 fall out of the if chain instead of
// returning (the original keeps the dead "mov edi, eax" of the stored result).
// Slot 10: starts playing. With the flag 0x10 the sound is started on a media object of the
// vector at +0x4D4 that is idle (else on a new one made through slot 5, kept in the list of
// streams; the flag 0x80 picks the object whose position is the latest instead); without it
// the buffer itself is started: slot 12 moves to the start, the loop region is set (the whole
// buffer or, with the flag 0x40 and no limit of loops, the loop points) and the buffer plays.
HRESULT __stdcall CSoundBuffer::StartPlaying(DWORD a) {
	HRESULT hr = S_OK;
	if (this->directSoundBuffer != NULL) {
		if ((a & 0x20) != 0) {
			a = (this->creation.defaultStartFlags | a) & ~0x20;
		}
		if ((a & 0x10) == 0 || ((a & 0x80) != 0 && this->media.size() == 0)) {
			this->startFlags = a;
			if ((a & 0x80000000) == 0) {
				if ((a & 1) != 0) {
					this->SetPosition(0, 0);
				} else {
					this->SetPosition(0, 1);
				}
				DWORD loops = a & 0x40;
				if (loops != 0 && this->loopCount == 0xFFFFFFFF) {
					this->directSoundBuffer->SetLoopRegion(this->loopStart, this->loopEnd - this->loopStart);
				} else {
					this->directSoundBuffer->SetLoopRegion(0, this->bufferDesc.dwBufferBytes);
				}
				hr = this->directSoundBuffer->Play(0, 0, 1);
				if ((a & 1) != 0) {
					hr = this->directSoundBuffer->SetCurrentPosition(this->startPosition);
				}
				if (hr >= 0) {
					if (loops != 0) {
						this->stateFlags = 0xD;
					} else if ((a & 2) != 0) {
						this->stateFlags = 5;
					} else {
						this->stateFlags = 1;
					}
					if ((a & 4) != 0) {
						if (this->fadeLevel != 0) {
							this->stopFlags &= ~1;
						}
						hr = this->GetVolumeFraction(&this->fadeLevel);
					}
				}
			}
		} else {
			CSoundBuffer * object = NULL;
			std::vector<CSoundBuffer *>::iterator it = this->media.begin();
			while (it != this->media.end()) {
				DWORD status;
				if ((*it)->GetStateFlags(&status) >= 0 && (status & 1) == 0) {
					object = *it;
					break;
				}
				it++;
			}
			if (object != NULL) {
				hr = object->StartPlaying((a & ~0x10) | 1);
			} else if ((a & 0x80) != 0) {
				LONGLONG latest;
				hr = this->GetPosition(&latest, 1);
				if (hr >= 0) {
					object = this;
					for (it = this->media.begin(); it != this->media.end(); ++it) {
						LONGLONG position;
						if ((*it)->GetPosition(&position, 1) >= 0 && (ULONGLONG)position >= (ULONGLONG)latest) {
							object = *it;
						}
					}
					hr = object->StartPlaying((a & ~0x10) | 1);
				}
			} else {
				hr = this->MakeCopy(&object);
				if (hr >= 0) {
					hr = object->StartPlaying(a & ~0x10);
					if (hr >= 0) {
						object->AddRef();
						this->streams.push_back(object);
					}
					if (object != NULL) {
						object->Release();
					}
				}
			}
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016F760
// Status: matching
// Slot 22: puts an entry (the block at the given position and the flags) at the end of the
// queue. The position is absolute, relative to the cursor (1) or to the end (other); flag 0x200
// empties the queue first. The counterpart of CStreamSound's 0x00172540.
HRESULT __stdcall CSoundBuffer::AddQueueEntry(int offset, DWORD flags) {
	DWORD origin = flags & 0xF;
	if ((flags & 0x200) != 0) {
		this->queue.clear();
		this->queuePosition = 0;
	}
	int position;
	if (origin == 0) {
		position = offset;
	} else if (origin == 1) {
		position = this->queuePosition + offset;
	} else {
		position = this->blocks.size() + offset;
	}
	if (position >= 0 && position < (int)this->blocks.size()) {
		QueueEntry entry;
		entry.index = position;
		entry.flags = flags;
		this->queue.push_back(entry);
	}
	return S_OK;
}

// Address: 0x0016F860
// Status: matching
// Symbol: ?push_back@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@QAEXABUSoundBlock@@@Z

// Address: 0x0022EBC4
DSMIXBINVOLUMEPAIR g_mixBinVolumePairs[4] = { { 2, 0 }, { 2, 0 }, { 2, 0 }, { 2, 0 } };


// Address: 0x0016F8F0
// Status: matching
// The sizes and flags of the request and its blocks are written before the block addresses:
// with the addresses first VC7 schedules the store of +0x44 ahead of the constant stores.
// Slot 14: makes the notifier (the inner object at +0x960) and the buffer (CreateBuffer,
// TakeSourceReference); then, by the flags, copies the settings of the source object (flag 0x8000: its
// slot 6 fills a request of all the entries that slot 7 of this object takes in) or makes the
// media objects through slot 5 (flag 0x10 of +0x4C0: as many as +0x4C4 says). The buffer must
// not exist yet.
HRESULT __stdcall CSoundBuffer::CreateParts() {
	if (this->directSoundBuffer != NULL) {
		return E_FAIL;
	}
	CPositionNotifier * notifier = new CPositionNotifier(NULL);
	this->inner = notifier;
	notifier->SetWatchedObject((CStreamSound *)this);
	HRESULT hr = this->CreateBuffer();
	if (hr >= 0) {
		HRESULT made = this->TakeSourceReference();
		if (made >= 0) {
			if ((this->creation.flags & 0x8000) != 0) {
				SoundParameters params;
				DSI3DL2BUFFER source;
				Buffer3DBlock block4c;
				EffectBlock effect;
				memset(&block4c, 0, sizeof(block4c));
				memset(&effect, 0, sizeof(effect));
				memset(&source, 0, sizeof(source));
				memset(&params, 0, sizeof(params));
				block4c.size = sizeof(Buffer3DBlock);
				effect.size = sizeof(EffectBlock);
				effect.flags = 0x80038000;
				params.size = sizeof(SoundParameters);
				params.flags = 0x307F8;
				params.block3D = &block4c;
				params.effects = &effect;
				params.block = &source;
				params.blockMask = 0x1FF;
				params.blockKind = 3;
				this->creation.object->FillParams(&params);
				this->ApplyParams(&params);
			} else if ((this->creation.defaultStartFlags & 0x10) != 0) {
				this->media.resize(this->creation.mediaCount);
				if (this->creation.mediaCount > 0) {
					UINT i = 0;
					do {
						hr = this->MakeCopy(&this->media[i]);
						i++;
					} while (i < this->creation.mediaCount);
					return hr;
				}
			}
		}
		return made;
	}
	return hr;
}

// Address: 0x0016FAD0
// Status: matching
// Written with one exit (E_INVALIDARG assigned in the else): with separate returns VC7 sends
// the "directSound == NULL" skip to the release block's copy of the epilogue instead of the
// success copy.
// Slot 3: makes the object from a description: keeps a block for it and a copy, takes a
// reference on the IDirectSound (and the buffer or the object it is made from) and makes the
// buffer through slot 14.
HRESULT __stdcall CSoundBuffer::InitFromDesc(SoundDesc * desc) {
	HRESULT hr;
	if (desc != NULL && desc->size == sizeof(SoundDesc) && (desc->flags & 1) != 0 && desc->directSound != NULL) {
		SoundBlock block;
		memset(&block, 0, sizeof(block));
		memcpy(&block, desc, sizeof(*desc));
		this->blocks.push_back(block);
		this->creation = *desc;
		IDirectSound_AddRef(this->creation.directSound);
		this->directSound = this->creation.directSound;
		if ((this->creation.flags & 0x80000000) != 0) {
			hr = S_OK;
		} else {
			hr = this->CreateParts();
		}
		if (hr >= 0) {
			if ((this->creation.flags & 0x2000) != 0 && this->creation.bufferOrFlags_MAYBE != 0) {
				IDirectSoundBuffer_AddRef((LPDIRECTSOUNDBUFFER)this->creation.bufferOrFlags_MAYBE);
			}
			if ((this->creation.flags & 0x8000) != 0) {
				if (this->creation.object != NULL) {
					this->creation.object->AddRef();
				}
			}
		} else if (this->directSound != NULL) {
			IDirectSound_Release(this->directSound);
			this->directSound = NULL;
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x0016FBF0
// Status: matching
// Slot 21: appends a block made from a description to the vector of blocks and, when the
// description has flags to play it with (+0x234), queues an entry for it (the number of blocks
// now in the vector and the flags). Without a description the vector is resized to one block
// from the local block, which was never set (an original defect: the stack's content).
HRESULT __stdcall CSoundBuffer::AddBlock(SoundDesc * desc) {
	SoundBlock block;
	if (desc != NULL) {
		memset(&block, 0, sizeof(block));
		memcpy(&block, desc, sizeof(*desc));
		this->blocks.push_back(block);
		DWORD flags = block.defaultStartFlags;
		if (flags != 0) {
			QueueEntry entry;
			entry.index = this->blocks.size();
			entry.flags = flags;
			this->queue.push_back(entry);
		}
	} else {
		this->blocks.resize(1, block);
	}
	return S_OK;
}
