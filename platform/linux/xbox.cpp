// The console around the game, on Linux: pads, memory units, saves, the dashboard's settings.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <xtl.h>
#include "../platform.h"

extern "C" {

XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE, XDEVICE_TYPE_MEMORY_UNIT_TABLE;

// ---- pads: one, in the first port, that only JSRF_INPUT presses ----

void __stdcall XInitDevices(ULONG, XDEVICE_PREALLOC_TYPE *) {}
DWORD __stdcall XGetDevices(XPP_DEVICE_TYPE * type) { return type == &XDEVICE_TYPE_GAMEPAD_TABLE ? 1 : 0; }
// Never a change: the pad was there from the start. The game does not list its pads while there is one to be told of.
BOOL __stdcall XGetDeviceChanges(XPP_DEVICE_TYPE *, PDWORD insertions, PDWORD removals) {
	*insertions = *removals = 0;
	return FALSE;
}
void * __stdcall XInputOpen(XPP_DEVICE_TYPE *, ULONG port, ULONG, XINPUT_POLLING_PARAMETERS *) {
	return port == 0 ? (void *)1 : NULL;
}
void __stdcall XInputClose(void *) {}
ULONG __stdcall XInputGetCapabilities(void *, XINPUT_CAPABILITIES * capabilities) {
	memset(capabilities, 0xFF, sizeof *capabilities);
	capabilities->SubType = 1;
	capabilities->Reserved = 0;
	return ERROR_SUCCESS;
}
ULONG __stdcall XInputPoll(void *) { return ERROR_SUCCESS; }
// JSRF_INPUT="start@20 a@24.5 up@30+5": presses for tests, at seconds since the game started, for a tenth of a second
// or as long as is given.
ULONG __stdcall XInputGetState(void *, XINPUT_STATE * state) {
	static const struct { const char * name; WORD button; int analog; SHORT x, y; } controls[] = {
		{ "up", 1, -1, 0, 0 }, { "down", 2, -1, 0, 0 }, { "left", 4, -1, 0, 0 }, { "right", 8, -1, 0, 0 },
		{ "start", 0x10, -1, 0, 0 }, { "back", 0x20, -1, 0, 0 }, { "lthumb", 0x40, -1, 0, 0 }, { "rthumb", 0x80, -1, 0, 0 },
		{ "a", 0, 0, 0, 0 }, { "b", 0, 1, 0, 0 }, { "x", 0, 2, 0, 0 }, { "y", 0, 3, 0, 0 },
		{ "black", 0, 4, 0, 0 }, { "white", 0, 5, 0, 0 }, { "lt", 0, 6, 0, 0 }, { "rt", 0, 7, 0, 0 },
		{ "forward", 0, -1, 0, 32767 }, { "backward", 0, -1, 0, -32767 }, { "lstick", 0, -1, -32767, 0 }, { "rstick", 0, -1, 32767, 0 },
	};
	static const double start = PlatformSeconds();
	static DWORD packet;
	memset(state, 0, sizeof *state);
	state->dwPacketNumber = ++packet;
	double now = PlatformSeconds() - start;
	const char * text = getenv("JSRF_INPUT");
	while (text && *text) {
		char name[16];
		double at, length = 0.1;
		int used = 0, more = 0;
		if (sscanf(text, " %15[^@ ]@%lf%n", name, &at, &used) < 2) break;
		text += used;
		if (*text == '+' && sscanf(text, "+%lf%n", &length, &more) == 1) text += more;
		if (now < at || now >= at + length) continue;
		for (const auto & control : controls) {
			if (strcmp(control.name, name)) continue;
			state->Gamepad.wButtons |= control.button;
			if (control.analog >= 0) state->Gamepad.bAnalogButtons[control.analog] = 255;
			if (control.x) state->Gamepad.sThumbLX = control.x;
			if (control.y) state->Gamepad.sThumbLY = control.y;
		}
	}
	RendererPad(&state->Gamepad);
	return ERROR_SUCCESS;
}
ULONG __stdcall XInputSetState(void *, XINPUT_FEEDBACK * feedback) {
	feedback->Header.dwStatus = ERROR_SUCCESS;
	return ERROR_SUCCESS;
}

// ---- memory units: none ----

DWORD __stdcall XMountMUA(DWORD, DWORD, PCHAR) { return ERROR_DEVICE_NOT_CONNECTED; }
DWORD __stdcall XUnmountMU(DWORD, DWORD) { return ERROR_SUCCESS; }

// ---- saves: a folder each, by name ----

static std::string SaveFolder(LPCSTR root, LPCWSTR name) {
	std::string folder(root, 1);
	folder += ":\\";
	for (; *name; name++) folder += *name < 0x80 && *name > ' ' && !strchr("\\/:*?\"<>|", *name) ? (char)*name : '_';
	return folder;
}
DWORD WINAPI XCreateSaveGame(LPCSTR root, LPCWSTR name, DWORD disposition, DWORD, LPSTR path, UINT size) {
	std::string folder = SaveFolder(root, name);
	WIN32_FIND_DATA data;
	HANDLE found = FindFirstFileA(folder.c_str(), &data);
	bool exists = found != INVALID_HANDLE_VALUE;
	if (exists) CloseHandle(found);
	if (!exists && disposition == OPEN_EXISTING) return ERROR_FILE_NOT_FOUND;
	if (exists && disposition == CREATE_NEW) return ERROR_ALREADY_EXISTS;
	if (!exists && !CreateDirectoryA(folder.c_str(), NULL)) return ERROR_CANNOT_MAKE;
	folder += "\\";
	if (folder.size() >= size) return ERROR_INVALID_PARAMETER;
	strcpy(path, folder.c_str());
	return ERROR_SUCCESS;
}
DWORD WINAPI XDeleteSaveGame(LPCSTR, LPCWSTR) {
	PlatformLog("XDeleteSaveGame: not done here, the save is kept");
	return ERROR_ACCESS_DENIED;
}

// A checksum in the place of the console's signature: the game compares what it stored with what it computes.
HANDLE WINAPI XCalculateSignatureBegin(DWORD) {
	DWORD * hash = (DWORD *)malloc(sizeof *hash);
	*hash = 2166136261u;
	return hash;
}
DWORD WINAPI XCalculateSignatureUpdate(HANDLE handle, const BYTE * data, ULONG bytes) {
	DWORD * hash = (DWORD *)handle;
	for (ULONG i = 0; i < bytes; i++) *hash = (*hash ^ data[i]) * 16777619u;
	return ERROR_SUCCESS;
}
DWORD WINAPI XCalculateSignatureEnd(HANDLE handle, PXCALCSIG_SIGNATURE signature) {
	DWORD words[5];
	for (int i = 0; i < 5; i++) words[i] = (*(DWORD *)handle ^ i) * 16777619u;
	memcpy(signature, words, sizeof words);
	free(handle);
	return ERROR_SUCCESS;
}

// ---- settings: an NTSC console in North America, stereo ----

DWORD WINAPI XGetVideoStandard(void) { return 1; }
DWORD WINAPI XGetVideoFlags(void) { return 0; }
DWORD WINAPI XGetAVPack(void) { return 0; }
DWORD __stdcall XGetAudioFlags(void) { return 0; }

DWORD WINAPI XLaunchNewImageA(LPCSTR image, PLAUNCH_DATA) {
	PlatformLog("the game leaves for %s", image ? image : "the dashboard");
	_Exit(0);
}

}  // extern "C"
