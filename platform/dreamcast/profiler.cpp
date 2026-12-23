// The on-screen profiler, after GT3 Revisited's (MIT; itself Moon Engine's and iortcw's): the frame rate, a graph of the last
// frames, where a frame's time goes (platform/profile.h), what it draws, and both memories, over half a second or a frame.
// Down on the d-pad twice, quickly, shows and hides it; JSRF_PROF=1 in jsrf.txt shows it from the start. Only the thread
// that draws is timed, and only while it is shown.
#include <kos.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <algorithm>
#include "../profile.h"
#include "profiler_font.inc"

bool g_profiling;

namespace {

const int GAME = PROFILE_SECTIONS, SECTIONS = GAME + 1;   // GAME: under no mark
const char * const s_names[SECTIONS] = { "unpack meshes", "vertices, fixed", "vertices, programs", "draws, the rest", "points of passes",
	"triangles to strips", "scenery", "textures", "send to the PVR", "wait for the PVR", "wait for the TV", "profiler", "game, engine, sound" };

// ---- the sections ----

int s_stack[16], s_depth;
uint64_t s_last, s_frame[SECTIONS];
kthread_t * s_owner;

void Charge(uint64_t now) {
	s_frame[s_depth ? s_stack[s_depth - 1] : GAME] += now - s_last;
	s_last = now;
}

}  // namespace

void ProfilePush(ProfileSection section) {
	if (thd_get_current() != s_owner || s_depth == 16) return;
	Charge(timer_ns_gettime64());
	s_stack[s_depth++] = section;
}
void ProfilePop() {
	if (thd_get_current() != s_owner) return;
	Charge(timer_ns_gettime64());
	if (s_depth) s_depth--;
}

