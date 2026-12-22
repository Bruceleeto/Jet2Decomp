/* JSRF Decompilation: MUSASHI/CSoundBuffer.cpp
MUSASHI, object 0x0016B720-0x0016BA9F: the first members of the sound object CSoundBuffer of the
sound library (vtable 0x001E3B90, 30 slots), the wrapper of one IDirectSoundBuffer that the sound
manager CSoundManager (SoundSystemFactory) keeps in its vector; see CSoundBuffer.hpp. The rest of the
class is the next object, SoundBufferPlayback.

Evidence for the end edge. The vector of blocks' size() 0x0016BA70 lies behind 0x0016B9F0 and ahead
of 0x0016BAA0, where only the template tail of an object can stand: an instance comes out behind the
members of the object that names it, and the functions from 0x0016BAA0 on that call size() come out
much later. The member of this object that named it is not in the image (the link dropped it); an
unused getter stands for it.

Evidence for the start edge. The previous object (SoundSystemFactory) ends with the manager's slot 10,
0x0016B6D0-0x0016B71F, the last of the 36 slots of its vtable 0x001E3B00. That vtable ends at
0x001E3B90 and the next vtable follows there without a gap: 0x001E3B90 lists 30 slots, 0x0016B810
(slot 4) to 0x0016EB70 (slot 29, the scalar deleting destructor) and 0x00170170 (slot 0), all
reached from here on, so the functions from 0x0016B720 belong to the class of that vtable (0x0016E7E0 is
the destructor body, not the constructor: it stores the vtable at 0x0016E7FE and the scalar
deleting destructor 0x0016EB70 calls it; the constructor is 0x0016F020, which stores it too). The
first function, 0x0016B720, is not in the vtable but calls the slots +0x1C, +0x28, +0x2C and +0x5C
of its own object (fields +0x0C, +0x38, +0x24C-0x254, +0x284), which the manager's functions
never do: the class changes there. The
edge is placed by that and by the data order; no forward call or jump table proves it.

Conventions. The methods are __stdcall members (the object is the first stack argument), 13 of
them the slots of the vtable (declared in order in the header, so that the object defining the
constructor emits the vtable). Every function of the class that returns an HRESULT has a single
result variable and one return in the original: written that way the early exits, the
shrink-wrapped register pushes and the order of the blocks of 0x0016B720, 0x0016B7B0, 0x0016BAE0
and 0x0016C550 come out as in the original. 0x0016B840 and 0x0016B8A0 leave that variable unset on success (the original
returns the stale argument slot, a non-negative pointer; the callers only test the sign).
*/

#include "fold_CSoundBuffer.h"
#include "CSoundBuffer.hpp"
#include "CStreamSound.hpp"

