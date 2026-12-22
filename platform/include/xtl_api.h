/* The functions of Direct3D, DirectSound, XAPI and XInput that the game calls, declared as the libraries in src/XDK
   define them. Included by xtl.h. */
#ifndef XTL_API_H
#define XTL_API_H

#ifdef __cplusplus
extern "C" {
#endif

BOOL __stdcall XGetDeviceChanges(XPP_DEVICE_TYPE * DeviceType, PDWORD pInsertions, PDWORD pRemovals);
BOOL WINAPI CloseHandle(HANDLE hObject);
BOOL WINAPI CopyFileA(LPCSTR lpExistingFileName, LPCSTR lpNewFileName, BOOL bFailIfExists);
BOOL WINAPI CopyRect(LPRECT prcDst, const RECT *prcSrc);
BOOL WINAPI CreateDirectoryA(LPCSTR lpPathName, LPSECURITY_ATTRIBUTES lpSecurityAttributes);
BOOL WINAPI DeleteFileA(LPCSTR);
BOOL WINAPI FlushFileBuffers(HANDLE hFile);
BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR lpDirectoryName, PULARGE_INTEGER lpFreeBytesAvailableToCaller, PULARGE_INTEGER lpTotalNumberOfBytes, PULARGE_INTEGER lpTotalNumberOfFreeBytes);
BOOL WINAPI HeapDestroy(HANDLE hHeap);
BOOL WINAPI HeapFree(HANDLE hHeap, DWORD dwFlags, LPVOID lpMem);
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *lpFrequency);
BOOL WINAPI ReadFile(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead, LPOVERLAPPED lpOverlapped);
BOOL WINAPI ReadFileEx(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPOVERLAPPED lpOverlapped, LPOVERLAPPED_COMPLETION_ROUTINE lpCompletionRoutine);
BOOL WINAPI ResetEvent(HANDLE hEvent);
BOOL WINAPI SetEvent(HANDLE hEvent);
BOOL WINAPI SetFileAttributesA(LPCSTR, DWORD);
BOOL WINAPI SetFilePointerEx(HANDLE hFile, LARGE_INTEGER liDistanceToMove, PLARGE_INTEGER lpNewFilePointer, DWORD dwMoveMethod);
BOOL WINAPI SetRect(LPRECT prc, int left, int top, int right, int bottom);
BOOL WINAPI SetThreadPriority(HANDLE hThread, int nPriority);
BOOL WINAPI SetThreadPriorityBoost(HANDLE hThread, BOOL bDisablePriorityBoost);
BOOL WINAPI VirtualFree(LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType);
BOOL WINAPI VirtualProtect(PVOID lpAddress, SIZE_T dwSize, DWORD flNewProtect, PDWORD lpflOldProtect);
BOOL WINAPI WriteFile(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped);
DWORD __stdcall D3DResource_GetType(D3DResource *pResource);
DWORD __stdcall XGetAudioFlags(void);
DWORD __stdcall XGetDevices(XPP_DEVICE_TYPE * DeviceType);
DWORD __stdcall XMountMUA(DWORD dwPort, DWORD dwSlot, PCHAR pchDrive);
DWORD __stdcall XUnmountMU(DWORD dwPort, DWORD dwSlot);
DWORD WINAPI D3DDevice_Swap(DWORD Flags);
DWORD WINAPI Direct3DCreate8(DWORD Unused);
DWORD WINAPI GetFileSize(HANDLE hFile, LPDWORD lpFileSizeHigh);
DWORD WINAPI GetLastError(void);
DWORD WINAPI GetTickCount(void);
DWORD WINAPI ResumeThread(HANDLE hThread);
DWORD WINAPI SetFilePointer(HANDLE hFile, LONG lDistanceToMove, PLONG lpDistanceToMoveHigh, DWORD dwMoveMethod);
DWORD WINAPI SleepEx(DWORD dwMilliseconds, BOOL bAlertable);
DWORD WINAPI SuspendThread(HANDLE hThread);
DWORD WINAPI WaitForMultipleObjects(DWORD nCount, const HANDLE *lpHandles, BOOL bWaitAll, DWORD dwMilliseconds);
DWORD WINAPI WaitForMultipleObjectsEx(DWORD nCount, const HANDLE *lpHandles, BOOL bWaitAll, DWORD dwMilliseconds, BOOL bAlertable);
DWORD WINAPI WaitForSingleObject(HANDLE hHandle, DWORD dwMilliseconds);
DWORD WINAPI WaitForSingleObjectEx(HANDLE hHandle, DWORD dwMilliseconds, BOOL bAlertable);
DWORD WINAPI XCalculateSignatureEnd(HANDLE hCalcSig, PXCALCSIG_SIGNATURE pSignature);
DWORD WINAPI XCalculateSignatureUpdate(HANDLE hCalcSig, const BYTE *pbData, ULONG cbData);
DWORD WINAPI XCreateSaveGame(LPCSTR lpRootPathName, LPCWSTR lpSaveGameName, DWORD dwCreationDisposition, DWORD dwCreateFlags, LPSTR lpPathBuffer, UINT uSize);
DWORD WINAPI XDeleteSaveGame(LPCSTR lpRootPathName, LPCWSTR lpSaveGameName);
DWORD WINAPI XGetDiskSectorSizeA(LPCSTR lpRootPathName);
DWORD WINAPI XGetVideoFlags(void);
DWORD WINAPI XGetVideoStandard(void);
DWORD WINAPI XLaunchNewImageA(LPCSTR lpTitlePath, PLAUNCH_DATA pLaunchData);
HANDLE WINAPI CreateEventA(LPSECURITY_ATTRIBUTES lpEventAttributes, BOOL bManualReset, BOOL bInitialState, LPCSTR lpName);
HANDLE WINAPI CreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES lpThreadAttributes, DWORD dwStackSize, LPTHREAD_START_ROUTINE lpStartAddress, LPVOID lpParameter, DWORD dwCreationFlags, LPDWORD lpThreadId);
HANDLE WINAPI FindFirstFileA(LPCSTR lpFileName, LPWIN32_FIND_DATA lpFindFileData);
HANDLE WINAPI GetProcessHeap(void);
HANDLE WINAPI XCalculateSignatureBegin(DWORD dwFlags);
HGLOBAL WINAPI GlobalAlloc(UINT uFlags, SIZE_T dwBytes);
HLOCAL WINAPI GlobalFree(HLOCAL hMem);
HRESULT __stdcall DirectSoundCreate(LPVOID pguidDeviceId, LPDIRECTSOUND *ppDirectSound, LPUNKNOWN pControllingUnknown);
HRESULT __stdcall IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER pBuffer, LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor);
HRESULT __stdcall IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER pBuffer, LPDWORD pdwStatus);
HRESULT __stdcall IDirectSoundBuffer_Lock(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetAllParameters(LPDIRECTSOUNDBUFFER pBuffer, LPCDS3DBUFFER pds3db, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetConeAngles(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwInsideConeAngle, DWORD dwOutsideConeAngle, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetConeOrientation(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwPlayCursor);
HRESULT __stdcall IDirectSoundBuffer_SetDistanceFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flDistanceFactor, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetDopplerFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flDopplerFactor, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetEG(LPDIRECTSOUNDBUFFER pBuffer, LPCDSENVELOPEDESC pEnvelopeDesc);
HRESULT __stdcall IDirectSoundBuffer_SetFilter(LPDIRECTSOUNDBUFFER pBuffer, LPCDSFILTERDESC pFilter);
HRESULT __stdcall IDirectSoundBuffer_SetFrequency(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwFrequency);
HRESULT __stdcall IDirectSoundBuffer_SetHeadroom(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwHeadroom);
HRESULT __stdcall IDirectSoundBuffer_SetLFO(LPDIRECTSOUNDBUFFER pBuffer, LPCDSLFODESC pLFODesc);
HRESULT __stdcall IDirectSoundBuffer_SetMaxDistance(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flMaxDistance, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetMinDistance(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flMinDistance, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetMixBins(LPDIRECTSOUNDBUFFER pBuffer, LPCDSMIXBINS pMixBins);
HRESULT __stdcall IDirectSoundBuffer_SetPosition(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetRolloffFactor(LPDIRECTSOUNDBUFFER pBuffer, FLOAT flRolloffFactor, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetVelocity(LPDIRECTSOUNDBUFFER pBuffer, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER pBuffer, LONG lVolume);
HRESULT __stdcall IDirectSoundBuffer_Stop(LPDIRECTSOUNDBUFFER pBuffer);
HRESULT __stdcall IDirectSoundBuffer_Unlock(LPDIRECTSOUNDBUFFER pBuffer, LPVOID pvLock1, DWORD dwLockSize1, LPVOID pvLock2, DWORD dwLockSize2);
HRESULT __stdcall IDirectSound_CommitDeferredSettings(LPDIRECTSOUND pDirectSound);
HRESULT __stdcall IDirectSound_Compact(LPDIRECTSOUND pDirectSound);
HRESULT __stdcall IDirectSound_CreateSoundBuffer(LPDIRECTSOUND pDirectSound, LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pUnkOuter);
HRESULT __stdcall IDirectSound_DownloadEffectsImage(LPDIRECTSOUND pDirectSound, LPCVOID pvImageBuffer, DWORD dwImageSize, LPCDSEFFECTIMAGELOC pImageLoc, LPDSEFFECTIMAGEDESC *ppImageDesc);
HRESULT __stdcall IDirectSound_GetCaps(LPDIRECTSOUND pDirectSound, LPDSCAPS pdsc);
HRESULT __stdcall IDirectSound_GetEffectData(LPDIRECTSOUND pDirectSound, DWORD dwEffectIndex, DWORD dwOffset, LPVOID pvData, DWORD dwDataSize);
HRESULT __stdcall IDirectSound_GetSpeakerConfig(LPDIRECTSOUND pDirectSound, LPDWORD pdwSpeakerConfig);
HRESULT __stdcall IDirectSound_SetAllParameters(LPDIRECTSOUND pDirectSound, LPCDS3DLISTENER pds3dl, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetCooperativeLevel(LPDIRECTSOUND pDirectSound, HANDLE hWnd, DWORD dwLevel);
HRESULT __stdcall IDirectSound_SetDistanceFactor(LPDIRECTSOUND pDirectSound, FLOAT flDistanceFactor, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetDopplerFactor(LPDIRECTSOUND pDirectSound, FLOAT flDopplerFactor, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetEffectData(LPDIRECTSOUND pDirectSound, DWORD dwEffectIndex, DWORD dwOffset, LPCVOID pvData, DWORD dwDataSize, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetI3DL2Listener(LPDIRECTSOUND pDirectSound, LPCDSI3DL2LISTENER pProperties, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetOrientation(LPDIRECTSOUND pDirectSound, FLOAT xFront, FLOAT yFront, FLOAT zFront, FLOAT xTop, FLOAT yTop, FLOAT zTop, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetPosition(LPDIRECTSOUND pDirectSound, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetRolloffFactor(LPDIRECTSOUND pDirectSound, FLOAT flRolloffFactor, DWORD dwFlags);
HRESULT __stdcall IDirectSound_SetVelocity(LPDIRECTSOUND pDirectSound, FLOAT x, FLOAT y, FLOAT z, DWORD dwFlags);
HRESULT WINAPI D3DDevice_CreateImageSurface(UINT Width, UINT Height, D3DFORMAT D3DFormat, D3DSurface** ppSurface);
HRESULT WINAPI D3DDevice_CreateIndexBuffer(UINT Length, DWORD Usage, DWORD Format, DWORD Pool, D3DIndexBuffer **ppIndexBuffer);
HRESULT WINAPI D3DDevice_CreatePixelShader(const D3DPIXELSHADERDEF *pPSDef, DWORD* pHandle);
HRESULT WINAPI D3DDevice_CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, D3DTexture** ppTexture);
HRESULT WINAPI D3DDevice_CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, DWORD Pool, D3DVertexBuffer **ppVertexBuffer);
HRESULT WINAPI D3DDevice_CreateVertexShader(const DWORD* pDeclaration, const DWORD* pFunction, DWORD* pHandle, DWORD Usage);
HRESULT WINAPI D3DDevice_CreateVolumeTexture(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, D3DVolumeTexture** ppVolumeTexture);
HRESULT WINAPI D3DDevice_GetDepthStencilSurface(D3DSurface** ppZStencilSurface);
HRESULT WINAPI D3DDevice_LightEnable(DWORD Index, BOOL Enable);
HRESULT WINAPI D3DDevice_Reset(D3DPRESENT_PARAMETERS* pPresentationParams);
HRESULT WINAPI D3DDevice_SetLight(DWORD Index, const D3DLIGHT8* pLight8);
HRESULT WINAPI D3DTexture_GetSurfaceLevel(D3DTexture *pTexture, UINT Level, D3DSurface **ppSurfaceLevel);
HRESULT WINAPI Direct3D_CreateDevice(UINT Adapter, DWORD DeviceType, void *pUnused, DWORD Flags, D3DPRESENT_PARAMETERS *pPresentationParams, struct D3DDevice **ppNewInterface);
HRESULT WINAPI Direct3D_EnumAdapterModes(UINT Adapter, UINT Mode, D3DDISPLAYMODE* pModeRet);
HRESULT WINAPI Direct3D_GetDeviceCaps(UINT Adapter, DWORD DeviceType, D3DCAPS8* pCaps);
int WINAPI GetThreadPriority(HANDLE hThread);
int WINAPI lstrcmpA(LPCSTR lpString1, LPCSTR lpString2);
int WINAPI lstrcmpiA(LPCSTR lpString1, LPCSTR lpString2);
int WINAPI lstrlenA(LPCSTR lpString);
int WINAPI wvsprintfA(LPSTR lpOut, LPCSTR lpFmt, va_list arglist);
LPSTR WINAPI lstrcatA(LPSTR lpString1, LPCSTR lpString2);
LPSTR WINAPI lstrcpyA(LPSTR lpString1, LPCSTR lpString2);
PVOID WINAPI VirtualAlloc(PVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
UINT WINAPI Direct3D_GetAdapterModeCount(UINT Adapter);
ULONG __stdcall IDirectSound_AddRef(LPDIRECTSOUND pDirectSound);
ULONG __stdcall IDirectSoundBuffer_AddRef(LPDIRECTSOUNDBUFFER pBuffer);
ULONG __stdcall IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER pBuffer);
ULONG __stdcall IDirectSound_Release(LPDIRECTSOUND pDirectSound);
ULONG __stdcall XInputGetCapabilities(void *hDevice, XINPUT_CAPABILITIES *pCapabilities);
ULONG __stdcall XInputGetState(void *hDevice, XINPUT_STATE *pState);
ULONG __stdcall XInputPoll(void *hDevice);
ULONG __stdcall XInputSetState(void *hDevice, XINPUT_FEEDBACK *pFeedback);
ULONG WINAPI D3DDevice_AddRef();
ULONG WINAPI D3DDevice_Release();
ULONG WINAPI D3DResource_AddRef(D3DResource *);
ULONG WINAPI D3DResource_Release(D3DResource *);
void __stdcall DirectSoundDoWork(void);
void __stdcall DirectSoundUseFullHRTF(void);
void __stdcall XInitDevices(ULONG NumDeviceTypes, XDEVICE_PREALLOC_TYPE *DeviceTypes);
void __stdcall XInputClose(void *hDevice);
void * __stdcall XInputOpen(XPP_DEVICE_TYPE *XppDeviceType, ULONG dwPort, ULONG dwSlot, XINPUT_POLLING_PARAMETERS *pPollingParameters);
void * WINAPI D3D_AllocContiguousMemory(SIZE_T Size, DWORD Alignment);
void WINAPI D3DDevice_Begin(DWORD PrimitiveType);
void WINAPI D3DDevice_BlockUntilVerticalBlank();
void WINAPI D3DDevice_Clear(DWORD Count, const D3DRECT *pRects, DWORD Flags, DWORD Color, float Z, DWORD Stencil);
void WINAPI D3DDevice_CopyRects(D3DSurface* pSourceSurface, const RECT* pSourceRectsArray, UINT cRects, D3DSurface* pDestinationSurface, const POINT* pDestPointsArray);
void WINAPI D3DDevice_DeletePixelShader(DWORD Handle);
void WINAPI D3DDevice_DeleteVertexShader(DWORD Handle);
void WINAPI D3DDevice_DrawIndexedVertices(DWORD PrimitiveType, UINT VertexCount, const WORD *pIndexData);
void WINAPI D3DDevice_DrawIndexedVerticesUP(DWORD PrimitiveType, UINT VertexCount, const void *pIndexData, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride);
void WINAPI D3DDevice_DrawVertices(DWORD PrimitiveType, UINT StartVertex, UINT VertexCount);
void WINAPI D3DDevice_DrawVerticesUP(DWORD PrimitiveType, UINT VertexCount, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride);
void WINAPI D3DDevice_End();
void WINAPI D3DDevice_GetBackBuffer(INT BackBuffer, DWORD Type, D3DSurface** ppBackBuffer);
void WINAPI D3DDevice_GetGammaRamp(D3DGAMMARAMP* pRamp);
void WINAPI D3DDevice_GetRasterStatus(D3DRASTER_STATUS* pRasterStatus);
void WINAPI D3DDevice_GetTexture2(DWORD Stage, D3DBaseTexture** ppTexture);
void WINAPI D3DDevice_GetTile(DWORD Index, D3DTILE* pTile);
void WINAPI D3DDevice_GetTransform(DWORD State, D3DMATRIX* pMatrix);
void WINAPI D3DDevice_SetGammaRamp(DWORD Flags, const D3DGAMMARAMP* pRamp);
void WINAPI D3DDevice_SetIndices(D3DIndexBuffer* pIndexBuffer, UINT BaseVertexIndex);
void WINAPI D3DDevice_SetMaterial(const D3DMATERIAL8* pMaterial);
void WINAPI D3DDevice_SetPixelShader(DWORD Handle);
void WINAPI D3DDevice_SetPixelShaderConstant(DWORD Register, const void* pConstantData, DWORD ConstantCount);
void WINAPI D3DDevice_SetRenderState_BackFillMode(DWORD Value);
void WINAPI D3DDevice_SetRenderState_CullMode(DWORD Value);
void WINAPI D3DDevice_SetRenderState_DoNotCullUncompressed(DWORD Value);
void WINAPI D3DDevice_SetRenderState_Dxt1NoiseEnable(DWORD Value);
void WINAPI D3DDevice_SetRenderState_EdgeAntiAlias(DWORD Value);
void WINAPI D3DDevice_SetRenderState_FillMode(DWORD Value);
void WINAPI D3DDevice_SetRenderState_FogColor(DWORD Value);
void WINAPI D3DDevice_SetRenderState_FrontFace(DWORD Value);
void WINAPI D3DDevice_SetRenderState_LineWidth(DWORD Value);
void WINAPI D3DDevice_SetRenderState_LogicOp(DWORD Value);
void WINAPI D3DDevice_SetRenderState_MultiSampleAntiAlias(DWORD Value);
void WINAPI D3DDevice_SetRenderState_MultiSampleMask(DWORD Value);
void WINAPI D3DDevice_SetRenderState_MultiSampleMode(DWORD Value);
void WINAPI D3DDevice_SetRenderState_MultiSampleRenderTargetMode(DWORD Value);
void WINAPI D3DDevice_SetRenderState_NormalizeNormals(DWORD Value);
void WINAPI D3DDevice_SetRenderState_OcclusionCullEnable(DWORD Value);
void WINAPI D3DDevice_SetRenderState_PSTextureModes(DWORD Value);
void WINAPI D3DDevice_SetRenderState_RopZCmpAlwaysRead(DWORD Value);
void WINAPI D3DDevice_SetRenderState_RopZRead(DWORD Value);
void WINAPI D3DDevice_SetRenderState_ShadowFunc(DWORD Value);
void WINAPI D3DDevice_SetRenderState_StencilCullEnable(DWORD Value);
void WINAPI D3DDevice_SetRenderState_StencilEnable(DWORD Value);
void WINAPI D3DDevice_SetRenderState_StencilFail(DWORD Value);
void WINAPI D3DDevice_SetRenderState_TextureFactor(DWORD Value);
void WINAPI D3DDevice_SetRenderState_TwoSidedLighting(DWORD Value);
void WINAPI D3DDevice_SetRenderState_VertexBlend(DWORD Value);
void WINAPI D3DDevice_SetRenderState_YuvEnable(DWORD Value);
void WINAPI D3DDevice_SetRenderState_ZBias(DWORD Value);
void WINAPI D3DDevice_SetRenderState_ZEnable(DWORD Value);
void WINAPI D3DDevice_SetRenderTarget(D3DSurface* pRenderTarget, D3DSurface* pZBuffer);
void WINAPI D3DDevice_SetShaderConstantMode(DWORD Mode);
void WINAPI D3DDevice_SetStreamSource(UINT StreamNumber, D3DResource *pVertexBuffer, UINT Stride);
void WINAPI D3DDevice_SetTexture(DWORD Stage, D3DBaseTexture* pTexture);
void WINAPI D3DDevice_SetTextureState_BorderColor(DWORD Stage, DWORD Value);
void WINAPI D3DDevice_SetTextureState_BumpEnv(DWORD Stage, DWORD Type, DWORD Value);
void WINAPI D3DDevice_SetTextureState_ColorKeyColor(DWORD Stage, DWORD Value);
void WINAPI D3DDevice_SetTextureState_TexCoordIndex(DWORD Stage, DWORD Value);
void WINAPI D3DDevice_SetTile(DWORD Index, const D3DTILE* pTile);
void WINAPI D3DDevice_SetTransform(DWORD State, const D3DMATRIX* pMatrix);
void WINAPI D3DDevice_SetVertexData2f(INT Register, FLOAT a, FLOAT b);
void WINAPI D3DDevice_SetVertexData4f(INT Register, FLOAT a, FLOAT b, FLOAT c, FLOAT d);
void WINAPI D3DDevice_SetVertexShader(DWORD Handle);
void WINAPI D3DDevice_SetVertexShaderConstant(INT Register, const void *pConstantData, DWORD ConstantCount);
void WINAPI D3DDevice_SetVerticalBlankCallback(D3DVBLANKCALLBACK pCallback);
void WINAPI D3DDevice_SetViewport(const D3DVIEWPORT8* pViewport);
void WINAPI D3D_FreeContiguousMemory(void *pMemory);
void WINAPI D3DResource_Register(D3DResource *pResource, void *pBase);
void WINAPI D3DSurface_GetDesc(D3DSurface *pSurface, D3DSURFACE_DESC *pDesc);
void WINAPI D3DSurface_LockRect(D3DSurface *pSurface, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags);
void WINAPI D3DTexture_GetLevelDesc(D3DTexture *pTexture, UINT Level, D3DSURFACE_DESC *pDesc);
void WINAPI D3DTexture_LockRect(D3DTexture *pTexture, UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags);
void WINAPI D3DVertexBuffer_Lock(D3DVertexBuffer *pVertexBuffer, UINT OffsetToLock, UINT SizeToLock, BYTE **ppbData, DWORD Flags);
void WINAPI D3DVolumeTexture_LockBox(D3DVolumeTexture *pTexture, UINT Level, D3DLOCKED_BOX *pLockedVolume, const D3DBOX *pBox, DWORD Flags);
void WINAPI Direct3D_SetPushBufferSize(DWORD PushBufferSize, DWORD KickOffSize);
void WINAPI ExitThread(DWORD dwExitCode);
void WINAPI GetLocalTime(LPSYSTEMTIME lpLocalTime);
void WINAPI OutputDebugStringA(LPCSTR lpOutputString);
void WINAPI Sleep(DWORD dwMilliseconds);

/* not among the prototypes above: inline or in assembly in the XDK */
void WINAPI D3DDevice_SetRenderState_Simple(DWORD Method, DWORD Value);
HRESULT __stdcall IDirectSoundBuffer_SetConeOutsideVolume(LPDIRECTSOUNDBUFFER pBuffer, LONG lConeOutsideVolume, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetMode(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwMode, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetI3DL2Source(LPDIRECTSOUNDBUFFER pBuffer, LPCDSI3DL2BUFFER pds3db, DWORD dwFlags);
HRESULT __stdcall IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER pBuffer, DWORD dwLoopStart, DWORD dwLoopLength);
HRESULT __stdcall IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER pBuffer, LPVOID pvBufferData, DWORD dwBufferBytes);
HRESULT WINAPI Direct3D_CheckDeviceFormat(UINT Adapter, DWORD DeviceType, DWORD AdapterFormat, DWORD Usage, DWORD RType, DWORD CheckFormat);
HRESULT WINAPI Direct3D_CheckDepthStencilMatch(UINT Adapter, DWORD DeviceType, DWORD AdapterFormat, DWORD RenderTargetFormat, DWORD DepthStencilFormat);
void WINAPI XGSetVertexBufferHeader(UINT Length, DWORD Usage, DWORD FVF, DWORD Pool, D3DVertexBuffer * pBuffer, UINT Data);
void WINAPI XGSetIndexBufferHeader(UINT Length, DWORD Usage, DWORD Format, DWORD Pool, D3DIndexBuffer * pBuffer, UINT Data);
void WINAPI XGSetSurfaceHeader(UINT Width, UINT Height, D3DFORMAT Format, D3DSurface * pSurface, UINT Data, UINT Pitch);
HRESULT WINAPI XGCompressRect(LPVOID pDestBuf, D3DFORMAT DestFormat, DWORD DestPitch, UINT Width, UINT Height, LPVOID pSrcData, D3DFORMAT SrcFormat, DWORD SrcPitch, FLOAT AlphaRef, DWORD Flags);
DWORD WINAPI XGetAVPack(void);
#ifdef __DREAMCAST__
#define _gcvt XboxGcvt   /* newlib has another function of that name */
#endif
char * __cdecl _gcvt(double value, int digits, char * buffer);
extern WORD * D3D__IndexData;
extern DWORD D3D__RenderState[];
extern DWORD D3D__TextureState[4][32];
extern DWORD D3D__DirtyFlags;
extern const DWORD D3DSIMPLERENDERSTATEENCODE[];
extern const DWORD D3DDIRTYFROMRENDERSTATE[];
extern const DWORD D3DDIRTYFROMTEXTURESTATE[];
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER * lpPerformanceCount);
void WINAPI InitializeCriticalSection(CRITICAL_SECTION * section);
void WINAPI EnterCriticalSection(CRITICAL_SECTION * section);
void WINAPI LeaveCriticalSection(CRITICAL_SECTION * section);
void WINAPI DeleteCriticalSection(CRITICAL_SECTION * section);
LPVOID WINAPI HeapAlloc(HANDLE hHeap, DWORD dwFlags, SIZE_T dwBytes);
HANDLE WINAPI GetCurrentThread(void);
DWORD WINAPI GetCurrentThreadId(void);
int __cdecl wsprintfA(LPSTR lpOut, LPCSTR lpFmt, ...);

#ifdef __cplusplus
}

/* the C++ names of the same functions */
struct IDirectSound
{
    __inline HRESULT __stdcall CreateSoundBuffer(LPCDSBUFFERDESC pdsbd, LPDIRECTSOUNDBUFFER *ppBuffer, LPUNKNOWN pUnkOuter)
    {
        return IDirectSound_CreateSoundBuffer(this, pdsbd, ppBuffer, pUnkOuter);
    }
};
struct IDirectSoundBuffer
{
    __inline ULONG __stdcall AddRef(void) { return IDirectSoundBuffer_AddRef(this); }
    __inline ULONG __stdcall Release(void) { return IDirectSoundBuffer_Release(this); }
    __inline HRESULT __stdcall SetFrequency(DWORD dwFrequency) { return IDirectSoundBuffer_SetFrequency(this, dwFrequency); }
    __inline HRESULT __stdcall SetVolume(LONG lVolume) { return IDirectSoundBuffer_SetVolume(this, lVolume); }
    __inline HRESULT __stdcall SetLFO(LPCDSLFODESC pLFODesc) { return IDirectSoundBuffer_SetLFO(this, pLFODesc); }
    __inline HRESULT __stdcall SetEG(LPCDSENVELOPEDESC pEnvelopeDesc) { return IDirectSoundBuffer_SetEG(this, pEnvelopeDesc); }
    __inline HRESULT __stdcall SetFilter(LPCDSFILTERDESC pFilterDesc) { return IDirectSoundBuffer_SetFilter(this, pFilterDesc); }
    __inline HRESULT __stdcall SetMixBins(LPCDSMIXBINS pMixBins) { return IDirectSoundBuffer_SetMixBins(this, pMixBins); }
    __inline HRESULT __stdcall SetAllParameters(LPCDS3DBUFFER pds3db, DWORD dwApply) { return IDirectSoundBuffer_SetAllParameters(this, pds3db, dwApply); }
    __inline HRESULT __stdcall SetConeOutsideVolume(LONG lConeOutsideVolume, DWORD dwApply) { return IDirectSoundBuffer_SetConeOutsideVolume(this, lConeOutsideVolume, dwApply); }
    __inline HRESULT __stdcall SetMaxDistance(FLOAT flMaxDistance, DWORD dwApply) { return IDirectSoundBuffer_SetMaxDistance(this, flMaxDistance, dwApply); }
    __inline HRESULT __stdcall SetMinDistance(FLOAT flMinDistance, DWORD dwApply) { return IDirectSoundBuffer_SetMinDistance(this, flMinDistance, dwApply); }
    __inline HRESULT __stdcall SetMode(DWORD dwMode, DWORD dwApply) { return IDirectSoundBuffer_SetMode(this, dwMode, dwApply); }
    __inline HRESULT __stdcall SetDistanceFactor(FLOAT flDistanceFactor, DWORD dwApply) { return IDirectSoundBuffer_SetDistanceFactor(this, flDistanceFactor, dwApply); }
    __inline HRESULT __stdcall SetDopplerFactor(FLOAT flDopplerFactor, DWORD dwApply) { return IDirectSoundBuffer_SetDopplerFactor(this, flDopplerFactor, dwApply); }
    __inline HRESULT __stdcall SetRolloffFactor(FLOAT flRolloffFactor, DWORD dwApply) { return IDirectSoundBuffer_SetRolloffFactor(this, flRolloffFactor, dwApply); }
    __inline HRESULT __stdcall SetI3DL2Source(LPCDSI3DL2BUFFER pds3db, DWORD dwApply) { return IDirectSoundBuffer_SetI3DL2Source(this, pds3db, dwApply); }
    __inline HRESULT __stdcall Play(DWORD dwReserved1, DWORD dwReserved2, DWORD dwFlags) { return IDirectSoundBuffer_Play(this, dwReserved1, dwReserved2, dwFlags); }
    __inline HRESULT __stdcall Stop(void) { return IDirectSoundBuffer_Stop(this); }
    __inline HRESULT __stdcall SetLoopRegion(DWORD dwLoopStart, DWORD dwLoopLength) { return IDirectSoundBuffer_SetLoopRegion(this, dwLoopStart, dwLoopLength); }
    __inline HRESULT __stdcall GetStatus(LPDWORD pdwStatus) { return IDirectSoundBuffer_GetStatus(this, pdwStatus); }
    __inline HRESULT __stdcall GetCurrentPosition(LPDWORD pdwPlayCursor, LPDWORD pdwWriteCursor) { return IDirectSoundBuffer_GetCurrentPosition(this, pdwPlayCursor, pdwWriteCursor); }
    __inline HRESULT __stdcall SetCurrentPosition(DWORD dwPlayCursor) { return IDirectSoundBuffer_SetCurrentPosition(this, dwPlayCursor); }
    __inline HRESULT __stdcall SetBufferData(LPVOID pvBufferData, DWORD dwBufferBytes) { return IDirectSoundBuffer_SetBufferData(this, pvBufferData, dwBufferBytes); }
    __inline HRESULT __stdcall Lock(DWORD dwOffset, DWORD dwBytes, LPVOID *ppvAudioPtr1, LPDWORD pdwAudioBytes1, LPVOID *ppvAudioPtr2, LPDWORD pdwAudioBytes2, DWORD dwFlags) { return IDirectSoundBuffer_Lock(this, dwOffset, dwBytes, ppvAudioPtr1, pdwAudioBytes1, ppvAudioPtr2, pdwAudioBytes2, dwFlags); }
    __inline HRESULT __stdcall Unlock(LPVOID pvLock1, DWORD dwLockSize1, LPVOID pvLock2, DWORD dwLockSize2) { return IDirectSoundBuffer_Unlock(this, pvLock1, dwLockSize1, pvLock2, dwLockSize2); }
};
struct Direct3D {
	static HRESULT WINAPI CheckDeviceFormat(UINT adapter, DWORD type, DWORD adapterFormat, DWORD usage, DWORD resource, DWORD format) {
		return Direct3D_CheckDeviceFormat(adapter, type, adapterFormat, usage, resource, format);
	}
	static HRESULT WINAPI CheckDepthStencilMatch(UINT adapter, DWORD type, DWORD adapterFormat, DWORD target, DWORD depth) {
		return Direct3D_CheckDepthStencilMatch(adapter, type, adapterFormat, target, depth);
	}
};
#endif
#endif
