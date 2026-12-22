// CompileFlags: /O2 /Gy
/* CRI ADX audio renderer front end (ADXRNA): adx_rnas.obj of the CRI ADX
   library. Every function is a tail call into the mwRna implementation, so
   the arguments are forwarded untouched (declared without prototypes).
   Written from the disassembly. */
#include "cri_ext.h"

extern void mwRnaInit(void);
extern void mwRnaFinish(void);
extern ADXRNA mwRnaCreate(SJ *sjo, Sint32 maxnch);
// Layout: stand-in (the mwRna functions are declared without prototypes and the forwarders take no parameters, so that each forward compiles to a bare jump; the real signatures are not written)
extern void mwRnaStop(ADXRNA rna);
extern void mwRnaSetTransSw(ADXRNA rna, Sint32 v);
extern void mwRnaSetPlaySw(ADXRNA rna, Sint32 v);
extern void mwRnaGetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale);
extern Sint32 mwRnaGetNumData(ADXRNA rna);
extern void mwRnaExecServer(void);
extern void mwRnaSetNumChan(ADXRNA rna, Sint32 v);
extern void mwRnaSetSfreq(ADXRNA rna, Sint32 v);
extern void mwRnaSetOutVol(ADXRNA rna, Sint32 v);
extern void mwRnaSetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan);
extern void mwRnaSetBitPerSmpl(ADXRNA rna, Sint32 v);
extern void mwRnaDestroy(ADXRNA rna);
extern void mwRnaSetStmHdInfo(ADXRNA rna, Sint32 b, Sint32 *out);

// Address: 0x0013C490
// Status: matching
void ADXRNA_Init(void)
{
	mwRnaInit();
}

// Address: 0x0013C4A0
// Status: matching
void ADXRNA_Finish(void)
{
	mwRnaFinish();
}

// Address: 0x0013C4B0
// Status: matching
ADXRNA ADXRNA_Create(SJ *sjo, Sint32 maxnch)
{
	return mwRnaCreate(sjo, maxnch);
}

// Address: 0x0013C4C0
// Status: matching
void ADXRNA_Destroy(ADXRNA rna)
{
	mwRnaStop(rna);
	mwRnaDestroy(rna);
}

// Address: 0x0013C4E0
// Status: matching
void ADXRNA_Stop(ADXRNA rna)
{
	mwRnaStop(rna);
}

// Address: 0x0013C4F0
// Status: matching
void ADXRNA_SetTransSw(ADXRNA rna, Sint32 v)
{
	mwRnaSetTransSw(rna, v);
}

// Address: 0x0013C500
// Status: matching
void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 v)
{
	mwRnaSetPlaySw(rna, v);
}

// Address: 0x0013C510
// Status: matching
void ADXRNA_GetTime(ADXRNA rna, Sint32 *ncount, Sint32 *tscale)
{
	mwRnaGetTime(rna, ncount, tscale);
}

// Address: 0x0013C520
// Status: matching
Sint32 ADXRNA_GetNumData(ADXRNA rna)
{
	return mwRnaGetNumData(rna);
}

// Address: 0x0013C530
// Status: matching
Sint32 ADXRNA_GetNumRoom(void)
{
	return 0x7fffffff;
}

// Address: 0x0013C540
// Status: matching
void ADXRNA_ExecServer(void)
{
	mwRnaExecServer();
}

// Address: 0x0013C550
// Status: matching
void ADXRNA_SetNumChan(ADXRNA rna, Sint32 v)
{
	mwRnaSetNumChan(rna, v);
}

// Address: 0x0013C560
// Status: matching
void ADXRNA_SetSfreq(ADXRNA rna, Sint32 v)
{
	mwRnaSetSfreq(rna, v);
}

// Address: 0x0013C570
// Status: matching
void ADXRNA_SetOutVol(ADXRNA rna, Sint32 v)
{
	mwRnaSetOutVol(rna, v);
}

// Address: 0x0013C580
// Status: matching
void ADXRNA_SetOutPan(ADXRNA rna, Sint32 ch, Sint32 pan)
{
	mwRnaSetOutPan(rna, ch, pan);
}

// Address: 0x0013C590
// Status: matching
void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 v)
{
	mwRnaSetBitPerSmpl(rna, v);
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_ClearBuf()
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_SetPcmType()
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_SetTotalNumSmpl()
{
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_rnas.obj).
void ADXRNA_SetWavFname()
{
}

// Address: 0x0013C5A0
// Status: matching
Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, Sint32 b)
{
	Sint32 r;
	mwRnaSetStmHdInfo(rna, b, &r);
	return r;
}
