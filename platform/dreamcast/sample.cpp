// Where the CPU is, for tools/samples.py. JSRF_SAMPLE=20: from 20 seconds after the start, timer 1 (KallistiOS has 0 for its
// threads and 2 for its clock) stops the program 2000 times a second for ten seconds and notes where it was and who
// called. They go to samples.bin beside Media, so the files must come from dcload. 160 KB while it runs, nothing otherwise.
#include <kos.h>
#include <stdio.h>
#include <stdlib.h>
#include "sample.h"

namespace {

const uint32_t RATE = 2000, MOST = RATE * 10;
struct Sample { uint32_t pc, pr; };
Sample * s_samples;
volatile uint32_t s_taken;
uint32_t s_frames;

void Tick(irq_t, irq_context_t * c, void *) {
	timer_clear(TMU1);
	if (s_taken == MOST) return;
	s_samples[s_taken] = { c->pc, c->pr };
	s_taken = s_taken + 1;
}

}  // namespace

void SampleFrame() {
	static const char * wanted = getenv("JSRF_SAMPLE");
	if (!wanted) return;
	if (!s_samples) {
		if (timer_ms_gettime64() < strtod(wanted, NULL) * 1000) return;
		s_samples = (Sample *)malloc(MOST * sizeof(Sample));
		if (!s_samples) {
			wanted = NULL;
			dbglog(DBG_WARNING, "sample: no room\n");
			return;
		}
		irq_set_handler(EXC_TMU1_TUNI1, Tick, NULL);
		timer_prime(TMU1, RATE, 1);
		timer_start(TMU1);
		dbglog(DBG_INFO, "sample: started\n");
		return;
	}
	s_frames++;
	if (s_taken < MOST) return;
	timer_stop(TMU1);
	wanted = NULL;
	char name[64];
	snprintf(name, sizeof name, "%s/samples.bin", getenv("JSRF_DATA"));
	uint32_t head[2] = { RATE, s_frames };
	FILE * file = fopen(name, "wb");
	bool good = file && fwrite(head, sizeof head, 1, file) == 1 && fwrite(s_samples, sizeof(Sample), MOST, file) == MOST;
	if (file) good &= !fclose(file);
	free(s_samples);
	dbglog(DBG_INFO, "sample: %s %s, %lu frames\n", name, good ? "written" : "could not be written", (unsigned long)s_frames);
}
