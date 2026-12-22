// CompileFlags: /O2 /Gy
/* CRI ADX stream controller (ADXSTM): adx_stmc.obj of the CRI ADX library.
   A stream is a 0x40 byte slot of a table at adxstmf_obj that reads a file
   through cvFs into an SJ. Written from the disassembly. */
#include "fold_adx_stmc.h"
#include "cri_ext.h"

typedef struct {
	Sint8 used;
	Sint8 stat;
	Sint8 busy;
	Sint8 rtryCnt;
	SJ sj;
	void *fh;
	Sint32 startPos;
	Sint32 base;
	Sint32 size;
	Sint32 bufMax;
	Sint32 bufMin;
	Sint32 reqSct;
	SJCK chunk;
	Sint32 maxReqSct;
	Sint32 eosSct;
	Sint32 readBytes;
	void (*eosFunc)(void *obj);
	void *eosObj;
} ADX_STM;

extern ADX_STM adxstmf_obj[40];
extern Sint32 adxstmf_rtim_ofst;
extern Sint32 adxstmf_rtim_num;

extern Sint32 cvFsSeek(void *fh, Sint32 off, Sint32 mode);
extern Sint32 cvFsTell(void *fh);
extern void cvFsStopTr(void *fh);
extern void cvFsClose(void *fh);
extern void *cvFsOpen(const char *path, Sint32 a, Sint32 b);
extern Sint32 cvFsGetFileSize(const char *path);
extern void adxstmf_stat_exec(ADX_STM *stm);

// Address: 0x0013BE70
// Status: matching
Sint32 ADXSTM_Init(void)
{
	memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
	return 1;
}

// Address: 0x0013BE90
// Status: matching
void ADXSTM_Finish(void)
{
	cvFsFinish();
}

// Address: 0x0013BEA0
// Status: matching
// The handle is stored right after the stream: that order of the stores gives the original
// argument loads.
ADX_STM *ADXSTMF_CreateCvfs_MAYBE(void *fh, Sint32 base, Sint32 size, SJ sj)
{
	ADX_STM *stm = 0;
	Sint32 i;
	ADXCRS_Lock();
	for (i = 0; i < adxstmf_rtim_num; i++) {
		stm = &adxstmf_obj[adxstmf_rtim_ofst + i];
		if (stm->used == 0)
			break;
	}
	if (i == adxstmf_rtim_num) {
		ADXCRS_Unlock();
		return 0;
	}
	stm->sj = sj;
	stm->fh = fh;
	stm->base = base;
	stm->size = size;
	stm->eosSct = (stm->size + 0x7ff) / 2048;
	stm->stat = 1;
	stm->busy = 0;
	stm->startPos = 0;
	stm->maxReqSct = 0x200;
	stm->used = 1;
	ADXCRS_Unlock();
	return stm;
}

// Address: 0x0013BF30
// Status: matching
Sint32 ADXT_GetStat(ADXT adxt)
{
	return adxt->stat;
}

// Address: 0x0013BF40
// Status: matching
Sint32 ADXSTM_Seek(ADX_STM *stm, Sint32 off)
{
	Sint32 pos;
	ADXCRS_Lock();
	cvFsSeek(stm->fh, stm->base + off, 0);
	pos = cvFsTell(stm->fh) - stm->base;
	ADXCRS_Unlock();
	return pos;
}

// Address: 0x0013BF70
// Status: matching
Sint32 ADXSTM_Tell(ADX_STM *stm)
{
	if (stm->fh != 0)
		return cvFsTell(stm->fh) - stm->base;
	return 0;
}

// Address: 0x0013BF90
// Status: matching
// The count of bytes read is cleared in each arm; the compiler makes one store of the two.
Sint32 ADXSTM_Start(ADX_STM *stm)
{
	ADXCRS_Lock();
	if (stm->size == 0) {
		stm->readBytes = 0;
		stm->startPos = 0;
		stm->stat = 3;
		ADXCRS_Unlock();
		return 1;
	}
	stm->readBytes = 0;
	stm->stat = 2;
	stm->startPos = ADXSTM_Tell(stm);
	stm->rtryCnt = 0;
	ADXCRS_Unlock();
	return 1;
}

