/* MUSASHI 0x00156D60-: CDrawFactory (the factory object CreateDrawFactory makes) and the classes
that follow it in the same object: the quad CQuad (vtable 0x001E141C), the quad list
CQuadBatch (0x001E144C), the list base CMeshList (0x001E1478) and its derived class
CShadowList (0x001E1498).
The object does not end at 0x0015802F: the vtables 0x001E141C-0x001E1498 and CDrawFactory's
(0x001E13F0) point into 0x00158030-0x0015AE70 (the other slots of CShadowList and
CQuadBatch, CDrawFactory's methods) and the code 0x00157F50 calls the registry functions
0x00159E90/0x00159F30 that those methods share.
The shared bodies in the vtable of CMeshList (AddRef 0x001532F0, Release 0x0014D080,
the stubs 0x00157F10/0x00157F20/0x00157F30) are inline virtuals, verified by content. 0x00157F40
(CMeshList::~CMeshList) stores only the vtable and returns nothing, so it
is the destructor of the base (the derived classes' destructors call it), not a constructor.
0x00158030-0x0015904F: the factories CDrawFactory::CreateList, CDrawFactory::CreateDrawBuffer and CDrawFactory::CreateVectorBuffer make three
families of objects (vtables 0x001E1498/0x001E14B8, 0x001E1508/0x001E1538/0x001E1568 and
0x001E15C0/0x001E15E8, over the bases 0x001E1478, 0x001E14D8 and 0x001E1598); every vtable is emitted by
the inline constructors in the factories and the slots in the next range (0x0015AD10-0x0015C6E0) are
declared in the hpp. A derived class's override carries the base
slot's name. The derived destructors are
explicit (the factories' failure paths store both vtables). Static functions 0x00157E20 and 0x00157E80
get register conventions from their callers in CShadowList::MakeEntry. The Release at 0x00159050 (two classes,
one folded body) lies in the next range but is defined here because the vtables need it.
0x00159050-0x0015A1BF: the factories CDrawFactory::CreateQuadBuffer and CreateEntryList make two more
families: the quad buffers CQuadBuffer (vtable 0x001E1610: a vertex buffer of quads with a
read-only system memory copy of 0x60 byte blocks, CreateBuffers sets it up) and the lists
CBufferEntryList (vtable 0x001E1640: entries of 0x20 bytes, each a vertex buffer with a memory block;
its slots lock, unlock and draw the entries and set up the texture stages). Their vtables are
emitted by the inline constructors in the factories like the others; slot 1 (0x0014E1F0), slot 5
(0x001583F0) and slot 25 (0x00165400) of CBufferEntryList are bodies shared with other classes and are
defined inline; the slots in the next range are declared in the hpp.
Compiler facts used here: VC7 puts the "positive" arm of a test first and the error return in a block at
the end (write `if (ok) {...; return 0;} return error;`); a local whose address is taken can live
in the dead slot of a parameter, and a second variable with its own declaration gets another dead
slot (RefillCopy needs two variables for the two VirtualProtect results).
*/
#include "fold_CDrawBuffer.h"
#include "CDrawBuffer.hpp"

#include <x86intrin.h>

static inline BOOL SameIID(const IID * a, const IID * b) {
	return memcmp(a, b, sizeof(IID)) == 0;
}

// Address: 0x00156D60
// Status: matching
HRESULT __stdcall CDrawFactory::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &CDrawFactory::iid) || SameIID(riid, &IID_IUnknown)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x00156DC0
// Status: matching
ULONG __stdcall CDrawFactory::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->Shutdown();
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x00156DF0
// Status: matching
// Makes the factory object, asks it for its interface (which takes the reference) and initializes it
// with the graphics object.
HRESULT __stdcall CreateDrawFactory(CMGameGL * graphics, CDrawFactory * * out) {
	CDrawFactory * com = new CDrawFactory;
	if (com != NULL) {
		HRESULT res = com->QueryInterface(&CDrawFactory::iid, (void * *)out);
		if (res >= 0) {
			res = com->Setup(graphics);
			if (res >= 0) {
				return 0;
			}
		}
		delete com;
		*out = NULL;
		return res;
	}
	*out = NULL;
	return 0x8007000E;
}


// Address: 0x00156E70
// Status: matching
// The lock result is kept in `res` and tested again after the fill to choose the return: a result that is
// read twice is compared with the zero register (`cmp eax, edi`) as in the original, where a single
// test of the call gives `test eax, eax`. The second test folds away.
// Sets the object up as a quad of the given size on the texture `textureIndex` of the graphics
// object: loads the (render target) texture, makes the view of it and a vertex buffer of four
// vertices (x, y, z, rhw, colour, 0, u, v) that cover size by size pixels, and registers the
// object. A failed lock returns the result of the buffer creation (zero): the original returns
// the result before the lock, not the lock's.
HRESULT __stdcall InitQuad(CQuad * self, int textureIndex, UINT size, DWORD unused) {
	if (g_drawGraphics->isTextureFormatSupported(3)) {
		TextureDesc desc;
		desc.data = NULL;
		desc.dimensions = size;
		desc.flags = 0x20803;
		desc.levels = 0;
		HRESULT hr = g_drawGraphics->LoadTexture(textureIndex, &desc);
		if (hr >= 0) {
			CSurfaceBase * view = NULL;
			hr = g_drawGraphics->CreateSurface(0, 0, textureIndex, 2, (CSurface * *)&view);
			if (hr >= 0) {
				CVertexBuffer * buffer = NULL;
				hr = g_drawGraphics->CreateBuffers(0x1C4, 4, 0, 0, &buffer);
				if (hr >= 0) {
					QuadVertexRec * vertex = NULL;
					HRESULT res = buffer->LockVertices((BYTE * *)&vertex, 0);
					if (res >= 0) {
						float z = g_drawGraphics->ProjectDepth(1.0f);
						float w = g_drawGraphics->ProjectRhw(1.0f);
						for (UINT i = 0; i < 4; i++) {
							vertex->x = (i & 1) ? 0.0f : (float)size;
							vertex->y = (i & 2) ? 0.0f : (float)size;
							vertex->z = z;
							vertex->w = w;
							vertex->color = 0xFFFFFFFF;
							vertex->reserved = 0;
							vertex->u = (i & 1) ? 0.0f : (float)size;
							vertex->v = (i & 2) ? 0.0f : (float)size;
							vertex++;
						}
						buffer->UnlockVertices();
						self->vertexBuffer = buffer;
						self->surface = view;
						self->textureIndex = textureIndex;
						self->size = (float)size;
						view->Fill(0);
						AddToRegistry(self->storage, self);
					}
					if (res >= 0) {
						return 0;
					}
				}
			}
		}
		return hr;
	}
	return 0x80004002;
}
// Address: 0x001570B0
// Status: matching
// Releases the vertex buffer (until its count is zero) and the texture and unregisters the object.
void __stdcall ReleaseQuad(CQuad * self) {
	self->FreeRecords();
	if (self->vertexBuffer != NULL) {
		while (self->vertexBuffer->Release() != 0) {}
		self->vertexBuffer = NULL;
	}
	g_drawGraphics->freeOneOrAllOfSomeTextureArray(self->textureIndex);
	RemoveFromRegistry(self->storage, self);
}

// CQuadDrawBuffer's slot 4: folded into the shared body 0x0014D080.
DWORD __stdcall CQuadDrawBuffer::EndWrite() {
	return 0;
}

// Frees an entry's vertex buffer and memory: folded into the shared body 0x001583F0.
void __stdcall CBufferEntryList::FreeEntry(BufferEntry * entry) {
	if (entry->buffer != NULL) {
		while (entry->buffer->Release() != 0) {}
		entry->buffer = NULL;
	}
	if (entry->data != NULL) {
		VirtualFree(entry->data, 0, MEM_RELEASE);
		entry->data = NULL;
	}
}

// Stores the two words: folded into the shared body 0x00165400.
HRESULT __stdcall CBufferEntryList::SetMemory(DWORD vertexData, DWORD indexData) {
	this->vertexMemory = vertexData;
	this->indexMemory = indexData;
	return 0;
}

// Address: 0x00157100
// Status: matching
// Fills the table of 256 rows of eight words: bit n of the row number, counted from the top, selects
// the colour (the 15 bit colour made from the 24 bit one, alpha set) or zero for word n, so a row
// is the eight pixels of one byte of a one bit image. The last argument says whether the image is
// inverted (+0x1038, bit 0).
HRESULT __stdcall CQuad::FillBitRowTable(DWORD color, DWORD inverted) {
	WORD pixel = (WORD)(((color >> 9) & 0xFC00) | ((color >> 6) & 0x3E0) | ((color >> 3) & 0x1F) | 0x8000);
	WORD * row = this->bitRows[0];
	for (UINT i = 0; i < 0x100; i++) {
		row[0] = (i & 0x80) ? pixel : 0;
		row[1] = (i & 0x40) ? pixel : 0;
		row[2] = (i & 0x20) ? pixel : 0;
		row[3] = (i & 0x10) ? pixel : 0;
		row[4] = (i & 0x08) ? pixel : 0;
		row[5] = (i & 0x04) ? pixel : 0;
		row[6] = (i & 0x02) ? pixel : 0;
		row[7] = (i & 0x01) ? pixel : 0;
		row += 8;
	}
	this->inverted = inverted & 1;
	return 0;
}

