/* JSRF Decompilation: MUSASHI/RiffReader.cpp
CRiffFile, CWave, CRiffChunk, 0x001730E0-0x00174960.

Order. In the first two classes QueryInterface lies between the destructor and the scalar deleting
destructor: it is an inline function, as one written in the class is, and comes out with the
vtable's functions when the destructor stores the vtable. The third class is written constructor
and destructor first: both wait for the list, the destructor also for the clearing member it calls,
so they come out behind the members, in that order, with the scalar deleting destructor behind them.
The members that add children (the reading of the children, slot 3 that calls it, and slot 11) wait
for the list's insert, which waits for _Incsize and its length_error, and come out last. Their
insert brings the list's second _Buynode, folded into its twin 0x0016E330, in behind the first
(0x00174220).
The list's erase 0x001741E0 lies behind the three members that walk the children: slot 4, which
changes nothing, is a const member and walks them through the list's const iterators. That puts
the const iterator's constructor ahead of the iterator's among the list's functions, so begin()
and end() are ready a pass sooner and the walking members with them. Slot 11 default-constructs
its two node iterators for the same reason: built from a null node they name the iterator's
constructor in the object's own code, ahead of the const iterator's, and the walking members come
out a pass late.
The slots of the reader and the wave that fold into shared bodies have no copy in the image, so where
they stand is free: those not left in the class are defined where the fold of identical functions
needs them to come out (docs/layout.md, "The fold").
*/

#include "CWave.hpp"

HRESULT __stdcall BuildChunkTree(CRiffFile * reader);
extern "C" HRESULT __stdcall OpenStream(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, IFileStream * * out, DWORD f);