// Address: 0x0013BFF0
// Status: matching
void ADXSTM_Stop(ADX_STM *stm)
{
	ADXCRS_Lock();
	stm->stat = 1;
	if (stm->busy == 1 && stm->fh != 0) {
		cvFsStopTr(stm->fh);
		stm->busy = 0;
	}
	ADXCRS_Unlock();
}

// Address: 0x0013C020
// Status: matching
void ADXSTM_EntryEosFunc(ADX_STM *stm, void (*func)(void *obj), void *obj)
{
	stm->eosFunc = func;
	stm->eosObj = obj;
}

// Address: 0x0013C040
// Status: matching
void ADXSTM_SetEos(ADX_STM *stm, Sint32 n)
{
	if (n < 0)
		n = (stm->size + 0x7ff) / 2048;
	stm->eosSct = n;
}

extern Sint32 cvFsGetStat(void *fh);
extern Sint32 cvFsReqRd(void *fh, Sint32 nsect, Sint8 *buf);
extern Sint32 adxstmf_num_rtry;
extern Sint32 adxstm_sj_internal_error_cnt;
extern void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);

// Address: 0x0013C070
// Status: matching
// Quality: stand-in (the read's count is stored to reqSct in each arm of its test only for the registers)
// Server step of one stream: completes the pending sector read (hands the data to the
// joint and counts it), retries after a read error up to adxstmf_num_rtry times, and
// starts the next read of up to maxReqSct sectors when the joint has room.
// The read's count is kept in st and stored to reqSct in each arm of its test; that extra reference to
// the chunk's block is what gives the chunk's address (kept in ebx) the register.
void adxstmf_stat_exec(ADX_STM *stm)
{
	SJ sj = stm->sj;
	SJCK a, b;
	Sint32 st, n, pos, limit, nbyte;
	if (stm->busy == 1) {
		st = cvFsGetStat(stm->fh);
		if (st == 1) {
			nbyte = stm->reqSct << 11;
			SJ_SplitChunk(&stm->chunk, nbyte, &a, &b);
			sj->vtbl->PutChunk(sj, 1, &a);
			sj->vtbl->UngetChunk(sj, 0, &b);
			if (ADXSTM_Tell(stm) == stm->eosSct && stm->eosFunc != 0)
				stm->eosFunc(stm->eosObj);
			stm->readBytes += nbyte;
			stm->busy = 0;
			if (ADXSTM_Tell(stm) >= (stm->size + 0x7ff) / 0x800)
				stm->stat = 3;
			stm->rtryCnt = 0;
		} else if (st == 3) {
			sj->vtbl->UngetChunk(sj, 0, &stm->chunk);
			limit = adxstmf_num_rtry;
			if (limit >= 0) {
				if (stm->rtryCnt >= limit)
					stm->stat = 4;
				else
					stm->rtryCnt++;
			}
			stm->busy = 0;
		}
	}
	if (stm->busy == 0) {
		if (sj != 0 && sj->vtbl != 0) {
			if (sj->vtbl->GetNumData(sj, 1) < stm->bufMin) {
				sj->vtbl->GetChunk(sj, 0, stm->bufMax, &stm->chunk);
				n = stm->chunk.len / 0x800;
				pos = stm->eosSct;
				pos -= ADXSTM_Tell(stm);
				if (n >= pos)
					n = pos;
				if (n >= stm->maxReqSct)
					n = stm->maxReqSct;
				if (n == 0) {
					sj->vtbl->UngetChunk(sj, 0, &stm->chunk);
					return;
				}
				st = cvFsReqRd(stm->fh, n, stm->chunk.data);
				if (st <= 0) {
					stm->reqSct = st;
					sj->vtbl->UngetChunk(sj, 0, &stm->chunk);
					if (cvFsGetStat(stm->fh) == 3) {
						limit = adxstmf_num_rtry;
						if (limit >= 0) {
							if (stm->rtryCnt >= limit) {
								stm->stat = 4;
								return;
							}
							stm->rtryCnt++;
							return;
						}
					}
				} else {
					stm->reqSct = st;
					stm->busy = 1;
				}
			}
		} else {
			adxstm_sj_internal_error_cnt++;
		}
	}
}