// Address: 0x001571E0
// Status: matching
// Sets the depth, reciprocal w and colour of the four vertices of the quad.
HRESULT __stdcall CQuad::SetQuadDepth(DWORD color, float depth) {
	float z = g_drawGraphics->ProjectDepth(depth);
	float w = g_drawGraphics->ProjectRhw(depth);
	QuadVertexRec * vertex = NULL;
	HRESULT hr = this->vertexBuffer->LockVertices((BYTE * *)&vertex, 0);
	if (hr >= 0) {
		vertex[0].z = z;
		vertex[0].w = w;
		vertex[0].color = color;
		vertex[1].z = z;
		vertex[1].w = w;
		vertex[1].color = color;
		vertex[2].z = z;
		vertex[2].w = w;
		vertex[2].color = color;
		vertex[3].z = z;
		vertex[3].w = w;
		vertex[3].color = color;
		this->vertexBuffer->UnlockVertices();
		return 0;
	}
	return hr;
}

// Address: 0x001572D0
// Status: matching
// Locks the surface of the texture for DrawString.
HRESULT __stdcall CQuad::LockSurface() {
	return this->surface->Lock(&this->bits, &this->pitch, 0);
}

// Address: 0x00157300
// Status: matching
void __stdcall CQuad::UnlockSurface() {
	this->surface->Unlock();
}

// Address: 0x00157320
// Status: matching
// Draws the quad: the vertices take the corners of the destination rectangle as positions and the
// corners of the source rectangle (the whole texture when it is null) as texture coordinates.
HRESULT __stdcall CQuad::DrawQuad(const RECT * dest, const RECT * source) {
	QuadVertexRec * vertex = NULL;
	HRESULT hr = this->vertexBuffer->LockVertices((BYTE * *)&vertex, 0);
	if (hr >= 0) {
		float left, top, right, bottom;
		if (source != NULL) {
			left = (float)source->left;
			top = (float)source->top;
			right = (float)source->right;
			bottom = (float)source->bottom;
		} else {
			top = 0.0f;
			left = 0.0f;
			right = bottom = this->size;
		}
		float destLeft = (float)dest->left;
		float destTop = (float)dest->top;
		float destRight = (float)dest->right;
		float destBottom = (float)dest->bottom;
		vertex[0].x = destLeft;
		vertex[0].y = destTop;
		vertex[0].u = left;
		vertex[0].v = top;
		vertex[1].x = destRight;
		vertex[1].y = destTop;
		vertex[1].u = right;
		vertex[1].v = top;
		vertex[2].x = destLeft;
		vertex[2].y = destBottom;
		vertex[2].u = left;
		vertex[2].v = bottom;
		vertex[3].x = destRight;
		vertex[3].y = destBottom;
		vertex[3].u = right;
		vertex[3].v = bottom;
		this->vertexBuffer->UnlockVertices();
		g_drawGraphics->SetAddressMode(0, 0);
		g_drawGraphics->setTextureByIndex(0, this->textureIndex);
		this->vertexBuffer->SetStreamSource(0);
		this->vertexBuffer->SelectVertexShader();
		this->vertexBuffer->DrawTriangleStrip(2);
		g_drawGraphics->setTextureByIndex(0, -1);
		g_drawGraphics->SetAddressMode(0, 1);
		hr = 0;
	}
	return hr;
}

// Address: 0x001574C0
// Status: matching
// The same with the destination given by its top left corner: the rectangle keeps the size of the
// source rectangle. The original reads the source rectangle even when it is null.
HRESULT __stdcall CQuad::DrawQuadAt(int x, int y, const RECT * source) {
	QuadVertexRec * vertex = NULL;
	HRESULT hr = this->vertexBuffer->LockVertices((BYTE * *)&vertex, 0);
	if (hr >= 0) {
		float left, top, right, bottom;
		if (source != NULL) {
			left = (float)source->left;
			top = (float)source->top;
			right = (float)source->right;
			bottom = (float)source->bottom;
		} else {
			top = 0.0f;
			left = 0.0f;
			right = bottom = this->size;
		}
		float destLeft = (float)x;
		float destTop = (float)y;
		float destRight = (float)((source->right - source->left) + x);
		float destBottom = (float)((source->bottom - source->top) + y);
		vertex[0].x = destLeft;
		vertex[0].y = destTop;
		vertex[0].u = left;
		vertex[0].v = top;
		vertex[1].x = destRight;
		vertex[1].y = destTop;
		vertex[1].u = right;
		vertex[1].v = top;
		vertex[2].x = destLeft;
		vertex[2].y = destBottom;
		vertex[2].u = left;
		vertex[2].v = bottom;
		vertex[3].x = destRight;
		vertex[3].y = destBottom;
		vertex[3].u = right;
		vertex[3].v = bottom;
		this->vertexBuffer->UnlockVertices();
		g_drawGraphics->SetAddressMode(0, 0);
		g_drawGraphics->setTextureByIndex(0, this->textureIndex);
		this->vertexBuffer->SetStreamSource(0);
		this->vertexBuffer->SelectVertexShader();
		this->vertexBuffer->DrawTriangleStrip(2);
		g_drawGraphics->setTextureByIndex(0, -1);
		g_drawGraphics->SetAddressMode(0, 1);
		hr = 0;
	}
	return hr;
}

// Address: 0x00157680
// Status: matching
CQuad::CQuad() {
	this->vertexBuffer = NULL;
	this->surface = NULL;
	this->textureIndex = 0;
	this->size = 1.0f;
	memset(this->storage, 0, sizeof(this->storage));
	this->bitRows = (WORD (*)[8])(((DWORD)this + 0x13) & 0xFFFFFFF0);
	this->data = NULL;
	this->count = 0;
	this->bits = NULL;
	this->pitch = 0;
	this->inverted = 0;
	this->refCnt = 0;
}

// Address: 0x001576F0
// Status: matching
ULONG __stdcall CQuad::AddRef() {
	return ++this->refCnt;
}

// Address: 0x00157710
// Status: matching
// Makes a quad, asks it for its interface (which takes the reference) and sets it up.
HRESULT __stdcall CDrawFactory::CreateQuad(int textureIndex, UINT size, DWORD unused, CQuad * * out) {
	CQuad * quad = new CQuad;
	if (quad != NULL) {
		HRESULT res = quad->QueryInterface(&g_iidCQuad, (void * *)&quad);
		if (res >= 0) {
			res = InitQuad(quad, textureIndex, size, unused);
			if (res >= 0) {
				*out = quad;
				return 0;
			}
		}
		delete quad;
		*out = NULL;
		return res;
	}
	*out = NULL;
	return 0x8007000E;
}

// Address: 0x001577C0
// Status: matching
HRESULT __stdcall CQuad::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidCQuad)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Committed, zeroed memory (null when the allocation fails)
static inline void * AllocateZeroed(UINT size) {
	void * memory = VirtualAlloc(NULL, size, 0x3000, 4);
	if (memory != NULL) {
		memset(memory, 0, size);
	}
	return memory;
}

// Address: 0x00157800
// Status: matching
// Takes `count` records of 72 bytes: from memory (mode 1), from the file with the name `source`
// (mode 2) or from the open file handle `source` (mode 4). The buffer is reused when it holds the
// same number of records.
HRESULT __stdcall CQuad::LoadRecords(void * source, int count, DWORD mode) {
	BYTE * buffer;
	UINT size = count * 72;
	if (this->count == count) {
		buffer = (BYTE *)this->data;
	} else {
		this->FreeRecords();
		buffer = (BYTE *)AllocateZeroed(size);
	}
	if (buffer != NULL) {
		this->data = buffer;
		this->count = count;
		switch (mode) {
		case 1:
			memcpy(buffer, source, size);
			break;
		case 2: {
			HANDLE file = CreateFile((LPCSTR)source, 0x80000000, 0, NULL, 3, 0x80, NULL);
			if (file != INVALID_HANDLE_VALUE) {
				if (ReadBytes(file, buffer, size) == size) {
					CloseFile(file);
					return 0;
				}
				CloseFile(file);
			}
			this->FreeRecords();
			return 0x80004005;
		}
		case 4: {
			DWORD read = 0;
			ReadFile((HANDLE)source, buffer, size, &read, NULL);
			if (read != size) {
				this->FreeRecords();
				return 0x80004005;
			}
			break;
		}
		default:
			this->FreeRecords();
			return 0x80070057;
		}
		return 0;
	}
	return 0x8007000E;
}

// Address: 0x00157960
// Status: matching
// Frees the records.
void __stdcall CQuad::FreeRecords() {
	if (this->data != NULL) {
		VirtualFree(this->data, 0, 0x8000);
		this->data = NULL;
		this->count = 0;
	}
}

