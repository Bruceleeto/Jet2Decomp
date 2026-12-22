/* JSRF Decompilation: JSRF/Core/CTextureSlots.cpp
Object 0x0006E000-0x0006E90F: CTextureSlots, texture
slots by key.

Order. The constructor and the five small members use nothing defined behind
them and come out first. The scalar deleting destructor waits for the
destructor, and every member that takes or frees a node waits for Link or
Free, the inline members at the end of the file: they follow in source order.
*/

#include <string.h>
#include "../Stage/CPointRegistry.hpp"
#include "CTextureSlots.hpp"
#include "../Files/Records.hpp"
#include "../../MUSASHI/CMGameGL.hpp"
#include "../../MUSASHI/MGameGL.hpp"

// Address: 0x0006E000
// Status: matching
CTextureSlots::CTextureSlots() {
	TextureSlot * pool = (TextureSlot *)operator new(0x400 * sizeof(TextureSlot));
	this->pool = pool;
	for (int i = 0; i < 0x400; i++) {
		pool[i].freeNext = &pool[i + 1];
	}
	this->freeHead = pool;
	this->freeTail = &pool[0x3FF];
	this->freeTail->freeNext = NULL;
	this->freeCount = 0x400;
	for (int j = 0; j < 256; j++) {
		this->buckets[j] = NULL;
		this->bucketTails[j] = &this->buckets[j];
	}
	for (int m = 0; m < 500; m++) {
		this->slotUsed[m] = FALSE;
	}
	this->key100Index = 0;
	this->key101Index = 0;
	for (int k = 0; k < 10; k++) {
		this->key100Handles[k] = 0xFFFFFFFF;
		this->key101Handles[k] = 0xFFFFFFFF;
	}
	this->lastKey = 0x10000;
}

// Address: 0x0006E0B0
// Status: matching
void CTextureSlots::SetKey100Handle(UINT index, DWORD handle) {
	if (index < 10) {
		this->key100Handles[index] = handle;
	}
}

// Address: 0x0006E0D0
// Status: matching
void CTextureSlots::SetKey101Handle(UINT index, DWORD handle) {
	if (index < 10) {
		this->key101Handles[index] = handle;
	}
}

// Address: 0x0006E0F0
// Status: matching
void CTextureSlots::SetKey100Index(UINT index) {
	if (index < 10) {
		this->key100Index = index;
	}
}

// Address: 0x0006E110
// Status: matching
void CTextureSlots::SetKey101Index(UINT index) {
	if (index < 10) {
		this->key101Index = index;
	}
}

// Address: 0x0006E130
// Status: matching
// Slot of a key, -1 if absent; keys 0x100 and 0x101 stand for the current
// entries of key100Handles and key101Handles.
int CTextureSlots::getTexIndex(UINT key) {
	switch (key) {
	case 0x100:
		key = this->key100Handles[this->key100Index];
		break;
	case 0x101:
		key = this->key101Handles[this->key101Index];
		break;
	}
	for (TextureSlot * node = this->buckets[key & 0xFF]; node != NULL; node = node->next) {
		if (node->key == key) {
			return node->slot < 500 ? node->slot : -1;
		}
	}
	return -1;
}

// Address: 0x0006E190
// Status: matching
// CTextureSlots::`scalar_deleting_destructor', generated with the global.

// A texture record of the files: the key, then the description, then the data
struct TextureRecord {
	UINT        key;
	DWORD       reserved_MAYBE[3];
	TextureDesc desc;   // 0x10
};