namespace {

// ---- laid out ----

enum { HISTORY = 128, LINE = 12, FONT_HIGH = 10, LEFT = 16, GRAPH_TOP = 44, GRAPH_HIGH = 64, RIGHT = 420, VALUES = 610 };
const uint32_t WHITE = 0xFFFFFFFF, GREY = 0xFF9AA0B0, GREEN = 0xFF40E060, YELLOW = 0xFFFFD040, RED = 0xFFFF5050, BLUE = 0xFF5080FF, PANEL = 0xC0101010;

volatile bool s_shown;
bool s_ready;                            // there are numbers to show
uint64_t s_sum[SECTIONS], s_total, s_most, s_chip;
unsigned s_frames, s_draws, s_triangles, s_vertices, s_shaded, s_sent, s_mostHeap, s_videoAll;
float s_ms[SECTIONS], s_history[HISTORY], s_waited[HISTORY], s_scale = 50;
int s_at;

struct Box { short x0, y0, x1, y1; } s_boxes[3];
struct Text { short x, y; uint32_t colour; char s[36]; } s_texts[96];
int s_boxCount, s_textCount, s_left, s_top, s_right, s_y;

// the font's characters from the space on, in rows 11 high
const uint8_t s_widths[95] = { 3, 1, 4, 6, 5, 7, 6, 2, 3, 3, 5, 5, 2, 4, 1, 7, 5, 2, 5, 5, 5, 5, 5, 5, 5, 5, 1, 1, 3, 4, 3, 6,
	7, 6, 6, 6, 6, 6, 6, 6, 6, 3, 5, 6, 5, 7, 6, 6, 6, 6, 6, 6, 7, 6, 7, 7, 6, 6, 6, 2, 7, 2, 3, 5,
	2, 5, 5, 5, 5, 5, 4, 5, 5, 1, 2, 5, 2, 5, 5, 5, 5, 5, 5, 5, 4, 5, 5, 5, 5, 5, 5, 3, 1, 3, 4 };
float s_charU[95], s_charV[95];
pvr_ptr_t s_font;
pvr_poly_hdr_t s_fontHeader, s_boxHeader;

int Width(const char * s) {
	int width = 0;
	for (; *s; s++) if (*s >= ' ' && *s <= '~') width += s_widths[*s - ' '] + 2;
	return width;
}
// From x on, or, a value, up to it
__attribute__((format(printf, 4, 5))) void Put(int x, bool value, uint32_t colour, const char * format, ...) {
	if (s_textCount == sizeof s_texts / sizeof *s_texts) return;
	Text & t = s_texts[s_textCount++];
	va_list a;
	va_start(a, format);
	vsnprintf(t.s, sizeof t.s, format, a);
	va_end(a);
	int width = Width(t.s);
	if (value) x -= width;
	t.x = x, t.y = s_y, t.colour = colour;
	s_right = std::max(s_right, x + width);
}
void BeginPanel(int x, int y) { s_left = s_right = x, s_top = s_y = y; }
void EndPanel() { s_boxes[s_boxCount++] = { (short)(s_left - 5), (short)(s_top - 4), (short)(s_right + 5), (short)(s_y + 2) }; }
void Row(const char * name, uint32_t colour, unsigned n) {
	Put(RIGHT, false, colour, "%s", name);
	Put(VALUES, true, colour, "%u", n);
	s_y += LINE;
}
void Title(const char * name, unsigned all) {
	s_y += 4;
	Put(RIGHT, false, GREY, "%s", name);
	Put(VALUES, true, GREY, "K of %u", all);
	s_y += LINE;
}
uint32_t Rate(float ms) { return ms <= 17.5f ? GREEN : ms <= 34.5f ? YELLOW : RED; }

void LayOut(float frame, float most, float chip) {
	s_boxCount = s_textCount = 0;
	BeginPanel(LEFT, 14);
	Put(LEFT, false, Rate(frame), "%.1f", 1000 / std::max(frame, 0.01f));
	Put(LEFT + 48, false, WHITE, "fps   %.1f ms   max %.1f", frame, most);
	s_y = 27;
	Put(LEFT + 48, false, BLUE, "PVR %.1f ms, waited for %.1f", chip, s_ms[PROFILE_WAIT]);
	// the graph's height is the least of these that all its frames fit in
	static const float scales[] = { 50, 100, 200, 500, 1000, 2000, 5000 };
	float highest = *std::max_element(s_history, s_history + HISTORY);
	for (float scale : scales) { s_scale = scale; if (scale >= highest) break; }
	int base = GRAPH_TOP + GRAPH_HIGH, x = LEFT + 2 * HISTORY + 4;
	if (s_scale <= 100) {
		s_y = base - (int)(33.3f * GRAPH_HIGH / s_scale) - 6;
		Put(x, false, YELLOW, "33.3");
		if (s_scale == 50) s_y = base - (int)(16.7f * GRAPH_HIGH / s_scale) - 6, Put(x, false, GREEN, "16.7");
	} else {
		s_y = GRAPH_TOP - 5;
		Put(x, false, GREY, "%.0f", s_scale);
		s_y = base - GRAPH_HIGH / 2 - 6;
		Put(x, false, GREY, "%.0f", s_scale / 2);
	}
	s_y = base + 2;
	EndPanel();

	// the sections, the longest first
	int order[SECTIONS], shown = 0, names = 0;
	for (int i = 0; i < SECTIONS; i++) {
		if (s_ms[i] < 0.005f) continue;
		order[shown++] = i;
		names = std::max(names, Width(s_names[i]));
	}
	std::sort(order, order + shown, [](int a, int b) { return s_ms[a] > s_ms[b]; });
	int ms = LEFT + names + 56, part = ms + 32;
	BeginPanel(LEFT, base + 12);
	Put(LEFT, false, GREY, "section");
	Put(ms, true, GREY, "ms");
	Put(part, true, GREY, "%%");
	s_y += LINE;
	for (int i = 0; i < shown; i++) {
		float t = s_ms[order[i]], share = t * 100 / std::max(frame, 0.01f);
		uint32_t colour = order[i] == PROFILE_WAIT || order[i] == PROFILE_BLANK ? BLUE : share >= 15 ? YELLOW : WHITE;
		Put(LEFT, false, colour, "%s", s_names[order[i]]);
		Put(ms, true, colour, "%.1f", t);
		Put(part, true, colour, "%.0f", share);
		s_y += LINE;
	}
	EndPanel();

	BeginPanel(RIGHT, 14);
	Put(RIGHT, false, GREY, "count");
	Put(VALUES, true, GREY, "a frame");
	s_y += LINE;
	Row("draws", WHITE, s_draws / s_frames);
	Row("triangles", WHITE, s_triangles / s_frames);
	Row("vertices placed", WHITE, s_vertices / s_frames);
	Row("vertices shaded", WHITE, s_shaded / s_frames);
	Row("vertices sent", WHITE, s_sent / s_frames);
	unsigned sent = s_sent / s_frames * 32 / 1024;   // (the chip's own count of it is not kept with one buffer)
	Title("PVR vertex buffer", 2048);
	Row("used", sent > 1792 ? RED : sent > 1536 ? YELLOW : WHITE, sent);
	// main memory: what the program is, and what malloc gave out and could still
	struct mallinfo heap = mallinfo();
	unsigned program = (uintptr_t)end - 0x8C000000u, used = heap.uordblks;
	unsigned left = _arch_mem_top - 64 * 1024 - (uintptr_t)sbrk(0) + heap.fordblks;
	s_mostHeap = std::max(s_mostHeap, used);
	Title("RAM", HW_MEMSIZE / 1024);
	Row("program", WHITE, program / 1024);
	Row("heap", WHITE, used / 1024);
	Row("heap, most seen", WHITE, s_mostHeap / 1024);
	Row("free", left < 512 * 1024 ? RED : left < 2048 * 1024 ? YELLOW : WHITE, left / 1024);
	if (program + used > 16u << 20) Row("over 16 MB by", YELLOW, (program + used - (16u << 20)) / 1024);
	unsigned video = pvr_mem_available();
	Title("texture memory", s_videoAll / 1024);
	Row("used", WHITE, (s_videoAll - video) / 1024);
	Row("free", video < 64 * 1024 ? YELLOW : WHITE, video / 1024);
	EndPanel();
}

// ---- drawn ----

void Rectangle(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, uint32_t colour) {
	pvr_vertex_t p[4];
	for (int i = 0; i < 4; i++) {
		p[i].flags = i == 3 ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
		p[i].x = i & 1 ? x1 : x0, p[i].y = i & 2 ? y1 : y0, p[i].z = 1;
		p[i].u = i & 1 ? u1 : u0, p[i].v = i & 2 ? v1 : v0;
		p[i].argb = colour, p[i].oargb = 0;
	}
	pvr_prim(p, sizeof p);
}
void Header(pvr_poly_hdr_t * header, pvr_poly_cxt_t * c) {
	c->gen.alpha = PVR_ALPHA_ENABLE;
	c->gen.culling = PVR_CULLING_NONE;
	c->depth.comparison = PVR_DEPTHCMP_ALWAYS;
	c->depth.write = PVR_DEPTHWRITE_DISABLE;
	c->blend.src = PVR_BLEND_SRCALPHA;
	c->blend.dst = PVR_BLEND_INVSRCALPHA;
	pvr_poly_compile(header, c);
}

// The pad, at each vertical blank: at a frame a second the game's own look at it misses a quick press
void Watch(uint32_t, void *) {
	static uint32_t before;
	static int since = 1000;             // blanks since the first press
	maple_device_t * device = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
	const cont_state_t * state = device ? (const cont_state_t *)maple_dev_status(device) : NULL;
	if (!state) return;
	uint32_t pressed = state->buttons & ~before;
	before = state->buttons;
	if (since < 1000) since++;
	if (pressed == CONT_DPAD_DOWN && since <= 20) s_shown = !s_shown, since = 1000;
	else if (pressed) since = pressed == CONT_DPAD_DOWN ? 0 : 1000;
}

void Reset() {
	memset(s_sum, 0, sizeof s_sum);
	s_total = s_most = s_chip = 0;
	s_frames = s_draws = s_triangles = s_vertices = s_shaded = s_sent = 0;
}

}  // namespace