// Address: 0x001579A0
// Status: matching
ULONG __stdcall CQuad::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		ReleaseQuad(this);
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x001579D0
// Status: matching
// Makes the buffer for `quads` quads: four vertices each at the corners of a 100 by 100 square
// (z and w from the graphics object, white) and six indices each (two triangles), then sets the
// scale to 1 and the second value to 0.01. The third argument is not used.
HRESULT __stdcall CQuadBatch::Init(UINT quads, DWORD unused) {
	if (quads != 0) {
		UINT vertexCount = quads * 4;
		UINT indexCount = quads * 6;
		CVertexBuffer * buffer = NULL;
		HRESULT hr = g_drawGraphics->CreateBuffers(0x1C4, vertexCount, indexCount, 0, &buffer);
		if (hr >= 0) {
			BYTE * data = NULL;
			hr = buffer->LockVertices(&data, 0);
			if (hr >= 0) {
				float z = g_drawGraphics->ProjectDepth(1.0f);
				float w = g_drawGraphics->ProjectRhw(1.0f);
				QuadVertexRec * vertex = (QuadVertexRec *)data;
				for (UINT i = 0; i < vertexCount; i++) {
					vertex->x = (i & 1) ? 0.0f : 100.0f;
					vertex->y = (i & 2) ? 0.0f : 100.0f;
					vertex->z = z;
					vertex->w = w;
					vertex->color = 0xFFFFFFFF;
					vertex->reserved = 0;
					vertex->u = (i & 1) ? 0.0f : 1.0f;
					vertex->v = (i & 2) ? 0.0f : 1.0f;
					vertex++;
				}
				buffer->UnlockVertices();
				hr = buffer->GetIndexData((WORD * *)&data, 0);
				if (hr >= 0) {
					WORD * index = (WORD *)data;
					UINT first = 0;
					for (UINT i = 0; i < indexCount; i += 6) {
						index[0] = (WORD)first;
						index[1] = (WORD)(first + 1);
						index[2] = (WORD)(first + 2);
						index[3] = (WORD)(first + 1);
						index[4] = (WORD)(first + 3);
						index[5] = (WORD)(first + 2);
						index += 6;
						first += 4;
					}
					buffer->UnlockIndices();
					this->buffer = buffer;
					this->quads = quads;
					this->SetScale(1.0f, 0.01f);
					AddToRegistry(&this->buffer, this);
					return 0;
				}
			}
		}
		return hr;
	}
	return 0x80070057;
}

// CMeshList's AddRef: folded into the shared body 0x001532F0.
ULONG __stdcall CMeshList::AddRef() {
	return ++refCnt;
}

// Address: 0x00157BB0
// Status: matching
// Releases the buffer (until its count is zero) and unregisters the object.
void __stdcall ReleaseBuffer(CQuadBatch * self) {
	if (self->buffer != NULL) {
		while (self->buffer->Release() != 0) {}
		self->buffer = NULL;
	}
	self->quads = 0;
	RemoveFromRegistry(&self->buffer, self);
}

// Address: 0x00157BF0
// Status: matching
void __stdcall CQuadBatch::SetScale(float scale, float depthStep) {
	this->depth = this->firstDepth = g_drawGraphics->ProjectDepth(scale);
	this->rhw = g_drawGraphics->ProjectRhw(scale);
	if (depthStep != 0.0f) {
		this->depthStep = depthStep;
	} else {
		this->depthStep = 0;
	}
}

// Address: 0x00157C50
// Status: matching
// Clears the vertices of the quads in use.
void __stdcall CQuadBatch::ClearVertices() {
	BYTE * vertices = NULL;
	if (this->buffer->LockVertices(&vertices, 0) >= 0) {
		memset(vertices, 0, this->quads * 4 * sizeof(QuadVertexRec));
		this->buffer->UnlockVertices();
	}
}

// Address: 0x00157CA0
// Status: matching
ULONG __stdcall CQuadBatch::AddRef() {
	return ++this->refCnt;
}

// Address: 0x00157CB0
// Status: matching
HRESULT __stdcall CDrawFactory::createChild(UINT quads, UINT unused, CQuadBatch * * out) {
	CQuadBatch * child = new CQuadBatch;
	if (child != NULL) {
		HRESULT res = child->QueryInterface(&CQuadBatch::iid, (void * *)&child);
		if (res >= 0) {
			res = child->Init(quads, unused);
			if (res >= 0) {
				*out = child;
				return 0;
			}
		}
		delete child;
		*out = NULL;
		return res;
	}
	*out = NULL;
	return 0x8007000E;
}

// Address: 0x00157D70
// Status: matching
HRESULT __stdcall CQuadBatch::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &CQuadBatch::iid)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x00157DB0
// Status: matching
ULONG __stdcall CQuadBatch::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		ReleaseBuffer(this);
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x00157DE0
// Status: matching
HRESULT __stdcall CShadowList::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidCShadowList)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// The body of CopyVertex, expanded in the second vertex loop of CShadowList::MakeEntry.
// Quality: stand-in (a static __forceinline helper; plain inline does not give the bytes)
static __forceinline void CopyVertexInline(const DWORD * source, DWORD * dest, DWORD flags) {
	switch (flags & 0xE) {
	case 6:
		dest[0] = source[0];
		dest[1] = source[1];
		dest[2] = source[2];
		source += 4;
		break;
	case 8:
		dest[0] = source[0];
		dest[1] = source[1];
		dest[2] = source[2];
		source += 5;
		break;
	default:
		dest[0] = source[0];
		dest[1] = source[1];
		const DWORD z = source[2];
		source += 3;
		dest[2] = z;
		break;
	}
	if (flags & 0x10) {
		source += 3;
	}
	if (flags & 0x40) {
		dest[4] = *source;
	} else {
		dest[4] = 0xFF000000;
	}
}

// Address: 0x00157E20
// Status: matching
// Copies the position, normal and colour of one source vertex (layout in `flags`) to a vertex of
// the shadow vertex buffer; a vertex without a colour gets opaque black. A static function of this
// object, so it has a register convention, and the second loop of MakeEntry has it inline.
static void CopyVertex(const DWORD * source, DWORD * dest, DWORD flags) {
	CopyVertexInline(source, dest, flags);
}

// Address: 0x00157E80
// Status: matching
// The pointer walks the triangles (it is the register parameter); the two edge directions are two
// tests (one joined condition pushes ebx before the zero-trip test).
// Finds the triangle other than `self` that has the edge a-b (in either direction) and returns its
// index, or `count` when there is none.
static UINT FindAdjacentTriangle(const EdgeTriangle * triangles, UINT count, WORD a, WORD b, UINT self) {
	UINT i;
	for (i = 0; i < count; triangles++, i++) {
		if (i == self) {
			continue;
		}
		if ((triangles->index[0] == b && triangles->index[1] == a) ||
			(triangles->index[1] == b && triangles->index[2] == a) ||
			(triangles->index[2] == b && triangles->wrapIndex == a)) {
			break;
		}
		if ((triangles->index[0] == a && triangles->index[1] == b) ||
			(triangles->index[1] == a && triangles->index[2] == b) ||
			(triangles->index[2] == a && triangles->wrapIndex == b)) {
			break;
		}
	}
	return i;
}

// Address: 0x00157F00
// Status: matching
HRESULT __stdcall CMeshList::QueryInterface(const IID * riid, void * * ppvObject) {
	return 0x8000FFFF;
}

// The stub slots are bodies the linker folded with identical ones of other classes
// (they return null or do nothing); the fold is pinned to this class's slot.
// Address: 0x00157F10
// Symbol: ?MakeEntry@CMeshList@@UAGPAUMeshEntry@@PBUMeshDescription@@@Z
// Status: matching
inline MeshEntry * __stdcall CMeshList::MakeEntry(const MeshDescription * mesh) {
	return 0;
}

// Address: 0x00157F20
// Symbol: ?FreeEntry@CMeshList@@UAGXPAUMeshEntry@@@Z
// Status: matching
inline void __stdcall CMeshList::FreeEntry(MeshEntry * entry) {
}

// Address: 0x00157F30
// Symbol: ?DrawShadowVolume@CMeshList@@UAGXPAUMeshEntry@@M@Z
// Status: matching
inline void __stdcall CMeshList::DrawShadowVolume(MeshEntry * entry, float scale) {
}

// Address: 0x00157F40
// Status: matching
// Symbol: ??1CMeshList@@QAE@XZ
inline CMeshList::~CMeshList() {
}

inline CShadowList::CShadowList() { entries = NULL; count = 0; caps = 0; }
inline CShadowList::~CShadowList() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CShadowList::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

inline CShapeList::CShapeList() { entries = NULL; count = 0; }
inline CShapeList::~CShapeList() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CShapeList::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

// CQuadDrawBuffer's slot 3: folded into the shared body 0x00150FD0.
HRESULT __stdcall CQuadDrawBuffer::BeginWrite() {
	return 0x80004001;
}

