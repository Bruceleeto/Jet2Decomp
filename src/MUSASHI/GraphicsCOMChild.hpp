/* JSRF Decompilation: MUSASHI/GraphicsCOMChild.hpp
The gamma ramp object of MUSASHI's graphics (MGameGL.hpp): the game sets its channels from the saved contrast and
luminance through the instance g_graphicsCOMChild. */

#ifndef GRAPHICSCOMCHILD_HPP
#define GRAPHICSCOMCHILD_HPP

#include <xtl.h>

// The gamma ramp object: vtable 0x001E1270, 0x60C bytes. The virtual methods are declared in
// slot order (the compiler emits the vtable).
enum Channel : int {
	CHANNEL_R   = 1,
	CHANNEL_G   = 2,
	CHANNEL_B   = 3,
	CHANNEL_ALL = 4
};

// A working copy of one channel of the ramp and the channel it was taken from.
struct RampCopy {
	BYTE * channel;
	BYTE   entries[256];
};

struct GraphicsCOMChild {
	D3DGAMMARAMP       gammaRamp1;          // 0x004
	D3DGAMMARAMP       gammaRamp2;          // 0x304
	RampCopy *         allocatedSomething;  // 0x604
	ULONG              refCnt;              // 0x608
	static const IID   iid;                 // 0x001E1350

	GraphicsCOMChild();
	~GraphicsCOMChild();
	void Delete_MAYBE();

	virtual HRESULT __stdcall QueryInterface(IID * riid, void * * ppvObject);   // 0x00151D70
	virtual ULONG   __stdcall AddRef();                                          // 0x00152150
	virtual ULONG   __stdcall Release();                                         // 0x00152230
	virtual void    __stdcall commitGammaRamp();                                 // 0x00152210
	virtual void    __stdcall setFirstToSecond();                                // 0x00151DB0
	virtual HRESULT __stdcall setGammaRampChannel(float contrast, float luminance, Channel channel);   // 0x00151DD0
	virtual HRESULT __stdcall allocateSomeMember(BYTE * * out, UINT channel);    // 0x00152060
	virtual void    __stdcall freeSomeMember();                                  // 0x00152110
	HRESULT ReadGammaRamps();                                              // 0x001521E0
};

extern GraphicsCOMChild * g_graphicsCOMChild;

#endif
