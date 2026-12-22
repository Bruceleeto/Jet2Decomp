// The window of the software PVR, on Linux.
#include "window.h"
#include <SDL2/SDL.h>
#include <vector>
#include "pvr_host.h"

bool WindowOpen() { return !pvr_host_open("JSRF", 2); }

void WindowShot(const char * name) {
	enum { WIDTH = 640, HEIGHT = 480 };
	std::vector<uint8_t> rows(WIDTH * HEIGHT * 3);
	pvr_host_read_front(rows.data(), WIDTH * 3);
	SDL_Surface * picture = SDL_CreateRGBSurfaceFrom(rows.data(), WIDTH, HEIGHT, 24, WIDTH * 3, 0xFF, 0xFF00, 0xFF0000, 0);
	SDL_SaveBMP(picture, name);
	SDL_FreeSurface(picture);
}