// Address: 0x00157F50
// Status: matching
// Allocates `count` entries of 0x14 bytes and registers the object.
HRESULT __stdcall CMeshList::AllocEntries(UINT count, DWORD unused) {
	if (count != 0) {
		UINT size = count * 20;
		BYTE * buffer = (BYTE *)VirtualAlloc(NULL, size, 0x3000, 4);
		if (buffer != NULL) {
			memset(buffer, 0, size);
			this->entries = buffer;
			this->count = count;
			AddToRegistry(&this->refCnt, this);
			return 0;
		}
		return 0x8007000E;
	}
	return 0x80070057;
}

// Address: 0x00157FC0
// Status: matching
// Lets the object clear every entry, frees them and unregisters the object.
void __stdcall CMeshList::FreeEntries() {
	if (this->entries != NULL) {
		for (UINT i = 0; i < this->count; i++) {
			this->FreeEntry((MeshEntry *)(this->entries + i * 20));
		}
		VirtualFree(this->entries, 0, 0x8000);
		this->entries = NULL;
		this->count = 0;
	}
	RemoveFromRegistry(&this->refCnt, this);
}

// Address: 0x00158030
// Status: matching
// The lock results go through `hr`, which the release test reads (an allocation failure sets E_OUTOFMEMORY,
// so the test folds away): that gives the original's `cmp eax, <zero>` for the vertex lock. The first
// vertex loop's counter is declared in its `for` after the lock succeeded (declared before the lock it is
// spilled and the lock's zero gets a register of its own; the original's counter in ebp is the zero), and
// `dest` advances before `source` (the original loads the stride into ebx instead of adding it from
// memory); the sizes are computed vertices first (their registers before the spill). The second triangle
// loop reads the repeated first index from wrapIndex for the third edge (that sets the walking pointer at
// +2) and index[0] for the fourth doubled index.
// The index lock reuses `data` (the original stores no NULL for it and has the frame of five words).
// Turns a mesh into an entry of the list: finds a free entry, copies the vertices (two 16 byte
// rows each) to a new vertex buffer, clears its index buffer, and builds in one block the triangle
// records (doubled indices, the neighbour across each edge, the plane normal) and the vertices
// the records refer to. Returns the entry, or NULL when the mesh, the layout or an allocation is
// not acceptable. The block's vertices are 0x10 bytes apart although CopyVertex writes the
// colour 0x10 bytes from the vertex: each colour is overwritten by the next vertex.
MeshEntry * __stdcall CShadowList::MakeEntry(const MeshDescription * mesh) {
	if (mesh == NULL || mesh->primitiveKind != 0) {
		return NULL;
	}
	MeshEntry * entry = NULL;
	for (UINT i = 0; i < this->count; i++) {
		if (((MeshEntry *)this->entries)[i].buffer == NULL) {
			entry = &((MeshEntry *)this->entries)[i];
			break;
		}
	}
	if (entry != NULL) {
		switch (mesh->flags & 0xE) {
		case 2:
		case 6:
		case 8:
			break;
		default:
			return NULL;
		}
		UINT vertexSize = mesh->vertexCount * 2;
		UINT indexSize = mesh->indexCount * 12;
		UINT triangleCount = mesh->indexCount / 3;
		CVertexBuffer * buffer = NULL;
		if (g_drawGraphics->CreateBuffers(0x42, vertexSize, indexSize, 0, &buffer) >= 0) {
			BYTE * data = NULL;
			HRESULT hr = buffer->LockVertices(&data, 0);
			if (hr >= 0) {
				DWORD * dest = (DWORD *)data;
				const BYTE * source = mesh->vertices;
				for (UINT i = 0; i < mesh->vertexCount; i++) {
					CopyVertex((const DWORD *)source, dest, mesh->flags);
					dest += 8;
					source += mesh->stride;
				}
				buffer->UnlockVertices();
				hr = buffer->GetIndexData((WORD * *)&data, 0);
				if (hr >= 0) {
					memset(data, 0, indexSize * 2);
					buffer->UnlockIndices();
					ShadowTriangle * block = (ShadowTriangle *)VirtualAlloc(NULL, (vertexSize + triangleCount * 2) * 16, 0x3000, 4);
					hr = 0x8007000E;
					if (block != NULL) {
						memset(block, 0, (vertexSize + triangleCount * 2) * 16);
						DWORD * vertices = (DWORD *)(block + triangleCount);
						const BYTE * source = mesh->vertices;
						DWORD * dest = vertices;
						for (UINT i = 0; i < mesh->vertexCount; i++, dest += 4) {
							CopyVertexInline((const DWORD *)source, dest, mesh->flags);
							source += mesh->stride;
						}
						EdgeTriangle * triangles = (EdgeTriangle *)GlobalAlloc(0x40, triangleCount * sizeof(EdgeTriangle));
						if (triangles != NULL) {
							const WORD * index = mesh->indices;
							for (UINT i = 0; i < triangleCount; i++) {
								triangles[i].index[0] = index[0];
								triangles[i].index[1] = index[1];
								triangles[i].index[2] = index[2];
								triangles[i].wrapIndex = index[0];
								TriangleNormal(&triangles[i].normal, (D3DVECTOR *)(vertices + index[0] * 4), (D3DVECTOR *)(vertices + index[1] * 4), (D3DVECTOR *)(vertices + index[2] * 4));
								index += 3;
							}
							for (UINT i = 0; i < triangleCount; i++) {
								block[i].index[0] = triangles[i].index[0] << 1;
								block[i].index[1] = triangles[i].index[1] << 1;
								block[i].index[2] = triangles[i].index[2] << 1;
								block[i].index[3] = triangles[i].index[0] << 1;
								block[i].neighbour[0] = FindAdjacentTriangle(triangles, triangleCount, triangles[i].index[0], triangles[i].index[1], i);
								block[i].neighbour[1] = FindAdjacentTriangle(triangles, triangleCount, triangles[i].index[1], triangles[i].index[2], i);
								block[i].neighbour[2] = FindAdjacentTriangle(triangles, triangleCount, triangles[i].index[2], triangles[i].wrapIndex, i);
								block[i].padding = 0;
								block[i].normal.x = triangles[i].normal.x;
								block[i].normal.y = triangles[i].normal.y;
								block[i].normal.z = triangles[i].normal.z;
							}
							GlobalFree(triangles);
							entry->buffer = buffer;
							entry->block = block;
							entry->triangleCount = triangleCount;
							entry->vertices = vertices;
							return entry;
						}
					}
				}
			}
			if (hr < 0) {
				while (buffer->Release() != 0) {}
			}
		}
	}
	return NULL;
}

// Address: 0x001583F0
// Status: matching
// Releases the entry's vertex buffer (until its count is zero) and frees its block.
void __stdcall CShadowList::FreeEntry(MeshEntry * entry) {
	if (entry->buffer != NULL) {
		while (entry->buffer->Release() != 0) {}
		entry->buffer = NULL;
	}
	if (entry->block != NULL) {
		VirtualFree(entry->block, 0, 0x8000);
		entry->block = NULL;
	}
}

// Address: 0x00158430
// Status: matching
ULONG __stdcall CShadowList::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->FreeEntries();
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x00158460
// Status: matching
ULONG __stdcall CShapeList::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->ReleaseEntries();
		delete this;
		count = 0;
	}
	return count;
}

// CQuadDrawBuffer's slot 5: folded into the shared body 0x001504B0.
HRESULT __stdcall CQuadDrawBuffer::AppendVector(const DWORD * vector) {
	return 0x80004001;
}

