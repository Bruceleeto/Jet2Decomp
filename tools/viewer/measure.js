// What becomes of each triangle from one camera, as the Dreamcast's scenery goes through them (platform/pvr/scenery.cpp).
export const FATES = ['not listed for this region', 'group out of view', 'off screen', 'faces away', 'too small for a pixel',
	'sent, but hidden', 'seen'];
export const [NOT_LISTED, GROUP_OUT, OFF_SCREEN, AWAY, TINY, SENT, SEEN] = FATES.keys();
export const WIDTH = 640, HEIGHT = 480;

const BRIDGE = 2;   // hidden triangles that a strip goes on through

// Whether a point is inside six planes: six points, then their normals (someVecsDirectionCheck)
function inside(volume, x, y, z) {
	for (let i = 0; i < 18; i += 3) {
		const dot = (volume[i] - x) * volume[i + 18] + (volume[i + 1] - y) * volume[i + 19] + (volume[i + 2] - z) * volume[i + 20];
		if (dot < 0) return false;
	}
	return true;
}

// The region a place is in, or -1 (CStageRegions::FindRegion)
export function regionAt(regions, x, y, z) {
	return regions.findIndex(r => inside(r.bounds, x, y, z) && r.subs.some(s => inside(s, x, y, z)));
}

// Whether a box is outside one of the picture's edges. m: from the world to the picture, by columns
function boxOutside(m, boxes, at) {
	for (let plane = 0; plane < 5; plane++) {
		const row = plane >> 1, sign = plane & 1 ? -1 : 1;
		let most = m[15] + sign * m[12 + row];
		for (let axis = 0; axis < 3; axis++) {
			const a = m[axis * 4 + 3] + sign * m[axis * 4 + row];
			most += a * (a > 0 ? boxes[at + 3 + axis] : boxes[at + axis]);
		}
		if (most < 0) return true;
	}
	return false;
}

function betweenPixels(a, b, c) {
	const low = Math.min(a, b, c), high = Math.max(a, b, c);
	return high - low < 1 && Math.ceil(low - 0.51) > Math.floor(high - 0.49);
}

const X = new Float64Array(3), Y = new Float64Array(3), W = new Float64Array(3);

function fateOf(m, positions, triangle, sizes) {
	let left = 0, right = 0, up = 0, down = 0, behind = 0;
	for (let k = 0; k < 3; k++) {
		const at = triangle * 9 + k * 3;
		const x = positions[at], y = positions[at + 1], z = positions[at + 2];
		const w = m[3] * x + m[7] * y + m[11] * z + m[15];
		const px = m[0] * x + m[4] * y + m[8] * z + m[12];
		const py = m[1] * x + m[5] * y + m[9] * z + m[13];
		if (px < -w) left++;
		if (px > w) right++;
		if (py < -w) down++;
		if (py > w) up++;
		if (w < 0.1) behind++;
		X[k] = (px / w + 1) * WIDTH / 2;
		Y[k] = (1 - py / w) * HEIGHT / 2;
		W[k] = w;
	}
	sizes[triangle] = 0;
	if (left === 3 || right === 3 || up === 3 || down === 3 || behind === 3) return OFF_SCREEN;
	if (behind) {
		sizes[triangle] = 1e6;       // it is cut at the camera
		return SENT;
	}
	const area = ((X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0])) / 2;
	sizes[triangle] = Math.abs(area);
	if (area < 0) return AWAY;
	if (betweenPixels(X[0], X[1], X[2]) || betweenPixels(Y[0], Y[1], Y[2])) return TINY;
	return SENT;
}

// The vertices that a run of one strip's triangles takes to send
function sentVertices(fates, strips, first, count) {
	let sent = 0, strip = -1, start = 0, last = -1;
	for (let t = first; t < first + count; t++) {
		if (strips[t] !== strip) {
			strip = strips[t];
			start = t;
			last = -1;
		}
		if (fates[t] !== SENT) continue;
		if (last >= 0 && t - last - 1 <= BRIDGE) sent += t - last;
		else sent += 3 + (t - start) % 2;
		last = t;
	}
	return sent;
}

// Fills fates and sizes (in pixels) for each triangle; `listed`: the regions the game draws from here, NULL for all
export function measure(stage, m, listed, fates, sizes) {
	const { blocks, boxes, positions, strip } = stage.arrays;
	const totals = { drawn: new Uint8Array(stage.objects.length), placed: 0, sent: 0, groups: 0 };
	for (let b = 0; b < blocks.length / 4; b++) {
		const first = blocks[b * 4], count = blocks[b * 4 + 1], vertices = blocks[b * 4 + 2], part = stage.parts[blocks[b * 4 + 3]];
		const region = stage.objects[part.object].region;
		let whole = -1;
		if (listed && !listed.has(region)) whole = NOT_LISTED;
		else if (boxOutside(m, boxes, b * 6)) whole = GROUP_OUT;
		if (whole >= 0) {
			fates.fill(whole, first, first + count);
			sizes.fill(0, first, first + count);
			continue;
		}
		for (let t = first; t < first + count; t++) fates[t] = fateOf(m, positions, t, sizes);
		totals.groups++;
		totals.placed += vertices;
		totals.sent += sentVertices(fates, strip, first, count);
	}
	return totals;
}
