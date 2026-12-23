// Characters, and all else that moves with bones, as DMS-Engine draws them: one matrix takes a vertex from the mesh to the
// picture, loaded when the bone changes. A vertex between two bones goes with the one that has the larger share of it.
// Which vertex programs come to this is found in draw/vertex.cpp; what it finds is Skin, in draw/vertex.h.
#include <algorithm>
#include <sh4zam/shz_xmtrx.h>
#include "../draw/draw.h"

namespace {

inline float Constant(uint16_t c) { return c == NO_CONSTANT ? 0 : g_vertexState.constants[c >> 2][c & 3]; }

// A draw's vertices, and the bone of each
class Reader {
	const uint8_t * data;
	const WORD * which;
	UINT stride, first, one, other, share;
	int bones, step;
	bool still, two;
public:
	UINT normal;                     // where it is in a vertex
	Reader(const Skin & skin, const Vertices & v) {
		const auto * slot = skin.layout->slot;
		data = v.streams[0].data, stride = v.streams[0].stride, which = v.which, first = v.first;
		still = skin.still, two = skin.weight != 0, bones = skin.bones;
		one = slot[skin.indices].offset + skin.index[0], other = slot[skin.indices].offset + skin.index[1];
		share = slot[skin.weight].offset, normal = slot[skin.normal].offset;
		step = still ? 0 : (int)(Constant(skin.indexScale) / 255 + 0.5f);
	}
	const uint8_t * At(UINT slot) const { return data + (which ? which[slot] : first + slot) * stride; }
	// the first of its matrix's constants
	int Bone(const uint8_t * vertex) const {
		if (still) return bones;
		UINT at = two && *(const float *)(vertex + share) < 0.5f ? other : one;
		return std::min(bones + vertex[at] * step, 188);
	}
};

}  // namespace

bool PlaceSkin(const Skin & skin, const Vertices & v, UINT count, float (*places)[4]) {
	const VertexState & s = g_vertexState;
	if (!v.streams[0].stride) return false;      // a packed mesh
	const Reader from(skin, v);
	// from the bones' space to the target's clip space, by way of the viewport's
	const D3DVIEWPORT8 & view = s.viewport;
	const float (*c)[4] = s.constants + skin.camera;
	const float wide = view.Width / s.targetWidth, high = view.Height / s.targetHeight;
	const float right = (2 * view.X + view.Width) / s.targetWidth - 1, up = 1 - (2 * view.Y + view.Height) / s.targetHeight;
	const float back = Constant(skin.back), grow = Constant(skin.grow);
	const bool grows = skin.grow != NO_CONSTANT;
	shz_mat4x4_t camera;
	for (int i = 0; i < 4; i++) {
		float w = c[3][i] + (i == 3 ? back : 0);
		camera.elem2D[i][0] = c[0][i] * wide + w * right;
		camera.elem2D[i][1] = c[1][i] * high + w * up;
		camera.elem2D[i][2] = 2 * (c[2][i] * (view.MaxZ - view.MinZ) + w * view.MinZ) - w;
		camera.elem2D[i][3] = w;
	}
	int last = -1;
	for (UINT i = 0; i < count; i++) {
		const uint8_t * vertex = from.At(i);
		const float * at = (const float *)vertex;
		int bone = from.Bone(vertex);
		if (bone != last) {
			shz_xmtrx_load_4x4(&camera);
			shz_xmtrx_apply_transpose_unaligned_4x4(s.constants[bone]);
			last = bone;
		}
		float x = at[0], y = at[1], z = at[2];
		if (grows) {
			const float * normal = (const float *)(vertex + from.normal);
			x += normal[0] * grow, y += normal[1] * grow, z += normal[2] * grow;
		}
		shz_vec4_t to = shz_xmtrx_transform_vec4(shz_vec4_init(x, y, z, 1));
		float * place = places[i];
		place[0] = to.x, place[1] = to.y, place[2] = to.z, place[3] = to.w;
	}
	return true;
}

