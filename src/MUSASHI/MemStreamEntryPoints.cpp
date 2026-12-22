/* JSRF Decompilation: MUSASHI/MemStreamEntryPoints.cpp
CMemoryStreamFactory, 0x00174960-0x00174BC0.
*/

#include "fold_MemStreamEntryPoints.h"
#include "unwind_MemStreamEntryPoints.h"
#include "CWave.hpp"

// The factory's constructor, defined where the factory is made (MemStreamFactory.cpp has why).
inline CMemoryStreamFactory::CMemoryStreamFactory() : outer(NULL), refCnt(1) {
}

// Address: 0x001749F0
// Status: matching
// Constructs the object CMemoryStream (0x78 bytes) for the outer object.
HRESULT __stdcall CreateMemStream(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CMemoryStream * object = new CMemoryStream(outer);
		if (object != NULL) {
			*out = (IUnknown *)object;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x00174A90
// Status: matching
// IClassFactory::LockServer: counts the locks (g_memStreamLockCount).
HRESULT __stdcall CMemoryStreamFactory::LockServer(BOOL lock) {
	if (lock) {
		_InterlockedIncrement(&g_memStreamLockCount);
	} else {
		_InterlockedDecrement(&g_memStreamLockCount);
	}
	return S_OK;
}

// ---- the entry points of the next object ----

// Address: 0x00174AC0
// Status: matching
// DllGetClassObject: the class factory of the next object.
HRESULT __stdcall MakeClassFactory(const IID * clsid, const IID * riid, void * * ppv) {
	if (SameIID(clsid, &CLSID_MemoryStream)) {
		CMemoryStreamFactory * factory = new CMemoryStreamFactory;
		if (factory != NULL) {
			HRESULT hr = factory->QueryInterface(riid, ppv);
			factory->Release();
			return hr;
		}
		return E_OUTOFMEMORY;
	}
	return CLASS_E_CLASSNOTAVAILABLE;
}

// Address: 0x00174B40
// Status: matching
// CoCreateInstance for the next object: gets the class factory, makes the object and asks it for
// the interface (the context is not used).
HRESULT __stdcall CreateObject(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * ppv) {
	IClassFactory * factory;
	HRESULT hr = MakeClassFactory(clsid, &IID_IClassFactory, (void * *)&factory);
	if (hr >= 0) {
		IUnknown * object;
		hr = factory->CreateInstance(outer, *riid, (void * *)&object);
		if (hr >= 0) {
			hr = object->QueryInterface(*riid, ppv);
			if (object != NULL) {
				object->Release();
				object = NULL;
			}
		}
		if (factory != NULL) {
			factory->Release();
		}
	}
	return hr;
}

// Address: 0x00174BC0
// Status: matching
// The entry point of the next object: makes a memory stream and gives it the buffer.
HRESULT __stdcall CreateMemStreamFromBuffer(void * buffer, DWORD length, IMemoryStream * * out, IUnknown * outer) {
	HRESULT hr = CreateObject(&CLSID_MemoryStream, outer, 1, &IID_IMemoryStream, (void * *)out);
	if (hr >= 0) {
		HRESULT result = ((CMemoryStream *)*out)->InitStream(buffer, length);
		if (result < 0) {
			if (*out != NULL) {
				(*out)->Release();
				*out = NULL;
			}
		}
		return result;
	}
	return hr;
}

// Address: 0x002651AC
LONG g_memStreamLockCount = 0;

#include "FactoryQuery.hpp"
DEFINE_FACTORY_QUERY(CMemoryStreamFactory)
