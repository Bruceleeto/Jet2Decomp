// CompileFlags: /O2 /Gy
/* CRI ADX talk server callbacks (adxt_*): adx_tsvr.obj of the CRI ADX library.
   Trap and end-of-stream entries that the decoder calls to keep the loop
   position and the output pan in sync. Written from the disassembly with the
   public ADX_TALK layout. */
#include "cri_ext.h"

extern Sint32 ADXSJD_GetLpStartPos(ADXSJD sjd);
extern Sint32 ADXSJD_GetLpStartOfst(ADXSJD sjd);
extern Sint32 ADXSJD_GetLpEndPos(ADXSJD sjd);
extern Sint32 ADXSJD_GetNumChan(ADXSJD sjd);
extern void ADXSJD_SetTrapNumSmpl(ADXSJD sjd, Sint32 v);
extern void ADXSJD_SetTrapCnt(ADXSJD sjd, Sint32 v);
extern void ADXSJD_SetTrapDtLen(ADXSJD sjd, Sint32 v);
extern void ADXSJD_SetDecPos(ADXSJD sjd, Sint32 v);
extern void ADXSTM_SetEos(ADXSTM stm, Sint32 n);
extern void ADXRNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan);
extern Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 off);

// Address: 0x0013CA20
// Status: matching
void adxt_trap_entry(ADXT adxt)
{
	ADXSJD sjd = adxt->sjd;
	SJ sji = adxt->sji;
	Sint32 a = ADXSJD_GetLpStartPos(sjd);
	Sint32 b = ADXSJD_GetLpStartOfst(sjd);
	Sint32 c = ADXSJD_GetLpEndPos(sjd);
	SJCK ck;
	if (adxt->stm == 0 && adxt->lpflg == 0) {
		ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
		return;
	}
	sji->vtbl->GetChunk(sji, 1, adxt->lp_skiplen, &ck);
	if (ck.len < adxt->lp_skiplen)
		ADXERR_CallErrFunc1("E8101201 adxt_trap_entry: not enough data");
	sji->vtbl->PutChunk(sji, 0, &ck);
	ADXSJD_SetTrapCnt(sjd, 0);
	adxt->trpnsmpl = c - a;
	ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl);
	ADXSJD_SetTrapDtLen(sjd, b);
	ADXSJD_SetDecPos(sjd, a);
	if (adxt->pmode == 2) {
		sji->vtbl->Reset(sji);
		sji->vtbl->GetChunk(sji, 1, b, &ck);
		sji->vtbl->PutChunk(sji, 0, &ck);
	}
	adxt->lpcnt++;
}

// Address: 0x0013CB20
// Status: matching
// The sjd local is read once; the stop path reloads adxt->sjd (without the local the
// reload takes ecx instead of eax).
void adxt_eos_entry(ADXT adxt)
{
	ADXSJD sjd = adxt->sjd;
	ADXSTM stm = adxt->stm;
	Sint32 pos = ADXSJD_GetLpStartOfst(sjd);
	if (adxt->lpflg == 0) {
		ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
		ADXSTM_SetEos(adxt->stm, 0x7fffffff);
		return;
	}
	ADXSTM_Seek(stm, pos / 2048);
}

// Address: 0x0013CB80
// Status: matching
void adxt_set_outpan(ADXT adxt)
{
	Sint32 nch = ADXSJD_GetNumChan(adxt->sjd);
	if (nch == 1) {
		if (adxt->outpan[0] == -128)
			ADXRNA_SetOutPan(adxt->rna, 0, 0);
		else
			ADXRNA_SetOutPan(adxt->rna, 0, adxt->outpan[0]);
		return;
	}
	if (adxt->outpan[0] == -128)
		ADXRNA_SetOutPan(adxt->rna, 0, -15);
	else
		ADXRNA_SetOutPan(adxt->rna, 0, adxt->outpan[0]);
	if (adxt->outpan[1] == -128)
		ADXRNA_SetOutPan(adxt->rna, 1, 15);
	else
		ADXRNA_SetOutPan(adxt->rna, 1, adxt->outpan[1]);
}

