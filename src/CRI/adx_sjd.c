// CompileFlags: /O2 /Gy
/* CRI ADX stream joint decoder (ADXSJD): adx_sjd.obj of the CRI ADX library.
   The decoder object is a 0x9C byte slot of a 16 entry table at adxsjd_obj;
   it wraps a lower level ADXB decoder handle (adxb). Written from the
   disassembly. */
#include "cri_ext.h"
#include "cri_adxb.h"

typedef struct {
	Sint8 used;
	Sint8 stat;
	Sint8 maxNch;
	Sint8 endWhenDry_MAYBE;
	ADXB_OBJ *adxb;
	SJ sji;
	SJ sjo[2];
	SJCK inChunk;
	SJCK outChunk[2];
	Sint32 outSmpl_MAYBE;
	Sint32 decDtLen;
	Sint32 decSmpl;
	Sint32 maxDecSmpl;
	Sint32 trapNumSmpl;
	Sint32 trapCnt;
	Sint32 trapDtLen;
	// Layout: stand-in (the trap and filter callbacks are kept as Sint32 words and cast to function types at each call)
	Sint32 trapFunc;
	Sint32 trapObj;
	Sint32 fltFunc_MAYBE[2];
	Sint8 spsdInfo[0x40];
	Sint32 hdrLen;
} ADX_SJD;

extern ADX_SJD adxsjd_obj[16];

