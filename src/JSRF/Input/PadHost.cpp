/* JSRF Decompilation: JSRF/Input/PadHost.cpp
Object 0x00065940-0x00065CAF: the input state. initInputs clears g_inputs and
asks CMusashi to read the pads, readInput turns CMusashi's pad state into
g_inputs once per frame, setStartButtonStatesToZero clears the "armed" flags.

*/

#include "PadHost.hpp"

#define BIT(word, n) (((word) >> (n)) & 1)

// Address: 0x00065940
// Status: matching
void __cdecl initInputs_MAYBE(void) {
	g_controllerReconnected_MAYBE = 0;
	for (UINT i = 0; i < 4; i++) {
		g_inputs[i].pressedButtonMask = 0;
		g_inputs[i].releasedButtonMask = 0;
		g_inputs[i].heldButtonMask = 0;
		g_inputs[i].downButtonMask = 0;
		g_inputs[i].startButtonState_MAYBE = 0;
		g_inputs[i].lStickX = 0;
		g_inputs[i].lStickY = 0;
		g_inputs[i].rStickX1 = 0;
		g_inputs[i].rStickX2 = 0;
		g_inputs[i].rStickY1 = 0;
		g_inputs[i].rStickY2 = 0;
		g_inputs[i].lTrigger = 0;
		g_inputs[i].rTrigger = 0;
		g_inputs[i].lStickAngle = 0;
		g_inputs[i].lStickMagnitude = 0;
	}
	g_lpMusashi->ReadControllers();
}

// Address: 0x000659C0
// Status: matching
// The old held and start masks are read into locals ahead of the five button statements (held first); the edges and the
// new masks are made from them, and the entry's down mask is stored last. The triggers are bytes 2 and 3 of the second
// button word; the button words declared c, b, a give b and c their registers and a its place on the stack.
void __stdcall readInput(void) {
	g_lpMusashi->ReadControllers();
	UINT i = 0;
	do {
		PadState * pad = &g_lpMusashi->controllers[i];
		int c = pad->buttonsC;
		int b = pad->buttonsB;
		int a = pad->buttonsA;
		UINT down = (((((((((((BIT(c, 31) << 1 | BIT(c, 23)) << 1 | BIT(b, 31)) << 1 | BIT(b, 23)) << 1 | BIT(b, 15)) << 1 |
			BIT(a, 31)) << 1 | BIT(a, 23)) << 1 | BIT(b, 7)) << 1 | BIT(a, 15)) << 1 | BIT(a, 7)) << 1 | BIT(c, 15)) << 1 | BIT(c, 7));
		int hat = pad->hat;
		if (hat != -1) {
			if (hat <= 0x1194 || hat >= 0x7B0C) {
				down |= 0x1000;
			}
			if (hat >= 0x34BC && hat <= 0x57E4) {
				down |= 0x2000;
			}
			if (hat >= 0x57E4 && hat <= 0x7B0C) {
				down |= 0x4000;
			}
			if (hat >= 0x1194 && hat <= 0x34BC) {
				down |= 0x8000;
			}
		}
		UINT held = g_inputs[i].heldButtonMask;
		UINT start = g_inputs[i].startButtonState_MAYBE;
		g_inputs[i].pressedButtonMask = ~held & start & down;
		g_inputs[i].releasedButtonMask = ~down & start & held;
		g_inputs[i].heldButtonMask = start & down;
		g_inputs[i].startButtonState_MAYBE = ~down | start;
		g_inputs[i].downButtonMask = down;
		g_inputs[i].lStickX = (float)pad->lStickX * 0.0001f;
		g_inputs[i].lStickY = (float)pad->lStickY * 0.0001f;
		g_inputs[i].rStickX1 = (float)pad->rStickX * 0.0001f;
		g_inputs[i].rStickX2 = (float)pad->rStickX * 0.0001f;
		g_inputs[i].rStickY1 = (float)pad->rStickY * 0.0001f;
		g_inputs[i].rStickY2 = (float)pad->rStickY * 0.0001f;
		g_inputs[i].lTrigger = (float)((pad->buttonsB >> 16) & 0xFF) * (1.0f / 255.0f);
		g_inputs[i].rTrigger = (float)((pad->buttonsB >> 24) & 0xFF) * (1.0f / 255.0f);
		g_inputs[i].lStickAngle = xyToAngle(g_inputs[i].lStickX, -g_inputs[i].lStickY);
		float magnitude = FSqrt(g_inputs[i].lStickX * g_inputs[i].lStickX + g_inputs[i].lStickY * g_inputs[i].lStickY) / FSqrt(2.0f);
		if (magnitude < 0.25f) {
			magnitude = 0.0f;
		} else if (magnitude > 0.7f) {
			magnitude = 1.0f;
		} else {
			magnitude = (magnitude - 0.25f) * 2.2222223f;
		}
		g_inputs[i].lStickMagnitude = magnitude;
		g_inputs[i].connected = (g_lpMusashi->connectedMask & (1 << i)) >> i;
		i++;
	} while (i < 4);
	g_activeControllerInput_MAYBE = g_inputs[g_activeController_MAYBE];
}

// Address: 0x00065C80
// Status: matching
void __cdecl setStartButtonStatesToZero(void) {
	for (UINT i = 0; i < 4; i++) {
		g_inputs[i].startButtonState_MAYBE = 0;
	}
}

// Address: 0x00251DD8
int g_controllerReconnected_MAYBE = 0;

// Address: 0x00251DE0
Inputs g_inputs[5] = { 0 };

// Address: 0x00251F20
UINT g_activeController_MAYBE = 0;