extern Sint32 ADX_DecodeFooter(Uint8 *buf, Sint32 siz, Sint16 *footsiz);
extern Sint32 ADX_ScanInfoCode(Uint8 *buf, Sint32 siz, Sint16 *ofst);
extern void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);
extern Sint32 ADXB_GetLpStartOfst(ADXSJD sjd);
extern void ADXSJD_Stop(ADXSJD sjd);
extern void ADXSJD_Start(ADXSJD sjd);
extern void ADXSJD_ExecHndl(ADXSJD sjd);
extern void ADXSJD_SetMaxDecSmpl(ADXSJD sjd, Sint32 v);
extern Sint32 ADXT_GetStat(void *sjd);
extern Sint32 ADXSJD_GetTotalNumSmpl(ADXSJD sjd);
extern Sint32 ADXSJD_GetSfreq(ADXSJD sjd);
extern Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd);
extern Sint32 ADXSJD_GetNumLoop(ADXSJD sjd);
extern Sint32 ADXSJD_GetOutBps(ADXSJD sjd);
extern Sint32 ADXSJD_GetLpEndOfst(ADXSJD sjd);
extern void *ADXSJD_GetSpsdInfo(ADXSJD sjd);
extern Sint32 ADXSJD_GetFormat(ADXSJD sjd);
extern void ADXSJD_EntryTrapFunc(ADXSJD sjd, void (*func)(void *obj), void *obj);
extern void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj);
extern void ADXRNA_SetNumChan(ADXRNA rna, Sint32 v);
extern void ADXRNA_SetSfreq(ADXRNA rna, Sint32 v);
extern void ADXRNA_SetOutVol(ADXRNA rna, Sint32 v);
extern void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 v);
extern void ADXRNA_SetStmHdInfo(ADXRNA rna, void *v);
extern void ADXRNA_SetTransSw(ADXRNA rna, Sint32 n);
extern void NoOp(ADXRNA rna, Sint32 v);
extern void ADXAMP_SetSfreq(ADXAMP amp, Sint32 v);
extern void ADXERR_ItoA2(Sint32 a, Sint32 b, char *buf, Sint32 n);
extern void ADXT_Stop(ADXT adxt);

// Address: 0x0013CC20
// Status: matching
// Loop-footer handling: finds the next info code after the ADX footer and splits the stream chunks there.
// The stat check returns early on failure: with an if/else ending the function, the
// lnkflg == 0 jump is threaded to the middle epilogue instead of the final one.
void adxt_nlp_trap_entry_MAYBE(ADXT adxt)
{
	ADXSJD sjd = adxt->sjd;
	SJ sji = adxt->sji;
	SJCK ck1, ck2, ck3, ck4;
	Sint32 ofst1, ofst2;
	Sint32 total, n, r1, r2;
	if (adxt->lnkflg == 0)
		return;
	sji->vtbl->GetChunk(sji, 1, 0x7fffffff, &ck1);
	sji->vtbl->GetChunk(sji, 1, 0x7fffffff, &ck2);
	if (ADX_DecodeFooter((Uint8 *)ck1.data, ck1.len, (Sint16 *)&ofst1) != 0) {
		adxt->lnkflg = 0;
		sji->vtbl->UngetChunk(sji, 1, &ck2);
		sji->vtbl->UngetChunk(sji, 1, &ck1);
		return;
	}
	total = ofst1;
	r1 = ADX_ScanInfoCode((Uint8 *)ck1.data + (Sint16)total, ck1.len - (Sint16)total, (Sint16 *)&ofst1);
	if (r1 == 0)
		r2 = -1;
	else
		r2 = ADX_ScanInfoCode((Uint8 *)ck2.data, ck2.len, (Sint16 *)&ofst2);
	total += ofst1;
	n = ofst2;
	if (r1 != 0 && r2 != 0) {
		sji->vtbl->UngetChunk(sji, 1, &ck2);
		sji->vtbl->UngetChunk(sji, 1, &ck1);
		adxt->lnkflg = 0;
		return;
	}
	if (r1 == 0) {
		sji->vtbl->UngetChunk(sji, 1, &ck2);
		SJ_SplitChunk(&ck1, (Sint16)total, &ck1, &ck3);
		sji->vtbl->PutChunk(sji, 0, &ck1);
		sji->vtbl->UngetChunk(sji, 1, &ck3);
	} else {
		sji->vtbl->PutChunk(sji, 0, &ck1);
		SJ_SplitChunk(&ck2, (Sint16)n, &ck2, &ck4);
		sji->vtbl->PutChunk(sji, 0, &ck2);
		sji->vtbl->UngetChunk(sji, 1, &ck4);
	}
	adxt->decofst += ADXB_GetLpStartOfst(sjd);
	ADXSJD_Stop(sjd);
	ADXSJD_Start(sjd);
	ADXSJD_ExecHndl(sjd);
	if (ADXT_GetStat(sjd) != 2) {
		adxt->lnkflg = 0;
		return;
	}
	ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
	ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
	ADXSJD_SetTrapDtLen(sjd, 0);
	ADXSJD_SetTrapCnt(sjd, 0);
}

