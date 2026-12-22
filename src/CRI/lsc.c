// CompileFlags: /O2 /Ob0 /Gy
/* CRI ADX stream controller for continuous (linked) playback (LSC): lsc_ini.obj
   and neighbours of the CRI ADX library. An LSC object is a 0x438 byte slot of
   a 12 entry table at lsc_obj with a 16 entry file list. Written from the
   disassembly. */
#include "cri_lsc.h"

extern LSC lsc_obj[16];
extern void (*lsc_stat_func)(void *obj, void *msg);
extern void *lsc_stat_obj1;
extern void *lsc_stat_obj2;

extern void LSC_CallErrFunc(const char *msg, ...);
extern char *strncpy(char *, const char *, unsigned int);
extern void ADXSTM_Stop(void *stm);
extern void lsc_ExecHndl(LSC *lsc);
extern void LSC_Stop(LSC *lsc);

// Address: 0x0013C5C0
// Status: matching
LSC *lsc_Alloc(void)
{
	LSC *lsc = 0;
	Sint32 i;
	for (i = 0; i < 16; i++) {
		if (lsc_obj[i].used == 0) {
			lsc = &lsc_obj[i];
			break;
		}
	}
	return lsc;
}

// Address: 0x0013C600
// Status: matching
// Quality: stand-in (the joint argument is copied into a local of its own only for where it is kept)
// The handle is a local copy and the lock word its own local, which is homed in the argument's dead
// slot. The unlock and the return are one join, which VC7 copies into both arms: that gives the
// original's `mov eax, esi` on the failure path, where an explicit `return 0` gives xor.
LSC *LSC_Create(SJ sj)
{
	SJ s = sj;
	LSC *lsc;
	Sint32 lock;
	Sint32 i;
	if (s == 0) {
		LSC_CallErrFunc("E0001: Illigal parameter=sj (LSC_Create)");
		return 0;
	}
	LSC_LockCrs(&lock);
	lsc = lsc_Alloc();
	if (lsc == 0) {
		LSC_CallErrFunc("E0002: Not enough instance (LSC_Create)");
	} else {
		lsc->sj = s;
		lsc->stat = 0;
		lsc->ibufSize = s->vtbl->GetNumData(s, 1) + s->vtbl->GetNumData(s, 0);
		lsc->reloadSct = (lsc->ibufSize * 8) / 10;
		for (i = 0; i < 16; i++)
			lsc->ent[i].stmStat = 0;
		lsc->used = 1;
	}
	LSC_UnlockCrs(&lock);
	return lsc;
}

// Address: 0x0013C6D0
// Status: matching
// Appends a file to the 16 entry ring of an LSC: the entry gets the previous entry's serial
// number plus one (0 after 0x7fffffff), the name (at most 0x28 bytes), three values supplied
// by the caller and zero progress. Returns the serial number, or -1 when the ring is full or
// a parameter is missing. A waiting LSC (stat 1) becomes stat 2.
Sint32 LSC_EntryFileRange(LSC *lsc, const char *fname, Sint32 a, Sint32 b, Sint32 c)
{
	LSC_ENT *ent;
	Sint32 prev;
	Sint32 n;
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return -1;
	}
	if (lsc->nstm >= 16)
		return -1;
	if (fname == 0) {
		LSC_CallErrFunc("E0011: Illigal parameter fname=%s", fname);
		return -1;
	}
	prev = lsc->ent[(lsc->appendIdx + 15) % 16].stmId;
	if (prev == 0x7fffffff)
		n = 0;
	else
		n = prev + 1;
	ent = &lsc->ent[lsc->appendIdx];
	ent->stmId = n;
	strncpy(ent->name, fname, 0x28);
	ent->rangeOfst_MAYBE = b;
	ent->rangeSct_MAYBE = c;
	ent->openMode_MAYBE = a;
	ent->stmStat = 0;
	ent->rdSct = 0;
	lsc->nstm++;
	lsc->appendIdx = (lsc->appendIdx + 1) % 16;
	if (lsc->stat == 1)
		lsc->stat = 2;
	return n;
}

// Address: 0x0013C7A0
// Status: matching
void LSC_Stop(LSC *lsc)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return;
	}
	if (lsc->stm != 0) {
		if (lsc->busy == 1) {
			ADXSTM_Stop(lsc->stm);
			lsc->busy = 0;
		}
		ADXSTM_Close(lsc->stm);
		lsc->stm = 0;
	}
	lsc->nsct = 0;
	lsc->appendIdx = 0;
	lsc->curIdx = 0;
	lsc->nstm = 0;
	lsc->lpCnt_MAYBE = 0;
	lsc->stat = 0;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