// Address: 0x0006E1C0
// Status: matching
// Takes a reference to the texture of a texture record (key, then a 16-byte
// description at +0x10 and the data at +0x20): a known key gains a reference,
// a new one gets a node and a slot that CMGameGL loads. Returns the key.
DWORD CTextureSlots::ParseTexture(void * texData) {
	TextureRecord * record = (TextureRecord *)texData;
	UINT key = record->key;
	UINT bucket = key & 0xFF;
	TextureDesc * header = &record->desc;
	TextureSlot * node;
	for (node = this->buckets[bucket]; node != NULL; node = node->next) {
		if (node->key == key) {
			node->refCount++;
			return key;
		}
	}
	node = this->freeHead;
	if (node != NULL) {
		this->freeHead = node->freeNext;
		if (this->freeHead == NULL) {
			this->freeTail = NULL;
		}
		this->freeCount--;
		this->Link(node, key, bucket);
		TextureDesc desc = *header;
		desc.data = header + 1;
		desc.flags |= 0x1000000;
		if ((desc.flags & 0x400) && desc.levels > 0) {
			for (UINT level = desc.levels - 1; level > 0; level--) {
				if ((desc.dimensions >> level) >= 4) {
					desc.levels = level + 1;
					break;
				}
			}
		}
		UINT slot;
		for (slot = 0; slot < 500; slot++) {
			if (!this->slotUsed[slot]) {
				break;
			}
		}
		if (slot < 500) {
			this->slotUsed[slot] = TRUE;
			g_pMGameGLInterface->LoadTexture(slot, &desc);
		}
		node->slot = slot;
	}
	return key;
}

// Address: 0x0006E360
// Status: matching
// Makes a new key (0x10000-0x100FF, skipping keys in use) with a slot of
// size bytes (flags 0x21002, a depth buffer); returns the key.
// Taking the node as this->freeHead->freeNext (not node->freeNext) gives the
// original store of node->next before the lea of its address.
UINT CTextureSlots::CreateDepthBufferKey_MAYBE(UINT size) {
	TextureSlot * node;
	UINT key;
	for (;;) {
		key = (this->lastKey + 1) & 0x100FF;
		this->lastKey = key;
		for (node = this->buckets[key & 0xFF]; node != NULL; node = node->next) {
			if (node->key == key) {
				break;
			}
		}
		if (node == NULL) {
			break;
		}
	}
	UINT bucket = key & 0xFF;
	if (this->freeHead != NULL) {
		node = this->freeHead;
		this->freeHead = this->freeHead->freeNext;
		if (this->freeHead == NULL) {
			this->freeTail = NULL;
		}
		this->freeCount--;
		this->Link(node, key, bucket);
		TextureDesc desc;
		desc.dimensions = size;
		desc.data = NULL;
		desc.flags = 0x21002;
		desc.levels = 0;
		UINT slot;
		for (slot = 0; slot < 500; slot++) {
			if (!this->slotUsed[slot]) {
				break;
			}
		}
		if (slot < 500) {
			this->slotUsed[slot] = TRUE;
			g_pMGameGLInterface->LoadTexture(slot, &desc);
		}
		node->slot = slot;
	}
	return key;
}

// Address: 0x0006E4E0
// Status: matching
// As CreateDepthBufferKey_MAYBE with the flags 0x20806.
UINT CTextureSlots::CreateRenderTargetKey(UINT size) {
	TextureSlot * node;
	UINT key;
	for (;;) {
		key = (this->lastKey + 1) & 0x100FF;
		this->lastKey = key;
		for (node = this->buckets[key & 0xFF]; node != NULL; node = node->next) {
			if (node->key == key) {
				break;
			}
		}
		if (node == NULL) {
			break;
		}
	}
	UINT bucket = key & 0xFF;
	if (this->freeHead != NULL) {
		node = this->freeHead;
		this->freeHead = this->freeHead->freeNext;
		if (this->freeHead == NULL) {
			this->freeTail = NULL;
		}
		this->freeCount--;
		this->Link(node, key, bucket);
		TextureDesc desc;
		desc.dimensions = size;
		desc.data = NULL;
		desc.flags = 0x20806;
		desc.levels = 0;
		UINT slot;
		for (slot = 0; slot < 500; slot++) {
			if (!this->slotUsed[slot]) {
				break;
			}
		}
		if (slot < 500) {
			this->slotUsed[slot] = TRUE;
			g_pMGameGLInterface->LoadTexture(slot, &desc);
		}
		node->slot = slot;
	}
	return key;
}

// Address: 0x0020CC40
// Keys of LoadFixedKeyTexture
static UINT g_fixedTextureKeys[2] = { 0x102, 0x103 };

// Address: 0x0018AF50
// Status: matching
// Symbol: _$E1
// Address: 0x0018CAF0
// Status: matching
// Symbol: _$E2
// Address: 0x00252790
CTextureSlots g_textureSlots;