// The light, and what coordinates are made of the normal by, are turned to the bone instead of each normal from it
bool ShadeSkin(const Skin & skin, const Vertices & v, const UINT * slots, UINT count, Shaded * shaded) {
	const VertexState & s = g_vertexState;
	if (!v.streams[0].stride) return false;
	const Reader from(skin, v);
	struct Made {                        // a coordinate: a float of the vertex, or three by these; then plus
		int stage, k;
		const Skin::Term * term;
		UINT offset;
		float by, plus, along[3];
	} made[8];
	int coordinates = 0;
	bool normals = skin.light != 0;
	for (int t = 0; t < 4; t++) {
		if (!(v.stages >> t & 1)) continue;
		for (int k = 0; k < 2; k++) {
			const Skin::Term & term = skin.uv[t][k];
			Made & m = made[coordinates++];
			m.stage = t, m.k = k, m.term = &term, m.offset = 0;
			m.by = term.by == NO_CONSTANT ? 1 : Constant(term.by), m.plus = Constant(term.plus);
			if (term.negative) m.by = -m.by;
			if (term.kind == Skin::INPUT) m.offset = skin.layout->slot[term.from].offset + 4 * term.component;
			else if (term.kind != Skin::NOTHING) normals = true;
		}
	}
	const bool fogged = skin.fogged && g_renderStates[D3DRS_FOGENABLE];
	const float grow = Constant(skin.grow), half = Constant(skin.half);
	const float none[4] = { 0, 0, 0, 1 }, * colour = skin.colour ? s.constants[skin.colour] : none;
	float flat[4], light[3] = {}, row[4] = {};
	auto within = [](float x) { return x > 0 ? x < 1 ? x : 1 : 0; };
	for (int k = 0; k < 4; k++) flat[k] = within(colour[k]);
	int last = -1;
	for (UINT i = 0; i < count; i++) {
		const UINT slot = slots ? slots[i] : i;
		const uint8_t * vertex = from.At(slot);
		int bone = from.Bone(vertex);
		if (bone != last) {
			const float (*b)[4] = s.constants + bone;
			auto turn = [&](const float * l, float by, float * to) { for (int k = 0; k < 3; k++) to[k] = (b[0][k] * l[0] + b[1][k] * l[1] + b[2][k] * l[2]) * by; };
			if (skin.light) turn(s.constants[skin.light], -half, light);
			for (int n = 0; n < coordinates; n++) {
				Made & m = made[n];
				if (m.term->kind == Skin::LIGHT) turn(s.constants[m.term->from], m.by, m.along);
				if (m.term->kind == Skin::NORMAL) for (int k = 0; k < 3; k++) m.along[k] = b[m.term->component][k] * m.by;
			}
			for (int k = 0; k < 4; k++) row[k] = b[2][k];
			last = bone;
		}
		float x = 0, y = 0, z = 0;
		if (normals || (fogged && grow)) {
			const float * normal = (const float *)(vertex + from.normal);
			x = normal[0], y = normal[1], z = normal[2];
		}
		Shaded & to = shaded[slot];
		if (skin.light) {
			float lit = half + x * light[0] + y * light[1] + z * light[2];
			for (int k = 0; k < 3; k++) to.diffuse[k] = within(colour[k] * lit);
		} else {
			for (int k = 0; k < 3; k++) to.diffuse[k] = flat[k];
		}
		to.diffuse[3] = flat[3];
		to.specular[0] = to.specular[1] = to.specular[2] = 0, to.specular[3] = 1;
		to.fog = 1;
		if (fogged) {
			const float * at = (const float *)vertex;
			to.fog = (at[0] + x * grow) * row[0] + (at[1] + y * grow) * row[1] + (at[2] + z * grow) * row[2] + row[3];
		}
		for (int n = 0; n < coordinates; n++) {
			const Made & m = made[n];
			float * uv = to.uv[m.stage], value = m.plus;
			if (m.term->kind == Skin::INPUT) value += *(const float *)(vertex + m.offset);
			else if (m.term->kind != Skin::NOTHING) value += x * m.along[0] + y * m.along[1] + z * m.along[2];
			uv[m.k] = value;
			uv[2] = 0, uv[3] = 1;
		}
	}
	return true;
}