// Address: 0x00158490
// Status: matching
// The explicit `else` for the invalid type makes VC7 merge the type 1 arm's tails into the type 0 arm, as the original does.
// Makes the list object of the given type (0 the shadow list, 1 the other) for `count` entries.
HRESULT __stdcall CDrawFactory::CreateList(UINT count, UINT type, CMeshList * * out) {
	if (type == 0) {
		CShadowList * list = new CShadowList;
		if (list != NULL) {
			HRESULT res = list->QueryInterface(&g_iidCShadowList, (void * *)&list);
			if (res >= 0) {
				res = list->AllocEntries(count, 0);
				if (res >= 0) {
					*out = list;
					return 0;
				}
			}
			delete list;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	} else if (type == 1) {
		CShapeList * list = new CShapeList;
		if (list != NULL) {
			HRESULT res = list->QueryInterface(&g_iidCShapeList, (void * *)&list);
			if (res >= 0) {
				res = AllocateEntries(list, count, 1);
				if (res >= 0) {
					*out = list;
					return 0;
				}
			}
			delete list;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	} else {
		return 0x80070057;
	}
}

// Address: 0x001585D0
// Status: matching
// The index lock reuses `locked` without clearing it again (the original stores no NULL there; the
// extra zero use made VC7 keep a zero register in ebp), and the first vertex of each quad is an int
// (as a WORD the stride and the vertex count swap esi and edi).
// Makes the vertex buffer of `count` vertices of the layout in the low bits of `flags` (0 points,
// 1 and 2 lines or strips, drawn as quads) and its indices, and clears the vertices.
HRESULT __stdcall CDrawBuffer::CreateVertexBuffer(UINT count, DWORD flags) {
	if (count != 0) {
		DWORD format = 0;
		UINT stride = 0;
		UINT vertexCount = 0;
		UINT indexCount = 0;
		switch (flags & 0xF) {
		case 0:
			format = 0x42;
			stride = 0x10;
			vertexCount = count;
			indexCount = 0;
			break;
		case 1:
			format = 0x142;
			stride = 0x18;
			vertexCount = count * 2;
			indexCount = ((count + 1) & ~1) * 3;
			break;
		case 2:
			format = 0x142;
			stride = 0x18;
			vertexCount = (count - 1) * 4;
			indexCount = (count - 1) * 6;
			break;
		}
		CVertexBuffer * vbuf = NULL;
		HRESULT res = g_drawGraphics->CreateBuffers(format, vertexCount, indexCount, flags & 0x100, &vbuf);
		if (res < 0) {
			return res;
		}
		void * locked = NULL;
		if (vbuf->LockVertices((BYTE * *)&locked, 0) >= 0) {
			memset(locked, 0, vertexCount * stride);
			vbuf->UnlockVertices();
		}
		if (indexCount != 0) {
			if (vbuf->GetIndexData((WORD * *)&locked, 0) >= 0) {
				WORD * index = (WORD *)locked;
				int first = 0;
				for (UINT i = 0; i < indexCount; i += 6) {
					index[0] = first;
					index[1] = first + 1;
					index[2] = first + 2;
					index[3] = first + 1;
					index[4] = first + 3;
					index[5] = first + 2;
					index += 6;
					first += 4;
				}
				vbuf->UnlockIndices();
			}
		}
		this->buffer = vbuf;
		this->count = count;
		return 0;
	}
	return 0x80070057;
}

// Address: 0x00158750
// Status: matching
// Releases the vertex buffer (until its count is zero).
void __stdcall CDrawBuffer::ReleaseBuffer() {
	if (this->buffer != NULL) {
		while (this->buffer->Release() != 0) {}
		this->buffer = NULL;
		this->count = 0;
	}
}

// Address: 0x00158780
// Status: matching
// Clears the vertices.
void __stdcall CDrawBuffer::Clear() {
	UINT stride = this->buffer->GetBufferProperty(2);
	BYTE * data = NULL;
	if (this->buffer->LockVertices(&data, 0) >= 0) {
		memset(data, 0, this->count * stride);
		this->buffer->UnlockVertices();
	}
}

// Address: 0x001587F0
// Status: matching
void __stdcall CDrawBuffer::SetScale(float scale, DWORD unused) {
	this->scale = scale;
}

// Address: 0x00158810
// Status: matching
// Sets the current state (eight words) from `state`, or to the default (0, 0, 1, 0, 0, 1, 1, 1).
void __stdcall CDrawBuffer::SetState(const DWORD * state, DWORD flags) {
	if (state != NULL) {
		this->current[0] = state[0];
		this->current[1] = state[1];
		this->current[2] = state[2];
		this->current[3] = state[3];
		this->current[4] = state[4];
		this->current[5] = state[5];
		this->current[6] = state[6];
		this->current[7] = state[7];
		this->stateFlags_MAYBE = flags;
		return;
	}
	this->current[0] = 0;
	this->current[1] = 0;
	this->current[2] = 0x3F800000;
	this->current[3] = 0;
	this->current[4] = 0;
	this->current[5] = 0x3F800000;
	this->current[6] = 0x3F800000;
	this->current[7] = 0x3F800000;
	this->stateFlags_MAYBE = flags;
}

// Address: 0x001588F0
// Status: matching
// Saves the first four words of the current state and locks the vertices.
HRESULT __stdcall CDrawBuffer::BeginWrite() {
	this->appendCount = 0;
	this->saved[0] = this->current[0];
	this->saved[1] = this->current[1];
	this->saved[2] = this->current[2];
	this->saved[3] = this->current[3];
	return this->buffer->LockVertices((BYTE * *)&this->locked, 0);
}

// Address: 0x00158960
// Status: matching
// Unlocks the vertices and restores the saved state.
DWORD __stdcall CDrawBuffer::EndWrite() {
	this->buffer->UnlockVertices();
	this->current[0] = this->saved[0];
	this->current[1] = this->saved[1];
	this->current[2] = this->saved[2];
	this->current[3] = this->saved[3];
	return this->appendCount;
}

// Address: 0x001589D0
// Status: matching
CDrawBuffer::CDrawBuffer() {
	this->current = (DWORD *)(((DWORD)this->stateStorage + 15) & ~15);
	this->saved = this->current + 8;
	this->buffer = NULL;
	this->count = 0;
	this->stateFlags_MAYBE = 0;
	this->scale = 1.0f;
	memset(this->stateStorage, 0, sizeof(this->stateStorage));
	this->locked = NULL;
	this->appendCount = 0;
	this->refCnt = 0;
}

// Address: 0x00158A30
// Status: matching
ULONG __stdcall CDrawBuffer::AddRef() {
	return ++this->refCnt;
}

// Address: 0x00158A50
// Status: matching
HRESULT __stdcall CDrawBuffer::AppendVector(const DWORD * vector) {
	return 0x8000FFFF;
}

// Address: 0x00158A60
// Status: matching
HRESULT __stdcall CDrawBuffer::WriteVertices(const void * source, UINT rows, int stride) {
	return 0x8000FFFF;
}

// Address: 0x00158A70
// Status: matching
// Symbol: ??1CDrawBuffer@@QAE@XZ
inline CDrawBuffer::~CDrawBuffer() {
}

inline CVertexDrawBuffer::CVertexDrawBuffer() {}
inline CVertexDrawBuffer::~CVertexDrawBuffer() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CVertexDrawBuffer::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

inline COutlineDrawBuffer::COutlineDrawBuffer() : outlineKind(0) {}
inline COutlineDrawBuffer::~COutlineDrawBuffer() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void COutlineDrawBuffer::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

inline CQuadDrawBuffer::CQuadDrawBuffer() {}
inline CQuadDrawBuffer::~CQuadDrawBuffer() {}

// CMeshList's slot 7: folded into 0x00157F20.
void __stdcall CMeshList::RedrawShadowVolume(MeshEntry * entry) {
}

// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CQuadDrawBuffer::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

// Address: 0x00158A80
// Status: matching
// The cases are written in the original's block order (2, 1, 0); with 0, 1, 2 the identical success and
// delete tails of cases 1 and 0 are merged the other way round.
// Makes the draw buffer of the given type (the low bits of `flags`) for `count` vertices.
HRESULT __stdcall CDrawFactory::CreateDrawBuffer(UINT count, DWORD flags, CDrawBuffer * * out) {
	switch (flags & 0xF) {
	case 2: {
		CQuadDrawBuffer * buffer = new CQuadDrawBuffer;
		if (buffer != NULL) {
			HRESULT res = buffer->QueryInterface(&g_iidQuadDrawBuffer, (void * *)&buffer);
			if (res >= 0) {
				res = InitDrawBuffer(buffer, count, flags);
				if (res >= 0) {
					*out = buffer;
					return 0;
				}
			}
			delete buffer;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	}
	case 1: {
		COutlineDrawBuffer * buffer = new COutlineDrawBuffer;
		if (buffer != NULL) {
			HRESULT res = buffer->QueryInterface(&g_iidOutlineDrawBuffer, (void * *)&buffer);
			if (res >= 0) {
				res = InitDrawBuffer(buffer, count, flags);
				if (res >= 0) {
					*out = buffer;
					return 0;
				}
			}
			delete buffer;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	}
	case 0: {
		CVertexDrawBuffer * buffer = new CVertexDrawBuffer;
		if (buffer != NULL) {
			HRESULT res = buffer->QueryInterface(&g_iidVertexDrawBuffer, (void * *)&buffer);
			if (res >= 0) {
				res = InitDrawBuffer(buffer, count, flags);
				if (res >= 0) {
					*out = buffer;
					return 0;
				}
			}
			delete buffer;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	}
	}
	return 0x80070057;
}

// Address: 0x00158C80
// Status: matching
ULONG __stdcall CVertexDrawBuffer::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->Destroy();
		delete this;
		count = 0;
	}
	return count;
}

ULONG __stdcall COutlineDrawBuffer::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->Destroy();
		delete this;
		count = 0;
	}
	return count;
}

ULONG __stdcall CQuadDrawBuffer::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->Destroy();
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x00158CB0
// Status: matching
// Makes the vertex buffer of `count` vectors and sets them all to (0, 0, 0, -1).
HRESULT __stdcall CVectorBuffer::CreateVectors(UINT count, DWORD flags) {
	if (count != 0) {
		CVertexBuffer * vbuf = NULL;
		HRESULT res = g_drawGraphics->CreateBuffers(0x42, count, 0, flags & 0x100, &vbuf);
		if (res >= 0) {
			DWORD * data = NULL;
			if (vbuf->LockVertices((BYTE * *)&data, 0) >= 0) {
				for (UINT i = 0; i < count; i++) {
					data[0] = 0;
					data[1] = 0;
					data[2] = 0;
					data[3] = 0xFFFFFFFF;
					data += 4;
				}
				vbuf->UnlockVertices();
			}
			this->buffer = vbuf;
			this->count = count;
			return 0;
		}
		return res;
	}
	return 0x80070057;
}

// Address: 0x00158D70
// Status: matching
// Starts appending: locks the vertices at the cursor.
HRESULT __stdcall CVectorBuffer::BeginAppend() {
	this->used = 0;
	return this->buffer->LockVertices((BYTE * *)&this->cursor, 0);
}

// Address: 0x00158D90
// Status: matching
// Unlocks the vertices and returns how many vectors were appended.
UINT __stdcall CVectorBuffer::EndAppend() {
	this->buffer->UnlockVertices();
	return this->used;
}

// Address: 0x00158DB0
// Status: matching
// Appends a vector to the locked vectors.
HRESULT __stdcall CVectorBuffer::AppendVector(const DWORD * vector) {
	DwordVector4 * dest = this->cursor;
	dest->x = vector[0];
	dest->y = vector[1];
	dest->z = vector[2];
	dest->w = vector[3];
	this->used++;
	this->cursor++;
	return 0;
}

// CBufferEntryList's AddRef: folded into the shared body 0x0014E1F0.
ULONG __stdcall CBufferEntryList::AddRef() {
	return ++refCnt;
}

// Address: 0x00158DF0
// Status: matching
// Copies `rows` rows of 16 bytes from `source` (`stride` bytes apart) to `dest`, two at a time
// (an odd count starts with one); both addresses must be 16 byte aligned. Hand written SSE (asm).
void CopyRows(void * dest, const void * source, UINT rows, int stride) {
	float * d = (float *)dest;
	const BYTE * s = (const BYTE *)source;
	for (; rows; rows--) {
		_mm_storeu_ps(d, _mm_loadu_ps((const float *)s));
		s += stride;
		d += 4;
	}
}

// Address: 0x00158E30
// Status: matching
HRESULT __stdcall CVectorBuffer::WriteVectors(const void * source, UINT rows, int stride) {
	void * data = NULL;
	HRESULT res = this->buffer->LockVertices((BYTE * *)&data, 0);
	if (res >= 0) {
		CopyRows(data, source, rows, stride);
		this->buffer->UnlockVertices();
		res = 0;
	}
	return res;
}

// Address: 0x00158E80
// Status: matching
// Clears the vectors.
void __stdcall CVectorBuffer::Clear() {
	BYTE * data = NULL;
	if (this->buffer->LockVertices(&data, 0) >= 0) {
		memset(data, 0, this->count * sizeof(D3DVECTOR4));
		this->buffer->UnlockVertices();
	}
}

// Address: 0x00158ED0
// Status: matching
void __stdcall CVectorBuffer::SetScale(float scale) {
	this->scale = scale;
}

// Address: 0x00158EE0
// Status: matching
ULONG __stdcall CVectorBuffer::AddRef() {
	return ++this->refCnt;
}

inline CVectorBuffer::CVectorBuffer() : buffer(NULL), count(0), scale(1.0f), cursor(NULL), used(0), refCnt(0) {}

// Address: 0x00158EF0
// Status: matching
// Symbol: ??1CVectorBuffer@@QAE@XZ
inline CVectorBuffer::~CVectorBuffer() {
}

inline CPointVectorBuffer::CPointVectorBuffer() {}

// CVectorBuffer's QueryInterface refuses: folded into the shared body 0x00157F00.
HRESULT __stdcall CVectorBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	return 0x8000FFFF;
}