void ProfilerFrame(unsigned draws, unsigned triangles, unsigned vertices, unsigned shaded, unsigned sent) {
	static uint64_t started;
	uint64_t now = timer_ns_gettime64();
	if (g_profiling != s_shown || !g_profiling) {   // from here on, if at all
		g_profiling = s_shown;
		s_owner = thd_get_current();
		s_last = started = now;
		s_depth = 0;
		s_ready = false;
		memset(s_frame, 0, sizeof s_frame);
		return Reset();
	}
	Charge(now);
	uint64_t took = now - started;
	started = now;
	s_total += took, s_most = std::max(s_most, took);
	s_draws += draws, s_vertices += vertices, s_triangles += triangles, s_shaded += shaded, s_sent += sent;
	pvr_stats_t chip;
	if (!pvr_get_stats(&chip)) s_chip += chip.rnd_last_time;
	s_history[s_at] = took / 1e6f, s_waited[s_at] = (s_frame[PROFILE_WAIT] + s_frame[PROFILE_BLANK]) / 1e6f;
	s_at = (s_at + 1) % HISTORY;
	for (int i = 0; i < SECTIONS; i++) s_sum[i] += s_frame[i];
	memset(s_frame, 0, sizeof s_frame);
	if (++s_frames < 30 && s_total < 500000000u) return;
	for (int i = 0; i < SECTIONS; i++) s_ms[i] = s_sum[i] / 1e6f / s_frames;
	LayOut(s_total / 1e6f / s_frames, s_most / 1e6f, s_chip / 1e6f / s_frames);
	s_ready = true;
	Reset();
}

