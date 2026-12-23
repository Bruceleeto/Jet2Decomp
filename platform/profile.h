/* Where a frame's time goes, for the Dreamcast's on-screen profiler (platform/dreamcast/profiler.cpp): PROFILE(PROFILE_FIXED)
counts the rest of its block under that. They nest, and each counts only its own time. Nothing in the other builds. */
#ifndef PROFILE_H
#define PROFILE_H
enum ProfileSection {
	PROFILE_UNPACK,     // packed meshes: what is in view, and their vertices
	PROFILE_FIXED,      // vertices by the fixed pipeline
	PROFILE_PROGRAMS,   // and by vertex programs
	PROFILE_DRAWS,      // a draw's passes, but the below
	PROFILE_POINTS,     // places in the picture, then each pass's colours, fog and coordinates
	PROFILE_STRIPS,     // its triangles: culled, cut, and made into strips
	PROFILE_SCENERY,    // scenery, all of it (platform/pvr/scenery.inc)
	PROFILE_TEXTURES,   // made and put in video memory
	PROFILE_SUBMIT,     // the lists to the chip
	PROFILE_WAIT,       // for the chip to finish the last frame
	PROFILE_BLANK,      // for the television
	PROFILE_PROFILER,
	PROFILE_SECTIONS
};
#ifdef __DREAMCAST__
extern bool g_profiling;                 // changes between frames only
void ProfilePush(ProfileSection section);
void ProfilePop();
struct ProfileScope {
	const bool on;
	explicit ProfileScope(ProfileSection section) : on(g_profiling) { if (on) ProfilePush(section); }
	~ProfileScope() { if (on) ProfilePop(); }
};
#define PROFILE_NAME2(a, b) a##b
#define PROFILE_NAME(a, b) PROFILE_NAME2(a, b)
#define PROFILE(section) ProfileScope PROFILE_NAME(profile, __LINE__)(section)
void ProfilerStart();                    // once the chip is started, before the textures
void ProfilerDraw();                     // the last in the open translucent list
void ProfilerFrame(unsigned draws, unsigned triangles, unsigned vertices, unsigned shaded, unsigned sent);   // since the last one
enum { PROFILER_BYTES = 192 * 1024 };    // of vertices, at most, while it is shown
#else
#define PROFILE(section) ((void)0)
#endif
#endif