// Address: 0x0016B720
// Status: matching
// Applies the settings kept for the object: the position/loop block when it has one, then
// the entries flagged in the three words at +0x24C, +0x250 and +0x254 (bit 31 set: the low 31
// bits are the argument of slot 10, 11 and 23). The result is the one of the last call made
// (slot 23 only when the object has the flag).
HRESULT __stdcall CSoundBuffer::ApplySettings() {
	HRESULT hr;
	if (this->directSound != NULL) {
		hr = S_OK;
		if (this->deferred.flags != 0) {
			this->ApplyParams(&this->deferred);
		}
		if ((this->startFlags & 0x80000000) != 0) {
			hr = this->StartPlaying(this->startFlags & 0x7FFFFFFF);
		}
		if ((this->stopFlags & 0x80000000) != 0) {
			hr = this->StopPlayback(this->stopFlags & 0x7FFFFFFF);
		}
		if ((this->stateFlags & 1) != 0 && (this->queueFlags & 0x80000000) != 0) {
			hr = this->StartQueueEntry(this->queueFlags & 0x7FFFFFFF);
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016B7B0
// Status: matching
// Slot 9: the state flags of the object in the public form.
HRESULT __stdcall CSoundBuffer::GetStateFlags(DWORD * flags) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (flags != NULL) {
			DWORD result = 0;
			if ((this->stateFlags & 1) != 0) {
				result = 1;
			}
			if ((this->stateFlags & 4) != 0) {
				result |= 4;
			}
			if ((this->stateFlags & 8) != 0) {
				result |= 8;
			}
			if ((this->pausedState & 1) != 0) {
				result |= 0x80000000;
			}
			*flags = result;
			hr = S_OK;
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016B810
// Status: matching
// Slot 4: fills a 0x10 byte record with the value at +0x24.
HRESULT __stdcall CSoundBuffer::GetBufferInfo(BufferInfo * info) {
	if (info != NULL && info->size == sizeof(BufferInfo)) {
		info->reserved1_MAYBE = 0;
		info->bufferBytes = this->bufferDesc.dwBufferBytes;
		info->reserved2_MAYBE = 0;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Slot 2: the last reference deletes the object through the scalar deleting destructor. Folded
// into CStreamSound's identical Release (0x0016FCE0).
ULONG __stdcall CSoundBuffer::Release() {
	if (_InterlockedDecrement((long *)&this->refCount) == 0) {
		delete this;
		return 0;
	}
	return this->refCount;
}

// Address: 0x0016B840
// Status: matching
// The volume as a fraction of the range [minVolume, maxVolume] in 1/10000. Original defect:
// the result variable is never set on success, so the function returns whatever the compiler
// left in its stack slot, which is the dead argument slot of the object (a non-negative
// pointer, so the sign tests of the callers still pass).
HRESULT __stdcall CSoundBuffer::GetVolumeFraction(int * out) {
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

// Address: 0x0016B8A0
// Status: matching
// The frequency set last. Same defect as 0x0016B840: the result is not set on success.
HRESULT __stdcall CSoundBuffer::GetFrequency(DWORD * out) {
	HRESULT hr = S_OK;
	if (this->directSoundBuffer != NULL) {
		if (out != NULL) {
			*out = this->frequency;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016B8D0
// Status: matching
// Slot 16: keeps a copy of the wave format (WAVEFORMATEX with its cbSize extra bytes).
HRESULT __stdcall CSoundBuffer::SetFormat(const WAVEFORMATEX * format) {
	HRESULT hr;
	if (format != NULL) {
		UINT size = format->cbSize + sizeof(WAVEFORMATEX);
		if (this->format != NULL) {
			HeapFree(GetProcessHeap(), 0, this->format);
			this->format = NULL;
		}
		WAVEFORMATEX * copy = (WAVEFORMATEX *)HeapAlloc(GetProcessHeap(), 0, size);
		this->format = copy;
		if (copy != NULL) {
			hr = S_OK;
			memcpy(copy, format, size);
		} else {
			hr = E_OUTOFMEMORY;
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x0016B960
// Status: matching
// Slot 17.
HRESULT __stdcall CSoundBuffer::GetFormat(WAVEFORMATEX * * format) {
	if (this->directSoundBuffer != NULL) {
		if (format != NULL) {
			*format = this->format;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016B990
// Status: matching
// Slot 24: the number of the current block, counted from 1.
HRESULT __stdcall CSoundBuffer::GetCurrentBlock(UINT * out) {
	if (out != NULL) {
		*out = this->queuePosition + 1;
	}
	return S_OK;
}

// Address: 0x0016B9B0
// Status: matching
// Slot 26: forwards to slot 6 of the inner object.
HRESULT __stdcall CSoundBuffer::SetNotifyDescription(const NotifyDescription * description) {
	if (this->inner != NULL) {
		return this->inner->SetDescription(description);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016B9D0
// Status: matching
// Slot 27: forwards to slot 7 of the inner object.
HRESULT __stdcall CSoundBuffer::GetNotifyDescription(NotifyDescription * description) {
	if (this->inner != NULL) {
		return this->inner->GetDescription(description);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x0016B9F0
// Status: matching
// Slot 28: the length of the data in bytes (flag 1) or milliseconds.
HRESULT __stdcall CSoundBuffer::GetLength(LONGLONG * length, BYTE flags) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (length != NULL) {
			if ((flags & 1) != 0) {
				*length = (ULONGLONG)(this->endPosition - this->startPosition);
			} else {
				*length = (LONGLONG)((ULONGLONG)(this->endPosition - this->startPosition) * 1000) / (LONGLONG)this->format->nAvgBytesPerSec;
			}
			hr = S_OK;
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Layout: stand-in (the object that ends at 0x0016BAA0 instantiates size() behind its last member, so something in it
// names size(); what does, the link dropped, and this unused getter stands for it)
UINT __cdecl unusedBlockCount(CSoundBuffer * object) {
	return object->blocks.size();
}

// The template tail of the object that ends at 0x0016BAA0.
// Address: 0x0016BA70
// Status: matching
// Symbol: ?size@?$vector@USoundBlock@@V?$allocator@USoundBlock@@@std@@@std@@QBEIXZ