// Address: 0x0006E660
// Status: matching
// Loads texture into the slot of key 0x102 or 0x103 (index 0 or 1), taking a
// node and a slot for the key first if it has none. Without a free node the
// original reads the slot through a null pointer.
// The found node goes through its own variable and the free list head is
// reread through this->freeHead: other forms swap eax and edx.
UINT CTextureSlots::LoadFixedKeyTexture(int index, UINT texture) {
	UINT key = g_fixedTextureKeys[index];
	UINT bucket = key & 0xFF;
	TextureSlot * node;
	for (TextureSlot * found = this->buckets[bucket]; found != NULL; found = found->next) {
		if (found->key == key) {
			node = found;
			goto load;
		}
	}
	node = NULL;
	if (this->freeHead != NULL) {
		node = this->freeHead;
		this->freeHead = this->freeHead->freeNext;
		if (this->freeHead == NULL) {
			this->freeTail = NULL;
		}
		this->freeCount--;
		this->Link(node, key, bucket);
		UINT slot;
		for (slot = 0; slot < 500; slot++) {
			if (!this->slotUsed[slot]) {
				break;
			}
		}
		if (slot < 500) {
			node->slot = slot;
			this->slotUsed[slot] = TRUE;
		}
	}
load:
	TextureDesc desc;
	desc.data = (void *)texture;
	desc.dimensions = 0x400;
	desc.flags = 0x1000206;
	desc.levels = 0;
	g_pMGameGLInterface->LoadTexture(node->slot, &desc);
	return key;
}

// Address: 0x0006E7B0
// Status: matching
// Drops a reference to a key; the last one frees its node and slot. The free
// count rises on every call, also when references remain (as in the
// original).
void CTextureSlots::ReleaseTexture(UINT key) {
	for (TextureSlot * node = this->buckets[key & 0xFF]; node != NULL; node = node->next) {
		if (node->key == key) {
			if (--node->refCount <= 0) {
				*node->prev = node->next;
				if (node->next != NULL) {
					node->next->prev = node->prev;
				} else {
					this->bucketTails[key & 0xFF] = node->prev;
				}
				this->Free(node);
				if (node->slot < 500) {
					this->slotUsed[node->slot] = FALSE;
					g_pMGameGLInterface->freeOneOrAllOfSomeTextureArray(node->slot);
				}
			}
			this->freeCount++;
			return;
		}
	}
}

// Address: 0x0006E860
// Status: matching
// Takes the textures of a list of records (each a size, then the record) and
// returns a block of their keys: the count, then the keys.
DWORD CTextureSlots::ParseTextureList(void * records) {
	UINT keys[100];
	UINT count = 0;
	BYTE * next = (BYTE *)records;
	DWORD size;
	while ((size = ReadWord(next)) != 0) {
		next += 4;
		keys[count] = ParseTexture(AlignRecord(next, size));
		next += size;
		count++;
	}
	UINT * block = (UINT *)operator new(count * 4 + 4);
	block[0] = count;
	for (UINT i = 0; i < count; i++) {
		block[i + 1] = keys[i];
	}
	return (DWORD)block;
}

// Address: 0x0006E8D0
// Status: matching
// Releases the keys of a block made by ParseTextureList and frees it.
void CTextureSlots::ReleaseTextureList(DWORD handle) {
	UINT * block = (UINT *)handle;
	for (UINT i = 0; i < block[0]; i++) {
		this->ReleaseTexture(block[i + 1]);
	}
	operator delete(block);
}

// The scalar deleting destructor 0x0006E190 has the body.
inline CTextureSlots::~CTextureSlots() {
	operator delete(this->pool);
}

// Gives a node its key and its first reference and appends it to the key's bucket.
inline void CTextureSlots::Link(TextureSlot * node, UINT key, UINT bucket) {
	node->key = key;
	node->refCount = 1;
	*this->bucketTails[bucket] = node;
	node->prev = this->bucketTails[bucket];
	node->next = NULL;
	this->bucketTails[bucket] = &node->next;
}

// Puts a node back at the end of the free list.
inline void CTextureSlots::Free(TextureSlot * node) {
	if (this->freeTail != NULL) {
		this->freeTail->freeNext = node;
		node->freeNext = NULL;
		this->freeTail = node;
	} else {
		this->freeHead = node;
		node->freeNext = NULL;
		this->freeTail = this->freeHead;
	}
}
