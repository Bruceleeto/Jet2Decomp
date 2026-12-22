/* JSRF Decompilation: JSRF/Input/PadHost.hpp
Types of the object 0x00065940-0x00065CAF: the pad state that the game loop
reads from CMusashi once per frame (g_inputs).
*/

#ifndef PADHOST_HPP
#define PADHOST_HPP

#include <stddef.h>
#include <xtl.h>
#include "../CMusashi.hpp"

// The state of one pad as CMusashi keeps it
#include "PadState.hpp"


// Pad state, one per controller at 0x00251DE0 (stride 0x40)
// Pad state, one per controller at 0x00251DE0 (stride 0x40)
struct Inputs {
	UINT  downButtonMask;      // 0x00
	UINT  heldButtonMask;      // 0x04
	UINT  pressedButtonMask;   // 0x08
	UINT  releasedButtonMask;  // 0x0C
	int   startButtonState_MAYBE;
	float lStickX;
	float lStickY;
	float rStickX1;
	float rStickX2;
	float rStickY1;
	float rStickY2;
	float rTrigger;
	float lTrigger;
	int   lStickAngle;
	float lStickMagnitude;
	BOOL  connected;
};

extern Inputs g_inputs[5];
// The pad state of the active controller (0x00251EE0), right after g_inputs
#define g_activeControllerInput_MAYBE g_inputs[4]   // some code gets here by controller 4

extern CMusashi * g_lpMusashi;

void __cdecl initInputs_MAYBE(void);
void __stdcall readInput(void);
void __cdecl setStartButtonStatesToZero(void);

float __cdecl FSqrt(float x);
int xyToAngle(float x, float y);
extern UINT g_activeController_MAYBE;
extern int g_controllerReconnected_MAYBE;

#endif
