// CompileFlags: /O2 /Gy
/* CRI ADX critical section (ADXCRS): adx_crs.obj of the CRI ADX library.
   A nesting counter around the platform lock (SVM_Lock / SVM_Unlock).
   Written from the disassembly. */
#include "cri_ext.h"

extern void SVM_Lock(void);
extern void SVM_Unlock(void);
extern Sint32 adxcrs_lvl;

// Address: 0x0013C450
// Status: matching
void ADXCRS_Init(void)
{
	adxcrs_lvl = 0;
}

// Address: 0x0013C460
// Status: matching
void ADXCRS_Lock(void)
{
	SVM_Lock();   // at every level: the level is shared by the threads, the lock is not
	adxcrs_lvl++;
}

// Address: 0x0013C480
// Status: matching
void ADXCRS_Unlock(void)
{
	adxcrs_lvl--;
	SVM_Unlock();
}

// Address: 0x0025EFEC
Sint32 adxcrs_lvl = 0;

// Address: 0x0025EFF0
Sint32 adxcrs_msk = 0;