void ProfilerDraw() {
	if (!g_profiling || !s_ready) return;
	PROFILE(PROFILE_PROFILER);
	pvr_prim(&s_boxHeader, sizeof s_boxHeader);
	for (int i = 0; i < s_boxCount; i++) Rectangle(s_boxes[i].x0, s_boxes[i].y0, s_boxes[i].x1, s_boxes[i].y1, 0, 0, 0, 0, PANEL);
	// the frames, the oldest first, what was waited for on top of the rest
	const float base = GRAPH_TOP + GRAPH_HIGH, scale = GRAPH_HIGH / s_scale;
	for (int i = 0; i < HISTORY; i++) {
		int at = (s_at + i) % HISTORY;
		float x = LEFT + 2 * i, high = std::min(s_history[at] * scale, (float)GRAPH_HIGH), waited = std::min(s_waited[at] * scale, high);
		if (high - waited >= 1) Rectangle(x, base - (high - waited), x + 2, base, 0, 0, 0, 0, Rate(s_history[at]));
		if (waited >= 1) Rectangle(x, base - high, x + 2, base - (high - waited), 0, 0, 0, 0, BLUE);
	}
	for (int i = 1; i < 3; i++) {
		float line = base - (int)(s_scale <= 100 ? 16.67f * i * scale : GRAPH_HIGH * i / 2.0f);
		Rectangle(LEFT, line, LEFT + 2 * HISTORY, line + 1, 0, 0, 0, 0, 0x90FFFFFF);
	}
	if (!s_font) return;
	pvr_prim(&s_fontHeader, sizeof s_fontHeader);
	for (int i = 0; i < s_textCount; i++) {
		float x = s_texts[i].x, y = s_texts[i].y;
		for (const char * s = s_texts[i].s; *s; s++) {
			if (*s < ' ' || *s > '~') continue;
			int c = *s - ' ';
			float wide = s_widths[c];
			if (c) Rectangle(x, y, x + wide, y + FONT_HIGH, s_charU[c], s_charV[c], s_charU[c] + wide / 128, s_charV[c] + FONT_HIGH / 128.0f, s_texts[i].colour);
			x += wide + 2;
		}
	}
}

void ProfilerStart() {
	pvr_poly_cxt_t c;
	const size_t skip = (perfFontDt[9] + 1) * 32;   // the file's header
	s_videoAll = pvr_mem_available();
	pvr_poly_cxt_col(&c, PVR_LIST_TR_POLY);
	Header(&s_boxHeader, &c);
	s_font = pvr_mem_malloc(sizeof perfFontDt - skip);   // 6 KB, now, as there may be none left later
	if (s_font) {
		uint32_t format;
		pvr_txr_load(perfFontDt + skip, s_font, sizeof perfFontDt - skip);
		memcpy(&format, perfFontDt + 16, 4);
		pvr_poly_cxt_txr(&c, PVR_LIST_TR_POLY, format & 0x7E000000, 128, 128, s_font, PVR_FILTER_NONE);
		c.txr.env = PVR_TXRENV_MODULATEALPHA;
		Header(&s_fontHeader, &c);
	}
	for (int i = 0, x = 1, y = 1; i < 95; i++) {
		if (x + s_widths[i] + 1 > 128) x = 1, y += FONT_HIGH + 1;
		s_charU[i] = x / 128.0f, s_charV[i] = y / 128.0f;
		x += s_widths[i] + 1;
	}
	const char * wanted = getenv("JSRF_PROF");
	s_shown = wanted && *wanted == '1';
	vblank_handler_add(Watch, NULL);
}