// Address: 0x001730E0
// Status: matching
// A failed open returns at once; the rest is in the else arm, and its failure branch returns hr
// itself before the final return: with one return after the if, VC7 holds the first result in
// esi instead of returning it in eax.
// Opens the file (OpenStream makes the file object), takes its name and builds the chunk
// tree (BuildChunkTree); a failure drops the file object again.
HRESULT __stdcall CRiffFile::Open(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) {
	HRESULT hr;
	if (this->stream != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	hr = OpenStream(a, b, c, d, e, &this->stream, 0);
	if (hr < 0) {
		return hr;
	} else {
		hr = this->stream->GetName(this->name, sizeof(this->name));
		if (hr >= 0) {
			hr = BuildChunkTree(this);
		}
		if (hr < 0 && this->stream != NULL) {
			this->stream->Release();
			this->stream = NULL;
			return hr;
		}
		return hr;
	}
}

// Address: 0x00173160
// Status: matching
// Slot 18: forwards to slot 4 of the chunk tree.
HRESULT __stdcall CRiffFile::EnumChunks(DWORD id, DWORD flags, ChunkCallback callback, DWORD param) {
	if (this->chunks != NULL) {
		return this->chunks->EnumChunks(id, flags, callback, param);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173180
// Status: matching
// Slot 19: forwards to slot 5 of the chunk tree (finds a chunk by its code).
HRESULT __stdcall CRiffFile::FindChunk(DWORD id, DWORD flags, CRiffChunk * * out) {
	if (this->chunks != NULL) {
		return this->chunks->FindChunk(id, flags, out);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001731A0
// Status: matching
// Slot 4: forwards to the read of the file object.
HRESULT __stdcall CRiffFile::Read(void * buffer, DWORD size, DWORD * done, DWORD flags) {
	if (this->stream != NULL) {
		return this->stream->Read(buffer, size, done, flags);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001731C0
// Status: matching
// Slot 8: copies the name of the file.
HRESULT __stdcall CRiffFile::GetName(char * name, DWORD size) {
	if (this->stream != NULL) {
		if (name != NULL && size != 0) {
			strncpy(name, this->name, size);
			name[size - 1] = 0;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173210
// Status: matching
// Slot 10: forwards to slot 10 of the file object.
HRESULT __stdcall CRiffFile::SetParams(ExtStreamParams * desc) {
	if (this->stream != NULL) {
		return this->stream->SetParams(desc);
	}
	return CO_E_NOTINITIALIZED;
}

// AddRef. Folded into the shared body 0x00177FE0.
ULONG __stdcall CRiffFile::AddRef() {
	return _InterlockedIncrement((long *)&this->refCnt);
}

// Address: 0x00173230
// Status: matching
// Slot 11: forwards to slot 11 of the file object.
HRESULT __stdcall CRiffFile::GetParams(ExtStreamParams * desc) {
	if (this->stream != NULL) {
		return this->stream->GetParams(desc);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173250
// Status: matching
// Slot 12: forwards to slot 12 of the file object.
HRESULT __stdcall CRiffFile::AddRange(FileRangeDesc * desc) {
	if (this->stream != NULL) {
		return this->stream->AddRange(desc);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173270
// Status: matching
// Slot 13: forwards to slot 13 of the file object.
HRESULT __stdcall CRiffFile::RemoveRange(DWORD a) {
	if (this->stream != NULL) {
		return this->stream->RemoveRange(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173290
// Status: matching
// Slot 14: forwards to slot 14 of the file object.
HRESULT __stdcall CRiffFile::GetStatus(DWORD a) {
	if (this->stream != NULL) {
		return this->stream->GetStatus(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001732B0
// Status: matching
// Slot 15: forwards to slot 15 of the file object.
HRESULT __stdcall CRiffFile::Poll(DWORD a) {
	if (this->stream != NULL) {
		return this->stream->Poll(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001732D0
// Status: matching
// Slot 16: forwards to slot 16 of the file object.
HRESULT __stdcall CRiffFile::Finish() {
	if (this->stream != NULL) {
		return this->stream->Finish();
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001732F0
// Status: matching
// Slot 17: forwards to slot 17 of the file object.
HRESULT __stdcall CRiffFile::SetRunning(DWORD a) {
	if (this->stream != NULL) {
		return this->stream->SetRunning(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Slot 5: forwards to the seek of the file object. Folded into the shared body 0x001773A0.
HRESULT __stdcall CRiffFile::Seek(int offset, DWORD origin) {
	if (this->stream != NULL) {
		return this->stream->Seek(offset, origin);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173370
// Status: matching
// Anything but IUnknown and the interfaces of the reader goes to the outer object.
inline HRESULT __stdcall CRiffFile::FindInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CRiffFile) || SameIID(riid, &IID_IFileStream)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x00173310
// Status: matching
// Releases the chunk tree, the file object and the outer object.
CRiffFile::~CRiffFile() {
	if (this->chunks != NULL) {
		this->chunks->Release();
		this->chunks = NULL;
	}
	if (this->stream != NULL) {
		this->stream->Release();
		this->stream = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_riffObjectCount);
}

// Address: 0x00173420
// Status: matching
// CRiffFile::`scalar_deleting_destructor', generated with the vtable.

// The wave's AddRef and its slots 5 to 8, which forward to the file reader. Each is folded into
// the shared body of the same slot: 0x00177FE0, 0x001773A0, 0x001773C0, 0x001773E0, 0x00177400.
ULONG __stdcall CWave::AddRef() {
	return _InterlockedIncrement((long *)&this->refCnt);
}

HRESULT __stdcall CWave::Seek(int offset, DWORD origin) {
	if (this->reader != NULL) {
		return this->reader->Seek(offset, origin);
	}
	return CO_E_NOTINITIALIZED;
}

HRESULT __stdcall CWave::GetPosition(ULONGLONG * position) {
	if (this->reader != NULL) {
		return this->reader->GetPosition(position);
	}
	return CO_E_NOTINITIALIZED;
}

HRESULT __stdcall CWave::GetLength(ULONGLONG * length) {
	if (this->reader != NULL) {
		return this->reader->GetLength(length);
	}
	return CO_E_NOTINITIALIZED;
}

HRESULT __stdcall CWave::GetName(char * name, DWORD size) {
	if (this->reader != NULL) {
		return this->reader->GetName(name, size);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173440
// Status: matching
CRiffFile::CRiffFile(IUnknown * outer) : outer(outer), refCnt(1), stream(NULL), chunks(NULL) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_riffObjectCount);
}

// ---- the wave CWave ----

// Address: 0x00173480
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CWave::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			delete this;
		}
		return 0;
	}
	return this->refCnt;
}

// The sampler chunk of a wave file with its first loop (0x3C bytes).
struct SamplerChunk {
	DWORD manufacturer;
	DWORD product;
	DWORD samplePeriod;
	DWORD midiUnityNote;
	DWORD midiPitchFraction;
	DWORD smpteFormat;
	DWORD smpteOffset;
	DWORD sampleLoops;
	DWORD samplerData;
	DWORD loopIdentifier;
	DWORD loopType;
	DWORD loopStart;
	DWORD loopEnd;
	DWORD loopFraction;
	DWORD loopPlayCount;
};

// Address: 0x001734B0
// Status: matching
// Quality: stand-in (the loop points and the regions share a union local only to size the frame)
// Opens the file reader on the file, finds the RIFF chunk, checks that it is a WAVE and reads
// the format chunk (kept in a heap block of at least 0x12 bytes), the position and length of the
// data chunk and the loop points of the sampler chunk when there is one (turned into byte
// offsets aligned to the block size), and hands the file object the regions of the data and the
// silence byte. The loop points and the two regions of slot 12 share one stack block in the
// original (a union here), and the sampler block reads the format through the member again:
// both keep the frame at 0xC4 bytes and the format pointer out of the registers.
HRESULT __stdcall CWave::OpenWave(DWORD a, DWORD b, DWORD c, DWORD d, DWORD e) {
	HRESULT hr;
	CRiffChunk * riff;
	CRiffChunk * fmt;
	CRiffChunk * data;
	CRiffChunk * smpl;
	ChunkInfo info;
	WAVEFORMATEX * format;
	union {
		ExtStreamParams loop;
		FileRangeDesc range;
	} desc;
	if (this->reader != NULL) {
		return CO_E_ALREADYINITIALIZED;
	}
	this->reader = new CRiffFile(NULL);
	if (this->reader == NULL) {
		return E_OUTOFMEMORY;
	}
	hr = this->reader->Open(a, b, c, d, e);
	if (hr >= 0) {
		hr = this->reader->FindChunk(FOURCC_RIFF, 0, &riff);
		if (hr >= 0) {
			hr = riff->GetInfo(&info);
			if (hr >= 0) {
				if (info.type == FOURCC_WAVE) {
					hr = riff->FindChunk(FOURCC_fmt, 0, &fmt);
					if (hr >= 0) {
						hr = fmt->GetInfo(&info);
						if (hr >= 0) {
							format = (WAVEFORMATEX *)HeapAlloc(GetProcessHeap(), 0, info.size > sizeof(WAVEFORMATEX) ? info.size : sizeof(WAVEFORMATEX));
							if (format == NULL) {
								hr = E_OUTOFMEMORY;
							} else {
								memset(format, 0, info.size > sizeof(WAVEFORMATEX) ? info.size : sizeof(WAVEFORMATEX));
								hr = fmt->Read(format, info.size, NULL, 0);
								if (hr >= 0) {
									hr = riff->FindChunk(FOURCC_data, 0, &data);
									if (hr >= 0) {
										hr = data->GetInfo(&info);
										if (hr >= 0) {
											this->dataOffset = info.dataOffset;
											this->format = format;
											this->dataLength = info.size;
											this->silence = format->wFormatTag != 1 ? 8 : (format->wBitsPerSample == 8 ? 0x80 : 0);
											if (riff->FindChunk(FOURCC_smpl, 1, &smpl) >= 0) {
												if (smpl->GetInfo(&info) >= 0 && info.size == sizeof(SamplerChunk)) {
													SamplerChunk sampler;
													if (smpl->Read(&sampler, sizeof(sampler), NULL, 0) >= 0) {
														DWORD bits = this->format->wBitsPerSample * this->format->nChannels;
														DWORD start = sampler.loopStart * bits >> 3;
														start = start / this->format->nBlockAlign * this->format->nBlockAlign;
														DWORD end = sampler.loopEnd * bits >> 3;
														end = end / this->format->nBlockAlign * this->format->nBlockAlign;
														memset(&desc.loop, 0, sizeof(desc.loop));
														desc.loop.loopStart = this->dataOffset + start;
														desc.loop.loopEnd = this->dataOffset + end;
														desc.loop.size = sizeof(desc.loop);
														desc.loop.flags = 0x18;
														this->reader->SetParams(&desc.loop);
													}
												}
												if (smpl != NULL) {
													smpl->Release();
													smpl = NULL;
												}
											}
											this->reader->Seek(0, 0);
											desc.range.start_MAYBE = 0;
											desc.range.startHigh_MAYBE = 0;
											desc.range.offset = this->dataOffset;
											desc.range.flags_MAYBE = 0;
											desc.range.silence = this->silence;
											this->reader->AddRange(&desc.range);
											desc.range.start_MAYBE = this->dataOffset + this->dataLength;
											desc.range.startHigh_MAYBE = 0;
											desc.range.offset = 0;
											desc.range.flags_MAYBE = 0;
											desc.range.silence = this->silence;
											this->reader->AddRange(&desc.range);
											ExtStreamParams region;
											memset(&region, 0, sizeof(region));
											region.silence = this->silence;
											region.size = sizeof(region);
											region.flags = 0xA0;
											region.blockAlign = 0x800;
											this->reader->SetParams(&region);
										}
										if (data != NULL) {
											data->Release();
											data = NULL;
										}
									}
								}
								if (hr < 0) {
									HeapFree(GetProcessHeap(), 0, format);
									this->format = NULL;
								}
							}
						}
						if (fmt != NULL) {
							fmt->Release();
							fmt = NULL;
						}
					}
				} else {
					hr = E_FAIL;
				}
			}
			if (riff != NULL) {
				riff->Release();
				riff = NULL;
			}
		}
		if (hr >= 0) {
			return hr;
		}
	}
	if (this->reader != NULL) {
		this->reader->Release();
		this->reader = NULL;
	}
	return hr;
}

// Address: 0x001738D0
// Status: matching
// Slot 21: hands out the format and the position and length of the data.
HRESULT __stdcall CWave::GetFormat(WAVEFORMATEX * * format, DWORD * dataOffset, DWORD * dataLength) {
	if (this->reader != NULL) {
		if (format != NULL) {
			*format = this->format;
		}
		if (dataOffset != NULL) {
			*dataOffset = this->dataOffset;
		}
		if (dataLength != NULL) {
			*dataLength = this->dataLength;
		}
		return S_OK;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173910
// Status: matching
// Slot 18: forwards to slot 18 of the file reader.
HRESULT __stdcall CWave::EnumChunks(DWORD id, DWORD flags, ChunkCallback callback, DWORD param) {
	if (this->reader != NULL) {
		return this->reader->EnumChunks(id, flags, callback, param);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173930
// Status: matching
// Slot 19: forwards to slot 19 of the file reader.
HRESULT __stdcall CWave::FindChunk(DWORD id, DWORD flags, CRiffChunk * * out) {
	if (this->reader != NULL) {
		return this->reader->FindChunk(id, flags, out);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173950
// Status: matching
// Slot 4: reads from the file reader. Without a count of bytes done the read must be complete
// (flag 0x10); for a format that is not PCM the flag 4 becomes 0x40.
HRESULT __stdcall CWave::Read(void * buffer, DWORD size, DWORD * done, DWORD flags) {
	if (this->reader != NULL) {
		if (buffer != NULL && size != 0) {
			if (done == NULL) {
				flags |= 0x10;
			}
			if (this->format->wFormatTag != 1 && (flags & 4)) {
				flags |= 0x40;
			}
			return this->reader->Read(buffer, size, done, flags);
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x001739C0
// Status: matching
// Slot 20: forwards to slot 20 of the file reader.
HRESULT __stdcall CWave::ForwardNotImplemented(DWORD a) {
	if (this->reader != NULL) {
		return this->reader->NotImplemented(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173A40
// Status: matching
inline HRESULT __stdcall CWave::FindInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CWave) || SameIID(riid, &IID_CRiffFile) || SameIID(riid, &IID_IFileStream)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// Address: 0x001739E0
// Status: matching
// Releases the file reader, frees the format and releases the outer object.
CWave::~CWave() {
	if (this->reader != NULL) {
		this->reader->Release();
		this->reader = NULL;
	}
	if (this->format != NULL) {
		HeapFree(GetProcessHeap(), 0, this->format);
		this->format = NULL;
	}
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_riffObjectCount);
}

// Address: 0x00173B10
// Status: matching
// CWave::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00173B30
// Status: matching
CWave::CWave(IUnknown * outer) : outer(outer), refCnt(1), reader(NULL), format(NULL), dataLength(0), dataOffset(0), silence(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	_InterlockedIncrement(&g_riffObjectCount);
}

// ---- the chunk CRiffChunk ----

// Address: 0x00174310
// Status: matching
// The header is zeroed with memset (`lea eax, [esi+0x18]; xor edx, edx` and the stores through
// eax), not field by field.
CRiffChunk::CRiffChunk(IUnknown * outer) : outer(outer), refCnt(1), stream(NULL), parent(NULL), position(0) {
	if (this->outer != NULL) {
		this->outer->AddRef();
	}
	memset(&this->info, 0, sizeof(this->info));
	_InterlockedIncrement(&g_riffObjectCount);
}

// Address: 0x001743B0
// Status: matching
// Removes the children, releases the outer object; the list goes with the members.
CRiffChunk::~CRiffChunk() {
	this->RemoveChild(NULL);
	if (this->outer != NULL) {
		this->outer->Release();
		this->outer = NULL;
	}
	_InterlockedDecrement(&g_riffObjectCount);
}

// Address: 0x00173B80
// Status: matching
// Release: the last reference deletes the object through the scalar deleting destructor.
ULONG __stdcall CRiffChunk::Release() {
	if (_InterlockedDecrement((long *)&this->refCnt) == 0) {
		if (this != NULL) {
			delete this;
		}
		return 0;
	}
	return this->refCnt;
}

// Address: 0x00173BB0
// Status: matching
// Reads the header of the chunk at the position of the stream: code and size (8 bytes), for a
// RIFF or LIST chunk the form type too; checks that the codes are four non zero characters and that
// the data ends inside the file. This does not use the object.
HRESULT __stdcall CRiffChunk::ReadChunkInfo(IFileStream * stream, ChunkInfo * info) {
	HRESULT hr;
	ULONGLONG position;
	ULONGLONG length;
	const BYTE * id;
	const BYTE * type;
	memset(info, 0, sizeof(*info));
	hr = stream->Read(info, 8, NULL, 0);
	if (hr == 0) {
		hr = stream->GetPosition(&position);
		if (hr >= 0) {
			hr = stream->GetLength(&length);
			if (hr >= 0) {
				info->dataOffset = (DWORD)position;
				if (info->id == FOURCC_RIFF || info->id == FOURCC_LIST) {
					hr = stream->Read(&info->type, 4, NULL, 0);
				}
				if (hr >= 0) {
					id = info->id != 0 ? (const BYTE *)&info->id : NULL;
					type = info->type != 0 ? (const BYTE *)&info->type : NULL;
					if (position + info->size > length || id == NULL
						|| ((info->id == FOURCC_RIFF || info->id == FOURCC_LIST) && type == NULL)
						|| info->size == 0
						|| id[0] == 0 || id[1] == 0 || id[2] == 0 || id[3] == 0
						|| (type != NULL && (type[0] == 0 || type[1] == 0 || type[2] == 0 || type[3] == 0))) {
						hr = 0x8007000B;
					}
				}
			}
		}
	} else if (hr == 1) {
		hr = 0x8007000B;
	}
	return hr;
}

// Address: 0x00174550
// Status: matching
// Reads the children of a chunk that holds a list (RIFF, LIST): while the stream position is
// inside the data (length bytes from where it starts) it makes a chunk, lets it read itself from
// the stream (slot 3) and appends it. Any failure removes all the children again.
HRESULT __stdcall CRiffChunk::ReadChildren(IFileStream * stream, DWORD length) {
	ULONGLONG start;
	ULONGLONG position;
	HRESULT hr = stream->GetPosition(&start);
	if (hr != 0) {
		return hr;
	}
	position = start;
	do {
		hr = stream->GetPosition(&position);
		if (hr != 0) {
			goto fail;
		}
		if (position < start + length) {
			CRiffChunk * child = new CRiffChunk(NULL);
			if (child == NULL) {
				hr = E_OUTOFMEMORY;
				goto fail;
			}
			hr = child->ReadChunk(stream, this);
			if (hr >= 0) {
				child->AddRef();
				this->children.push_back(child);
			}
			child->Release();
			if (hr != 0) {
				goto fail;
			}
		}
	} while (position < start + length);
	return hr;
fail:
	if (hr < 0) {
		this->RemoveChild(NULL);
	}
	return hr;
}

// Address: 0x001746E0
// Status: matching
// Slot 3: takes the stream, reads the header of the chunk and then either the children (a
// RIFF or LIST chunk, read by 0x00174550) or skips the data (padded to an even size).
HRESULT __stdcall CRiffChunk::ReadChunk(IFileStream * stream, CRiffChunk * parent) {
	HRESULT hr;
	if (this->stream != NULL) {
		hr = CO_E_ALREADYINITIALIZED;
	} else if (stream != NULL) {
		hr = this->ReadChunkInfo(stream, &this->info);
		if (hr >= 0) {
			if (this->info.type) {
				hr = this->ReadChildren(stream, this->info.size - 4);
			} else {
				DWORD size = this->info.size + (this->info.size & 1);
				hr = stream->Seek(size, 1);
			}
			if (hr >= 0) {
				this->parent = parent;
				this->stream = stream;
			}
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// Address: 0x00173CF0
// Status: matching
// Slot 8: sets the read position (origin 0 start, 1 current, 2 end of the data), not below 0.
HRESULT __stdcall CRiffChunk::Seek(int offset, DWORD origin) {
	ChunkInfo info;
	HRESULT hr = this->GetInfo(&info);
	if (hr < 0) {
		return hr;
	}
	if (origin == 0) {
		this->position = offset;
		if (this->position < 0) {
			this->position = 0;
		}
		return S_OK;
	}
	if (origin == 1) {
		this->position += offset;
		if (this->position < 0) {
			this->position = 0;
		}
		return S_OK;
	}
	if (origin == 2) {
		this->position = offset + info.size;
		if (this->position < 0) {
			this->position = 0;
		}
		return S_OK;
	} else {
		return E_INVALIDARG;
	}
}

// Address: 0x00173D70
// Status: matching
// Slot 9: hands out the read position; S_OK while there is data left, S_FALSE at the end.
HRESULT __stdcall CRiffChunk::GetPosition(int * position) {
	ChunkInfo info;
	HRESULT hr = this->GetInfo(&info);
	if (hr < 0) {
		return hr;
	}
	if (position != NULL) {
		*position = this->position;
	}
	return this->position >= (int)info.size;
}

// Address: 0x00173DB0
// Status: matching
// Slot 10: reads from the data of the chunk at the read position (flag 8 starts at the
// beginning). With flag 0x10 a short read is filled up with the silence byte of the file object.
HRESULT __stdcall CRiffChunk::Read(void * buffer, DWORD size, DWORD * done, DWORD flags) {
	int count;
	ChunkInfo info;
	ExtStreamParams desc;
	DWORD read;
	HRESULT hr;
	HRESULT result = this->GetInfo(&info);
	if (result >= 0) {
		if (flags & 8) {
			this->position = 0;
			flags &= ~8;
		}
		result = this->stream->Seek(this->position + info.dataOffset, 0);
		if (result < 0) {
			return result;
		}
		count = size < info.size ? size : info.size;
		hr = this->stream->Read(buffer, count, &read, flags);
		if (hr < 0) {
			return hr;
		} else {
			this->position += read;
			if ((flags & 0x10) && read < size) {
				IFileStream * stream = this->stream;
				DWORD missing = size - read;
				memset(&desc, 0, sizeof(desc));
				desc.size = sizeof desc;
				desc.flags = 0x20;
				hr = stream->GetParams(&desc);
				if (hr >= 0) {
					memset(((BYTE *)buffer) + read, desc.silence, missing);
					read += missing;
				}
			}
			if (done != NULL) {
				*done = read;
			}
			return hr;
		}
	}
	return result;
}

// Address: 0x00173ED0
// Status: matching
// Slot 7: hands out the parent chunk (with a reference); S_FALSE without one.
HRESULT __stdcall CRiffChunk::GetParent(CRiffChunk * * out) {
	if (this->stream != NULL) {
		if (out != NULL) {
			if (this->parent != NULL) {
				this->parent->AddRef();
				*out = this->parent;
				return S_OK;
			}
			*out = NULL;
			return S_FALSE;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// The wave's slot 17: forwards to slot 17 of the file reader. Folded into CRiffFile::SetRunning
// (0x001732F0).
HRESULT __stdcall CWave::SetRunning(DWORD a) {
	if (this->reader != NULL) {
		return this->reader->SetRunning(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173F30
// Status: matching
HRESULT __stdcall CRiffChunk::QueryInterface(const IID * riid, void * * ppvObject) {
	HRESULT hr;
	if (SameIID(riid, &IID_IUnknown) || SameIID(riid, &IID_CRiffChunk)) {
		*ppvObject = this;
		this->AddRef();
		hr = S_OK;
	} else if (this->outer != NULL) {
		hr = this->outer->QueryInterface(*riid, ppvObject);
	} else {
		*ppvObject = NULL;
		hr = E_NOINTERFACE;
	}
	return hr;
}

// The wave's slots 16 and 15: forward to the same slots of the file reader. Folded into
// CRiffFile::Finish (0x001732D0) and CRiffFile::Poll (0x001732B0).
HRESULT __stdcall CWave::Finish() {
	if (this->reader != NULL) {
		return this->reader->Finish();
	}
	return CO_E_NOTINITIALIZED;
}

HRESULT __stdcall CWave::Poll(DWORD a) {
	if (this->reader != NULL) {
		return this->reader->Poll(a);
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00173FC0
// Status: matching
// Slot 6: hands out the header. A chunk that has no size (a container made by the program) gets
// the sum of its children: data, the header of 8 bytes and a pad byte for odd sizes, 4 bytes
// more for the form type.
HRESULT __stdcall CRiffChunk::GetInfo(ChunkInfo * info) {
	ChunkInfo childInfo;
	if (this->stream != NULL) {
		if (this->info.size == 0) {
			for (ChunkIt it = this->children.begin(); it != this->children.end(); ++it) {
				CRiffChunk * child = *it;
				if (child->GetInfo(&childInfo) >= 0) {
					if (childInfo.size & 1) {
						this->info.size++;
					}
					this->info.size += childInfo.size + 8;
				}
			}
			if (this->children.size() != 0) {
				this->info.size += 4;
			}
		}
		if (info != NULL) {
			*info = this->info;
			return S_OK;
		}
		return E_INVALIDARG;
	}
	return CO_E_NOTINITIALIZED;
}

// Address: 0x00174060
// Status: matching
// One result variable with nested ifs, one return, and a break out of the loop give the lazy
// pushes of the original. A const member: see the note on the order at the top of the file.
// Slot 4: calls the callback for the chunks with the code (any with 0), the chunk itself first;
// with flag 1 the children are searched through their own slot 4. It stops at the first
// callback that returns 0 and returns 1 then.
HRESULT __stdcall CRiffChunk::EnumChunks(DWORD id, DWORD flags, ChunkCallback callback, DWORD param) const {
	HRESULT hr;
	if (this->stream != NULL) {
		if (callback != NULL) {
			if (id == 0 || id == this->info.id) {
				hr = !callback((CRiffChunk *)this, param);
			} else {
				hr = 0;
			}
			if (hr == 0) {
				ChunkList::const_iterator it = this->children.begin();
				if (it != this->children.end()) {
					DWORD recurse = flags & 1;
					do {
						CRiffChunk * child = *it;
						if (recurse) {
							hr = child->EnumChunks(id, flags, callback, param);
						} else if (id == 0 || id == child->info.id) {
							hr = !callback(child, param);
						}
						if (hr != 0) {
							break;
						}
						++it;
					} while (it != this->children.end());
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

// Address: 0x00174120
// Status: matching
// The loop has the shape of slot 4 (0x00174060): the iterator tested once before a do-while, one
// result variable and a single return; the flag is tested in the loop (the compiler hoists it
// into a stack slot itself).
// Slot 5: finds the chunk with the code (this one, a child, with flag 1 any below) and hands it
// out with a reference; DIERR_OBJECTNOTFOUND when there is none.
HRESULT __stdcall CRiffChunk::FindChunk(DWORD id, DWORD flags, CRiffChunk * * out) {
	HRESULT hr;
	if (this->stream != NULL) {
		if (id != 0 && out != NULL) {
			if (id == this->info.id) {
				this->AddRef();
				*out = this;
				hr = S_OK;
			} else {
				hr = DIERR_OBJECTNOTFOUND;
				ChunkIt it = this->children.begin();
				if (it != this->children.end()) {
					do {
						CRiffChunk * child = *it;
						if (flags & 1) {
							hr = child->FindChunk(id, flags, out);
						} else if (id == child->info.id) {
							child->AddRef();
							*out = child;
							hr = S_OK;
							break;
						}
						if (hr == 0) {
							break;
						}
						++it;
					} while (it != this->children.end());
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

// Address: 0x001741E0
// Status: matching
// Symbol: ?erase@?$list@PAUCRiffChunk@@V?$allocator@PAUCRiffChunk@@@std@@@std@@QAE?AViterator@12@V312@@Z

// Address: 0x00174220
// Status: matching
// Symbol: ?_Buynode@?$list@PAUCRiffChunk@@V?$allocator@PAUCRiffChunk@@@std@@@std@@IAEPAU_Node@?$_List_nod@PAUCRiffChunk@@V?$allocator@PAUCRiffChunk@@@std@@@2@XZ

// Address: 0x00174760
// Status: matching
// Slot 11: moves the child `b` of a RIFF or LIST chunk to follow the child `a` (to the front when
// `a` is this chunk, to the end when it is NULL). The chunk loses its size. The first two cases
// erase and relink inline; the third finds both nodes and uses 0x001741E0 and 0x00174510.
HRESULT __stdcall CRiffChunk::MoveChild(CRiffChunk * a, CRiffChunk * b) {
	HRESULT hr;
	if (this->info.id != FOURCC_RIFF && this->info.id != FOURCC_LIST) {
		hr = E_FAIL;
	} else {
		if (b != NULL) {
			if (a == this) {
				for (ChunkIt it = this->children.begin(); it != this->children.end(); ++it) {
					if (*it == b) {
						this->children.erase(it);
						break;
					}
				}
				this->children.push_front(b);
				hr = S_OK;
				this->info.size = 0;
			} else if (a == NULL) {
				for (ChunkIt it = this->children.begin(); it != this->children.end(); ++it) {
					if (*it == b) {
						this->children.erase(it);
						break;
					}
				}
				this->children.push_back(b);
				hr = S_OK;
				this->info.size = 0;
			} else if (a != b) {
				ChunkIt nodeA;
				ChunkIt nodeB;
				hr = (HRESULT)0x800710D8L;
				for (ChunkIt it = this->children.begin(); it != this->children.end(); ++it) {
					if (*it == a) {
						nodeA = it;
					} else if (*it == b) {
						nodeB = it;
					}
					if (nodeA != ChunkIt() && nodeB != ChunkIt()) {
						hr = S_OK;
						b->AddRef();
						this->children.erase(nodeB);
						this->children.insert(++nodeA, b);
						this->info.size = 0;
						break;
					}
				}
			} else {
				hr = S_OK;
			}
		} else {
			hr = E_INVALIDARG;
		}
	}
	return hr;
}

// Address: 0x00174240
// Status: matching
// Slot 12: removes a child (releasing it) or, with NULL, all of them. The chunk loses its size.
// The result is DIERR_OBJECTNOTFOUND when a child was given, found or not: the original returns
// the constant it preset for the failure. One result variable for both branches keeps that
// constant in a register (ebx); the loops compare against end() each time (head reloaded).
HRESULT __stdcall CRiffChunk::RemoveChild(CRiffChunk * child) {
	HRESULT hr;
	if (child != NULL) {
		hr = DIERR_OBJECTNOTFOUND;
		for (ChunkIt it = this->children.begin(); it != this->children.end(); ++it) {
			if (*it == child) {
				child->Release();
				this->children.erase(it);
				this->info.size = 0;
				break;
			}
		}
	} else {
		for (ChunkIt it = this->children.begin(); it != this->children.end(); ++it) {
			CRiffChunk * item = *it;
			if (item != NULL) {
				item->Release();
				*it = NULL;
			}
		}
		this->children.clear();
		this->info.size = 0;
		hr = S_OK;
	}
	return hr;
}

// Address: 0x00174440
// Status: matching
// CRiffChunk::`scalar_deleting_destructor', generated with the vtable.

// Address: 0x00174460
// Status: matching
// Symbol: ?_Incsize@?$list@PAUCRiffChunk@@V?$allocator@PAUCRiffChunk@@@std@@@std@@IAEXI@Z

// Address: 0x00174510
// Status: matching
// Symbol: ?insert@?$list@PAUCRiffChunk@@V?$allocator@PAUCRiffChunk@@@std@@@std@@QAE?AViterator@12@V312@ABQAUCRiffChunk@@@Z

extern const IID IID_IFileStream;

// Address: 0x001E3CF0
extern const IID IID_CWave = { 0x588211a3, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E3D00
extern const IID IID_CRiffChunk = { 0x588211a2, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x0, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E3D10
extern const IID IID_CRiffFile = { 0x588211a1, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x00, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x001E3D20
extern const IID CLSID_SoundLibrary = { 0x588211a0, 0xf18c, 0x11d2, { 0x8d, 0x16, 0x00, 0x10, 0x5a, 0x6b, 0x71, 0x66 } };

// Address: 0x002651A4
LONG g_riffObjectCount = 0;

// The server lock count beside the object count; the factory's LockServer counts in g_streamSoundLockCount.
// Address: 0x002651A8
LONG g_riffServerLocks_MAYBE = 0;
