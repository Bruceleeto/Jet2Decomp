/* JSRF Decompilation: MUSASHI/InputEntryPoints.cpp
MUSASHI, object 0x00166590-0x001667CC: what makes the objects of the input wrapper. The helper
that CreateInstance (CInputClassFactory.cpp) calls, the factory's LockServer and the three entry points.
*/

#include "CInputClassFactory.hpp"

#include "CDirectInput8.hpp"

// The factory's constructor, defined where the factory is made (CInputClassFactory.cpp has why).
inline CInputClassFactory::CInputClassFactory() : outer(NULL), refCnt(1) {
}

// Address: 0x00166590
// Status: matching
// Constructs the manager (0x28 bytes) for the outer object.
HRESULT __stdcall NewManager(IUnknown * outer, IUnknown * * out) {
	if (out != NULL) {
		CDirectInput8 * manager = new CDirectInput8(outer);
		if (manager != NULL) {
			*out = (IUnknown *)manager;
			return S_OK;
		}
		*out = NULL;
		return E_OUTOFMEMORY;
	}
	return E_INVALIDARG;
}

// Address: 0x00166630
// Status: matching
// IClassFactory::LockServer: counts the locks (g_inputFactoryLocks).
HRESULT __stdcall CInputClassFactory::LockServer(BOOL lock) {
	if (lock) {
		_InterlockedIncrement(&g_inputFactoryLocks);
	} else {
		_InterlockedDecrement(&g_inputFactoryLocks);
	}
	return S_OK;
}

// Address: 0x00166660
// Status: matching
// Hands out the class factory of the input wrapper for its class id (DllGetClassObject).
HRESULT __stdcall GetInputClassObject(const IID * clsid, const IID * riid, void * * out) {
	if (SameIID(clsid, &CLSID_DirectInput8)) {
		CInputClassFactory * factory = new CInputClassFactory;
		if (factory != NULL) {
			HRESULT hr = factory->QueryInterface(riid, out);
			factory->Release();
			return hr;
		}
		return E_OUTOFMEMORY;
	}
	return CLASS_E_CLASSNOTAVAILABLE;
}