// Address: 0x0013C290
// Status: matching
void ADXSTM_ExecServer(void)
{
	Sint32 i;
	for (i = 0; i < 40; i++) {
		if (adxstmf_obj[i].used == 1 && adxstmf_obj[i].stat == 2)
			adxstmf_stat_exec(&adxstmf_obj[i]);
	}
}

// Address: 0x0013C2C0
// Status: matching
Sint32 ADXSTM_GetCurOfst(ADX_STM *stm, Sint32 *out)
{
	Sint32 pos;
	if (stm->fh != 0)
		pos = cvFsTell(stm->fh) - stm->base;
	else
		pos = 0;
	*out = pos - stm->startPos;
	return 1;
}

// Address: 0x0013C300
// Status: matching
Sint32 ADXSTM_SetBufSize(ADX_STM *stm, Sint32 a, Sint32 b)
{
	stm->bufMin = a;
	stm->bufMax = b;
	return 1;
}

// Address: 0x0013C320
// Status: matching
ADX_STM *ADXSTM_OpenFnameRangeExRt(const char *path, Sint32 a, Sint32 b, Sint32 c, SJ d)
{
	void *fh = cvFsOpen(path, a, 0);
	ADX_STM *stm;
	if (fh == 0) {
		ADXERR_CallErrFunc2("E00041205 ADXSTM_OpenFnameRangeExRt: can't open ", path);
		return 0;
	}
	stm = ADXSTMF_CreateCvfs_MAYBE(fh, b, c << 11, d);
	if (stm != 0) {
		cvFsSeek(stm->fh, stm->base, 0);
		cvFsTell(stm->fh);
	}
	return stm;
}

// Address: 0x0013C390
// Status: matching
ADX_STM *ADXSTM_OpenFnameEx(const char *path, SJ sj)
{
	Sint32 size = cvFsGetFileSize(path);
	void *fh = cvFsOpen(path, 0, 0);
	ADX_STM *stm;
	if (fh == 0) {
		ADXERR_CallErrFunc2("E00041205 ADXSTM_OpenFnameEx: can't open ", path);
		return 0;
	}
	stm = ADXSTMF_CreateCvfs_MAYBE(fh, 0, size, sj);
	if (stm != 0) {
		cvFsSeek(stm->fh, stm->base, 0);
		cvFsTell(stm->fh);
	}
	return stm;
}

// Address: 0x0013C400
// Status: matching
void ADXSTM_Close(ADX_STM *stm)
{
	if (stm == 0)
		return;
	ADXCRS_Lock();
	stm->stat = 1;
	if (stm->busy == 1 && stm->fh != 0) {
		cvFsStopTr(stm->fh);
		stm->busy = 0;
	}
	if (stm->fh != 0)
		cvFsClose(stm->fh);
	memset(stm, 0, sizeof(ADX_STM));
	ADXCRS_Unlock();
}

// Address: 0x0022DB28
Sint32 adxstmf_rtim_num = 8;

// Address: 0x0022DB2C
Sint32 adxstmf_nrml_ofst = 8;

// Address: 0x0022DB30
Sint32 adxstmf_nrml_num = 0x20;


// Address: 0x0025EFE0
Sint32 adxstmf_rtim_ofst = 0;

// Address: 0x0025EFE4
Sint32 adxstmf_num_rtry = 0;

// Address: 0x0025EFE8
Sint32 adxstm_sj_internal_error_cnt = 0;

