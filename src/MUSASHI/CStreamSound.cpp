/* JSRF Decompilation: MUSASHI/CStreamSound.cpp
MUSASHI, object 0x0016FD10-0x001710DF: the first part of the stream sound object CStreamSound of
the sound library (vtable 0x001E3C08, 30 slots); see CStreamSound.hpp. The class goes on in
StreamSoundControl.cpp.

Evidence for the start edge. The sound object CSoundBuffer (CSoundBuffer) owns the code up to
0x0016FD0F: its scalar deleting destructor 0x0016EB70 is slot 29 of the vtable 0x001E3B90 and
the functions to 0x0016FCDF are its slots, its constructor 0x0016F020 and its STL helpers. The
vtable 0x001E3C08 follows 0x001E3B90 in the data and shares two slots with it: slot 2 is
0x0016FCE0 and slot 0 is 0x00170170, one body each for both classes (the two layouts agree on
the owner at +0x04 and the count at +0x08, so the linker folded the identical functions). From
0x0016FD10 on the functions read the layout of CStreamSound (buffer +0x10, the stream +0x12C,
the state +0x380, the vector of blocks +0x3BC, the list of entries +0x3D0, the inner object
+0x838) and are its slots or its helpers (0x0016FD10 applies the settings kept before the
buffer existed). 0x0016FCE0 is this class's Release (StreamSoundRelease), and CSoundBuffer has its own
copy (CSoundBuffer); 0x00170170 lies
among the slots of the second class, so its body is defined here, as the member of this class.
That is the reading the data allows: no forward call or jump table crosses 0x0016FD10. The two
classes could also be one translation unit (the folds would look the same); nothing here tells
the two readings apart.

Evidence for the end edge. 0x00170D10, 0x00170D60 and 0x00171030 use the vector of blocks. A
function that uses an instance of a template waits for the end of its object, and these three lie
behind the functions that use none, up to 0x00170C50, and ahead of 0x001710E0 and what follows,
which is in place: the object ends between them. One file gives no such order.
*/

#include "CStreamSound.hpp"

