// The console around the game, on Linux: pads, memory units, saves, the dashboard's settings.
#include <stdlib.h>
#include <string>
#include <xtl.h>
#include "../platform.h"

extern "C" {

XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE, XDEVICE_TYPE_MEMORY_UNIT_TABLE;

// ---- pads: one, in the first port, that nothing is pressed on yet ----

void __stdcall XInitDevices(ULONG, XDEVICE_PREALLOC_TYPE *) {}
DWORD __stdcall XGetDevices(XPP_DEVICE_TYPE * type) { return type == &XDEVICE_TYPE_GAMEPAD_TABLE ? 1 : 0; }
BOOL __stdcall XGetDeviceChanges(XPP_DEVICE_TYPE * type, PDWORD insertions, PDWORD removals) {
	static bool told;
	*insertions = *removals = 0;
	if (type != &XDEVICE_TYPE_GAMEPAD_TABLE || told) return FALSE;
	told = true;
	*insertions = 1;
	return TRUE;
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
ULONG __stdcall XInputGetState(void *, XINPUT_STATE * state) {
	memset(state, 0, sizeof *state);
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
