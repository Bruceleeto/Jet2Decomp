// Which triangles of a stage can be seen from which places, worked out on the graphics card. tools/sight.py runs it.
//
// In: how many triangles, how many places; nine floats a triangle; a byte a triangle, whether it hides what is behind it;
// three floats a place. Out: for each place a float, the share of its view that is the back of something (inside a wall it is
// large), then a bit a triangle, in words.
#define GL_GLEXT_PROTOTYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

static const int SIDE = 1024;            // of each of the six pictures: finer than the game's 640x480
static const float NEAR = 2, FAR = 30000;

static void Fail(const char * what) {
	fprintf(stderr, "visible: %s\n", what);
	exit(1);
}

static const char * VERTEX = R"(#version 430
layout(location = 0) in vec3 position;
uniform mat4 view;
void main() { gl_Position = view * vec4(position, 1); })";

static const char * NOTHING = R"(#version 430
void main() {})";

// Counts the pixels, and those of them that are a back
static const char * COUNT = R"(#version 430
layout(early_fragment_tests) in;
layout(std430, binding = 1) buffer Counts { uint all, backs; };
void main() {
	atomicAdd(all, 1u);
	if (!gl_FrontFacing) atomicAdd(backs, 1u);
})";

static const char * MARK = R"(#version 430
layout(early_fragment_tests) in;
layout(std430, binding = 0) buffer Seen { uint seen[]; };
void main() {
	uint bit = 1u << (gl_PrimitiveID & 31);
	if ((seen[gl_PrimitiveID >> 5] & bit) == 0u) atomicOr(seen[gl_PrimitiveID >> 5], bit);
})";

static GLuint Program(const char * fragment) {
	GLuint program = glCreateProgram();
	const char * sources[] = { VERTEX, fragment };
	const GLenum kinds[] = { GL_VERTEX_SHADER, GL_FRAGMENT_SHADER };
	for (int i = 0; i < 2; i++) {
		GLuint shader = glCreateShader(kinds[i]);
		glShaderSource(shader, 1, &sources[i], NULL);
		glCompileShader(shader);
		glAttachShader(program, shader);
	}
	glLinkProgram(program);
	GLint linked;
	glGetProgramiv(program, GL_LINK_STATUS, &linked);
	if (!linked) Fail("a shader does not build");
	return program;
}

// A context without a window on this display, or false
static bool OpenOn(EGLDisplay display) {
	if (!eglInitialize(display, NULL, NULL)) return false;
	eglBindAPI(EGL_OPENGL_API);
	const EGLint wanted[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_NONE };
	const EGLint version[] = { EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 5, EGL_NONE };
	EGLConfig config;
	EGLint count = 0;
	eglChooseConfig(display, wanted, &config, 1, &count);
	EGLContext context = count ? eglCreateContext(display, config, EGL_NO_CONTEXT, version) : EGL_NO_CONTEXT;
	return context != EGL_NO_CONTEXT && eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, context);
}

// The first of the graphics cards that will do; the processor in place of one comes last among them
static void Open() {
	auto devices = (PFNEGLQUERYDEVICESEXTPROC)eglGetProcAddress("eglQueryDevicesEXT");
	auto open = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
	EGLDeviceEXT cards[8];
	EGLint count = 0;
	bool opened = false;
	if (devices && open) devices(8, cards, &count);
	for (int i = 0; i < count && !opened; i++) opened = OpenOn(open(EGL_PLATFORM_DEVICE_EXT, cards[i], NULL));
	if (!opened && !OpenOn(eglGetDisplay(EGL_DEFAULT_DISPLAY))) Fail("no OpenGL 4.5");
	fprintf(stderr, "visible: %s\n", (const char *)glGetString(GL_RENDERER));
}