void LSC_Pause(LSC *lsc, Sint32 sw)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return;
	}
	lsc->pauseFlg = (sw == 1);
}

// Address: 0x0013C800
// Status: matching
void LSC_ExecServer(void)
{
	Sint32 i;
	for (i = 0; i < 16; i++) {
		if (lsc_obj[i].used == 1)
			lsc_ExecHndl(&lsc_obj[i]);
	}
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
Sint32 LSC_GetStat(LSC *lsc)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return -1;
	}
	return lsc->stat;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
Sint32 LSC_GetNumStm(LSC *lsc)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return -1;
	}
	return lsc->nstm;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
Sint32 LSC_GetStmId(LSC *lsc, Sint32 no)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return -1;
	}
	if (no < 0 || no >= lsc->nstm) {
		LSC_CallErrFunc("E0009: Illigal parameter no=%d\n", no);
		return -1;
	}
	return lsc->ent[(lsc->curIdx + no) % 16].stmId;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
char * LSC_GetStmFname(LSC *lsc, Sint32 stmid)
{
	Sint32 i;
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return 0;
	}
	for (i = 0; i < 16; i++) {
		if (lsc->ent[i].stmId == stmid)
			break;
	}
	if (i == 16) {
		LSC_CallErrFunc("E0012: Can not find stream ID =%d", stmid);
		return 0;
	}
	return lsc->ent[i].name;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
Sint32 LSC_GetStmStat(LSC *lsc, Sint32 stmid)
{
	Sint32 i;
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return -1;
	}
	for (i = 0; i < 16; i++) {
		if (lsc->ent[i].stmId == stmid)
			break;
	}
	if (i == 16) {
		LSC_CallErrFunc("E0012: Can not find stream ID =%d", stmid);
		return -1;
	}
	return lsc->ent[i].stmStat;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
Sint32 LSC_GetStmRdSct(LSC *lsc, Sint32 stmid)
{
	Sint32 i;
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return 0;
	}
	for (i = 0; i < 16; i++) {
		if (lsc->ent[i].stmId == stmid)
			break;
	}
	if (i == 16) {
		LSC_CallErrFunc("E0012: Can not find stream ID =%d", stmid);
		return 0;
	}
	return lsc->ent[i].rdSct;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
void LSC_SetFlowLimit(LSC *lsc, Sint32 min)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return;
	}
	if (min >= 0 && min <= lsc->ibufSize)
		lsc->reloadSct = min;
	else
		LSC_CallErrFunc("E0010: Illigal parameter min=%d\n", min);
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
Sint32 LSC_GetFlowLimit(LSC *lsc)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return -1;
	}
	return lsc->reloadSct;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
void LSC_EntryChgStatFunc(void (*func)(void *obj, void *msg), void *obj1, void *obj2)
{
	if (func == 0) {
		lsc_stat_func = 0;
		lsc_stat_obj1 = 0;
		lsc_stat_obj2 = 0;
		return;
	}
	lsc_stat_func = func;
	lsc_stat_obj1 = obj1;
	lsc_stat_obj2 = obj2;
}

// Address: 0x0013C830
// Status: matching
void LSC_CallStatFunc(void)
{
	if (lsc_stat_func != 0)
		lsc_stat_func(lsc_stat_obj1, lsc_stat_obj2);
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
void LSC_SetLpFlg(LSC *lsc, Sint32 flg)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return;
	}
	lsc->lpFlg = (Sint8)flg;
}

// Address: 0x0013C850
// Status: matching
void LSC_Destroy(void *obj)
{
	LSC *lsc = (LSC *)obj;
	if (lsc != 0) {
		LSC_Stop(lsc);
		lsc->used = 0;
		memset(lsc, 0, sizeof(LSC));
	}
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's lsc.obj).
void LSC_Start(LSC *lsc)
{
	if (lsc == 0) {
		LSC_CallErrFunc("E0003: Illigal parameter lsc=NULL");
		return;
	}
	if (lsc->stat != 0)
		LSC_Stop(lsc);
	if (lsc->nstm > 0)
		lsc->stat = 2;
	else
		lsc->stat = 1;
}

extern void LSC_EntryErrFunc(void *func, void *obj);
extern Sint32 lsc_init_cnt;

// Address: 0x0025EFF4
void (*lsc_stat_func)(void *obj, void *msg) = 0;


// Address: 0x0025EFF8
void * lsc_stat_obj1 = 0;

// Address: 0x0025EFFC
void * lsc_stat_obj2 = 0;
