/* Some files hold records one after another whose sizes are not multiples of 4, so that most of them begin at odd
   addresses. The Pentium reads those; the SH4 traps. */
#ifndef RECORDS_HPP
#define RECORDS_HPP

#include <xtl.h>
#include <string.h>

// The word at any address
static inline UINT ReadWord(const void * p) {
	UINT word;
	memcpy(&word, p, sizeof word);
	return word;
}

// Moves the record of size bytes down to the multiple of 4 below it and returns where it is now. That goes over the last
// bytes of the record before it, which must have been read already; the record after it stays in place.
static inline void * AlignRecord(void * record, UINT size) {
	UINT past = (UINT)record & 3;
	void * aligned = (BYTE *)record - past;
	if (past != 0) {
		memmove(aligned, record, size);
	}
	return aligned;
}

#endif
