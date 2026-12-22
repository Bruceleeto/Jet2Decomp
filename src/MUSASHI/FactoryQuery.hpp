/* QueryInterface of a class factory, the same in all of them: the linker had merged them with CEventFactory's
(EventFactory.cpp), and only that one was written. `outer` is each factory's member at 0x04. */
#ifndef MUSASHI_FACTORYQUERY_HPP
#define MUSASHI_FACTORYQUERY_HPP

#define DEFINE_FACTORY_QUERY(Factory) \
	HRESULT __stdcall Factory::QueryInterface(const IID * riid, void * * ppvObject) { \
		if (memcmp(riid, &IID_IUnknown, sizeof(IID)) == 0 || memcmp(riid, &IID_IClassFactory, sizeof(IID)) == 0) { \
			*ppvObject = this; \
			this->AddRef(); \
			return S_OK; \
		} \
		IUnknown * outer = ((IUnknown * *)this)[1]; \
		if (outer != NULL) { \
			return outer->QueryInterface(*riid, ppvObject); \
		} \
		*ppvObject = NULL; \
		return E_NOINTERFACE; \
	}

#endif