inline CPointVectorBuffer::~CPointVectorBuffer() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CPointVectorBuffer::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

inline CPointSpriteVectorBuffer::CPointSpriteVectorBuffer() {}
inline CPointSpriteVectorBuffer::~CPointSpriteVectorBuffer() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CPointSpriteVectorBuffer::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

// Address: 0x00158F00
// Status: matching
// A switch with case 1 written first, the original's block order (see CreateDrawBuffer).
// Makes the vector buffer of the given type (the low bits of `flags`) for `count` vectors.
HRESULT __stdcall CDrawFactory::CreateVectorBuffer(UINT count, DWORD flags, CVectorBuffer * * out) {
	switch (flags & 0xF) {
	case 1: {
		CPointSpriteVectorBuffer * buffer = new CPointSpriteVectorBuffer;
		if (buffer != NULL) {
			HRESULT res = buffer->QueryInterface(&g_iidPointSpriteVectorBuffer, (void * *)&buffer);
			if (res >= 0) {
				res = InitVectorBuffer(buffer, count, flags);
				if (res >= 0) {
					*out = buffer;
					return 0;
				}
			}
			delete buffer;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	}
	case 0: {
		CPointVectorBuffer * buffer = new CPointVectorBuffer;
		if (buffer != NULL) {
			HRESULT res = buffer->QueryInterface(&g_iidPointVectorBuffer, (void * *)&buffer);
			if (res >= 0) {
				res = InitVectorBuffer(buffer, count, flags);
				if (res >= 0) {
					*out = buffer;
					return 0;
				}
			}
			delete buffer;
			*out = NULL;
			return res;
		}
		*out = NULL;
		return 0x8007000E;
	}
	}
	return 0x80070057;
}

// Address: 0x00159050
// Status: matching
// Outside the range assigned with this part (0x00158030-0x0015904F), defined here because the
// vtables of the two classes need it and the folded body of the other class.
ULONG __stdcall CPointVectorBuffer::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->Destroy();
		delete this;
		count = 0;
	}
	return count;
}

ULONG __stdcall CPointSpriteVectorBuffer::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		this->Destroy();
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x00159080
// Status: matching
void __stdcall CQuadBuffer::BeginQuads() {
	this->used = 0;
	this->cursor = NULL;
	this->buffer->LockVertices((BYTE * *)&this->cursor, 0);
}

// Address: 0x001590B0
// Status: matching
UINT __stdcall CQuadBuffer::EndQuads() {
	this->buffer->UnlockVertices();
	return this->used;
}

// Address: 0x001590D0
// Status: matching
void __stdcall CQuadBuffer::ClearQuads() {
	BYTE * data = NULL;
	if (this->buffer->LockVertices(&data, 0) >= 0) {
		UINT vertexSize = this->buffer->GetBufferProperty(3);
		UINT vertexCount = this->buffer->GetBufferProperty(2);
		memset(data, 0, vertexSize * vertexCount);
		this->buffer->UnlockVertices();
	}
}

// Address: 0x00159140
// Status: matching
ULONG ChangeProtection(LPVOID address, SIZE_T size, DWORD protect) {
	DWORD old = 0;
	VirtualProtect(address, size, protect, &old);
	return old;
}

// Address: 0x00159170
// Status: matching
ULONG __stdcall CQuadBuffer::AddRef() {
	return ++this->refCnt;
}

// CMeshList's Release: folded into the shared body 0x0014D080.
ULONG __stdcall CMeshList::Release() {
	return 0;
}

// Address: 0x00159180
// Status: matching
HRESULT __stdcall CQuadBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidCQuadBuffer)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x001591C0
// Status: matching
// The old protection that VirtualProtect returns is written into `count` itself, which is dead by then:
// the original's frame has one local (the vertex buffer) and the store goes to count's slot.
// Makes the vertex buffer of `count` quads (four vertices of 0x18 bytes, all cleared) and the
// system memory copy of `blocks` blocks of 0x60 bytes (read-only), and registers the object.
HRESULT __stdcall CreateBuffers(CQuadBuffer * self, DWORD count, UINT blocks, DWORD flags) {
	UINT size = blocks * 0x60;
	HRESULT res;
	BYTE * mem = (BYTE *)VirtualAlloc(NULL, size, 0x3000, 4);
	if (mem != NULL) {
		memset(mem, 0, size);
		UINT vertices = count * 4;
		CVertexBuffer * vbuf = NULL;
		res = g_drawGraphics->CreateBuffers(0x142, vertices, 0, flags & 0x100, &vbuf);
		if (res >= 0) {
			BYTE * data = NULL;
			if (vbuf->LockVertices(&data, 0) >= 0) {
				memset(data, 0, vertices * 0x18);
				vbuf->UnlockVertices();
			}
			self->buffer = vbuf;
			self->count = count;
			self->mem = mem;
			self->memCount = blocks;
			count = 0;
			VirtualProtect(mem, size, 2, &count);
			AddToRegistry(&self->buffer, self);
			return 0;
		}
	} else {
		res = 0x8007000E;
	}
	return res;
}