// Address: 0x0013CE30
// Status: matching
// The quotient is written in both arms (VC7 hoists the shared division); a named quotient
// local gives the sample rate one use fewer and swaps it with the sample count (ebx/ebp).
void adxt_stat_decinfo(ADXT adxt)
{
	ADXSJD sjd = adxt->sjd;
	Sint32 nch, sfreq, nsmpl, unit, x, y, z;
	char buf[32];
	if (ADXT_GetStat(sjd) != 2)
		return;
	nch = ADXSJD_GetNumChan(sjd);
	if (nch > adxt->maxnch) {
		ADXERR_ItoA2(nch, adxt->maxnch, buf, 16);
		ADXERR_CallErrFunc2("E9081001 adxt_stat_decinfo: can't play this number of channels", buf);
		ADXT_Stop(adxt);
		return;
	}
	sfreq = ADXSJD_GetSfreq(sjd);
	nsmpl = ADXSJD_GetNumLoop(sjd);
	if (nsmpl > 0)
		adxt->maxdecsmpl = sfreq / adxt->svrfreq * 3;
	else
		adxt->maxdecsmpl = sfreq / adxt->svrfreq * 3 / 2;
	unit = ADXSJD_GetBlkSmpl(sjd) * 2;
	adxt->maxdecsmpl = (adxt->maxdecsmpl + unit) / unit * unit;
	ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
	if (nsmpl > 0) {
		if (adxt->pmode == 2) {
			adxt->lp_skiplen = 0;
		} else {
			x = ADXSJD_GetLpEndOfst(sjd);
			adxt->lp_skiplen = (2048 - x % 2048) % 2048;
			adxt->lesct = (x + 2047) / 2048;
			ADXSTM_SetEos(adxt->stm, adxt->lesct);
			ADXSTM_EntryEosFunc(adxt->stm, (void (*)(void *))adxt_eos_entry, adxt);
		}
		adxt->trpnsmpl = ADXSJD_GetLpEndPos(sjd);
		ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl);
		ADXSJD_SetTrapDtLen(sjd, 0);
		ADXSJD_SetTrapCnt(sjd, 0);
		ADXSJD_EntryTrapFunc(sjd, (void (*)(void *))adxt_trap_entry, adxt);
	} else {
		if (adxt->stm != 0)
			ADXSTM_SetEos(adxt->stm, 0x7fffffff);
		ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
		ADXSJD_SetTrapDtLen(sjd, 0);
		ADXSJD_SetTrapCnt(sjd, 0);
		ADXSJD_EntryTrapFunc(sjd, (void (*)(void *))adxt_nlp_trap_entry_MAYBE, adxt);
	}
	x = ADXSJD_GetSfreq(sjd);
	y = ADXSJD_GetNumChan(sjd);
	z = ADXSJD_GetTotalNumSmpl(sjd);
	ADXRNA_SetBitPerSmpl(adxt->rna, ADXSJD_GetOutBps(sjd));
	ADXRNA_SetSfreq(adxt->rna, x);
	ADXRNA_SetNumChan(adxt->rna, y);
	NoOp(adxt->rna, z);
	ADXRNA_SetOutVol(adxt->rna, adxt->outvol);
	adxt_set_outpan(adxt);
	if (adxt->amp != 0)
		ADXAMP_SetSfreq(adxt->amp, x);
	if (ADXSJD_GetFormat(sjd) == 2)
		ADXRNA_SetStmHdInfo(adxt->rna, ADXSJD_GetSpsdInfo(sjd));
	ADXRNA_SetTransSw(adxt->rna, 1);
	adxt->stat = 2;
}