// Address: 0x0016FD10
// Status: matching
// Applies the settings kept before the buffer existed (the data at +0x30, the volume, the
// frequency, the playing state).
HRESULT __stdcall CStreamSound::ApplyPendingSettings() {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		hr = S_OK;
		if (this->pendingParams.flags != 0) {
			hr = this->SetParameters(&this->pendingParams);
		}
		if ((this->startFlags & 0x80000000) != 0) {
			hr = this->Start(this->startFlags & 0x7FFFFFFF);
		}
		if ((this->stopFlags & 0x80000000) != 0) {
			hr = this->StopPlayback(this->stopFlags & 0x7FFFFFFF);
		}
		if ((this->state & 1) != 0 && (this->queueFlags & 0x80000000) != 0) {
			hr = this->GoToNextEntry(this->queueFlags & 0x7FFFFFFF);
			return hr;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016FD90
// Status: matching
// Slot 9: the state flags of the object in the public form.
HRESULT __stdcall CStreamSound::GetStateFlags(DWORD * flags) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (flags != NULL) {
			DWORD result = 0;
			if ((this->state & 1) != 0) {
				result = 1;
			}
			if ((this->state & 2) != 0) {
				result |= 4;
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

// Address: 0x0016FDF0
// Status: matching
// Slot 4: fills a 0x10 byte record with the size of the buffer.
HRESULT __stdcall CStreamSound::GetCaps(SoundCaps * caps) {
	if (caps != NULL && caps->size == sizeof(SoundCaps)) {
		caps->flags_MAYBE = 0;
		caps->bufferMemoryBytes = this->bufferDesc.dwBufferBytes;
		caps->reserved_MAYBE = 0;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x0016FE20
// Status: matching
// The volume as a fraction of the range [minVolume, maxVolume] in 1/10000. Same defect as
// CSoundBuffer::GetVolumeFraction: the result is not set on success.
HRESULT __stdcall CStreamSound::ReadVolumeFraction(int * out) {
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

// Address: 0x0016FE80
// Status: matching
// The frequency set last. Same defect: the result is not set on success.
HRESULT __stdcall CStreamSound::GetFrequency(DWORD * out) {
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

// Address: 0x0016FEB0
// Status: matching
// Slot 17: the wave format.
HRESULT __stdcall CStreamSound::GetFormat(WAVEFORMATEX * * format) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (format != NULL) {
			*format = this->format;
			hr = S_OK;
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016FEE0
// Status: matching
// Slot 12: moves the play position of the source. origin 1: from the current position, 2: from
// the end of the data. The target is rounded down to a block of the format (at least 0x40
// bytes) and kept before the end.
HRESULT __stdcall CStreamSound::SetPlayPosition(int ms, int origin) {
	HRESULT hr;
	if (this->stream != NULL) {
		if (this->inner != NULL) {
			this->inner->ClearLastPosition();
		}
		DWORD bytes = (DWORD)((LONGLONG)this->format->nAvgBytesPerSec * ms / 1000);
		DWORD start;
		unsigned __int64 current;
		DWORD length;
		this->stream->vtbl->GetFormat(this->stream, NULL, &start, &length);
		if (origin == 1) {
			this->stream->vtbl->GetPosition(this->stream, &current);
			bytes += (DWORD)current - start;
		} else if (origin == 2) {
			bytes += length;
		}
		UINT align = this->format->nBlockAlign;
		if (this->format->nBlockAlign <= 0x40) {
			align = 0x40;
		}
		bytes = bytes / align * align;
		if (bytes >= length) {
			bytes = length;
		}
		hr = this->stream->vtbl->Seek(this->stream, start + bytes, 0);
		this->state &= ~0x10;
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x0016FFE0
// Status: matching
// Slot 19: ends or starts the playing state kept in +0xF0 (a is the new state: 0 stops).
HRESULT __stdcall CStreamSound::SetPlaying(DWORD a) {
	if (this->directSoundBuffer != NULL) {
		DWORD status;
		this->GetStateFlags(&status);
		if (a != 0) {
			if ((this->pausedState & 1) == 0 && (status & 1) != 0) {
				this->StopPlayback(0);
				this->pausedState = status;
				return S_OK;
			}
		} else if ((this->pausedState & 1) != 0) {
			if ((this->pausedState & 4) != 0) {
				this->Start(2);
				this->pausedState = 0;
				return S_OK;
			}
			this->Start(0);
			this->pausedState = 0;
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00170070
// Status: matching
// Slot 24.
HRESULT __stdcall CStreamSound::GetNextBlockIndex(UINT * out) {
	if (out != NULL) {
		*out = this->cursor + 1;
	}
	return S_OK;
}

// Address: 0x00170090
// Status: matching
// Slot 26: forwards to slot 6 of the notifier (sets its description).
HRESULT __stdcall CStreamSound::SetNotifyDescription(const NotifyDescription * description) {
	if (this->inner != NULL) {
		return this->inner->SetDescription(description);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001700B0
// Status: matching
// Slot 27: forwards to slot 7 of the notifier (hands out its description).
HRESULT __stdcall CStreamSound::GetNotifyDescription(NotifyDescription * description) {
	if (this->inner != NULL) {
		return this->inner->GetDescription(description);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001700D0
// Status: matching
// Slot 28: the length of the source in bytes (flag 1) or milliseconds.
HRESULT __stdcall CStreamSound::GetLength(LONGLONG * length, BYTE flags) {
	HRESULT hr;
	if (this->stream != NULL) {
		if (length != NULL) {
			*length = 0;
			DWORD bytes;
			hr = this->stream->vtbl->GetFormat(this->stream, NULL, NULL, &bytes);
			if (hr >= 0) {
				if ((flags & 1) != 0) {
					*length = bytes;
				} else {
					*length = (LONGLONG)((ULONGLONG)bytes * 1000) / (LONGLONG)this->format->nAvgBytesPerSec;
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

// Address: 0x00170170
// Status: matching
// Slot 0 of both sound objects: answers for its own interface ids, else asks the owner.
HRESULT __stdcall CStreamSound::QueryInterface(const IID * riid, void * * ppvObject) {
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

// Address: 0x00170200
// Status: matching
// Slot 6: fills a request (0x48 bytes) from the state of the object, the counterpart of
// CSoundBuffer's slot 6 (0x0016BAE0; see there for the flags). Differences: only the 0x4C byte
// 3D block (+0x78), kept when the object has +0x14, answers the flags 0x7F8; the positions
// 0x2000-0x1000000 come from the stream (+0x12C, asked with a request of 0x30 bytes whose flags
// 4, 8 and 0x10 select the values; 0x800000 asks slot 21 of the stream) and are milliseconds
// of the format's byte rate unless 0x2000000 asks for bytes; 0x1000000 is always 0.
HRESULT __stdcall CStreamSound::GetParameters(SoundParameters * params) {
	HRESULT hr;
	if (this->directSoundBuffer != NULL) {
		if (params != NULL && params->size == sizeof(SoundParameters)) {
			hr = S_OK;
			if ((params->flags & 1) != 0) {
				hr = E_NOTIMPL;
			}
			if ((params->flags & 2) != 0) {
				hr = this->ReadVolumeFraction(&params->volume);
			}
			if ((params->flags & 4) != 0) {
				hr = this->GetFrequency(&params->frequency);
			}
			DWORD flags = params->flags;
			if ((flags & 0x7F8) != 0 && this->buffer3D != NULL) {
				Buffer3DBlock * block = (Buffer3DBlock *)params->block3D;
				if ((flags & 0x7F8) == 0x7F8) {
					*block = this->block3D;
				} else if (block != NULL && block->size == sizeof(Buffer3DBlock)) {
					if ((flags & 8) != 0) {
						block->position = this->block3D.position;
					}
					if ((params->flags & 0x10) != 0) {
						block->velocity = this->block3D.velocity;
					}
					if ((params->flags & 0x20) != 0) {
						block->insideConeAngle = this->block3D.insideConeAngle;
						block->outsideConeAngle = this->block3D.outsideConeAngle;
					}
					if ((params->flags & 0x40) != 0) {
						block->coneOrientation = this->block3D.coneOrientation;
					}
					if ((params->flags & 0x80) != 0) {
						block->coneOutsideVolume = this->block3D.coneOutsideVolume;
					}
					if ((params->flags & 0x100) != 0) {
						block->minDistance = this->block3D.minDistance;
					}
					if ((params->flags & 0x200) != 0) {
						block->maxDistance = this->block3D.maxDistance;
					}
					if ((params->flags & 0x400) != 0) {
						block->mode = this->block3D.mode;
					}
					if ((params->flags & 0x40) != 0) {
						block->distanceFactor = this->block3D.distanceFactor;
					}
					if ((params->flags & 0x80) != 0) {
						block->rolloffFactor = this->block3D.rolloffFactor;
					}
					if ((params->flags & 0x100) != 0) {
						block->dopplerFactor = this->block3D.dopplerFactor;
					}
				}
			}
			flags = params->flags;
			if ((flags & 0x1000) != 0) {
				params->fadeStep = this->fadeStep;
			}
			ExtStreamParams request;
			if ((flags & 0x2000) != 0) {
				memset(&request, 0, sizeof(request));
				request.size = sizeof(request);
				request.flags = 4;
				this->stream->vtbl->GetParams(this->stream, &request);
				params->loopCount = request.loopCount;
			}
			if ((params->flags & 0x4000) != 0) {
				memset(&request, 0, sizeof(request));
				request.size = sizeof(request);
				request.flags = 8;
				this->stream->vtbl->GetParams(this->stream, &request);
				DWORD value = request.loopStart;
				if ((params->flags & 0x2000000) == 0) {
					value = value * 1000 / this->format->nAvgBytesPerSec;
				}
				params->loopStart = value;
			}
			if ((params->flags & 0x8000) != 0) {
				memset(&request, 0, sizeof(request));
				request.size = sizeof(request);
				request.flags = 0x10;
				this->stream->vtbl->GetParams(this->stream, &request);
				if ((params->flags & 0x2000000) != 0) {
					params->loopEnd = request.loopEnd;
				} else {
					params->loopEnd = request.loopEnd * 1000 / this->format->nAvgBytesPerSec;
				}
			}
			if ((params->flags & 0x1000000) != 0) {
				params->startPosition = 0;
			}
			if ((params->flags & 0x800000) != 0) {
				DWORD end;
				this->stream->vtbl->GetFormat(this->stream, NULL, NULL, &end);
				if ((params->flags & 0x2000000) != 0) {
					params->endPosition = end;
				} else {
					params->endPosition = (DWORD)((LONGLONG)((ULONGLONG)end * 1000) / (LONGLONG)this->format->nAvgBytesPerSec);
				}
			}
			if ((params->flags & 0x800) != 0) {
				params->playbackKind_MAYBE = 3;
			}
			if ((params->flags & 0x10000) != 0 && params->blockKind == 3) {
				DWORD mask;
				DSI3DL2BUFFER * dest;
				if ((mask = params->blockMask) != 0 && (dest = (DSI3DL2BUFFER *)params->block) != NULL && (mask & 0x40000000) == 0) {
					if ((mask & 0x1FF) == 0x1FF) {
						memcpy(dest, &this->i3dl2Source, sizeof(this->i3dl2Source));
					} else {
						if ((mask & 1) != 0) {
							dest->lDirect = this->i3dl2Source.lDirect;
						}
						if ((params->blockMask & 2) != 0) {
							dest->lDirectHF = this->i3dl2Source.lDirectHF;
						}
						if ((params->blockMask & 4) != 0) {
							dest->lRoom = this->i3dl2Source.lRoom;
						}
						if ((params->blockMask & 8) != 0) {
							dest->lRoomHF = this->i3dl2Source.lRoomHF;
						}
						if ((params->blockMask & 0x10) != 0) {
							dest->flRoomRolloffFactor = this->i3dl2Source.flRoomRolloffFactor;
						}
						mask = params->blockMask;
						if ((mask & 0x60) != 0) {
							dest->Obstruction = this->i3dl2Source.Obstruction;
						} else if ((mask & 0x20) != 0) {
							dest->Obstruction.lHFLevel = this->i3dl2Source.Obstruction.lHFLevel;
						} else if ((mask & 0x40) != 0) {
							dest->Obstruction.flLFRatio = this->i3dl2Source.Obstruction.flLFRatio;
						}
						mask = params->blockMask;
						if ((mask & 0x180) != 0) {
							dest->Occlusion = this->i3dl2Source.Occlusion;
						} else if ((mask & 0x80) != 0) {
							dest->Occlusion.lHFLevel = this->i3dl2Source.Occlusion.lHFLevel;
						} else if ((mask & 0x100) != 0) {
							dest->Occlusion.flLFRatio = this->i3dl2Source.Occlusion.flLFRatio;
						}
					}
				}
			}
			if ((params->flags & 0x20000) != 0) {
				EffectBlock * effects = params->effects;
				if (effects != NULL && effects->size == sizeof(EffectBlock)) {
					effects->mixBins.dwMixBinCount = this->mixBins.dwMixBinCount;
					effects->mixBins.lpMixBinVolumePairs = this->mixBins.lpMixBinVolumePairs;
					if ((effects->flags & 0x80000000) != 0) {
						effects->flags = this->effectHeader[1];
					}
					if ((effects->flags & 1) != 0) {
						DWORD * data = this->effect1Params;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x20, data, 8);
						effects->effectParams1_MAYBE[0] = data[0];
						effects->effectParams1_MAYBE[1] = data[1];
					}
					if ((effects->flags & 2) != 0) {
						DWORD * data = this->effect2Params;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x28, data, 8);
						effects->effectParams2_MAYBE[0] = data[0];
						effects->effectParams2_MAYBE[1] = data[1];
					}
					if ((effects->flags & 4) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x1C, this->effect4Params, 0x2C);
						memcpy(effects->effectParams4_MAYBE, this->effect4Params, sizeof(this->effect4Params));
					}
					if ((effects->flags & 8) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x1C, &this->effect8Value, 4);
						effects->effectParams8_MAYBE = this->effect8Value;
					}
					if ((effects->flags & 0x10) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x24, &this->effect10Value, 4);
						effects->effectParams10_MAYBE = this->effect10Value;
					}
					if ((effects->flags & 0x20) != 0) {
						DWORD * data = this->effect20Params;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x20, data, 8);
						effects->effectParams20_MAYBE[0] = data[0];
						effects->effectParams20_MAYBE[1] = data[1];
					}
					if ((effects->flags & 0x40) != 0) {
						DWORD * data = this->effect40Params;
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x28, data, 8);
						effects->effectParams40_MAYBE[0] = data[0];
						effects->effectParams40_MAYBE[1] = data[1];
					}
					if ((effects->flags & 0x80) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x48, this->effect80Params, 0x78);
						memcpy(effects->effectParams80_MAYBE, this->effect80Params, sizeof(this->effect80Params));
					}
					if ((effects->flags & 0x100) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0xA8, this->effect100Params, 0x178);
						memcpy(effects->effectParams100_MAYBE, this->effect100Params, sizeof(this->effect100Params));
					}
					if ((effects->flags & 0x200) != 0) {
						IDirectSound_GetEffectData(this->directSound, effects->effectIndex, 0x1C, &this->effect200Vec, 0xC);
						effects->effectVector_MAYBE = this->effect200Vec;
					}
					if ((effects->flags & 0x8000) != 0) {
						memcpy(effects->lfoDesc, this->lfo, sizeof(this->lfo));
					}
					if ((effects->flags & 0x10000) != 0) {
						memcpy(effects->envelopeDesc, this->envelope, sizeof(this->envelope));
					}
					if ((effects->flags & 0x20000) != 0) {
						memcpy(effects->filterDesc, this->filter, sizeof(this->filter));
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

// Address: 0x00170890
// Status: matching
// Sets the volume from a fraction (1/10000) of the range [minVolume, maxVolume].
HRESULT __stdcall CStreamSound::SetVolumeFraction(int fraction) {
	if (this->directSoundBuffer != NULL) {
		return IDirectSoundBuffer_SetVolume(this->directSoundBuffer, this->volume = this->minVolume + (this->maxVolume - this->minVolume) * fraction / 10000);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001708F0
// Status: matching
// Sets the frequency.
HRESULT __stdcall CStreamSound::SetFrequency(DWORD frequency) {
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

// Address: 0x00170920
// Status: matching
// Slot 13: sets the range of the volume and applies the fraction the volume had.
HRESULT __stdcall CStreamSound::SetVolumeRange(int minVolume, int maxVolume) {
	if (this->directSoundBuffer != NULL) {
		int fraction;
		HRESULT hr = ReadVolumeFraction(&fraction);
		if (hr < 0) {
			return hr;
		}
		this->minVolume = minVolume;
		this->maxVolume = maxVolume;
		return SetVolumeFraction(fraction);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00170970
// Status: matching
// Original defect: without a buffer the result is never set, and the function returns the word in the slot of offset (+0x14, the
// reused `this` slot), which holds 0 there. The unset result is homed there because flags is a full word: a byte parameter's
// home is the first the compiler tries, and the result would take it.
// The region is read as this->regions[index]: a region pointer local adds a lea and rotates the registers.
// Slot 20: the play position in the stream, in bytes (flag 1) or milliseconds: the start of
// the region the play cursor is in plus the offset of the cursor in that region.
HRESULT __stdcall CStreamSound::GetPlayPosition(LONGLONG * position, DWORD flags) {
	HRESULT hr = S_OK;
	if (this->stream != NULL) {
		if (position != NULL) {
			UINT index = 0;
			DWORD offset = 0;
			if (this->directSoundBuffer != NULL) {
				hr = this->directSoundBuffer->GetCurrentPosition(&offset, NULL);
				if (hr >= 0) {
					index = offset / this->regionSize;
					offset = offset % this->regionSize;
				}
			}
			if ((flags & 1) != 0) {
				*position = this->regions[index].start + offset;
			} else {
				*position = (LONGLONG)((this->regions[index].start + offset) * 1000) / (LONGLONG)this->format->nAvgBytesPerSec;
			}
		} else {
			hr = E_INVALIDARG;
		}
	} else {
		hr = CO_E_NOTINITIALIZED;
	}
	return hr;
}

// Address: 0x00170A50
// Status: matching
// The destination is made from the members again, block + size - rest, beside `done = size - rest`; written
// `block + done` the byte count and the destination trade ebx and ebp through the whole function. The status of
// GetStatus is its own local (it shares the stack slot of the read flags, which then stay in memory), every arm
// returns itself, and the padding loop is a while loop with the three steps written out. The read's result has to
// live out of the block of the call: with a plain `return S_OK` the rest takes ecx in the last read and the region's
// index ecx behind the Unlock, where the original has edx in both (one point of the allocator either way).
// Finishes the region being filled (state 4): reads the rest of it from the stream (flag 0x22,
// or 0x12/0x36 when slot 23 moved to another block: the stream changed, so the bytes up to the
// next sample boundary are padded with the silence value the stream reports), then unlocks it
// and marks it filled. A read that ends with 0x8000000A leaves the region locked for later.
HRESULT __stdcall CStreamSound::FinishRegion() {
	if (this->directSoundBuffer != NULL) {
		if ((this->state & 4) != 0) {
			HRESULT hr = this->stream->vtbl->Poll(this->stream, 0);
			if (hr >= 0) {
				if (this->bytesRead < this->bytesToRead) {
					DWORD flags = 0x22;
					if (this->GoToNextEntry(0) == 1) {
						if ((this->state & 2) != 0) {
							flags = 0x26;
						} else {
							DWORD status;
							this->directSoundBuffer->GetStatus(&status);
							if ((this->state & 1) != 0 && (status & 1) == 0) {
								this->state |= 0x10;
							}
							flags = 2;
						}
						flags |= 0x10;
					}
					this->bytesToRead -= this->bytesRead;
					DWORD done = this->lockedSize - this->bytesToRead;
					BYTE * dest = this->lockedData + this->lockedSize - this->bytesToRead;
					if (done % this->format->nBlockAlign != 0) {
						ExtStreamParams info;
						memset(&info, 0, sizeof(info));
						info.size = sizeof(info);
						info.flags = 0x20;
						this->stream->vtbl->GetParams(this->stream, &info);
						while (done < this->lockedSize && done % this->format->nBlockAlign != 0) {
							*dest = info.silence;
							dest++;
							done++;
							this->bytesToRead--;
						}
					}
					if (this->bytesToRead != 0) {
						hr = this->stream->vtbl->Read(this->stream, dest, this->bytesToRead, &this->bytesRead, flags);
						if (hr == 0x8000000A) {
							// Quality: stand-in (the read's result is returned through a conditional, which folds to S_OK; a plain return S_OK loads the rest into another register)
							return hr == 0x8000000A ? S_OK : hr;
						}
					}
				}
				hr = this->directSoundBuffer->Unlock(this->lockedData, this->lockedSize, NULL, 0);
				if (hr >= 0) {
					this->lockedData = 0;
					this->lockedSize = 0;
					this->regions[this->region].filled = 1;
					this->state &= ~4;
				}
			}
			return hr;
		} else {
			return S_OK;
		}
	} else {
		return CO_E_NOTINITIALIZED;
	}
}

// Address: 0x00170C50
// Status: matching
// Slot 11: stops the object (flag 1: only fades, through the volume level kept at +0x104).
// The regions are flushed first (0x00170A50); when that fails the object is marked 0x60.
HRESULT __stdcall CStreamSound::StopPlayback(DWORD flags) {
	if (this->directSoundBuffer != NULL) {
		this->lastTickCount = GetTickCount();
		if ((flags & 1) != 0) {
			this->stopFlags = flags;
			this->startFlags &= ~4;
			return this->ReadVolumeFraction(&this->fadeLevel);
		}
		HRESULT hr = this->FinishRegion();
		this->stopFlags = 0;
		if (hr >= 0) {
			this->state &= ~0x23;
			this->startFlags = 0;
			this->pausedState = 0;
			this->lastCursor = 0;
			this->directSoundBuffer->Stop();
			return this->directSoundBuffer->SetCurrentPosition(0);
		}
		this->state = (this->state & ~3) | 0x60;
		return hr;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00170D10
// Status: matching
// Slot 25: makes the given block the next one to play (the cursor goes one before it).
HRESULT __stdcall CStreamSound::SetNextBlock(UINT index) {
	if (index < this->blocks.size()) {
		this->cursor = index - 1;
		return S_OK;
	}
	return E_INVALIDARG;
}

// Address: 0x00170D60
// Status: matching
// The region size reads the format through this->format although the local holds it: through
// the local the operands of the 32x32 multiply load the other way round.
// Makes the buffer: opens the stream of every block (OpenWave by the kind of the block:
// 0xC memory, 0x1E0 a file region, else a file by name) and moves it to its start, takes the
// stream of the first block as the current one, sizes a region from the length in
// milliseconds of the description (+0x218; whole blocks of the format for format 0x69, else
// multiples of 0x800 bytes) and makes a buffer of two regions. On failure the streams are
// released again.
HRESULT __stdcall CStreamSound::CreateBuffer() {
	HRESULT hr = E_FAIL;
	SoundBlockVector::iterator block;
	for (block = this->blocks.begin(); block != this->blocks.end(); ++block) {
		if ((block->flags & 0xC) != 0) {
			hr = OpenWave(0, &block->source, &block->secondName_MAYBE, 0, 0xC, &block->stream, 0);
		} else if ((block->flags & 0x1E0) != 0) {
			hr = OpenWave(block->source, (void *)block->sourceStart_MAYBE, (void *)block->sourceEnd_MAYBE, block->sourceFlags_MAYBE, 1, &block->stream, 0);
		} else {
			hr = OpenWave(0, NULL, (void *)block->source, block->sourceStart_MAYBE, 2, &block->stream, 0);
		}
		if (hr < 0) {
			break;
		}
		ExtStreamParams info;
		memset(&info, 0, sizeof(info));
		info.chunkSize = 0;
		info.size = sizeof(info);
		info.flags = 0x100;
		block->stream->vtbl->SetParams(block->stream, &info);
		DWORD start;
		block->stream->vtbl->GetFormat(block->stream, NULL, &start, NULL);
		block->stream->vtbl->Seek(block->stream, start, 0);
	}
	if (hr >= 0) {
		this->cursor = 0;
		this->stream = this->blocks.begin()->stream;
		this->stream->vtbl->AddRef(this->stream);
		DWORD start;
		this->stream->vtbl->GetFormat(this->stream, &this->format, &start, NULL);
		WAVEFORMATEX * format = this->format;
		this->regionSize = (DWORD)((ULONGLONG)this->format->nAvgBytesPerSec * this->description.regionLength / 1000);
		if (format->wFormatTag == 0x69) {
			this->regionSize = this->regionSize / format->nBlockAlign * format->nBlockAlign;
			ExtStreamParams info;
			memset(&info, 0, sizeof(info));
			info.size = sizeof(info);
			info.flags = 8;
			this->stream->vtbl->GetParams(this->stream, &info);
			if (info.loopStart == 0) {
				info.loopStart = start;
				info.flags = 8;
				this->stream->vtbl->SetParams(this->stream, &info);
			}
			this->stream->vtbl->Seek(this->stream, start, 0);
		} else {
			this->regionSize = this->regionSize / 0x800 * 0x800;
		}
		memset(&this->bufferDesc, 0, sizeof(this->bufferDesc));
		this->bufferDesc.dwSize = sizeof(DSBUFFERDESC);
		this->bufferDesc.dwFlags = this->description.bufferOrFlags_MAYBE;
		this->bufferDesc.dwBufferBytes = this->regionSize * 2;
		this->bufferDesc.lpwfxFormat = this->format;
		if ((this->mixBinFlags_MAYBE & 0x10000) != 0 && (this->bufferDesc.dwFlags & 0x10) == 0) {
			this->defaultMixBins_MAYBE.dwMixBinCount = 2;
			this->defaultMixBins_MAYBE.lpMixBinVolumePairs = &g_mixBinVolumePairs[2];
			this->bufferDesc.lpMixBins = &this->defaultMixBins_MAYBE;
		}
		hr = this->directSound->CreateSoundBuffer(&this->bufferDesc, &this->directSoundBuffer, NULL);
		if (hr >= 0) {
			hr = this->directSoundBuffer->SetCurrentPosition(0);
			if (hr >= 0) {
				return hr;
			}
			if (this->directSoundBuffer != NULL) {
				this->directSoundBuffer->Release();
				this->directSoundBuffer = NULL;
			}
		}
		if (this->stream != NULL) {
			this->stream->vtbl->Release(this->stream);
			this->stream = NULL;
		}
	}
	if (hr < 0) {
		for (block = this->blocks.begin(); block != this->blocks.end(); ++block) {
			if (block->stream != NULL) {
				block->stream->vtbl->Release(block->stream);
				block->stream = NULL;
			}
		}
	}
	return hr;
}

// Address: 0x00171030
// Status: matching
// Slot 14: makes the position notifier and the buffer (0x00170D60), unless the object has a
// buffer. With the flag 0x10 of the description of the buffer it is kept at +0x14 too.
HRESULT __stdcall CStreamSound::CreateNotifiedBuffer() {
	if (this->directSoundBuffer != NULL) {
		return E_FAIL;
	}
	this->inner = new CPositionNotifier(NULL);
	this->inner->SetWatchedObject(this);
	HRESULT hr = this->CreateBuffer();
	if (hr < 0) {
		return hr;
	}
	if ((this->bufferDesc.dwFlags & 0x10) != 0) {
		IDirectSoundBuffer_AddRef(this->directSoundBuffer);
		this->buffer3D = this->directSoundBuffer;
	}
	return S_OK;
}