// Address: 0x001592D0
// Status: matching
void __stdcall FreeBuffers(CQuadBuffer * self) {
	if (self->mem != NULL) {
		VirtualFree(self->mem, 0, MEM_RELEASE);
		self->mem = NULL;
		self->memCount = 0;
	}
	if (self->buffer != NULL) {
		self->buffer->Release();
		self->buffer = NULL;
		self->count = 0;
	}
	RemoveFromRegistry(&self->buffer, self);
}

// CDrawBuffer's QueryInterface refuses: folded into the shared body 0x00157F00.
HRESULT __stdcall CDrawBuffer::QueryInterface(const IID * riid, void * * ppvObject) {
	return 0x8000FFFF;
}

// A point of the records RefillCopy reads: position and texture coordinates.
struct QuadPoint {
	float x;
	float y;
	float z;
	float u;
	float v;
};
// A vertex of the quad buffer's memory copy: a point and one word that refilling leaves alone.
struct QuadCopyVertex {
	float x;
	float y;
	float z;
	float u;
	float v;
	DWORD extra;
};

// Address: 0x00159330
// Status: matching
// Refills the system memory copy from `count` source records of four points (the copy's records
// are four vertices of 0x18 bytes). The third and fourth
// points change places: the source is in quad order, the copy in strip order.
HRESULT __stdcall CQuadBuffer::RefillCopy(const DWORD * source, UINT count) {
	DWORD old = 0;
	VirtualProtect(this->mem, this->memCount * 0x60, 4, &old);
	QuadCopyVertex * dest = (QuadCopyVertex *)this->mem;
	const QuadPoint * src = (const QuadPoint *)source;
	for (UINT i = 0; i < count; i++) {
		dest[0].x = src[0].x;
		dest[0].y = src[0].y;
		dest[0].z = src[0].z;
		dest[0].u = src[0].u;
		dest[0].v = src[0].v;
		dest[1].x = src[1].x;
		dest[1].y = src[1].y;
		dest[1].z = src[1].z;
		dest[1].u = src[1].u;
		dest[1].v = src[1].v;
		dest[2].x = src[3].x;
		dest[2].y = src[3].y;
		dest[2].z = src[3].z;
		dest[2].u = src[3].u;
		dest[2].v = src[3].v;
		dest[3].x = src[2].x;
		dest[3].y = src[2].y;
		dest[3].z = src[2].z;
		dest[3].u = src[2].u;
		dest[3].v = src[2].v;
		dest += 4;
		src += 4;
	}
	DWORD protection = 0;
	VirtualProtect(this->mem, this->memCount * 0x60, 2, &protection);
	return 0;
}

// CVectorBuffer's slot 9: folded into 0x00157F20.
void __stdcall CVectorBuffer::DrawPoints(UINT vectorCount) {
}

inline CQuadBuffer::CQuadBuffer() : buffer(NULL), count(0), mem(NULL), memCount(0), cursor(NULL), used(0), refCnt(0) {}
inline CQuadBuffer::~CQuadBuffer() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CQuadBuffer::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

// CMeshList's slot 6: folded into 0x00157F20.
void __stdcall CMeshList::SetCaps(DWORD caps) {
}

// Address: 0x00159420
// Status: matching
ULONG __stdcall CQuadBuffer::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		FreeBuffers(this);
		delete this;
		count = 0;
	}
	return count;
}

// CDrawBuffer's Release: folded into the shared body 0x0014D080.
ULONG __stdcall CDrawBuffer::Release() {
	return 0;
}

// Address: 0x00159450
// Status: matching
HRESULT __stdcall CDrawFactory::CreateQuadBuffer(UINT count, UINT blocks, DWORD flags, CQuadBuffer * * out) {
	CQuadBuffer * obj = new CQuadBuffer;
	if (obj != NULL) {
		HRESULT res = obj->QueryInterface(&g_iidCQuadBuffer, (void * *)&obj);
		if (res >= 0) {
			res = CreateBuffers(obj, count, blocks, flags);
			if (res >= 0) {
				*out = obj;
				return 0;
			}
		}
		delete obj;
		*out = NULL;
		return res;
	}
	*out = NULL;
	return 0x8007000E;
}

// Address: 0x00159510
// Status: matching
// Locks the vertices of the entry; each requested value is a result (the data, the strides of
// the vertices and of the indices).
HRESULT __stdcall CBufferEntryList::LockVertices(BufferEntry * entry, BYTE * * outData, UINT * outStride3, UINT * outStride1) {
	CVertexBuffer * buffer = entry->buffer;
	BYTE * data = NULL;
	HRESULT res = buffer->LockVertices(&data, 0);
	if (res < 0) {
		return res;
	}
	if (outData != NULL) {
		*outData = data;
	}
	if (outStride3 != NULL) {
		*outStride3 = buffer->GetBufferProperty(3);
	}
	if (outStride1 != NULL) {
		*outStride1 = buffer->GetBufferProperty(1);
	}
	return 0;
}

// Address: 0x00159570
// Status: matching
void __stdcall CBufferEntryList::UnlockVertices(BufferEntry * entry) {
	entry->buffer->UnlockVertices();
}

// Address: 0x00159580
// Status: matching
HRESULT __stdcall CBufferEntryList::LockIndices(BufferEntry * entry, WORD * * outIndices, UINT * outStride4) {
	CVertexBuffer * buffer = entry->buffer;
	WORD * indices = NULL;
	HRESULT res = buffer->GetIndexData(&indices, 0);
	if (res < 0) {
		return res;
	}
	if (outIndices != NULL) {
		*outIndices = indices;
	}
	if (outStride4 != NULL) {
		*outStride4 = buffer->GetBufferProperty(4);
	}
	return 0;
}

// Address: 0x001595D0
// Status: matching
void __stdcall CBufferEntryList::UnlockIndices(BufferEntry * entry) {
	entry->buffer->UnlockIndices();
}

// Address: 0x001595E0
// Status: matching
CVertexBuffer * __stdcall CBufferEntryList::GetEntryBuffer(BufferEntry * entry, DWORD * out) {
	if (out != NULL) {
		*out = entry->flags;
	}
	return entry->buffer;
}

// Address: 0x00159600
// Status: matching
// Draws the entry (indexed when bit 0 of its flags is set).
void __stdcall CBufferEntryList::DrawBufferEntry(BufferEntry * entry) {
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	CVertexBuffer * buffer = entry->buffer;
	if (entry->flags & 1) {
		buffer->SelectVertexShader();
		buffer->SetStreamSource(0);
		buffer->DrawBufferIndexedStrip();
	} else {
		buffer->SelectVertexShader();
		buffer->SetStreamSource(0);
		buffer->DrawBufferIndexedTriangles();
	}
}

// Address: 0x00159650
// Status: matching
void __stdcall CBufferEntryList::DrawEntryRange(BufferEntry * entry, DWORD triangles, DWORD firstIndex) {
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	CVertexBuffer * buffer = entry->buffer;
	if (entry->flags & 1) {
		buffer->SelectVertexShader();
		buffer->SetStreamSource(0);
		buffer->DrawIndexedTriangleStrip(triangles, firstIndex);
	} else {
		buffer->SelectVertexShader();
		buffer->SetStreamSource(0);
		buffer->DrawIndexedTriangleList(triangles, firstIndex);
	}
}

// Address: 0x001596B0
// Status: matching
void __stdcall CBufferEntryList::DrawEntryStrip(BufferEntry * entry) {
	g_drawGraphics->setTransform(6, (D3DMATRIX *)-1);
	CVertexBuffer * buffer = entry->buffer;
	buffer->SelectVertexShader();
	buffer->SetStreamSource(0);
	buffer->DrawBufferStrip();
}

// Address: 0x001596E0
// Status: matching
void __stdcall CBufferEntryList::SetWorldMatrix_MAYBE(DWORD matrix) {
	g_drawGraphics->setTransform(7, (D3DMATRIX *)matrix);
}

// Address: 0x00159700
// Status: matching
// Sets the kind of texture transform of a stage and the texture stage mode that goes with it.
HRESULT __stdcall CBufferEntryList::SetTextureTransformKind(UINT stage, UINT kind) {
	g_textureTransformKinds[stage] = kind;
	switch (kind) {
	case 4:
		return g_drawGraphics->SetTexCoordGen(stage, 0x10002);
	case 1:
		return g_drawGraphics->SetTexCoordGen(stage, 0x10002);
	case 5:
		return g_drawGraphics->SetTexCoordGen(stage, 0x10002);
	case 2:
		return g_drawGraphics->SetTexCoordGen(stage, 0x20002);
	case 3:
		return g_drawGraphics->SetTexCoordGen(stage, 0x20002);
	case 6:
		return g_drawGraphics->SetTexCoordGen(stage, 0x10002);
	case 7:
		return g_drawGraphics->SetTexCoordGen(stage, 2);
	case 8:
		return g_drawGraphics->SetTexCoordGen(stage, 0x20103);
	case 0:
		return g_drawGraphics->SetTexCoordGen(stage, 0);
	default:
		return 0x80070057;
	}
}