extern Sint32 ADXT_GetStat(void *sjd);
extern Sint32 ADXRNA_GetNumData(ADXRNA rna);
extern void ADXRNA_SetTransSw(ADXRNA rna, Sint32 n);
extern void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 n);
extern Uint32 adxt_vsync_cnt;
extern Sint32 adxt_dbg_ndt;
extern Sint32 adxt_dbg_nch;
extern Sint32 adxt_dbg_rna_ndata;

// Address: 0x0013D080
// Status: matching
void adxt_stat_prep(ADXT adxt)
{
	ADXSJD sjd = adxt->sjd;
	ADXRNA rna = adxt->rna;
	Sint32 wr = ADXRNA_GetNumData(rna);
	Sint32 pre = ADXRNA_GetNumRoom(rna);
	Sint32 i, nch, len;
	SJCK ck;
	if (wr >= adxt->maxdecsmpl * 2 || pre <= ADXSJD_GetBlkSmpl(sjd) || ADXT_GetStat(adxt->sjd) == 3) {
		if (adxt->pstwait_flag == 0) {
			if (adxt->pause_flag == 0) {
				ADXRNA_SetPlaySw(rna, 1);
				adxt->tvofst = 0;
				adxt->svcnt = adxt_vsync_cnt;
			}
			adxt->stat = 3;
		}
		adxt->pstready_flag = 1;
	}
	if (ADXT_GetStat(adxt->sjd) == 3) {
		nch = ADXT_GetNumChan(adxt);
		len = adxt->maxdecsmpl * nch * 2;
		for (i = 0; i < nch; i++) {
			SJ sjo = adxt->sjo[i];
			sjo->vtbl->GetChunk(sjo, 0, len, &ck);
			memset(ck.data, 0, ck.len);
			sjo->vtbl->PutChunk(sjo, 1, &ck);
		}
	}
}
extern void ADXT_Stop(ADXT adxt);
extern Sint32 ADXB_GetLpStartOfst(ADXSJD sjd);

// Address: 0x0013D1A0
// Status: matching
void adxt_stat_playing(ADXT adxt)
{
	Sint32 i, nch;
	if (ADXT_GetStat(adxt->sjd) == 3) {
		nch = ADXSJD_GetNumChan(adxt->sjd);
		adxt_dbg_nch = nch;
		for (i = 0; i < nch; i++) {
			adxt_dbg_ndt = adxt->sjo[i]->vtbl->GetNumData(adxt->sjo[i], 1);
			if (adxt_dbg_ndt >= 0x40)
				break;
		}
		if (i == nch) {
			ADXRNA_SetTransSw(adxt->rna, 0);
			adxt->stat = 4;
		}
	}
}

// Address: 0x0013D210
// Status: matching
void adxt_stat_decend(ADXT adxt)
{
	adxt_dbg_rna_ndata = ADXRNA_GetNumData(adxt->rna);
	if (ADXRNA_GetNumData(adxt->rna) <= 0) {
		ADXRNA_SetPlaySw(adxt->rna, 0);
		adxt->stat = 5;
	}
}

extern void ADXSTM_Stop(ADXSTM stm);
extern void ADXSTM_Start(ADXSTM stm);
extern void ADXSJD_Stop(ADXSJD sjd);
extern void adxt_start_sj(ADXT adxt, SJ sji);

