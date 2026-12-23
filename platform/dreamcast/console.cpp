// The Dreamcast around the game: where its files are, settings, the pad, and what the SH4 traps on that a Pentium does not.
//
// The files are what tools/convert.py made (pc/), on the disc or in the folder that dcload serves (dc-tool -m pc -x jsrf.elf).
// A file jsrf.txt beside Media sets the variables of the Linux builds, one NAME=value a line: JSRF_START=1,10,6
#include <kos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <xtl.h>
#include "../platform.h"
#include "../draw/draw.h"
#include "../pvr/window.h"
#include "sample.h"

KOS_INIT_FLAGS(INIT_DEFAULT);

namespace {

// ---- misaligned loads and stores ----
// Some of the game's files have values at odd multiples of two. Done here a byte at a time and said once for each
// place, so that they can be found: each costs far more than a load does.

uint32_t Take(uint32_t at, int bytes) {
	uint32_t value = 0;
	for (int i = 0; i < bytes; i++) value |= (uint32_t)((const uint8_t *)at)[i] << 8 * i;
	return value;
}
void Put(uint32_t at, uint32_t value, int bytes) {
	for (int i = 0; i < bytes; i++) ((uint8_t *)at)[i] = value >> 8 * i;
}

// One load or store; false for another instruction. pc: its own
bool Carry(irq_context_t * c, uint16_t op, uint32_t pc) {
	uint32_t * r = c->r, * fr = (uint32_t *)c->fr;
	int n = op >> 8 & 15, m = op >> 4 & 15, d = op & 15;
	auto word = [](uint32_t v) { return (uint32_t)(int32_t)(int16_t)v; };
	switch (op >> 12) {
	case 0:
		switch (d) {
		case 5: Put(r[0] + r[n], r[m], 2); return true;           // mov.w Rm,@(R0,Rn)
		case 6: Put(r[0] + r[n], r[m], 4); return true;
		case 13: r[n] = word(Take(r[0] + r[m], 2)); return true;    // mov.w @(R0,Rm),Rn
		case 14: r[n] = Take(r[0] + r[m], 4); return true;
		}
		return false;
	case 1: Put(r[n] + d * 4, r[m], 4); return true;              // mov.l Rm,@(disp,Rn)
	case 2:
		switch (d) {
		case 1: Put(r[n], r[m], 2); return true;
		case 2: Put(r[n], r[m], 4); return true;
		case 5: { uint32_t v = r[m]; r[n] -= 2; Put(r[n], v, 2); return true; }
		case 6: { uint32_t v = r[m]; r[n] -= 4; Put(r[n], v, 4); return true; }
		}
		return false;
	case 5: r[n] = Take(r[m] + d * 4, 4); return true;
	case 6:
		switch (d) {
		case 1: r[n] = word(Take(r[m], 2)); return true;
		case 2: r[n] = Take(r[m], 4); return true;
		case 5: { uint32_t v = word(Take(r[m], 2)); r[m] += 2; r[n] = v; return true; }
		case 6: { uint32_t v = Take(r[m], 4); r[m] += 4; r[n] = v; return true; }
		}
		return false;
	case 8:
		if (n == 1) { Put(r[m] + d * 2, r[0], 2); return true; }   // mov.w R0,@(disp,Rn)
		if (n == 5) { r[0] = word(Take(r[m] + d * 2, 2)); return true; }
		return false;
	case 15: {
		if (c->fpscr & 1 << 20) return false;                        // pairs
		switch (d) {
		case 6: fr[n] = Take(r[0] + r[m], 4); return true;
		case 7: Put(r[0] + r[n], fr[m], 4); return true;
		case 8: fr[n] = Take(r[m], 4); return true;
		case 9: fr[n] = Take(r[m], 4); r[m] += 4; return true;
		case 10: Put(r[n], fr[m], 4); return true;
		case 11: r[n] -= 4; Put(r[n], fr[m], 4); return true;
		}
		return false;
	}
	}
	return false;
}

// Where a branch goes whose delay slot did it; false for what is not a branch
bool Jump(irq_context_t * c, uint16_t op, uint32_t pc, uint32_t * to) {
	uint32_t n = c->r[op >> 8 & 15];
	bool t = c->sr & 1;
	int32_t close = (int8_t)op * 2, wide = ((int32_t)(op << 20) >> 20) * 2;
	if (op == 0x000B) *to = c->pr;                                     // rts
	else if ((op & 0xF0FF) == 0x400B) *to = n, c->pr = pc + 4;       // jsr
	else if ((op & 0xF0FF) == 0x402B) *to = n;                       // jmp
	else if ((op & 0xF0FF) == 0x0003) *to = pc + 4 + n, c->pr = pc + 4;   // bsrf
	else if ((op & 0xF0FF) == 0x0023) *to = pc + 4 + n;              // braf
	else if ((op & 0xF000) == 0xA000) *to = pc + 4 + wide;            // bra
	else if ((op & 0xF000) == 0xB000) *to = pc + 4 + wide, c->pr = pc + 4;   // bsr
	else if ((op & 0xFF00) == 0x8D00) *to = t ? pc + 4 + close : pc + 4;     // bt/s
	else if ((op & 0xFF00) == 0x8F00) *to = !t ? pc + 4 + close : pc + 4;    // bf/s
	else return false;
	return true;
}

void Misaligned(irq_t code, irq_context_t * c, void *) {
	static uint32_t said[64];
	static int places;
	uint32_t pc = c->pc, next = pc + 2, at = pc;
	uint16_t op = *(const uint16_t *)pc;
	uint32_t address = *(volatile uint32_t *)0xFF00000C;   // TEA
	bool plain = address >= 0x8C000000 && address < 0x8E000000;
	// the branch is taken from the registers as they were before its slot
	irq_context_t before = *c;
	if (Jump(&before, op, pc, &next)) at = pc + 2;
	if (plain && Carry(c, *(const uint16_t *)at, at)) {
		if (at != pc) c->pr = before.pr;
		c->pc = next;
		for (int i = 0; i < places; i++) if (said[i] == at) return;
		if (places == 64) return;
		said[places++] = at;
		dbglog(DBG_WARNING, "misaligned: %08lx at %08lx\n", address, at);
		return;
	}
	dbglog(DBG_DEAD, "address error %x: %08lx at %08lx (%04x) pr %08lx\n", (unsigned)code, address, pc, op, c->pr);
	for (int i = 0; i < 16; i += 4) dbglog(DBG_DEAD, "r%-2d %08lx %08lx %08lx %08lx\n", i, c->r[i], c->r[i + 1], c->r[i + 2], c->r[i + 3]);
	arch_panic("address error");
}

// ---- before the game's own constructors ----

bool There(const char * folder) {
	char name[64];
	snprintf(name, sizeof name, "%s/Media/Stage", folder);
	file_t dir = fs_open(name, O_RDONLY | O_DIR);
	if (dir == FILEHND_INVALID) return false;
	fs_close(dir);
	return true;
}

__attribute__((constructor(101))) void Console() {
	irq_set_handler(EXC_DATA_ADDRESS_READ, Misaligned, NULL);
	irq_set_handler(EXC_DATA_ADDRESS_WRITE, Misaligned, NULL);
	static const char * const folders[] = { "/cd", "/pc", "/pc/pc", "/sd/jsrf", "/ide/jsrf" };
	const char * folder = NULL;
	for (const char * f : folders) if (!folder && There(f)) folder = f;
	if (!folder) {
		dbglog(DBG_DEAD, "JSRF: no Media folder on the disc or from dcload (dc-tool -m pc -x jsrf.elf)\n");
		folder = "/cd";
	}
	dbglog(DBG_INFO, "JSRF: files in %s, %lu MB of RAM\n", folder, (unsigned long)(HW_MEMSIZE >> 20));
	setenv("JSRF_DATA", folder, 1);
	setenv("JSRF_CACHE", folder, 1);
	setenv("JSRF_SAVE", "/ram", 1);
	char line[160];
	snprintf(line, sizeof line, "%s/jsrf.txt", folder);
	if (FILE * settings = fopen(line, "r")) {
		while (fgets(line, sizeof line, settings)) {
			line[strcspn(line, "\r\n")] = 0;
			char * value = strchr(line, '=');
			if (value) *value = 0, setenv(line, value + 1, 1);
		}
		fclose(settings);
	}
}

}  // namespace

