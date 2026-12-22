/* JSRF Decompilation: MUSASHI/InputManager.cpp
The object after CManagerFactory: the manager of the input wrapper, CInputManager, up to
0x00161C60. Its two lists are vectors of different types, so _Xlen and _Insert_n are instantiated
twice; the code folds and each second exception table stays in the image, ahead of the first.
*/

#include "CManagerFactory.hpp"
#include "CEventGroup.hpp"

#pragma intrinsic(_InterlockedIncrement, _InterlockedDecrement)

// The device whose vertical blank callback setVBlankCallback sets
#include <xtl.h>

extern UINT g_vblankCount;

// The factory's constructor, defined where the factory is made (InputManagerFactory.cpp has why).
inline CManagerFactory::CManagerFactory() : outer(0), refCnt(1) {
}

// Address: 0x0015FAF0
// Status: matching
// Makes the manager (the 0x4C bytes of CInputManager, constructed at 0x001616F0) and stores
// it in *out; E_OUTOFMEMORY and *out = NULL when that fails.
HRESULT __stdcall MakeManager(IUnknown * outer, CInputManager * * out) {
	if (out != NULL) {
		CInputManager * manager = new CInputManager(outer);
		if (manager != NULL) {
			*out = manager;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x0015FB90
// Status: matching
// Slot 4 of the class factory (IClassFactory::LockServer).
HRESULT __stdcall CManagerFactory::LockServer(BOOL lock) {
	if (lock) {
		_InterlockedIncrement(&g_inputLockCount);
	} else {
		_InterlockedDecrement(&g_inputLockCount);
	}
	return S_OK;
}

// Address: 0x0015FBC0
// Status: matching
// DllGetClassObject: the class factory of the manager.
HRESULT __stdcall GetClassObject(const IID * clsid, const IID * riid, void * * ppv) {
	if (SameIID(clsid, &CLSID_CInputManager)) {
		CManagerFactory * factory = new CManagerFactory;
		if (factory != NULL) {
			HRESULT hr = factory->QueryInterface(riid, ppv);
			factory->Release();
			return hr;
		}
		return E_OUTOFMEMORY;
	}
	return CLASS_E_CLASSNOTAVAILABLE;
}

// Address: 0x0015FC40
// Status: matching
// CoCreateInstance for the manager: gets the class factory, makes the object and asks it for
// the interface (the context is not used).
HRESULT __stdcall CreateClassInstance(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * ppv) {
	IClassFactory * factory;
	HRESULT hr = GetClassObject(clsid, &IID_IClassFactory, (void * *)&factory);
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

// Address: 0x0015FCC0
// Status: matching
// The entry point of the wrapper (DirectInput8Create shaped): makes the manager and
// initializes it; the manager is released again when that fails.
HRESULT __stdcall CreateInputManager(DWORD instance, DWORD window, DWORD unused, IInputManager * * out, IUnknown * outer) {
	HRESULT hr;
	if (out != NULL) {
		hr = CreateClassInstance(&CLSID_CInputManager, outer, 1, &IID_IInputManager, (void * *)out);
		if (hr >= 0) {
			hr = (*out)->Initialize(instance, window, unused);
			if (hr >= 0) {
				hr = (*out)->PollDevices(NULL, NULL);
			}
			if (hr < 0) {
				if (*out != NULL) {
					(*out)->Release();
					*out = NULL;
				}
			}
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

// The locks of the server (LockServer).

// Address: 0x00265178
LONG g_inputLockCount = 0;

#include "FactoryQuery.hpp"
DEFINE_FACTORY_QUERY(CManagerFactory)