// Address: 0x0013D250
// Status: matching
void adxt_RcvrReplay(ADXT adxt)
{
	Sint32 i;
	ADXCRS_Lock();
	ADXRNA_SetTransSw(adxt->rna, 0);
	ADXRNA_SetPlaySw(adxt->rna, 0);
	ADXSJD_Stop(adxt->sjd);
	ADXCRS_Unlock();
	if (adxt->stm != 0) {
		ADXSTM_Stop(adxt->stm);
		adxt->sji->vtbl->Reset(adxt->sji);
	}
	ADXCRS_Lock();
	for (i = 0; i < adxt->maxnch; i++)
		adxt->sjo[i]->vtbl->Reset(adxt->sjo[i]);
	if (adxt->stm != 0) {
		ADXSTM_Seek(adxt->stm, 0);
		ADXSTM_Start(adxt->stm);
	}
	adxt_start_sj(adxt, adxt->sji);
	ADXCRS_Unlock();
}

extern Sint32 ADXRNA_GetNumRoom(ADXRNA rna);
extern Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd);
extern Sint32 ADXT_GetNumChan(ADXT adxt);

// Address: 0x0013D300
// Status: matching
void ADXT_ExecErrChk(ADXT adxt)
{
	Sint32 stat = adxt->stat;
	Sint32 ercode0 = adxt->ercode, ercode = ercode0;
	if (stat == 3 && adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != stat) {
		Sint32 pos = ADXB_GetLpStartOfst(adxt->sjd);
		if (adxt->edecpos == pos) {
			adxt->edeccnt++;
			if (adxt->edeccnt > adxt->svrfreq * 5)
				ercode = -2;
		} else {
			adxt->edeccnt = 0;
		}
		adxt->edecpos = pos;
		if (ercode != 0) {
			if (adxt->autorcvr == 1 || adxt->autorcvr == 2)
				ADXT_Stop(adxt);
			if (adxt->autorcvr != 0) {
				ercode = 0;
				adxt->edeccnt = 0;
			}
		}
	} else {
		adxt->edeccnt = 0;
	}
	if (stat >= 1 && stat <= 3 && adxt->pause_flag == 0 && ADXT_GetStat(adxt->sjd) != 3
	    && (adxt->sji == 0 || adxt->sji->vtbl->GetNumData(adxt->sji, 1) < 0x40)) {
		adxt->eshrtcnt++;
		if (stat == 3) {
			if (adxt->eshrtcnt > adxt->svrfreq * 5)
				ercode = -1;
		} else {
			if (adxt->eshrtcnt > adxt->svrfreq * 20)
				ercode = -1;
		}
		if (ercode != 0) {
			if (adxt->autorcvr == 1)
				ADXT_Stop(adxt);
			else if (adxt->autorcvr == 2)
				adxt_RcvrReplay(adxt);
			if (adxt->autorcvr != 0) {
				ercode = 0;
				adxt->eshrtcnt = 0;
			}
		}
	} else {
		adxt->eshrtcnt = 0;
	}
	if (adxt->stm != 0 && ADXT_GetStat(adxt->stm) == 4) {
		if (adxt->autorcvr == 1)
			ADXT_Stop(adxt);
		else if (adxt->autorcvr == 2)
			adxt_RcvrReplay(adxt);
		if (adxt->autorcvr != 0) {
			ercode = 0;
			adxt->eshrtcnt = 0;
		}
	}
	if (ercode != ercode0)
		adxt->ercode = ercode;
}

// Address: 0x0013D470
// Status: matching
void ADXT_ExecHndl(ADXT adxt)
{
	Sint8 stat = adxt->stat;
	if (stat == 3) {
		adxt_stat_playing(adxt);
	} else if (stat == 1) {
		adxt_stat_decinfo(adxt);
	} else if (stat == 2) {
		adxt_stat_prep(adxt);
	} else if (stat == 4) {
		adxt_stat_decend(adxt);
	}
	ADXT_ExecErrChk(adxt);
}