// From the world to one of the six pictures around a place, by columns. Right, up and ahead are as Direct3D has them
static void Look(const float * eye, int side, float * m) {
	static const float AXES[6][3][3] = {
		{ { 0, 0, -1 }, { 0, 1, 0 }, { 1, 0, 0 } }, { { 0, 0, 1 }, { 0, 1, 0 }, { -1, 0, 0 } },
		{ { 1, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 } }, { { 1, 0, 0 }, { 0, 0, 1 }, { 0, -1, 0 } },
		{ { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, { { -1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 } },
	};
	const float (* a)[3] = AXES[side];
	const float scale = (FAR + NEAR) / (FAR - NEAR), offset = -2 * FAR * NEAR / (FAR - NEAR);
	float at[3];
	for (int i = 0; i < 3; i++) at[i] = -(a[i][0] * eye[0] + a[i][1] * eye[1] + a[i][2] * eye[2]);
	for (int column = 0; column < 3; column++) {
		m[column * 4 + 0] = a[0][column];
		m[column * 4 + 1] = a[1][column];
		m[column * 4 + 2] = a[2][column] * scale;
		m[column * 4 + 3] = a[2][column];
	}
	m[12] = at[0];
	m[13] = at[1];
	m[14] = at[2] * scale + offset;
	m[15] = at[2];
}

template <class T> static std::vector<T> Read(size_t count) {
	std::vector<T> data(count);
	if (fread(data.data(), sizeof(T), count, stdin) != count) Fail("the input ends early");
	return data;
}

int main() {
	std::vector<uint32_t> head = Read<uint32_t>(2);
	const uint32_t triangles = head[0], places = head[1];
	std::vector<float> positions = Read<float>(triangles * 9);
	std::vector<uint8_t> hides = Read<uint8_t>(triangles);
	std::vector<float> eyes = Read<float>(places * 3);
	Open();

	std::vector<uint32_t> solid;
	for (uint32_t t = 0; t < triangles; t++) {
		if (hides[t]) for (uint32_t k = 0; k < 3; k++) solid.push_back(t * 3 + k);
	}
	GLuint array, buffers[4], picture, frame;
	glGenVertexArrays(1, &array);
	glBindVertexArray(array);
	glGenBuffers(4, buffers);
	glBindBuffer(GL_ARRAY_BUFFER, buffers[0]);
	glBufferData(GL_ARRAY_BUFFER, positions.size() * 4, positions.data(), GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, NULL);
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, solid.size() * 4, solid.data(), GL_STATIC_DRAW);
	std::vector<uint32_t> seen((triangles + 31) / 32), counts(2);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffers[2]);
	glBufferData(GL_SHADER_STORAGE_BUFFER, seen.size() * 4, NULL, GL_DYNAMIC_READ);
	glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, buffers[3]);
	glBufferData(GL_SHADER_STORAGE_BUFFER, 8, NULL, GL_DYNAMIC_READ);

	glGenRenderbuffers(1, &picture);
	glBindRenderbuffer(GL_RENDERBUFFER, picture);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT32F, SIDE, SIDE);
	glGenFramebuffers(1, &frame);
	glBindFramebuffer(GL_FRAMEBUFFER, frame);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, picture);
	glDrawBuffer(GL_NONE);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) Fail("no picture to draw in");
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glFrontFace(GL_CW);                    // Direct3D's front
	glCullFace(GL_BACK);

	const GLuint depth = Program(NOTHING), count = Program(COUNT), mark = Program(MARK);
	const uint32_t zero = 0;
	for (uint32_t p = 0; p < places; p++) {
		glClearNamedBufferData(buffers[2], GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
		glClearNamedBufferData(buffers[3], GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
		for (int side = 0; side < 6; side++) {
			float view[16];
			Look(&eyes[p * 3], side, view);
			for (GLuint program : { depth, count, mark }) glProgramUniformMatrix4fv(program, glGetUniformLocation(program, "view"), 1, GL_FALSE, view);
			// a small one with both sides of everything, to tell whether the place is inside something
			glViewport(0, 0, 64, 64);
			glDisable(GL_CULL_FACE);
			glDepthMask(GL_TRUE);
			glClear(GL_DEPTH_BUFFER_BIT);
			glUseProgram(depth);
			glDrawElements(GL_TRIANGLES, solid.size(), GL_UNSIGNED_INT, NULL);
			glDepthMask(GL_FALSE);
			glUseProgram(count);
			glDrawElements(GL_TRIANGLES, solid.size(), GL_UNSIGNED_INT, NULL);
			// what hides, then all that is not behind it
			glViewport(0, 0, SIDE, SIDE);
			glEnable(GL_CULL_FACE);
			glDepthMask(GL_TRUE);
			glClear(GL_DEPTH_BUFFER_BIT);
			glUseProgram(depth);
			glDrawElements(GL_TRIANGLES, solid.size(), GL_UNSIGNED_INT, NULL);
			glDepthMask(GL_FALSE);
			glUseProgram(mark);
			glDrawArrays(GL_TRIANGLES, 0, triangles * 3);
		}
		glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
		glGetNamedBufferSubData(buffers[2], 0, seen.size() * 4, seen.data());
		glGetNamedBufferSubData(buffers[3], 0, 8, counts.data());
		float backs = counts[0] ? (float)counts[1] / counts[0] : 1;
		fwrite(&backs, 4, 1, stdout);
		fwrite(seen.data(), 4, seen.size(), stdout);
	}
	if (glGetError()) Fail("OpenGL found an error");
	return 0;
}
