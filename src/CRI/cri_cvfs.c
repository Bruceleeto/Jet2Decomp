// CompileFlags: /O2 /Gy
/* CRI file system front end (cvFs): cri_cvfs.obj of the CRI ADX library.
   A cvFs handle is {vtbl, obj}; every operation checks the handle and the
   vtbl slot and reports through the registered error function. Only the
   handle-level wrappers are recovered here. Written from the disassembly. */
#include "fold_cri_cvfs.h"
#include "cri.h"

/* A device's interface: what cvFs calls for the device and for each file handle it opened. */
typedef struct {
	void (*exec)(void);
	void (*entryerr)(void (*func)(void *, const char *, Sint32), void *obj);
	Sint32 (*getfilesize)(const char *file);
	void *unusedSlot_0x0c;
	void *(*open)(const char *file, Sint32 a, Sint32 b);
	void (*close)(void *obj);
	Sint32 (*seek)(void *obj, Sint32 off, Sint32 mode);
	Sint32 (*tell)(void *obj);
	Sint32 (*reqrd)(void *obj, Sint32 a, Sint32 b);
	void *unusedSlot_0x24;
	void (*stoptr)(void *obj);
	Sint32 (*getstat)(void *obj);
	void *unusedSlot_0x30[12];
	Sint32 (*query)(Sint32 a, Sint32 b, Sint32 c, Sint32 d);
} CVFS_DEVIF;

typedef struct {
	CVFS_DEVIF *vtbl;
	void *obj;
} CVFS_HANDLE;

typedef struct {
	CVFS_DEVIF *dev;
	char name[12];
} CVFS_DEV;

extern void (*cvfs_errfn)();
extern void *cvfs_errobj;
extern CVFS_DEV cvfs_tbl[32];
extern char cvfs_defdev[16];
extern Sint32 cvfs_init_cnt;
extern void *memset(void *, int, unsigned int);
#pragma intrinsic(memset)
extern CVFS_HANDLE cvfs_obj[40];
extern char add_dev_tmp[304];
static const char *const volatile cvfs_build = "\nCVFS/XB Ver.2.23 Build:Dec 10 2001 17:51:34\n";

extern unsigned int strlen(const char *);
extern void *memcpy(void *, const void *, unsigned int);
extern int strncmp(const char *, const char *, unsigned int);
extern char *strcpy(char *, const char *);
extern int sprintf(char *, const char *, ...);
#pragma intrinsic(strlen, strcpy, memcpy)
/* String copy that the library compiles as strlen + block move. */
/* Upper-case a string in place, terminator included. */
#define UPCASE(name) do { 		Uint32 len_ = strlen(name) + 1; 		Uint32 i_; 		for (i_ = 0; i_ < len_; i_++) { 			char c_ = (name)[i_]; 			if (c_ >= 'a' && c_ <= 'z') 				(name)[i_] = c_ - 0x20; 		} 	} while (0)
#define COPYSTR(d, s) memcpy((d), (s), strlen(s) + 1)

// Address: 0x0013D840
// Status: matching
// The original took and passed on the object alone, so the message was whatever the stack held.
void cvFsCallUsrErrFn(void *p, const char *msg, Sint32 code)
{
	if (cvfs_errfn != 0)
		cvfs_errfn(cvfs_errobj, msg, code);
}

// Address: 0x0013D860
// Status: matching
void cvFsError(const char *msg)
{
	if (cvfs_errfn != 0)
		cvfs_errfn(cvfs_errobj, msg, 0);
}

// Address: 0x0013D880
// Status: matching
void cvFsFinish(void)
{
	CVFS_HANDLE *h;
	Sint32 i;
	if (--cvfs_init_cnt == 0) {
		for (i = 0; i < 40; i++) {
			h = &cvfs_obj[i];
			if (h->vtbl != 0)
				h->vtbl->close(h->obj);
			h->vtbl = 0;
			h->obj = 0;
		}
		for (i = 0; i < 32; i++)
			cvfs_tbl[i].name[0] = 0;
		memset(cvfs_defdev, 0, 9);
		cvfs_defdev[0] = 0;
	}
}

