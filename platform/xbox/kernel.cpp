// The Xbox's kernel and Win32 functions that the game calls, on Linux and KallistiOS: threads, events, files, memory, time, strings.
//
// Suspending is cooperative: a thread another one suspends goes on to its next wait and stops there. Stopping it
// anywhere, as the Xbox does, could leave it holding a lock (malloc's, say), and the Dreamcast cannot do it either.
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#ifndef __DREAMCAST__
#include <sys/mman.h>
#endif
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <deque>
#include <map>
#include <string>
#include <vector>
#include <xtl.h>
#include "../platform.h"

// glibc's layout, which -malign-double and -mms-bitfields both change (Makefile)
#ifndef __DREAMCAST__
static_assert(offsetof(struct stat64, st_size) == 44, "the system's structures are laid out wrongly");
enum { STACK = 1 << 20 };
#else
// files are far smaller than 2 GB, and the C library has no more than one name for each
#define stat64 stat
#define fstat64 fstat
#define lseek64 lseek
#define off64_t off_t
#define O_CLOEXEC 0
enum { STACK = 64 << 10 };   // as the game's image asks of the Xbox

static pthread_mutex_t s_fileLock = PTHREAD_MUTEX_INITIALIZER;
template <class F> static ssize_t At(int fd, off_t at, F act) {
	pthread_mutex_lock(&s_fileLock);
	off_t was = lseek(fd, 0, SEEK_CUR);
	ssize_t done = lseek(fd, at, SEEK_SET) < 0 ? -1 : act();
	lseek(fd, was, SEEK_SET);
	pthread_mutex_unlock(&s_fileLock);
	return done;
}
static ssize_t pread64(int fd, void * to, size_t bytes, off_t at) { return At(fd, at, [&] { return read(fd, to, bytes); }); }
static ssize_t pwrite64(int fd, const void * from, size_t bytes, off_t at) { return At(fd, at, [&] { return write(fd, from, bytes); }); }
static int fsync(int) { return 0; }
extern "C" int sched_yield(void);
static void flockfile(FILE *) {}
static void funlockfile(FILE *) {}
extern "C" char * gcvt(double value, int digits, char * buffer);
static int access(const char * path, int) {
	struct stat status;
	return stat(path, &status);
}
#endif