extern void ADXB_Init(void);
extern void ADXB_Destroy(ADXB_OBJ *adxb);
extern void AdxbSetInSj_MAYBE(ADXB_OBJ *adxb, SJ sj);
extern void AdxbSetMaxDecSmpl(ADXB_OBJ *adxb, Sint32 v);
extern void ADXB_Stop(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetTotalNumSmpl(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetDecDtLen(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetDecNumSmpl(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetFormat(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetSfreq(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetNumChan(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetOutBps(ADXB_OBJ *adxb);
extern Sint32 ADXPD_GetNumBlk(void *adxb);
extern Sint32 ADXB_GetNumLoop(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetLpStartPos(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetLpStartOfst(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetLpEndPos(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetLpEndOfst(ADXB_OBJ *adxb);
extern Sint32 ADXB_GetStat(ADXB_OBJ *adxb);
extern void ADXB_ExecHndl(ADXB_OBJ *adxb);
extern void ADXB_EntryData(ADXB_OBJ *adxb, Sint8 *data, Sint32 len);
extern void ADXB_Start(ADXB_OBJ *adxb);
#define GET16(p) ((Uint16)((*(Uint16 *)(p) << 8) | (*(Uint16 *)(p) >> 8)))
extern void adxsjd_decexec_end(ADX_SJD *sjd);
extern void adxsjd_decexec_extra(ADX_SJD *sjd);

// Address: 0x0013B500
// Status: matching
void ADXSJD_Init(void)
{
	ADXB_Init();
	memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
}

// Address: 0x0013B520
// Status: matching
void ADXSJD_Finish(void)
{
	memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
}

// Address: 0x0013B540
// Status: matching
void ADXSJD_Destroy(ADXSJD obj)
{
	ADX_SJD *sjd = (ADX_SJD *)obj;
	if (sjd == 0)
		return;
	if (sjd->adxb != 0)
		ADXB_Destroy(sjd->adxb);
	ADXCRS_Lock();
	memset(sjd, 0, sizeof(ADX_SJD));
	ADXCRS_Unlock();
}

// Address: 0x0013B570
// Status: matching
void ADXSJD_SetInSj(ADX_SJD *sjd, SJ sj)
{
	sjd->sji = sj;
	AdxbSetInSj_MAYBE(sjd->adxb, sj);
}

// Address: 0x0013B590
// Status: matching
void ADXSJD_SetMaxDecSmpl(ADX_SJD *sjd, Sint32 v)
{
	sjd->maxDecSmpl = v;
	AdxbSetMaxDecSmpl(sjd->adxb, v);
}

// Address: 0x0013B5B0
// Status: matching
void ADXSJD_Start(ADX_SJD *sjd)
{
	sjd->hdrLen = 0;
	sjd->outSmpl_MAYBE = 0;
	sjd->decDtLen = 0;
	sjd->decSmpl = 0;
	sjd->maxDecSmpl = 0x7fffffff;
	sjd->trapNumSmpl = -1;
	sjd->trapCnt = 0;
	sjd->trapDtLen = 0;
	sjd->endWhenDry_MAYBE = 0;
	sjd->stat = 1;
}

// Address: 0x0013B5F0
// Status: matching
void ADXSJD_Stop(ADX_SJD *sjd)
{
	ADXB_Stop(sjd->adxb);
	sjd->stat = 0;
}

extern Sint32 ADXB_DecodeHeader(ADXB_OBJ *adxb, Sint8 *data, Sint32 len);
extern void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);

// Address: 0x0013B610
// Status: matching
// The state is set once, behind the if/else: with a store on each path sjd has
// one reference more than the header size and keeps a register across the copy
// in its place.
void adxsjd_decode_prep(ADX_SJD *sjd)
{
	SJ sji = sjd->sji;
	ADXB_OBJ *adxb = sjd->adxb;
	SJCK ck, rest;
	Sint32 hdr, n;
	sji->vtbl->GetChunk(sji, 1, 0x1000, &ck);
	if (ck.len < 0x10) {
		sji->vtbl->UngetChunk(sji, 1, &ck);
		return;
	}
	hdr = ADXB_DecodeHeader(adxb, ck.data, ck.len);
	if (hdr == 0 || hdr > ck.len) {
		sji->vtbl->UngetChunk(sji, 1, &ck);
		return;
	}
	sjd->hdrLen = hdr;
	if (ADXB_GetFormat(adxb) == 4)
		sjd->endWhenDry_MAYBE = 1;
	if (ADXB_GetFormat(adxb) == 2) {
		n = ck.len;
		if (n >= 0x40)
			n = 0x40;
		memcpy(sjd->spsdInfo, ck.data, n);
	}
	if (ADXB_GetFormat(adxb) == 10) {
		sji->vtbl->UngetChunk(sji, 1, &ck);
	} else {
		SJ_SplitChunk(&ck, hdr, &ck, &rest);
		sji->vtbl->PutChunk(sji, 0, &ck);
		sji->vtbl->UngetChunk(sji, 1, &rest);
	}
	sjd->stat = 2;
}

extern Sint32 ADXB_GetPcmBuf(ADXB_OBJ *adxb);
extern void ADXB_Reset(ADXB_OBJ *adxb);
extern void ADXB_EntryGetWrFunc_MAYBE(ADXB_OBJ *adxb, Sint32 (*func)(ADX_SJD *, Sint32 *, Sint32 *, Sint32 *), ADX_SJD *obj);
extern Sint8 *SJRBF_GetBufPtr(SJ sj);
extern Uint32 SJRBF_GetBufSize(SJ sj);
extern Uint32 SJRBF_GetXtrSize(SJ sj);
extern void *ADXB_Create(Sint32 maxnch, Sint8 *buf, Sint32 half, Sint32 total);

// Address: 0x0013B750
// Status: matching
// Output-area callback of the decoder (registered with ADXB_EntryGetWrFunc_MAYBE by ADXSJD_Create): takes
// a chunk of 0x4000 bytes from each output joint and reports where, and how many
// samples, the ADXB may write.
Sint32 adxsjd_get_wr(ADX_SJD *sjd, Sint32 *p, Sint32 *n, Sint32 *total)
{
	Sint32 i;
	Sint32 len;
	SJ sj0 = sjd->sjo[0];
	for (i = 0; i < ADXB_GetNumChan(sjd->adxb); i++)
		sjd->sjo[i]->vtbl->GetChunk(sjd->sjo[i], 0, 0x4000, &sjd->outChunk[i]);
	*p = (Uint32)(sjd->outChunk[0].data - SJRBF_GetBufPtr(sj0)) >> 1;
	len = (Uint32)sjd->outChunk[0].len >> 1;
	if (len >= sjd->maxDecSmpl)
		len = sjd->maxDecSmpl;
	*n = len;
	if (sjd->trapNumSmpl >= 0)
		*total = sjd->trapNumSmpl - sjd->trapCnt;
	else
		*total = 0x1fffffff;
	return ADXB_GetPcmBuf(sjd->adxb);
}

// Address: 0x0013B810
// Status: matching
// Input-consumed callback: moves the decoded data between the joints after one
// ADXB step and updates the counters, then ends the decode step.
// The counters are updated in field order (decDtLen between outSmpl_MAYBE and decSmpl), which gives
// the original registers of the loads.
void adxsjd_decexec_end(ADX_SJD *sjd)
{
	SJ sji = sjd->sji;
	ADXB_OBJ *adxb = sjd->adxb;
	Sint32 total = ADXB_GetTotalNumSmpl(adxb);
	Sint32 consumed = ADXB_GetDecDtLen(adxb);
	Sint32 n = ADXB_GetDecNumSmpl(adxb);
	SJCK x, y;
	Sint32 i;
	if (n >= total - sjd->decSmpl)
		n = total - sjd->decSmpl;
	SJ_SplitChunk(&sjd->inChunk, consumed, &x, &y);
	sji->vtbl->PutChunk(sji, 0, &x);
	sji->vtbl->UngetChunk(sji, 1, &y);
	for (i = 0; i < ADXB_GetNumChan(sjd->adxb); i++) {
		SJ_SplitChunk(&sjd->outChunk[i], n * 2, &x, &y);
		if (sjd->fltFunc_MAYBE[0] != 0)
			((void (*)(Sint32, Sint32, Sint8 *, Sint32))sjd->fltFunc_MAYBE[0])(sjd->fltFunc_MAYBE[1], i, x.data, x.len);
		sjd->sjo[i]->vtbl->PutChunk(sjd->sjo[i], 1, &x);
		sjd->sjo[i]->vtbl->UngetChunk(sjd->sjo[i], 0, &y);
	}
	sjd->outSmpl_MAYBE += n;
	sjd->decDtLen += consumed;
	sjd->decSmpl += n;
	sjd->trapCnt += n;
	sjd->trapDtLen += consumed;
	if (sjd->trapNumSmpl >= 0 && sjd->trapCnt >= sjd->trapNumSmpl && sjd->trapFunc != 0)
		((void (*)(Sint32))sjd->trapFunc)(sjd->trapObj);
	ADXB_Reset(adxb);
}

// Address: 0x0013B990
// Status: matching
void adxsjd_decexec_extra(ADX_SJD *sjd)
{
	ADXB_OBJ *adxb = sjd->adxb;
	Sint32 a = ADXB_GetTotalNumSmpl(adxb);
	Sint32 b = ADXB_GetDecDtLen(adxb);
	Sint32 n = ADXB_GetDecNumSmpl(adxb);
	if (n >= a - sjd->decSmpl)
		n = a - sjd->decSmpl;
	sjd->outSmpl_MAYBE += n;
	sjd->decDtLen += b;
	sjd->decSmpl += n;
}

// Address: 0x0013B9E0
// Status: matching
void ADXSJD_SetDecPos(ADX_SJD *sjd, Sint32 v)
{
	sjd->decSmpl = v;
}

// Address: 0x0013B9F0
// Status: matching
void ADXSJD_EntryTrapFunc(ADX_SJD *sjd, Sint32 func, Sint32 obj)
{
	sjd->trapFunc = func;
	sjd->trapObj = obj;
}

// Address: 0x0013BA10
// Status: matching
void ADXSJD_SetTrapNumSmpl(ADX_SJD *sjd, Sint32 v)
{
	sjd->trapNumSmpl = v;
}

// Address: 0x0013BA20
// Status: matching
void ADXSJD_SetTrapCnt(ADX_SJD *sjd, Sint32 v)
{
	sjd->trapCnt = v;
}

// Address: 0x0013BA30
// Status: matching
void ADXSJD_SetTrapDtLen(ADX_SJD *sjd, Sint32 v)
{
	sjd->trapDtLen = v;
}

// Address: 0x0013BA40
// Status: matching
Sint32 ADXSJD_GetFormat(ADX_SJD *sjd)
{
	return ADXB_GetFormat(sjd->adxb);
}

// Address: 0x0013BA50
// Status: matching
Sint32 ADXSJD_GetSfreq(ADX_SJD *sjd)
{
	return ADXB_GetSfreq(sjd->adxb);
}

// Address: 0x0013BA60
// Status: matching
Sint32 ADXSJD_GetNumChan(ADX_SJD *sjd)
{
	return ADXB_GetNumChan(sjd->adxb);
}

// Address: 0x0013BA70
// Status: matching
Sint32 ADXSJD_GetOutBps(ADX_SJD *sjd)
{
	return ADXB_GetOutBps(sjd->adxb);
}

// Address: 0x0013BA80
// Status: matching
Sint32 ADXSJD_GetBlkSmpl(ADX_SJD *sjd)
{
	return ADXPD_GetNumBlk(sjd->adxb);
}

// Address: 0x0013BA90
// Status: matching
Sint32 ADXSJD_GetTotalNumSmpl(ADX_SJD *sjd)
{
	return ADXB_GetTotalNumSmpl(sjd->adxb);
}

// Address: 0x0013BAA0
// Status: matching
Sint32 ADXSJD_GetNumLoop(ADX_SJD *sjd)
{
	return ADXB_GetNumLoop(sjd->adxb);
}

// Address: 0x0013BAB0
// Status: matching
Sint32 ADXSJD_GetLpStartPos(ADX_SJD *sjd)
{
	return ADXB_GetLpStartPos(sjd->adxb);
}

// Address: 0x0013BAC0
// Status: matching
Sint32 ADXSJD_GetLpStartOfst(ADX_SJD *sjd)
{
	return ADXB_GetLpStartOfst(sjd->adxb);
}

// Address: 0x0013BAD0
// Status: matching
Sint32 ADXSJD_GetLpEndPos(ADX_SJD *sjd)
{
	return ADXB_GetLpEndPos(sjd->adxb);
}

// Address: 0x0013BAE0
// Status: matching
Sint32 ADXSJD_GetLpEndOfst(ADX_SJD *sjd)
{
	return ADXB_GetLpEndOfst(sjd->adxb);
}

// Address: 0x0013BAF0
// Status: matching
void *ADXSJD_GetSpsdInfo(ADX_SJD *sjd)
{
	return sjd->spsdInfo;
}

// Address: 0x0013BB00
// Status: matching
ADXSJD ADXSJD_Create(SJ sji, Sint32 maxnch, SJ *sjo)
{
	SJ out0 = sjo[0];
	Sint32 i;
	ADX_SJD *sjd;
	Sint8 *buf;
	Sint32 half;
	ADXB_OBJ *adxb;
	for (i = 0; i < 16; i++) {
		if (adxsjd_obj[i].used == 0)
			break;
	}
	if (i == 16)
		return 0;
	sjd = &adxsjd_obj[i];
	buf = SJRBF_GetBufPtr(out0);
	half = SJRBF_GetBufSize(out0) >> 1;
	adxb = ADXB_Create(maxnch, buf, half, half + (SJRBF_GetXtrSize(out0) >> 1));
	sjd->adxb = adxb;
	if (adxb == 0)
		return 0;
	ADXB_EntryGetWrFunc_MAYBE(adxb, adxsjd_get_wr, sjd);
	sjd->sji = sji;
	sjd->maxNch = maxnch;
	for (i = 0; i < maxnch; i++)
		sjd->sjo[i] = sjo[i];
	sjd->hdrLen = 0;
	sjd->outSmpl_MAYBE = 0;
	sjd->decDtLen = 0;
	sjd->decSmpl = 0;
	sjd->trapCnt = 0;
	sjd->trapDtLen = 0;
	sjd->trapFunc = 0;
	sjd->trapObj = 0;
	sjd->fltFunc_MAYBE[0] = 0;
	sjd->fltFunc_MAYBE[1] = 0;
	sjd->stat = 0;
	sjd->maxDecSmpl = 0x7fffffff;
	sjd->trapNumSmpl = -1;
	sjd->endWhenDry_MAYBE = 0;
	sjd->used = 1;
	return sjd;
}

// Address: 0x0013BC60
// Status: matching
// Step of the decoder while no stream header is being read (stat 2, ADXB not started):
// takes the whole input, ends the stream on a footer (0x8001) or when everything announced
// has been decoded, gives it back while the output joint lacks room for one ADXB step, and
// otherwise hands the chunk to the ADXB. The footer test uses the big-endian 16 bit read
// that the original builds as mov ax / movzx cx, ah / mov ch, al, which
// (Uint16)((w << 8) | (w >> 8)) over a Uint16 load reproduces (see GET16).
void adxsjd_decexec_start(ADX_SJD *sjd)
{
	ADXB_OBJ *adxb = sjd->adxb;
	SJ sji = sjd->sji;
	Sint32 n;
	if (sjd->endWhenDry_MAYBE == 1 && sji->vtbl->GetNumData(sji, 1) == 0) {
		sjd->stat = 3;
		return;
	}
	sji->vtbl->GetChunk(sji, 1, 0x7fffffff, &sjd->inChunk);
	if (ADXB_GetFormat(adxb) == 0 && sjd->inChunk.len >= 2 && GET16(sjd->inChunk.data) == 0x8001) {
		sjd->stat = 3;
		sji->vtbl->UngetChunk(sji, 1, &sjd->inChunk);
		return;
	}
	if (sjd->decSmpl >= ADXB_GetTotalNumSmpl(sjd->adxb)) {
		sjd->stat = 3;
		sji->vtbl->UngetChunk(sji, 1, &sjd->inChunk);
		return;
	}
	n = ADXPD_GetNumBlk(sjd->adxb);
	if ((Sint32)((Uint32)sjd->sjo[0]->vtbl->GetNumData(sjd->sjo[0], 0) >> 1) < n) {
		sji->vtbl->UngetChunk(sji, 1, &sjd->inChunk);
		return;
	}
	if (ADXB_GetFormat(adxb) == 10)
		sji->vtbl->UngetChunk(sji, 1, &sjd->inChunk);
	ADXB_EntryData(adxb, sjd->inChunk.data, sjd->inChunk.len);
	ADXB_Start(adxb);
}

// Address: 0x0013BD60
// Status: matching
void adxsjd_decode_exec(ADX_SJD *sjd)
{
	ADXB_OBJ *adxb = sjd->adxb;
	if (ADXB_GetStat(adxb) == 0)
		adxsjd_decexec_start(sjd);
	ADXB_ExecHndl(adxb);
	if (ADXB_GetStat(adxb) == 3)
		adxsjd_decexec_end(sjd);
	if (adxb->format == 10)
		adxsjd_decexec_extra(sjd);
}

// Address: 0x0013BDC0
// Status: matching
void ADXSJD_ExecHndl(ADX_SJD *sjd)
{
	Sint8 stat = sjd->stat;
	if (stat == 2)
		adxsjd_decode_exec(sjd);
	else if (stat == 1)
		adxsjd_decode_prep(sjd);
}

// Address: 0x0013BDF0
// Status: matching
void ADXSJD_ExecServer(void)
{
	Sint32 i;
	for (i = 0; i < 16; i++) {
		ADX_SJD *sjd = &adxsjd_obj[i];
		if (sjd->used == 1) {
			if (sjd->stat == 2) {
				ADXB_OBJ *adxb = sjd->adxb;
				if (ADXB_GetStat(adxb) == 0)
					adxsjd_decexec_start(sjd);
				ADXB_ExecHndl(adxb);
				if (ADXB_GetStat(adxb) == 3)
					adxsjd_decexec_end(sjd);
				if (adxb->format == 10)
					adxsjd_decexec_extra(sjd);
			} else if (sjd->stat == 1) {
				adxsjd_decode_prep(sjd);
			}
		}
	}
}