// Address: 0x0013D8F0
// Status: matching
static CVFS_DEVIF *getDevice(const char *name)
{
	Sint32 len = strlen(name);
	Uint32 i;
	for (i = 0; i < 32; i++) {
		if (strncmp(name, cvfs_tbl[i].name, len) == 0)
			return cvfs_tbl[i].dev;
	}
	return 0;
}

// Address: 0x0013D940
// Status: matching
// Quality: stand-in (noinline keeps the call the original has)
static __declspec(noinline) void toUpperStr(char *name)
{
	UPCASE(name);
}

// Address: 0x0013D970
// Status: matching
static CVFS_HANDLE *allocCvFsHn(void)
{
	Sint32 i;
	for (i = 0; i < 40; i++) {
		if (cvfs_obj[i].obj == 0)
			break;
	}
	if (i == 40)
		return 0;
	return &cvfs_obj[i];
}

// Gives a handle back. Expanded at every use, so it has no address; CRI's later library keeps it
// as the static releaseCvFsHn behind the allocator.
static void releaseCvFsHn(CVFS_HANDLE *h)
{
	h->obj = 0;
	h->vtbl = 0;
}

// Address: 0x0013DA40
// Status: matching
// Splits "DEV:file" into the upper-cased device name and the file name.
void getDevName(char *dev, char *file, const char *path)
{
	Sint32 i;
	Sint32 j;
	if (path == 0)
		return;
	for (i = 0; i < 297; i++) {
		if (path[i] == ':' || path[i] == 0)
			break;
		dev[i] = path[i];
	}
	if (path[i] == 0) {
		dev[i] = 0;
		COPYSTR(file, dev);
		dev[0] = 0;
		return;
	}
	dev[i] = 0;
	i++;
	if (i == 2) {
		i = 0;
		dev[0] = 0;
	}
	for (j = i; j < 297; j++) {
		if (path[j] == 0)
			break;
		file[j - i] = path[j];
	}
	file[j - i] = 0;
	UPCASE(dev);
}

// Address: 0x0013DBE0
// Status: matching
static void getDefDev(char *dst)
{
	Uint32 len = strlen(cvfs_defdev);
	if (cvfs_defdev[0] == 0)
		dst[0] = 0;
	else
		memcpy(dst, cvfs_defdev, len + 1);
}

// Address: 0x0013DC30
// Status: matching
void cvFsClose(CVFS_HANDLE *h)
{
	if (h == 0) {
		cvFsError("cvFsClose #1:handle error");
		return;
	}
	if (h->vtbl->close != 0) {
		h->vtbl->close(h->obj);
		releaseCvFsHn(h);
		return;
	}
	cvFsError("cvFsClose #2:vtbl error");
}

// Address: 0x0013DCA0
// Status: matching
Sint32 cvFsTell(CVFS_HANDLE *h)
{
	Sint32 ret;
	if (h == 0) {
		cvFsError("cvFsTell #1:handle error");
		return 0;
	}
	if (h->vtbl->tell != 0) {
		ret = h->vtbl->tell(h->obj);
	} else {
		ret = 0;
		cvFsError("cvFsTell #2:vtbl error");
	}
	return ret;
}

// Address: 0x0013DD00
// Status: matching
Sint32 cvFsSeek(CVFS_HANDLE *h, Sint32 off, Sint32 mode)
{
	Sint32 ret;
	if (h == 0) {
		cvFsError("cvFsSeek #1:handle error");
		return 0;
	}
	if (h->vtbl->seek != 0) {
		ret = h->vtbl->seek(h->obj, off, mode);
	} else {
		ret = 0;
		cvFsError("cvFsSeek #2:vtbl error");
	}
	return ret;
}

