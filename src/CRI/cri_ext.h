/* Declarations of ADX library functions and globals shared between the
   objects under src/CRI. */
#ifndef CRI_EXT_H
#define CRI_EXT_H
#include "cri.h"

extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)

extern void ADXCRS_Lock(void);
extern void ADXCRS_Unlock(void);
extern void LSC_Destroy(void *lsc);
extern void ADXRNA_Destroy(ADXRNA rna);
extern void ADXSJD_Destroy(ADXSJD sjd);
extern void ADXAMP_Destroy(ADXAMP amp);
extern SJ SJRBF_Create(void *buf, Sint32 len, Sint32 xlen);
extern ADXSJD ADXSJD_Create(SJ sjf, Sint32 maxnch, SJ *sjo);
extern void ADXERR_CallErrFunc2(const char *msg, const char *path);
extern void ADXERR_CallErrFunc1(const char *msg);
extern void cvFsEntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
extern Sint32 cvFsAddDev(const char *name, void (*func)(), void *arg);
extern void cvFsSetDefDev(const char *name);
extern void mfCiGetInterface();
extern void wxCiGetInterface();
extern void cvfssetbuf(Sint32 buf);
extern void wxFicSetup(void);
extern void wxFicTeardown(void);
extern void cvFsFinish(void);
struct MWRNA_LOCK_IF;
extern void mwRnaSetupSnd(struct MWRNA_LOCK_IF *iface, void *arg);
extern void ADXCRS_Init(void);
extern void SJUNI_Init(void);
extern void SJRBF_Init(void);
extern void SJMEM_Init(void);
extern void ADXERR_Init(void);
extern void ADXSJD_Init(void);
extern void ADXF_Init_MAYBE(void);
extern void ADXRNA_Init(void);
extern void LSC_Init(void);
extern Sint32 ADXXB_ExecServerEx(void *obj);
extern Sint32 SVM_SetCbSvr(Sint32 id, void (*func)(void *obj), void *obj);
extern void SVM_DelCbSvr(Sint32 id, Sint32 handle);
extern void ADXRNA_Finish(void);
extern void ADXF_Finish_MAYBE(void);
extern void LSC_Finish(void);
extern void SFA_Finish(void);
extern void ADXSJD_Finish(void);
extern void SJMEM_Finish(void);
extern void SJRBF_Finish(void);
extern void SJUNI_Finish(void);
extern Sint32 adxxb_init_cnt;
extern Sint32 adxxb_svr_handle;
extern Sint32 adxxb_svr_enable_MAYBE;

#endif
