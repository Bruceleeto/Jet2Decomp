// The window's input: its keyboard, and a pad.
#include "draw.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
#include <algorithm>
#include "../platform.h"

static XINPUT_GAMEPAD s_pad;
static pthread_mutex_t s_padLock = PTHREAD_MUTEX_INITIALIZER;
static SDL_GameController * s_controller;

void InputStart() { SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER); }

void InputRead() {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		if (event.type == SDL_QUIT) _exit(0);   // the game never ends, and its threads would go on using what exit() takes down
		if (event.type == SDL_CONTROLLERDEVICEADDED && !s_controller) s_controller = SDL_GameControllerOpen(event.cdevice.which);
		if (event.type == SDL_CONTROLLERDEVICEREMOVED && s_controller) SDL_GameControllerClose(s_controller), s_controller = NULL;
	}
	XINPUT_GAMEPAD pad = {};
	// The keyboard: arrows the left stick, IJKL the right one, TFGH the pad, the rest as listed
	const Uint8 * keys = SDL_GetKeyboardState(NULL);
	static const struct { SDL_Scancode key; WORD button; } buttons[] = {
		{ SDL_SCANCODE_T, 1 }, { SDL_SCANCODE_G, 2 }, { SDL_SCANCODE_F, 4 }, { SDL_SCANCODE_H, 8 },
		{ SDL_SCANCODE_RETURN, 0x10 }, { SDL_SCANCODE_BACKSPACE, 0x20 }, { SDL_SCANCODE_1, 0x40 }, { SDL_SCANCODE_2, 0x80 },
	};
	static const SDL_Scancode analog[8] = { SDL_SCANCODE_SPACE, SDL_SCANCODE_X, SDL_SCANCODE_Z, SDL_SCANCODE_C,
	                                        SDL_SCANCODE_E, SDL_SCANCODE_R, SDL_SCANCODE_A, SDL_SCANCODE_S };   // A B X Y black white LT RT
	for (const auto & b : buttons) if (keys[b.key]) pad.wButtons |= b.button;
	for (int i = 0; i < 8; i++) if (keys[analog[i]]) pad.bAnalogButtons[i] = 255;
	pad.sThumbLX = 32767 * (keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT]);
	pad.sThumbLY = 32767 * (keys[SDL_SCANCODE_UP] - keys[SDL_SCANCODE_DOWN]);
	pad.sThumbRX = 32767 * (keys[SDL_SCANCODE_L] - keys[SDL_SCANCODE_J]);
	pad.sThumbRY = 32767 * (keys[SDL_SCANCODE_I] - keys[SDL_SCANCODE_K]);
	if (s_controller) {
		static const SDL_GameControllerButton digital[8] = {
			SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
			SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK };
		static const SDL_GameControllerButton face[6] = { SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X,
			SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_LEFTSHOULDER };
		for (int i = 0; i < 8; i++) if (SDL_GameControllerGetButton(s_controller, digital[i])) pad.wButtons |= 1 << i;
		for (int i = 0; i < 6; i++) if (SDL_GameControllerGetButton(s_controller, face[i])) pad.bAnalogButtons[i] = 255;
		auto axis = [](SDL_GameControllerAxis which) { return (int)SDL_GameControllerGetAxis(s_controller, which); };
		pad.bAnalogButtons[6] = std::max((int)pad.bAnalogButtons[6], axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) >> 7);
		pad.bAnalogButtons[7] = std::max((int)pad.bAnalogButtons[7], axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >> 7);
		if (!pad.sThumbLX) pad.sThumbLX = axis(SDL_CONTROLLER_AXIS_LEFTX);
		if (!pad.sThumbLY) pad.sThumbLY = -1 - axis(SDL_CONTROLLER_AXIS_LEFTY);
		if (!pad.sThumbRX) pad.sThumbRX = axis(SDL_CONTROLLER_AXIS_RIGHTX);
		if (!pad.sThumbRY) pad.sThumbRY = -1 - axis(SDL_CONTROLLER_AXIS_RIGHTY);
	}
	pthread_mutex_lock(&s_padLock);
	s_pad = pad;
	pthread_mutex_unlock(&s_padLock);
}

// On top of the scripted presses: a stick goes to whichever is pushed further, as a real one at rest is never quite 0
void RendererPad(XINPUT_GAMEPAD * pad) {
	pthread_mutex_lock(&s_padLock);
	pad->wButtons |= s_pad.wButtons;
	for (int i = 0; i < 8; i++) pad->bAnalogButtons[i] = std::max(pad->bAnalogButtons[i], s_pad.bAnalogButtons[i]);
	if (abs(s_pad.sThumbLX) > abs(pad->sThumbLX)) pad->sThumbLX = s_pad.sThumbLX;
	if (abs(s_pad.sThumbLY) > abs(pad->sThumbLY)) pad->sThumbLY = s_pad.sThumbLY;
	if (abs(s_pad.sThumbRX) > abs(pad->sThumbRX)) pad->sThumbRX = s_pad.sThumbRX;
	if (abs(s_pad.sThumbRY) > abs(pad->sThumbRY)) pad->sThumbRY = s_pad.sThumbRY;
	pthread_mutex_unlock(&s_padLock);
}