// Address: 0x0013DD70
// Status: matching
Sint32 cvFsReqRd(CVFS_HANDLE *h, Sint32 a, Sint32 b)
{
	Sint32 ret;
	if (h == 0) {
		cvFsError("cvFsReqRd #1:handle error");
		return 0;
	}
	if (h->vtbl->reqrd != 0) {
		ret = h->vtbl->reqrd(h->obj, a, b);
	} else {
		ret = 0;
		cvFsError("cvFsReqRd #2:vtbl error");
	}
	return ret;
}

// Address: 0x0013DDE0
// Status: matching
void cvFsStopTr(CVFS_HANDLE *h)
{
	if (h == 0) {
		cvFsError("cvFsStopTr #1:handle error");
		return;
	}
	if (h->vtbl->stoptr != 0) {
		h->vtbl->stoptr(h->obj);
		return;
	}
	cvFsError("cvFsStopTr #2:vtbl error");
}

// Address: 0x0013DE40
// Status: matching
void cvFsExecServer(void)
{
	Sint32 i;
	for (i = 0; i < 32; i++) {
		if (cvfs_tbl[i].dev != 0 && cvfs_tbl[i].dev->exec != 0)
			cvfs_tbl[i].dev->exec();
	}
}

// Address: 0x0013DE70
// Status: matching
Sint32 cvFsGetStat(CVFS_HANDLE *h)
{
	Sint32 ret = 3;
	if (h == 0) {
		cvFsError("cvFsGetStat #1:handle error");
		return 3;
	}
	if (h->vtbl->getstat != 0) {
		ret = h->vtbl->getstat(h->obj);
	} else {
		cvFsError("cvFsGetStat #2:vtbl error");
	}
	return ret;
}

// Address: 0x0013DEE0
// Status: matching
void cvFsEntryErrFunc(void (*func)(), void *obj)
{
	if (func == 0) {
		cvfs_errfn = 0;
		cvfs_errobj = 0;
		return;
	}
	cvfs_errfn = func;
	cvfs_errobj = obj;
}

// Address: 0x0013DF10
// Status: matching
static void addDevName(char *dev, char *file)
{
	CVFS_DEVIF *d;
	if (dev == 0)
		dev = cvfs_defdev;
	d = getDevice(dev);
	if (d != 0 && d->query != 0 && d->query(0, 100, 0, 0) == 1) {
		strcpy(add_dev_tmp, file);
		sprintf(file, "%s:%s", dev, add_dev_tmp);
	}
}

// Address: 0x0013DF70
// Status: matching
static CVFS_DEVIF *addDevice(char *name, CVFS_DEVIF *(*func)(void))
{
	CVFS_DEVIF *d;
	Sint32 i;
	toUpperStr(name);
	d = func();
	if (getDevice(name) == 0) {
		for (i = 0; i < 32; i++) {
			if (cvfs_tbl[i].name[0] == 0)
				break;
		}
		if (i == 32)
			return 0;
		cvfs_tbl[i].dev = d;
		COPYSTR(cvfs_tbl[i].name, name);
	}
	return d;
}

// Address: 0x0013E050
// Status: matching
void cvFsSetDefDev(char *name)
{
	Sint32 len;
	Sint32 i;
	if (name == 0) {
		cvFsError("cvFsSetDefDev #1:illegal device name");
		return;
	}
	len = strlen(name);
	if (len == 0) {
		cvfs_defdev[0] = 0;
		return;
	}
	toUpperStr(name);
	for (i = 0; i < 32; i++) {
		if (strncmp(name, cvfs_tbl[i].name, len) == 0) {
			memcpy(cvfs_defdev, name, len + 1);
			return;
		}
	}
	cvFsError("cvFsSetDefDev #2:unknown device name");
}

