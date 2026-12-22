// CompileFlags: /O2 /Gy
/* CRI middleware lock helpers: jump thunks to the server manager's lock and unlock
   (SVM_Lock / SVM_Unlock of svm.c) as used by wxCi (wxci.c) and
   mwRna (mw_rna.c), and the two loops that drop every lock held by the current
   thread (while GetThreadPriority(-2) reports 15 the unlock is called and
   counted) and take them again. Unit evidence: the four functions are the only
   direct users of the mwSnd lock callbacks, and they are adjacent. Written from
   the disassembly. */
#include "cri_ext.h"

extern void SVM_Lock(void);
extern void SVM_Unlock(void);
extern int __stdcall GetThreadPriority(void *thread);
// Layout: stand-in (a made-up local function standing in for the SDK's GetCurrentThread)
static void *GetCurrentThread(void)
{
	return (void *)-2;
}

// Address: 0x00143790
// Status: matching
void wxCrsLock(void)
{
	SVM_Lock();
}

// Address: 0x001437A0
// Status: matching
void wxCrsUnlock(void)
{
	SVM_Unlock();
}

// Address: 0x001437B0
// Status: matching
// Releases the lock until the current thread priority leaves 15; returns the
// number of unlocks, which wxCrsRestoreLock undoes. It stops too when this thread does not hold the lock.
extern Sint32 adxm_lock_level;
extern volatile unsigned int adxm_lock_owner;
Sint32 wxCrsForceUnlock(void)
{
	Uint32 n;
	for (n = 0; adxm_lock_level > 0 && adxm_lock_owner == GetCurrentThreadId(); n++) {
		if (GetThreadPriority(GetCurrentThread()) != 15)
			break;
		SVM_Unlock();
	}
	return n;
}

// Address: 0x001437D0
// Status: matching
// Takes the lock n times.
void wxCrsRestoreLock(Sint32 n)
{
	while (n > 0) {
		SVM_Lock();
		n--;
	}
}