// Address: 0x00159860
// Status: matching
HRESULT __stdcall CBufferEntryList::ResetTextureTransform(UINT stage) {
	g_textureTransformKinds[stage] = 0;
	return g_drawGraphics->SetTexCoordGen(stage, 0);
}

// Address: 0x00159890
// Status: matching
// Every case hands the matrix over and returns itself (no `break` to one call after the switch): VC7 then
// cross-jumps the identical endings the original's way (case 3 back into the m[1]/m[3] copies of case 1, the
// others to the call after case 7). With `break` the endings merge forwards into case 3.
// Builds the transform of the texture stage from the 2x4 (or 2x3) matrix `m` according to its
// kind (SetTextureTransformKind) and hands it to the graphics object; kind 8 passes `m` itself. Kinds 4 and
// 5 multiply by a vector the graphics object keeps (its selector 7 and 8).
void __stdcall CBufferEntryList::SetTextureTransform(UINT stage, const float * m) {
	const float * v;
	switch (g_textureTransformKinds[stage]) {
	case 4:
		v = (const float *)g_drawGraphics->getManyThings(7, 0);
		g_textureTransform[0] = v[0] * m[0];
		g_textureTransform[1] = v[0] * m[2];
		g_textureTransform[4] = m[0] * v[1];
		g_textureTransform[5] = v[1] * m[2];
		g_textureTransform[8] = v[2] * m[0];
		g_textureTransform[9] = v[2] * m[2];
		g_textureTransform[12] = m[1];
		g_textureTransform[13] = m[3];
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 1:
		g_textureTransform[0] = m[0];
		g_textureTransform[1] = 0;
		g_textureTransform[4] = 0;
		g_textureTransform[5] = -m[2];
		g_textureTransform[8] = 0;
		g_textureTransform[9] = 0;
		g_textureTransform[12] = m[1];
		g_textureTransform[13] = m[3];
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 5:
		v = (const float *)g_drawGraphics->getManyThings(8, 0);
		g_textureTransform[0] = v[0] * m[0];
		g_textureTransform[1] = v[0] * m[2];
		g_textureTransform[4] = m[0] * v[1];
		g_textureTransform[5] = v[1] * m[2];
		g_textureTransform[8] = v[2] * m[0];
		g_textureTransform[9] = v[2] * m[2];
		g_textureTransform[12] = m[1];
		g_textureTransform[13] = m[3];
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 2:
		g_textureTransform[0] = m[0];
		g_textureTransform[1] = 0;
		g_textureTransform[4] = 0;
		g_textureTransform[5] = -m[2];
		g_textureTransform[8] = 0;
		g_textureTransform[9] = 0;
		g_textureTransform[12] = m[1];
		g_textureTransform[13] = m[3];
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 3:
		g_textureTransform[0] = m[0];
		g_textureTransform[1] = 0;
		g_textureTransform[4] = 0;
		g_textureTransform[5] = 0;
		g_textureTransform[8] = 0;
		g_textureTransform[9] = -m[2];
		g_textureTransform[12] = m[1];
		g_textureTransform[13] = m[3];
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 6:
		g_textureTransform[0] = m[0];
		g_textureTransform[1] = m[4];
		g_textureTransform[4] = m[1];
		g_textureTransform[5] = m[5];
		g_textureTransform[8] = m[2];
		g_textureTransform[9] = m[6];
		g_textureTransform[12] = m[3];
		g_textureTransform[13] = m[7];
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 7:
		g_textureTransform[0] = m[0];
		g_textureTransform[1] = m[3];
		g_textureTransform[4] = m[1];
		g_textureTransform[5] = m[4];
		g_textureTransform[8] = m[2];
		g_textureTransform[9] = m[5];
		g_textureTransform[12] = 0;
		g_textureTransform[13] = 0;
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)g_textureTransform);
		return;
	case 8:
		g_drawGraphics->setTextureTransform(stage, (D3DMATRIX *)m);
		return;
	default:
		return;
	}
}


// Address: 0x00159B70
// Status: matching
HRESULT __stdcall CBufferEntryList::QueryInterface(const IID * riid, void * * ppvObject) {
	if (SameIID(riid, &g_iidCBufferEntryList)) {
		*ppvObject = this;
		this->AddRef();
		return S_OK;
	}
	*ppvObject = 0;
	return 0x80004002;
}

// Address: 0x00159BB0
// Status: matching
// Makes the memory for `count` entries (cleared) and registers the object.
HRESULT __stdcall AllocEntries(CBufferEntryList * self, UINT count, DWORD unused) {
	if (count != 0) {
		UINT size = count * sizeof(BufferEntry);
		BYTE * mem = (BYTE *)VirtualAlloc(NULL, size, 0x3000, 4);
		if (mem != NULL) {
			memset(mem, 0, size);
			self->entries = (BufferEntry *)mem;
			self->count = count;
			AddToRegistry(&self->entries, self);
			return 0;
		}
		return 0x8007000E;
	}
	return 0x80070057;
}

// CDrawBuffer's slot 10: folded into 0x00157F20.
void __stdcall CDrawBuffer::DrawStrip(UINT vertexCount) {
}

// Address: 0x00159C20
// Status: matching
// Releases the entries' buffers and memory, then the entries.
void __stdcall FreeEntries(CBufferEntryList * self) {
	if (self->entries != NULL) {
		for (UINT i = 0; i < self->count; i++) {
			self->FreeEntry(&self->entries[i]);
		}
		VirtualFree(self->entries, 0, MEM_RELEASE);
		self->entries = NULL;
		self->count = 0;
	}
	RemoveFromRegistry(&self->entries, self);
}

// Address: 0x00159C90
// Status: matching
// Gives out the entry's memory block (its address, the stride of the vertices and the count)
// and makes it writable.
HRESULT __stdcall CBufferEntryList::MakeEntryWritable(BufferEntry * entry, BYTE * * outData, UINT * outStride3, UINT * outCount) {
	BYTE * data = entry->data;
	if (data != NULL) {
		UINT stride = entry->buffer->GetBufferProperty(3);
		if (outData != NULL) {
			*outData = data;
		}
		if (outStride3 != NULL) {
			*outStride3 = stride;
		}
		if (outCount != NULL) {
			*outCount = entry->format;
		}
		DWORD old = 0;
		VirtualProtect(data, entry->vertexSize * stride, 4, &old);
		return 0;
	}
	return 0x80004005;
}

// Address: 0x00159D00
// Status: matching
// Makes the entry's memory block read-only again.
void __stdcall CBufferEntryList::MakeEntryReadOnly(BufferEntry * entry) {
	BYTE * data = entry->data;
	UINT stride = entry->buffer->GetBufferProperty(3);
	DWORD old = 0;
	VirtualProtect(data, entry->vertexSize * stride, 2, &old);
}

inline CBufferEntryList::CBufferEntryList() : entries(NULL), count(0), vertexMemory(0), indexMemory(0), refCnt(0) {}

// CVectorBuffer's Release: folded into the shared body 0x0014D080.
ULONG __stdcall CVectorBuffer::Release() {
	return 0;
}

inline CBufferEntryList::~CBufferEntryList() {}
// Layout: stand-in (an uncalled member whose delete places the deleting destructor)
inline void CBufferEntryList::Delete_MAYBE() { delete this; } // never called; places the deleting destructor

// CDrawBuffer's slot 11: folded into 0x00157F20.
void __stdcall CDrawBuffer::DrawList(UINT vertexCount) {
}

// Address: 0x00159D40
// Status: matching
ULONG __stdcall CBufferEntryList::Release() {
	ULONG count = this->refCnt - 1;
	this->refCnt = count;
	if (count == 0) {
		FreeEntries(this);
		delete this;
		count = 0;
	}
	return count;
}

// Address: 0x00159D70
// Status: matching
HRESULT __stdcall CDrawFactory::CreateEntryList(UINT count, DWORD unused, CBufferEntryList * * out) {
	CBufferEntryList * obj = new CBufferEntryList;
	if (obj != NULL) {
		HRESULT res = obj->QueryInterface(&g_iidCBufferEntryList, (void * *)&obj);
		if (res >= 0) {
			res = AllocEntries(obj, count, unused);
			if (res >= 0) {
				*out = obj;
				return 0;
			}
		}
		delete obj;
		*out = NULL;
		return res;
	}
	*out = NULL;
	return 0x8007000E;
}

// Address: 0x00159E20
// Status: matching
// Releases every object in the registry (until its count is zero) and frees the registry.
void __stdcall ReleaseRegistry(void * node) {
	if (g_registryCapacity != 0) {
		for (UINT i = 0; i < g_registryCapacity; i++) {
			if (g_registry[i] != NULL) {
				IUnknown * object;
				do {
					object = (IUnknown *)g_registry[i];
				} while (object->Release() != 0);
				g_registry[i] = NULL;
			}
		}
		if (g_registry != NULL) {
			GlobalFree(g_registry);
			g_registry = NULL;
			g_registryCapacity = 0;
		}
	}
}