// Address: 0x0013E100
// Status: matching
static CVFS_DEVIF *variousProc(char *dev, char *file, const char *path)
{
	CVFS_DEVIF *d;
	if (dev[0] == 0) {
		getDefDev(dev);
		if (dev[0] == 0)
			return 0;
	}
	addDevName(dev, file);
	d = getDevice(dev);
	if (d == 0) {
		getDefDev(dev);
		d = getDevice(dev);
		if (d == 0)
			return 0;
		strcpy(file, path);
	}
	return d;
}

// Address: 0x0013E1A0
// Status: matching
// The error report is expanded at the first four of its calls here and called at the rest, which the
// compiler then joins behind the push of the message. Three of the four are in the image; the fourth is
// the test of the device name buffer, which is never null, so the compiler drops it and its message.
CVFS_HANDLE *cvFsOpen(const char *path, Sint32 a, Sint32 b)
{
	char file[300];
	char dev[300];
	CVFS_HANDLE *h;
	if (path == 0) {
		cvFsError("cvFsOpen #1:illegal file name");
		return 0;
	}
	getDevName(dev, file, path);
	if (file[0] == 0) {
		cvFsError("cvFsOpen #1:illegal file name");
		return 0;
	}
	if (dev == 0) {
		cvFsError("cvFsOpen #2:illegal device name");
		return 0;
	}
	h = allocCvFsHn();
	if (h == 0) {
		cvFsError("cvFsOpen #3:failed handle alloced");
		return 0;
	}
	h->vtbl = variousProc(dev, file, path);
	if (h->vtbl == 0) {
		releaseCvFsHn(h);
		cvFsError("cvFsOpen #4:device not found");
		return 0;
	}
	if (h->vtbl->open != 0) {
		h->obj = h->vtbl->open(file, a, b);
		if (h->obj == 0) {
			releaseCvFsHn(h);
			cvFsError("cvFsOpen #6:open failed");
			return 0;
		}
	} else {
		releaseCvFsHn(h);
		cvFsError("cvFsOpen #5:vtbl error");
		return 0;
	}
	return h;
}

// Address: 0x0013E2B0
// Status: matching
// The error is reported at each of the two tests: the block stays inline after the second, and esi is saved early only.
Sint32 cvFsGetFileSize(const char *path)
{
	char file[300];
	char dev[300];
	CVFS_DEVIF *d;
	if (path == 0) {
		cvFsError("cvFsGetFileSize #1:illegal file name");
		return 0;
	}
	getDevName(dev, file, path);
	if (file[0] == 0) {
		cvFsError("cvFsGetFileSize #1:illegal file name");
		return 0;
	}
	d = variousProc(dev, file, path);
	if (d == 0)
		cvFsError("cvFsGetFileSize #3:device not found");
	if (d->getfilesize != 0)
		return d->getfilesize(file);
	cvFsError("cvFsGetFileSize #4:vtbl error");
	return 0;
}

// Address: 0x0013E390
// Status: matching
void cvFsAddDev(const char *name, CVFS_DEVIF *(*func)(void), void *unused)
{
	CVFS_DEVIF *d;
	(void)cvfs_build;
	if (name == 0) {
		cvFsError("cvFsAddDev #1:illegal device name");
		return;
	}
	if (func == 0) {
		cvFsError("cvFsAddDev #2:illegal I/F func name");
		return;
	}
	d = addDevice(name, func);
	if (d == 0) {
		cvFsError("cvFsAddDev #3:failed added a device");
		return;
	}
	if (d->entryerr != 0)
		d->entryerr(cvFsCallUsrErrFn, 0);
}

// Address: 0x00261108
char cvfs_defdev[16] = {0};

// Address: 0x00261118
CVFS_HANDLE cvfs_obj[40] = {0};

// Address: 0x00261258
char add_dev_tmp[304] = {0};

// Address: 0x00261388
CVFS_DEV cvfs_tbl[32] = {0};

// Address: 0x00261588
void (*cvfs_errfn)() = 0;


// Address: 0x0026158C
void * cvfs_errobj = 0;

// Address: 0x00261590
Sint32 cvfs_init_cnt = 0;