namespace {

struct Object {
	enum Kind : int { THREAD, EVENT, FILE_, FIND } kind;
	int references;
	explicit Object(Kind k) : kind(k), references(1) {}
	virtual ~Object() {}
};
struct Completion { LPOVERLAPPED_COMPLETION_ROUTINE routine; DWORD bytes; OVERLAPPED * overlapped; };
struct Thread : Object {
	Thread() : Object(THREAD), routine(NULL), parameter(NULL), suspended(0), priority(0), done(false), error(0) {}
	LPTHREAD_START_ROUTINE routine;
	void * parameter;
	int suspended, priority;
	bool done;
	DWORD id, error;
	std::deque<Completion> completions;   // called at the thread's next alertable wait
};
struct Event : Object {
	Event() : Object(EVENT) {}
	bool manual, signaled;
};
struct File : Object {
	File() : Object(FILE_) {}
	~File() { close(fd); }
	int fd;
};
struct Find : Object { Find() : Object(FIND) {} };

pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t s_changed;   // something that is waited for changed
__attribute__((init_priority(101))) std::vector<Object *> s_handles;   // a handle is 4 * (index + 1)
DWORD s_nextId = 1000;
__thread Thread * t_self;

struct Locked {
	Locked() { pthread_mutex_lock(&s_lock); }
	~Locked() { pthread_mutex_unlock(&s_lock); }
};

__attribute__((constructor(101))) void Start() {
	pthread_condattr_t monotonic;
	pthread_condattr_init(&monotonic);
	pthread_condattr_setclock(&monotonic, CLOCK_MONOTONIC);
	pthread_cond_init(&s_changed, &monotonic);
}

Thread * Self() {
	if (!t_self) {   // the first thread
		t_self = new Thread;
		t_self->id = __sync_fetch_and_add(&s_nextId, 1);
	}
	return t_self;
}

// These three with the lock held
HANDLE NewHandle(Object * object) {
	size_t i = 0;
	while (i < s_handles.size() && s_handles[i]) i++;
	if (i == s_handles.size()) s_handles.push_back(NULL);
	s_handles[i] = object;
	return (HANDLE)((i + 1) * 4);
}
Object * Get(HANDLE handle) {
	uintptr_t value = (uintptr_t)handle;
	if (value == (uintptr_t)-2) return Self();   // GetCurrentThread
	if (!value || value % 4 || value / 4 > s_handles.size()) return NULL;
	return s_handles[value / 4 - 1];
}
template <class T> T * Get(HANDLE handle, Object::Kind kind) {
	Object * object = Get(handle);
	return object && object->kind == kind ? (T *)object : NULL;
}

void Release(Object * object) {
	if (--object->references == 0) delete object;
}

timespec Deadline(DWORD milliseconds) {
	timespec at;
	clock_gettime(CLOCK_MONOTONIC, &at);
	uint64_t wait = (uint64_t)(milliseconds * 1e6 / PlatformSpeed());
	at.tv_sec += wait / 1000000000;
	at.tv_nsec += wait % 1000000000;
	if (at.tv_nsec >= 1000000000) at.tv_nsec -= 1000000000, at.tv_sec++;
	return at;
}

void Park(Thread * self) {   // with the lock held
	while (self->suspended > 0) pthread_cond_wait(&s_changed, &s_lock);
}

void SetError(DWORD error) { Self()->error = error; }

DWORD ErrorOf(int error) {
	switch (error) {
	case ENOENT: return ERROR_FILE_NOT_FOUND;
	case ENOTDIR: return ERROR_PATH_NOT_FOUND;
	case EEXIST: return ERROR_ALREADY_EXISTS;
	case EACCES: case EPERM: return ERROR_ACCESS_DENIED;
	case ENOSPC: return ERROR_DISK_FULL;
	case EBADF: return ERROR_INVALID_HANDLE;
	default: return ERROR_INVALID_PARAMETER;
	}
}

void * ThreadMain(void * data) {
	t_self = (Thread *)data;
	{
		Locked locked;
		Park(t_self);   // created suspended
	}
	ExitThread(t_self->routine(t_self->parameter));
	return NULL;
}

// ---- paths ----
// D: is the disc's files (JSRF_DATA, else ./game), U: and T: the saves (JSRF_SAVE, else ./save), Z: the game's cache
// of the disc on the hard disk (JSRF_CACHE, else ./cache). With the PowerVR's renderer both are ./pc, what tools/convert.py
// made of them, as on the Dreamcast. Names match whatever their case, as on the Xbox.

std::string Folder(const char * variable, const char * otherwise) {
	const char * value = getenv(variable);
	std::string folder = value && *value ? value : otherwise;
	return folder;
}

std::string InFolder(const std::string & folder, const std::string & name) {
	struct stat status;
	if (!stat((folder + "/" + name).c_str(), &status)) return name;
	std::string found = name;
	if (DIR * dir = opendir(folder.c_str())) {
		while (dirent * entry = readdir(dir))
			if (!strcasecmp(entry->d_name, name.c_str())) {
				found = entry->d_name;
				break;
			}
		closedir(dir);
	}
	return found;
}

std::string Native(const char * name) {
	std::string path;
	if (name[0] && name[1] == ':') {
		static const std::string disc = Folder("JSRF_DATA", g_discFolder), save = Folder("JSRF_SAVE", "save"),
		                         cache = Folder("JSRF_CACHE", g_cacheFolder);
		switch (toupper(name[0])) {
		case 'D': path = disc; break;
		case 'T': case 'U': path = save; mkdir(save.c_str(), 0755); break;
		case 'Z': path = cache; mkdir(cache.c_str(), 0755); break;
		default: return "";
		}
		name += 2;
	} else {
		path = ".";
	}
	while (*name) {
		while (*name == '\\' || *name == '/') name++;
		size_t length = strcspn(name, "\\/");
		if (length) {
			std::string part(name, length);
			path += "/" + InFolder(path, part);
		}
		name += length;
	}
	return path;
}

int FdOf(HANDLE handle) {
	Locked locked;
	File * file = Get<File>(handle, Object::FILE_);
	return file ? file->fd : -1;
}

BOOL Finish(OVERLAPPED * overlapped, DWORD * done, size_t total, DWORD wanted, bool reading) {
	if (done) *done = total;
	if (overlapped) {
		overlapped->Internal = 0;
		overlapped->InternalHigh = total;
		if (overlapped->hEvent) SetEvent(overlapped->hEvent);
		if (reading && !total && wanted) {
			SetError(ERROR_HANDLE_EOF);
			return FALSE;
		}
	}
	return TRUE;
}

// ---- memory ----
__attribute__((init_priority(101))) std::map<uintptr_t, size_t> s_regions;   // VirtualAlloc's
pthread_mutex_t s_regionsLock = PTHREAD_MUTEX_INITIALIZER;

size_t Pages(size_t bytes) { return (bytes + 4095) & ~(size_t)4095; }

// ---- critical sections ----
// Made when first entered: the game has some it never initializes.
pthread_mutex_t * MutexOf(CRITICAL_SECTION * section) {
	pthread_mutex_t * volatile * slot = (pthread_mutex_t * volatile *)&section->Event[0];
	pthread_mutex_t * mutex = __atomic_load_n(slot, __ATOMIC_ACQUIRE);
	if (mutex) return mutex;
	pthread_mutexattr_t recursive;
	pthread_mutexattr_init(&recursive);
	pthread_mutexattr_settype(&recursive, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutex_t * made = (pthread_mutex_t *)malloc(sizeof *made), * none = NULL;
	pthread_mutex_init(made, &recursive);
	if (__atomic_compare_exchange_n(slot, &none, made, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return made;
	free(made);
	return none;
}

}  // namespace

void PlatformLog(const char * format, ...) {
	va_list arguments;
	va_start(arguments, format);
	flockfile(stderr);
	vfprintf(stderr, format, arguments);
	fputc('\n', stderr);
	funlockfile(stderr);
	va_end(arguments);
}

double PlatformSeconds() {
	timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return (now.tv_sec + now.tv_nsec / 1e9) * PlatformSpeed();
}
double PlatformSpeed() {
	static const double speed = getenv("JSRF_SPEED") ? atof(getenv("JSRF_SPEED")) : 1;
	return speed > 0 ? speed : 1;
}

extern "C" {

BOOL WINAPI CloseHandle(HANDLE handle) {
	Locked locked;
	uintptr_t value = (uintptr_t)handle;
	if (!value || value % 4 || value / 4 > s_handles.size() || !s_handles[value / 4 - 1]) return FALSE;
	Release(s_handles[value / 4 - 1]);
	s_handles[value / 4 - 1] = NULL;
	return TRUE;
}
DWORD WINAPI GetLastError(void) { return Self()->error; }

// ---- threads ----

HANDLE WINAPI CreateThread(LPSECURITY_ATTRIBUTES, DWORD, LPTHREAD_START_ROUTINE routine, LPVOID parameter, DWORD flags, LPDWORD id) {
	Thread * thread = new Thread;
	thread->routine = routine;
	thread->parameter = parameter;
	thread->suspended = flags & CREATE_SUSPENDED ? 1 : 0;
	thread->references = 2;   // the handle's and the thread's own
	thread->id = __sync_fetch_and_add(&s_nextId, 1);
	HANDLE handle;
	{
		Locked locked;
		handle = NewHandle(thread);
	}
	if (id) *id = thread->id;
	pthread_attr_t attributes;
	pthread_attr_init(&attributes);
	pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
	pthread_attr_setstacksize(&attributes, STACK);
	pthread_t started;
	int error = pthread_create(&started, &attributes, ThreadMain, thread);
	pthread_attr_destroy(&attributes);
	if (error) {
		PlatformLog("CreateThread: %s", strerror(error));
		abort();
	}
	return handle;
}

void WINAPI ExitThread(DWORD) {
	{
		Locked locked;
		Thread * self = Self();
		self->done = true;
		pthread_cond_broadcast(&s_changed);
		Release(self);
	}
	pthread_exit(NULL);
}

HANDLE WINAPI GetCurrentThread(void) { return (HANDLE)-2; }
DWORD WINAPI GetCurrentThreadId(void) { return Self()->id; }

DWORD WINAPI SuspendThread(HANDLE handle) {
	Locked locked;
	Thread * thread = Get<Thread>(handle, Object::THREAD);
	if (!thread) return (DWORD)-1;
	DWORD before = thread->suspended++;
	if (thread == Self()) Park(thread);
	return before;
}

DWORD WINAPI ResumeThread(HANDLE handle) {
	Locked locked;
	Thread * thread = Get<Thread>(handle, Object::THREAD);
	if (!thread) return (DWORD)-1;
	DWORD before = thread->suspended;
	if (before && --thread->suspended == 0) pthread_cond_broadcast(&s_changed);
	return before;
}

BOOL WINAPI SetThreadPriority(HANDLE handle, int priority) {
	Locked locked;
	Thread * thread = Get<Thread>(handle, Object::THREAD);
	if (thread) thread->priority = priority;
	return thread != NULL;
}
int WINAPI GetThreadPriority(HANDLE handle) {
	Locked locked;
	Thread * thread = Get<Thread>(handle, Object::THREAD);
	return thread ? thread->priority : THREAD_PRIORITY_ERROR_RETURN;
}
BOOL WINAPI SetThreadPriorityBoost(HANDLE, BOOL) { return TRUE; }

// ---- events and waits ----

HANDLE WINAPI CreateEventA(LPSECURITY_ATTRIBUTES, BOOL manual, BOOL signaled, LPCSTR) {
	Event * event = new Event;
	event->manual = manual != 0;
	event->signaled = signaled != 0;
	Locked locked;
	return NewHandle(event);
}
static BOOL Signal(HANDLE handle, bool signaled) {
	Locked locked;
	Event * event = Get<Event>(handle, Object::EVENT);
	if (!event) return FALSE;
	event->signaled = signaled;
	if (signaled) pthread_cond_broadcast(&s_changed);
	return TRUE;
}
BOOL WINAPI SetEvent(HANDLE handle) { return Signal(handle, true); }
BOOL WINAPI ResetEvent(HANDLE handle) { return Signal(handle, false); }

DWORD WINAPI WaitForMultipleObjectsEx(DWORD count, const HANDLE * handles, BOOL all, DWORD milliseconds, BOOL alertable) {
	Thread * self = Self();
	timespec deadline = Deadline(milliseconds == INFINITE ? 0 : milliseconds);
	std::deque<Completion> completions;
	{
		Locked locked;
		for (bool late = false;;) {
			Park(self);
			if (alertable && !self->completions.empty()) {
				completions.swap(self->completions);
				break;
			}
			DWORD ready = 0, first = count;
			for (DWORD i = 0; i < count; i++) {
				Object * object = Get(handles[i]);
				if (!object) return WAIT_FAILED;
				if (object->kind == Object::EVENT ? ((Event *)object)->signaled
				                                  : object->kind == Object::THREAD && ((Thread *)object)->done) {
					ready++;
					if (first == count) first = i;
				}
			}
			if (count && (all ? ready == count : ready > 0)) {
				for (DWORD i = all ? 0 : first; i < (all ? count : first + 1); i++) {
					Event * event = Get<Event>(handles[i], Object::EVENT);
					if (event && !event->manual) event->signaled = false;
				}
				return WAIT_OBJECT_0 + (all ? 0 : first);
			}
			if (late) return WAIT_TIMEOUT;
			if (milliseconds == INFINITE) pthread_cond_wait(&s_changed, &s_lock);
			else late = pthread_cond_timedwait(&s_changed, &s_lock, &deadline) == ETIMEDOUT;
		}
	}
	for (size_t i = 0; i < completions.size(); i++)
		completions[i].routine(0, completions[i].bytes, completions[i].overlapped);
	return WAIT_IO_COMPLETION;
}
DWORD WINAPI WaitForMultipleObjects(DWORD count, const HANDLE * handles, BOOL all, DWORD milliseconds) {
	return WaitForMultipleObjectsEx(count, handles, all, milliseconds, FALSE);
}
DWORD WINAPI WaitForSingleObjectEx(HANDLE handle, DWORD milliseconds, BOOL alertable) {
	return WaitForMultipleObjectsEx(1, &handle, FALSE, milliseconds, alertable);
}
DWORD WINAPI WaitForSingleObject(HANDLE handle, DWORD milliseconds) {
	return WaitForMultipleObjectsEx(1, &handle, FALSE, milliseconds, FALSE);
}
DWORD WINAPI SleepEx(DWORD milliseconds, BOOL alertable) {
	if (!milliseconds) sched_yield();
	return WaitForMultipleObjectsEx(0, NULL, FALSE, milliseconds, alertable) == WAIT_IO_COMPLETION ? WAIT_IO_COMPLETION : 0;
}
void WINAPI Sleep(DWORD milliseconds) { SleepEx(milliseconds, FALSE); }

void WINAPI InitializeCriticalSection(CRITICAL_SECTION * section) {
	memset(section, 0, sizeof *section);
	MutexOf(section);
}
void WINAPI EnterCriticalSection(CRITICAL_SECTION * section) { pthread_mutex_lock(MutexOf(section)); }
void WINAPI LeaveCriticalSection(CRITICAL_SECTION * section) { pthread_mutex_unlock(MutexOf(section)); }
void WINAPI DeleteCriticalSection(CRITICAL_SECTION * section) {
	free((void *)section->Event[0]);
	section->Event[0] = 0;
}

// ---- time ----

DWORD WINAPI GetTickCount(void) {
	return (DWORD)(uint64_t)(PlatformSeconds() * 1000);
}
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER * count) {
	count->QuadPart = (LONGLONG)(PlatformSeconds() * 10000000);
	return TRUE;
}
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER * frequency) {
	frequency->QuadPart = 10000000;
	return TRUE;
}
void WINAPI GetLocalTime(LPSYSTEMTIME out) {
	timeval now;
	gettimeofday(&now, NULL);
	tm local;
	localtime_r(&now.tv_sec, &local);
	out->wYear = local.tm_year + 1900;
	out->wMonth = local.tm_mon + 1;
	out->wDayOfWeek = local.tm_wday;
	out->wDay = local.tm_mday;
	out->wHour = local.tm_hour;
	out->wMinute = local.tm_min;
	out->wSecond = local.tm_sec;
	out->wMilliseconds = now.tv_usec / 1000;
}

// ---- files ----

HANDLE WINAPI CreateFileA(LPCSTR name, DWORD access, DWORD, LPSECURITY_ATTRIBUTES, DWORD disposition, DWORD, HANDLE) {
	static const bool said = getenv("JSRF_FILES") != NULL;
	int flags = access & GENERIC_WRITE ? (access & GENERIC_READ ? O_RDWR : O_WRONLY) : O_RDONLY;
	switch (disposition) {
	case CREATE_NEW: flags |= O_CREAT | O_EXCL; break;
	case CREATE_ALWAYS: flags |= O_CREAT | O_TRUNC; break;
	case OPEN_ALWAYS: flags |= O_CREAT; break;
	case TRUNCATE_EXISTING: flags |= O_TRUNC; break;
	}
	std::string path = Native(name);
	int fd = open(path.c_str(), flags | O_CLOEXEC, 0644);
	struct stat status;
	if (fd >= 0 && !fstat(fd, &status) && S_ISDIR(status.st_mode)) {
		close(fd);
		fd = -1;
		errno = EACCES;
	}
	if (fd < 0) {
		SetError(ErrorOf(errno));
		// the game looks on U: and Z: for what may not be there yet; on the disc everything should be
		if (said || toupper(name[0]) == 'D') PlatformLog("missing file: %s", name);
		return INVALID_HANDLE_VALUE;
	}
	if (said) PlatformLog("open %s", name);
	File * file = new File;
	file->fd = fd;
	Locked locked;
	return NewHandle(file);
}

// A read or write is done when it returns, also one that is asked for with an OVERLAPPED.
BOOL WINAPI ReadFile(HANDLE handle, LPVOID buffer, DWORD bytes, LPDWORD done, LPOVERLAPPED overlapped) {
	int fd = FdOf(handle);
	size_t total = 0;
	off64_t at = overlapped ? (off64_t)((uint64_t)overlapped->OffsetHigh << 32 | overlapped->Offset) : 0;
	while (total < bytes) {
		ssize_t got = overlapped ? pread64(fd, (char *)buffer + total, bytes - total, at + total)
		                         : read(fd, (char *)buffer + total, bytes - total);
		if (got < 0 && errno == EINTR) continue;
		if (got < 0) {
			SetError(ErrorOf(errno));
			return FALSE;
		}
		if (!got) break;
		total += got;
	}
	return Finish(overlapped, done, total, bytes, true);
}
BOOL WINAPI WriteFile(HANDLE handle, LPCVOID buffer, DWORD bytes, LPDWORD done, LPOVERLAPPED overlapped) {
	int fd = FdOf(handle);
	size_t total = 0;
	off64_t at = overlapped ? (off64_t)((uint64_t)overlapped->OffsetHigh << 32 | overlapped->Offset) : 0;
	while (total < bytes) {
		ssize_t put = overlapped ? pwrite64(fd, (const char *)buffer + total, bytes - total, at + total)
		                         : write(fd, (const char *)buffer + total, bytes - total);
		if (put < 0 && errno == EINTR) continue;
		if (put < 0) {
			SetError(ErrorOf(errno));
			return FALSE;
		}
		total += put;
	}
	return Finish(overlapped, done, total, bytes, false);
}
// Read here, and the routine called at the thread's next alertable wait
BOOL WINAPI ReadFileEx(HANDLE handle, LPVOID buffer, DWORD bytes, LPOVERLAPPED overlapped, LPOVERLAPPED_COMPLETION_ROUTINE routine) {
	HANDLE own = overlapped->hEvent;   // the caller's to use, not an event
	overlapped->hEvent = NULL;
	DWORD done = 0;
	BOOL ok = ReadFile(handle, buffer, bytes, &done, overlapped);
	overlapped->hEvent = own;
	if (!ok && GetLastError() != ERROR_HANDLE_EOF) return FALSE;
	Completion completion = { routine, done, overlapped };
	Self()->completions.push_back(completion);
	return TRUE;
}

BOOL WINAPI SetFilePointerEx(HANDLE handle, LARGE_INTEGER distance, PLARGE_INTEGER now, DWORD method) {
	off64_t at = lseek64(FdOf(handle), distance.QuadPart, method == FILE_BEGIN ? SEEK_SET : method == FILE_CURRENT ? SEEK_CUR : SEEK_END);
	if (at < 0) {
		SetError(errno == EINVAL ? ERROR_NEGATIVE_SEEK : ErrorOf(errno));
		return FALSE;
	}
	if (now) now->QuadPart = at;
	return TRUE;
}
DWORD WINAPI SetFilePointer(HANDLE handle, LONG distance, PLONG high, DWORD method) {
	LARGE_INTEGER to, now;
	to.QuadPart = distance;
	if (high) to.LowPart = distance, to.HighPart = *high;
	if (!SetFilePointerEx(handle, to, &now, method)) return (DWORD)-1;
	if (high) *high = now.HighPart;
	SetError(ERROR_SUCCESS);
	return now.LowPart;
}
DWORD WINAPI GetFileSize(HANDLE handle, LPDWORD high) {
	struct stat64 status;
	if (fstat64(FdOf(handle), &status)) {
		SetError(ErrorOf(errno));
		return (DWORD)-1;
	}
	if (high) *high = (DWORD)(status.st_size >> 32);
	return (DWORD)status.st_size;
}
BOOL WINAPI FlushFileBuffers(HANDLE handle) { return !fsync(FdOf(handle)); }

static BOOL Answer(int result) {
	if (result) SetError(ErrorOf(errno));
	return !result;
}
BOOL WINAPI CreateDirectoryA(LPCSTR name, LPSECURITY_ATTRIBUTES) { return Answer(mkdir(Native(name).c_str(), 0755)); }
BOOL WINAPI DeleteFileA(LPCSTR name) { return Answer(unlink(Native(name).c_str())); }
BOOL WINAPI SetFileAttributesA(LPCSTR name, DWORD) { return Answer(access(Native(name).c_str(), F_OK)); }
BOOL WINAPI CopyFileA(LPCSTR from, LPCSTR to, BOOL keep) {
	int in = open(Native(from).c_str(), O_RDONLY | O_CLOEXEC);
	if (in < 0) return Answer(-1);
	int out = open(Native(to).c_str(), O_WRONLY | O_CREAT | O_CLOEXEC | (keep ? O_EXCL : O_TRUNC), 0644);
	bool ok = out >= 0;
	char buffer[65536];
	while (ok) {
		ssize_t got = read(in, buffer, sizeof buffer);
		if (got <= 0) {
			ok = !got;
			break;
		}
		ok = write(out, buffer, got) == got;
	}
	int error = errno;
	close(in);
	if (out >= 0) close(out);
	errno = error;
	return Answer(ok ? 0 : -1);
}

// The game only asks this whether a file is there, by its whole name.
HANDLE WINAPI FindFirstFileA(LPCSTR name, LPWIN32_FIND_DATA data) {
	std::string path = Native(name);
	struct stat64 status;
	if (stat64(path.c_str(), &status)) {
		SetError(ErrorOf(errno));
		return INVALID_HANDLE_VALUE;
	}
	memset(data, 0, sizeof *data);
	data->dwFileAttributes = S_ISDIR(status.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
	data->nFileSizeHigh = (DWORD)(status.st_size >> 32);
	data->nFileSizeLow = (DWORD)status.st_size;
	strncpy(data->cFileName, path.c_str() + path.rfind('/') + 1, sizeof data->cFileName - 1);
	Locked locked;
	return NewHandle(new Find);
}

BOOL WINAPI GetDiskFreeSpaceExA(LPCSTR, PULARGE_INTEGER available, PULARGE_INTEGER total, PULARGE_INTEGER free) {
	const ULONGLONG room = 1ull << 31;
	if (available) available->QuadPart = room;
	if (total) total->QuadPart = room;
	if (free) free->QuadPart = room;
	return TRUE;
}
DWORD WINAPI XGetDiskSectorSizeA(LPCSTR) { return 2048; }

// ---- memory ----

PVOID WINAPI VirtualAlloc(PVOID address, SIZE_T bytes, DWORD, DWORD) {
	if (address) return address;   // committing what is reserved: all of it is there already
	if (!bytes) return NULL;
#if defined HEAP || defined __DREAMCAST__
	void * memory = NULL;
	posix_memalign(&memory, 32, bytes);        // the Dreamcast has no pages to give
	if (memory) memset(memory, 0, bytes);
	else {
#else
	bytes = Pages(bytes);
	void * memory = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (memory == MAP_FAILED) {
#endif
		SetError(ERROR_NOT_ENOUGH_MEMORY);
		return NULL;
	}
	pthread_mutex_lock(&s_regionsLock);
	s_regions[(uintptr_t)memory] = bytes;
	pthread_mutex_unlock(&s_regionsLock);
	return memory;
}
// The game frees some twice, and NULL: as on the Xbox, that does nothing.
BOOL WINAPI VirtualFree(LPVOID address, SIZE_T, DWORD type) {
	if (!(type & MEM_RELEASE)) return TRUE;
	pthread_mutex_lock(&s_regionsLock);
	std::map<uintptr_t, size_t>::iterator region = s_regions.find((uintptr_t)address);
	bool known = region != s_regions.end();
	if (known) {
#if defined HEAP || defined __DREAMCAST__
		free(address);
#else
		munmap(address, region->second);
#endif
		s_regions.erase(region);
	}
	pthread_mutex_unlock(&s_regionsLock);
	return known;
}
BOOL WINAPI VirtualProtect(PVOID, SIZE_T, DWORD, PDWORD old) {
	if (old) *old = PAGE_READWRITE;
	return TRUE;
}
HANDLE WINAPI GetProcessHeap(void) { return (HANDLE)1; }
LPVOID WINAPI HeapAlloc(HANDLE, DWORD flags, SIZE_T bytes) { return flags & HEAP_ZERO_MEMORY ? calloc(1, bytes) : malloc(bytes); }
BOOL WINAPI HeapFree(HANDLE, DWORD, LPVOID memory) {
	free(memory);
	return TRUE;
}
BOOL WINAPI HeapDestroy(HANDLE) { return TRUE; }
HGLOBAL WINAPI GlobalAlloc(UINT flags, SIZE_T bytes) { return flags & GMEM_ZEROINIT ? calloc(1, bytes) : malloc(bytes); }
HLOCAL WINAPI GlobalFree(HLOCAL memory) {
	free(memory);
	return NULL;
}

// ---- strings and the rest ----

int WINAPI lstrcmpA(LPCSTR a, LPCSTR b) { return strcmp(a, b); }
int WINAPI lstrcmpiA(LPCSTR a, LPCSTR b) { return strcasecmp(a, b); }
int WINAPI lstrlenA(LPCSTR text) { return text ? strlen(text) : 0; }
LPSTR WINAPI lstrcatA(LPSTR to, LPCSTR from) { return strcat(to, from); }
LPSTR WINAPI lstrcpyA(LPSTR to, LPCSTR from) { return strcpy(to, from); }
// Through a buffer: the game formats a path into itself, wsprintf(path, "%s%02d.dat", path, ...). The original writes
// 1024 characters at most, too.
int WINAPI wvsprintfA(LPSTR out, LPCSTR format, va_list arguments) {
	char buffer[1024];
	vsnprintf(buffer, sizeof buffer, format, arguments);
	strcpy(out, buffer);
	return strlen(buffer);
}
int __cdecl wsprintfA(LPSTR out, LPCSTR format, ...) {
	va_list arguments;
	va_start(arguments, format);
	int length = wvsprintfA(out, format, arguments);
	va_end(arguments);
	return length;
}
char * __cdecl _gcvt(double value, int digits, char * buffer) { return gcvt(value, digits, buffer); }
void WINAPI OutputDebugStringA(LPCSTR text) { fputs(text, stderr); }

BOOL WINAPI SetRect(LPRECT rect, int left, int top, int right, int bottom) {
	rect->left = left;
	rect->top = top;
	rect->right = right;
	rect->bottom = bottom;
	return TRUE;
}
BOOL WINAPI CopyRect(LPRECT to, const RECT * from) {
	*to = *from;
	return TRUE;
}

const IID IID_IUnknown = { 0, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
const IID IID_IClassFactory = { 1, 0, 0, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
const IID GUID_NULL = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };

}  // extern "C"
