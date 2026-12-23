// Puts triangles in the order of strips, for tools/convert.py.
//
// In, any number of times: the counts of vertices and of triangles, the number of the first triangle, a position (3 floats) for each vertex, and three
// indices (32 bits) for each triangle. Out, for each: the same triangles, three indices each. A triangle that goes on from
// the one before it in a strip has its corners written as Direct3D reads a strip, so the strips can be found again.
//
// Triangles that are near each other are kept together in groups that end at multiples of GROUP, as the console leaves out a
// group at a time.
#include <stdint.h>
#include <stdio.h>
#include <algorithm>
#include <array>
#include <map>
#include <vector>
#include "tri_stripper.h"

namespace {

const size_t GROUP = 128;   // BLOCK_TRIANGLES in platform/draw/pack.cpp

struct Position { float at[3]; };
typedef std::array<uint32_t, 3> Triangle;
typedef std::vector<size_t> Strip;

struct Mesh {
	std::vector<Position> positions;
	std::vector<Triangle> triangles;
	uint32_t first;
};

// Three times the triangle's middle
float Middle(const Mesh & mesh, const Triangle & t, int axis) {
	return mesh.positions[t[0]].at[axis] + mesh.positions[t[1]].at[axis] + mesh.positions[t[2]].at[axis];
}

// The strips joined where one begins with the edge that another ends with
std::vector<Strip> Join(const std::vector<Strip> & strips) {
	std::multimap<std::pair<size_t, size_t>, size_t> beginningWith;
	for (size_t i = 0; i < strips.size(); i++) {
		beginningWith.insert({ { strips[i][0], strips[i][1] }, i });
	}
	std::vector<bool> used(strips.size());
	std::vector<Strip> joined;
	for (size_t i = 0; i < strips.size(); i++) {
		if (used[i]) continue;
		used[i] = true;
		Strip strip = strips[i];
		// after an odd number of triangles the next one would face the other way
		bool found = true;
		while (found && strip.size() % 2 == 0) {
			found = false;
			auto range = beginningWith.equal_range({ strip[strip.size() - 2], strip[strip.size() - 1] });
			for (auto next = range.first; next != range.second; ++next) {
				if (used[next->second]) continue;
				used[next->second] = true;
				strip.insert(strip.end(), strips[next->second].begin() + 2, strips[next->second].end());
				found = true;
				break;
			}
		}
		joined.push_back(strip);
	}
	return joined;
}

std::vector<Strip> MakeStrips(const Triangle * triangles, size_t count) {
	triangle_stripper::indices indices;
	for (size_t i = 0; i < count; i++) {
		indices.insert(indices.end(), triangles[i].begin(), triangles[i].end());
	}
	triangle_stripper::tri_stripper stripper(indices);
	stripper.SetMinStripSize(0);
	stripper.SetCacheSize(0);
	stripper.SetBackwardSearch(true);
	triangle_stripper::primitive_vector made;
	stripper.Strip(&made);

	std::vector<Strip> strips;
	for (const auto & group : made) {
		if (group.Type == triangle_stripper::TRIANGLE_STRIP) {
			strips.push_back(group.Indices);
			continue;
		}
		for (size_t i = 0; i + 2 < group.Indices.size(); i += 3) {
			strips.push_back(Strip(group.Indices.begin() + i, group.Indices.begin() + i + 3));
		}
	}
	return Join(strips);
}

// A triangle whatever corner it begins with
Triangle Turned(Triangle t) {
	std::rotate(t.begin(), std::min_element(t.begin(), t.end()), t.end());
	return t;
}

void StripGroup(Triangle * triangles, size_t count) {
	std::vector<Triangle> out;
	for (const Strip & strip : MakeStrips(triangles, count)) {
		for (size_t i = 0; i + 2 < strip.size(); i++) {
			Triangle t = { (uint32_t)strip[i], (uint32_t)strip[i + 1], (uint32_t)strip[i + 2] };
			if (i % 2) std::swap(t[0], t[1]);
			out.push_back(t);
		}
	}
	// they must be the ones that went in; if not, those stay
	std::vector<Triangle> before, after;
	for (size_t i = 0; i < count; i++) before.push_back(Turned(triangles[i]));
	for (const Triangle & t : out) after.push_back(Turned(t));
	std::sort(before.begin(), before.end());
	std::sort(after.begin(), after.end());
	if (before == after) std::copy(out.begin(), out.end(), triangles);
	else fprintf(stderr, "strips: %zu triangles left as they were\n", count);
}

// Halves the triangles along their longest side until they are one group. The first group has room for `room`
void StripNear(const Mesh & mesh, Triangle * triangles, size_t count, size_t room) {
	if (count <= room) return StripGroup(triangles, count);
	int longest = 0;
	float most = -1;
	for (int axis = 0; axis < 3; axis++) {
		float low = Middle(mesh, triangles[0], axis), high = low;
		for (size_t i = 1; i < count; i++) {
			float middle = Middle(mesh, triangles[i], axis);
			low = std::min(low, middle);
			high = std::max(high, middle);
		}
		if (high - low > most) {
			most = high - low;
			longest = axis;
		}
	}
	size_t groups = 1 + (count - room + GROUP - 1) / GROUP;
	size_t half = room + (groups / 2 - 1) * GROUP;
	std::nth_element(triangles, triangles + half, triangles + count, [&](const Triangle & a, const Triangle & b) {
		return Middle(mesh, a, longest) < Middle(mesh, b, longest);
	});
	StripNear(mesh, triangles, half, room);
	StripNear(mesh, triangles + half, count - half, GROUP);
}

bool ReadMesh(Mesh * mesh) {
	uint32_t counts[3];
	if (fread(counts, 4, 3, stdin) != 3) return false;
	mesh->first = counts[2];
	mesh->positions.resize(counts[0]);
	mesh->triangles.resize(counts[1]);
	return fread(mesh->positions.data(), sizeof(Position), counts[0], stdin) == counts[0]
		&& fread(mesh->triangles.data(), sizeof(Triangle), counts[1], stdin) == counts[1];
}

}  // namespace

int main() {
	Mesh mesh;
	while (ReadMesh(&mesh)) {
		// triangles without area go last, as the stripper does not know them
		auto flat = std::stable_partition(mesh.triangles.begin(), mesh.triangles.end(), [](const Triangle & t) {
			return t[0] != t[1] && t[1] != t[2] && t[0] != t[2];
		});
		size_t count = flat - mesh.triangles.begin();
		if (count) StripNear(mesh, mesh.triangles.data(), count, GROUP - mesh.first % GROUP);
		fwrite(mesh.triangles.data(), sizeof(Triangle), mesh.triangles.size(), stdout);
	}
	return 0;
}