// ---- the picture ----

bool WindowOpen() {
	vid_set_mode(DM_640x480, PM_RGB565);
	return true;
}
void WindowShot(const char *) {}

// ---- the pad ----

void InputStart() {}
void InputRead() { SampleFrame(); }

// Start, the face buttons and the triggers are the Xbox's; the pad with X held is the right stick, with Y the black and white
// buttons and Back
void RendererPad(XINPUT_GAMEPAD * pad) {
	maple_device_t * device = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
	const cont_state_t * state = device ? (const cont_state_t *)maple_dev_status(device) : NULL;
	if (!state) return;
	uint32_t b = state->buttons;
	if (b & CONT_START) pad->wButtons |= 0x10;
	auto press = [&](int which, int how) { pad->bAnalogButtons[which] = std::max((int)pad->bAnalogButtons[which], how); };
	if (b & CONT_A) press(0, 255);
	if (b & CONT_B) press(1, 255);
	if (b & CONT_X) press(2, 255);
	if (b & CONT_Y) press(3, 255);
	press(6, state->ltrig);
	press(7, state->rtrig);
	int up = !!(b & CONT_DPAD_UP) - !!(b & CONT_DPAD_DOWN), right = !!(b & CONT_DPAD_RIGHT) - !!(b & CONT_DPAD_LEFT);
	if (b & CONT_X) {
		if (right) pad->sThumbRX = 32767 * right;
		if (up) pad->sThumbRY = 32767 * up;
	} else if (b & CONT_Y) {
		if (up > 0) press(4, 255);
		if (up < 0) press(5, 255);
		if (right) pad->wButtons |= 0x20;
	} else {
		pad->wButtons |= (up > 0) | (up < 0) << 1 | (right < 0) << 2 | (right > 0) << 3;
	}
	if (abs(state->joyx) > 8) pad->sThumbLX = std::max(-32767, std::min(32767, state->joyx * 256));
	if (abs(state->joyy) > 8) pad->sThumbLY = std::max(-32767, std::min(32767, -state->joyy * 256));
}