// Address: 0x001666E0
// Status: matching
// CoCreateInstance for the input wrapper: gets the factory, creates the object and asks it for
// the interface.
HRESULT __stdcall CreateInputObject(const IID * clsid, IUnknown * outer, DWORD context, const IID * riid, void * * out) {
	IClassFactory * factory;
	HRESULT hr = GetInputClassObject(clsid, &IID_IClassFactory, (void * *)&factory);
	if (hr >= 0) {
		IUnknown * object;
		hr = factory->CreateInstance(outer, *riid, (void * *)&object);
		if (hr >= 0) {
			hr = object->QueryInterface(*riid, out);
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

// Address: 0x00166760
// Status: matching
// Creates the manager of the input wrapper (class 0x001E2178) for riid and initializes it with
// instance and version (slot 7); the result is handed out with a reference of its own. The
// object lives in the stack slot of the argument that holds the result pointer.
HRESULT __stdcall CreateInputWrapperManager(DWORD instance, DWORD version, const IID * riid, void * * out, IUnknown * outer) {
	HRESULT hr;
	if (out) {
		IUnknown * object;
		hr = CreateInputObject(&CLSID_DirectInput8, outer, 1, riid, (void * *)&object);
		if (hr >= 0) {
			hr = ((IDirectInput8Base *)object)->MakeControllers(instance, version);
			if (hr >= 0) {
				object->AddRef();
				*out = object;
			}
			if (object != NULL) {
				object->Release();
			}
		}
	} else {
		hr = E_INVALIDARG;
	}
	return hr;
}

extern const IID CLSID_DirectInput8;

// Address: 0x00265184
LONG g_inputFactoryLocks = 0;


// DirectInput's effect and object GUIDs, kept here behind the factory's vtable and ahead of this
// object's own ids: the effect creators of the device object and the data format below read them.
extern const IID GUID_Spring;
// Address: 0x001E20B8
const IID GUID_Spring = { 0x13541c27, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x0, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };

extern const IID GUID_SawtoothDown;
// Address: 0x001E20C8
const IID GUID_SawtoothDown = { 0x13541c26, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x0, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };

extern const IID GUID_SawtoothUp;
// Address: 0x001E20D8
const IID GUID_SawtoothUp = { 0x13541c25, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x0, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };

extern const IID GUID_Triangle;
// Address: 0x001E20E8
const IID GUID_Triangle = { 0x13541c24, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x0, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };

extern const IID GUID_RampForce;
// Address: 0x001E20F8
const IID GUID_RampForce = { 0x13541c21, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x0, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };

extern const IID GUID_ConstantForce;
// Address: 0x001E2108
const IID GUID_ConstantForce = { 0x13541c20, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x0, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } };

extern const IID GUID_Button;
// Address: 0x001E2118
const IID GUID_Button = { 0xa36d02f0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

extern const IID GUID_Slider;
// Address: 0x001E2128
const IID GUID_Slider = { 0xa36d02e4, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

extern const IID GUID_YAxis;
// Address: 0x001E2138
const IID GUID_YAxis = { 0xa36d02e1, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

extern const IID GUID_XAxis;
// Address: 0x001E2148
const IID GUID_XAxis = { 0xa36d02e0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

extern const IID IID_IDirectInputDevice8;
// Address: 0x001E2158
const IID IID_IDirectInputDevice8 = { 0x54d41080, 0xdc15, 0x4833, { 0xa4, 0x1b, 0x74, 0x8f, 0x73, 0xa3, 0x81, 0x79 } };

extern const IID IID_IDirectInput8;
// Address: 0x001E2168
const IID IID_IDirectInput8 = { 0xbf798030, 0x483a, 0x4da2, { 0xaa, 0x99, 0x5d, 0x64, 0xed, 0x36, 0x97, 0x0 } };

extern const IID CLSID_DirectInput8;
// Address: 0x001E2178
const IID CLSID_DirectInput8 = { 0x25e609e4, 0xb259, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x0, 0x0 } };

// The objects of the joystick state that g_joystickDataFormat describes: a GUID, the offset in the state, the type and
// the flags of each.
extern const IID GUID_Button;
extern const IID GUID_Slider;
extern const IID GUID_YAxis;
extern const IID GUID_XAxis;
// DIOBJECTDATAFORMAT: 0x10 bytes.
struct DIObjectDataFormat {
	const GUID * pguid;
	DWORD dwOfs;
	DWORD dwType;
	DWORD dwFlags;
};
// Address: 0x0022EAA8
DIObjectDataFormat g_joystickObjectFormats[17] = {
	{ &GUID_XAxis, 0, 3, 0 },
	{ &GUID_YAxis, 4, 0x103, 0 },
	{ &GUID_Slider, 0x18, 0x203, 0 },
	{ &GUID_Slider, 0x1c, 0x303, 0 },
	{ &GUID_Button, 0x30, 0xc, 0 },
	{ &GUID_Button, 0x31, 0x10c, 0 },
	{ &GUID_Button, 0x32, 0x20c, 0 },
	{ &GUID_Button, 0x33, 0x30c, 0 },
	{ &GUID_Button, 0x34, 0x40c, 0 },
	{ &GUID_Button, 0x35, 0x50c, 0 },
	{ &GUID_Button, 0x36, 0x60c, 0 },
	{ &GUID_Button, 0x37, 0x70c, 0 },
	{ &GUID_Button, 0x38, 0x80c, 0 },
	{ &GUID_Button, 0x39, 0x90c, 0 },
	{ &GUID_Button, 0x3a, 0xa0c, 0 },
	{ &GUID_Button, 0x3b, 0xb0c, 0 },
	{ &GUID_Button, 0x20, 0x10, 0 }
};

extern const DIDataFormat g_joystickDataFormat;
// Address: 0x001E2188
const DIDataFormat g_joystickDataFormat = { 0x18, 0x10, 1, 0x50, 0x11, g_joystickObjectFormats };

#include "FactoryQuery.hpp"
DEFINE_FACTORY_QUERY(CInputClassFactory)
