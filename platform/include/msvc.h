/* VC7's keywords in GCC's words. Included ahead of every file (Makefile). */
#ifndef MSVC_H
#define MSVC_H

#define __int64 long long
#define __forceinline inline __attribute__((always_inline))
#define __inline inline

#define __cdecl    __attribute__((cdecl))
#define __stdcall  __attribute__((stdcall))
#define __fastcall __attribute__((fastcall))
#define __thiscall __attribute__((thiscall))

#define __declspec(x) MSVC_DECLSPEC_##x
#define MSVC_DECLSPEC_naked       __attribute__((naked))
#define MSVC_DECLSPEC_novtable
#define MSVC_DECLSPEC_noinline    __attribute__((noinline))
#define MSVC_DECLSPEC_selectany   __attribute__((weak))
#define MSVC_DECLSPEC_align(n)    __attribute__((aligned(n)))

static inline unsigned int _rotl(unsigned int x, int n) { return x << (n & 31) | x >> (-n & 31); }

#define _InterlockedIncrement(p) __sync_add_and_fetch((volatile long *)(p), 1)
#define _InterlockedDecrement(p) __sync_sub_and_fetch((volatile long *)(p), 1)

#endif
