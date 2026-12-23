// The page of the stage viewer. All of a stage is one mesh, in the game's places; a small texture has a colour for each
// triangle, by which they are coloured and left out.
import * as THREE from 'three';
import { FATES, GROUP_OUT, HEIGHT, NOT_LISTED, SEEN, SENT, WIDTH, measure, regionAt } from './measure.js';

const $ = id => document.getElementById(id);
const ROW = 2048;                      // triangles in a row of the texture of colours
const NEAR = 1, FAR = 20000;
const FIELD = 2 * Math.atan(0.5743) * 180 / Math.PI;   // the game's, top to bottom
const MISSION_STARTS = { 12: [3646.97, 204.47, 1555.12, -0.7499, -0.0802, -0.1325] };   // 1,10: a place, a direction

const FATE_COLOURS = ['#30343c', '#4a5060', '#7a5cc8', '#3f7fd0', '#e0b030', '#e04848', '#4fc070'];
const SEAMS = [['same texture, other coordinates', '#ff4d4d'], ['the same but for whole repeats', '#ff9ad5'],
	['only the shade or normal differs', '#ffd23e'], ['another texture', '#4db2ff'], ['nothing on the other side', '#8a919c']];
const STRIP_STEPS = [[2, '#e04848', '1-2 triangles'], [4, '#e08a30', '3-4'], [8, '#e0d030', '5-8'], [16, '#90c840', '9-16'], [1e9, '#30b070', '17 and more']];
const SIZE_STEPS = [[1, '#e04848', 'under 1 pixel'], [4, '#e08a30', '1-4'], [16, '#e0d030', '4-16'], [64, '#90c840', '16-64'], [1e9, '#30b070', '64 and more']];
const MODES = {
	texture: 'textures', strips: 'strips', length: 'length of strips', groups: 'groups of 128', parts: 'which texture',
	regions: 'regions', size: 'size in pixels', fate: 'what becomes of it',
};
const SHOWS = ['everything', 'what the game lists from here', 'groups in view', 'what is sent', 'what is seen'];

let stage, solid, blended, lines, colours, fates, sizes, stripLength, picked = -1, pickedTexture = -1, frozen = null;
const yawPitch = { yaw: 0, pitch: 0 }, keys = new Set();
let speed = 400, stale = true;          // stale: the colours and numbers are to be made again

const canvas = $('canvas');
const renderer = new THREE.WebGLRenderer({ canvas, antialias: true });
const scene = new THREE.Scene();
scene.background = new THREE.Color('#20242c');
const world = new THREE.Group();
world.scale.z = -1;                    // Direct3D's z goes into the picture
scene.add(world);
const camera = new THREE.PerspectiveCamera(FIELD, WIDTH / HEIGHT, NEAR, FAR);
const gameCamera = camera.clone();
const gameView = new THREE.CameraHelper(gameCamera);
gameView.visible = false;
scene.add(gameView);
const numbers = new THREE.WebGLRenderTarget(WIDTH, HEIGHT);
const pixels = new Uint8Array(WIDTH * HEIGHT * 4);


// ---- drawing ----

const shared = { colours: { value: null }, textured: { value: 1 }, wire: { value: 0 }, numbers: { value: 0 } };
const vertexShader = `
	uniform sampler2D colours;
	varying vec2 at;
	varying vec3 corner, place;
	flat varying vec4 colour;
	flat varying int number;
	void main() {
		number = gl_VertexID / 3;
		colour = texelFetch(colours, ivec2(number % ${ROW}, number / ${ROW}), 0);
		at = uv;
		corner = vec3(gl_VertexID % 3 == 0, gl_VertexID % 3 == 1, gl_VertexID % 3 == 2);
		place = position;
		gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0);
		if (colour.a == 0.0) gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
	}`;
const fragmentShader = `
	uniform sampler2D map;
	uniform float textured, wire, numbers, holes;
	varying vec2 at;
	varying vec3 corner, place;
	flat varying vec4 colour;
	flat varying int number;
	void main() {
		vec4 texel = texture2D(map, at);
		if (holes > 0.0 && texel.a < 0.5) discard;
		if (numbers > 0.0) {
			int n = number + 1;
			gl_FragColor = vec4(float(n & 255), float(n >> 8 & 255), float(n >> 16 & 255), 255.0) / 255.0;
			return;
		}
		vec3 normal = normalize(cross(dFdx(place), dFdy(place)));
		vec3 plain = colour.rgb * (0.65 + 0.35 * abs(dot(normal, vec3(0.3, 0.8, 0.52))));
		vec3 shown = mix(plain, texel.rgb, textured);
		if (colour.a < 0.75) shown = mix(shown, vec3(1.0, 0.9, 0.1), 0.6);   // the chosen
		vec3 edge = corner / fwidth(corner);
		float line = 1.0 - min(min(edge.x, min(edge.y, edge.z)), 1.0);
		gl_FragColor = vec4(mix(shown, vec3(0.0), line * wire * 0.8), 1.0);
	}`;

function materialOf(texture, name) {
	const map = texture.side ? new THREE.TextureLoader().load(`/texture/${name}/${texture.id}`, () => stale = true) : new THREE.DataTexture(new Uint8Array([128, 128, 128, 255]), 1, 1);
	map.needsUpdate = !texture.side;
	map.flipY = false;
	map.wrapS = map.wrapT = THREE.RepeatWrapping;
	map.anisotropy = 4;
	return new THREE.ShaderMaterial({ uniforms: { ...shared, map: { value: map }, holes: { value: texture.holes ? 1 : 0 } }, vertexShader, fragmentShader });
}

// The triangles of the opaque or of the blended objects, a run for each texture
function meshOf(geometry, materials, isBlended) {
	const mine = geometry.clone();
	mine.setAttribute('position', geometry.attributes.position);
	mine.setAttribute('uv', geometry.attributes.uv);
	const order = [];
	stage.textures.forEach((_, texture) => {
		const first = order.length;
		for (const part of stage.parts) {
			if (part.texture !== texture || (stage.objects[part.object].type === 3) !== isBlended) continue;
			for (let i = part.first * 3; i < (part.first + part.count) * 3; i++) order.push(i);
		}
		mine.addGroup(first, order.length - first, texture);
	});
	mine.setIndex(new THREE.BufferAttribute(new Uint32Array(order), 1));
	const mesh = new THREE.Mesh(mine, materials);
	mesh.frustumCulled = false;
	return mesh;
}

async function open(name) {
	$('status').textContent = `reading stage ${name}…`;
	const data = await (await fetch(`/stage/${name}`)).arrayBuffer();
	const length = new DataView(data).getUint32(0, true);
	stage = JSON.parse(new TextDecoder().decode(new Uint8Array(data, 4, length)));
	for (const [key, [kind, at, size]] of Object.entries(stage.arrays)) {
		stage.arrays[key] = new (kind === 'f' ? Float32Array : Uint32Array)(data, 4 + length + at, size);
	}
	world.clear();
	const count = stage.triangles, rows = Math.ceil(count / ROW);
	colours = new THREE.DataTexture(new Uint8Array(rows * ROW * 4), ROW, rows);
	shared.colours.value = colours;
	fates = new Uint8Array(count);
	sizes = new Float32Array(count);
	stripLength = new Uint16Array(stage.strips);
	for (const s of stage.arrays.strip) stripLength[s]++;

	const geometry = new THREE.BufferGeometry();
	geometry.setAttribute('position', new THREE.BufferAttribute(stage.arrays.positions, 3));
	geometry.setAttribute('uv', new THREE.BufferAttribute(stage.arrays.uvs, 2));
	const materials = stage.textures.map(t => materialOf(t, name));
	solid = meshOf(geometry, materials, false);
	blended = meshOf(geometry, materials, true);
	const edges = new THREE.BufferGeometry();
	edges.setAttribute('position', new THREE.BufferAttribute(stage.arrays.lines, 3));
	const tint = new Float32Array(stage.arrays.lines.length), colour = new THREE.Color();
	stage.arrays.lineKinds.forEach((kind, i) => {
		colour.set(SEAMS[kind][1]);
		colour.toArray(tint, i * 6);
		colour.toArray(tint, i * 6 + 3);
	});
	edges.setAttribute('color', new THREE.BufferAttribute(tint, 3));
	lines = new THREE.LineSegments(edges, new THREE.LineBasicMaterial({ vertexColors: true }));
	lines.frustumCulled = false;
	world.add(solid, blended, lines);

	picked = pickedTexture = -1;
	$('frozen').checked = false;
	frozen = null;
	$('status').textContent = '';
	fillWhole();
	fillTextures();
	fillRegions();
	start();
	options();
}


// ---- colours ----

// Far apart for numbers that are near each other
function mixed(n) {
	const hue = n * 0.61803 % 1, light = 0.45 + n * 0.37 % 1 * 0.25;
	return colourOf(new THREE.Color().setHSL(hue, 0.65, light));
}
const colourOf = colour => {
	const hex = new THREE.Color(colour).getHex(THREE.SRGBColorSpace);
	return [hex >> 16, hex >> 8 & 255, hex & 255];
};
const steps = list => list.map(([most, colour]) => [most, colourOf(colour)]);
const stripSteps = steps(STRIP_STEPS), sizeSteps = steps(SIZE_STEPS), fateColours = FATE_COLOURS.map(colourOf);
const palette = Array.from({ length: 1024 }, (_, i) => mixed(i));

function paint() {
	const mode = $('colour').value, least = [0, GROUP_OUT, GROUP_OUT + 1, SENT, SEEN][$('show').selectedIndex];
	const { part, block, strip } = stage.arrays, out = colours.image.data;
	const of = {
		texture: () => palette[0],
		strips: t => palette[strip[t] % 1024],
		length: t => stripSteps.find(s => stripLength[strip[t]] <= s[0])[1],
		groups: t => palette[block[t] % 1024],
		parts: t => palette[stage.parts[part[t]].texture % 1024],
		regions: t => palette[stage.objects[stage.parts[part[t]].object].region % 1024],
		size: t => sizeSteps.find(s => sizes[t] <= s[0])[1],
		fate: t => fateColours[fates[t]],
	}[mode];
	for (let t = 0; t < stage.triangles; t++) {
		const [r, g, b] = of(t);
		const chosen = picked >= 0 ? strip[t] === strip[picked] : pickedTexture >= 0 && stage.parts[part[t]].texture === pickedTexture;
		out[t * 4] = r;
		out[t * 4 + 1] = g;
		out[t * 4 + 2] = b;
		out[t * 4 + 3] = fates[t] < least ? 0 : chosen ? 128 : 255;
	}
	colours.needsUpdate = true;
}

function fillKey() {
	const mode = $('colour').value;
	let rows = { length: STRIP_STEPS.map(s => [s[1], s[2]]), size: SIZE_STEPS.map(s => [s[1], s[2]]),
		fate: FATES.map((f, i) => [FATE_COLOURS[i], f]), strips: [['#888', 'each strip its own colour']],
		groups: [['#888', 'each group its own colour: the console draws or skips a whole one']] }[mode] || [];
	if ($('seams').checked) rows = [...rows, ...SEAMS.map(s => [s[1], `edge: ${s[0]}`])];
	$('key').innerHTML = rows.map(([colour, text]) => `<div><i style="background:${colour}"></i>${text}</div>`).join('');
	$('key').hidden = !rows.length;
}


// ---- measuring ----

// Which triangles own a pixel: each is drawn in its number. Blended ones hide nothing.
function findSeen(eye) {
	shared.numbers.value = 1;
	for (let t = 0; t < stage.triangles; t++) colours.image.data[t * 4 + 3] = fates[t] === SENT ? 255 : 0;
	colours.needsUpdate = true;
	const [background, showLines, showGame] = [scene.background, lines.visible, gameView.visible];
	scene.background = null;
	lines.visible = gameView.visible = false;
	renderer.setRenderTarget(numbers);
	renderer.setClearColor(0, 0);
	const seen = new Set();
	for (const pass of [solid, blended]) {
		solid.visible = pass === solid;
		blended.visible = pass === blended;
		renderer.autoClear = pass === solid;
		renderer.render(scene, eye);
		renderer.readRenderTargetPixels(numbers, 0, 0, WIDTH, HEIGHT, pixels);
		for (let i = 0; i < pixels.length; i += 4) seen.add(pixels[i] | pixels[i + 1] << 8 | pixels[i + 2] << 16);
	}
	seen.delete(0);
	for (const n of seen) fates[n - 1] = SEEN;
	renderer.autoClear = solid.visible = blended.visible = true;
	renderer.setRenderTarget(null);
	scene.background = background;
	lines.visible = showLines;
	gameView.visible = showGame;
	shared.numbers.value = 0;
}

function look() {
	const eye = frozen || camera;
	eye.updateMatrixWorld();
	world.updateMatrixWorld();
	const m = new THREE.Matrix4().multiplyMatrices(eye.projectionMatrix, eye.matrixWorldInverse).multiply(world.matrixWorld);
	const region = regionAt(stage.regions, eye.position.x, eye.position.y, -eye.position.z);
	const listed = region >= 0 ? new Set(stage.regions[region].visible) : null;
	const totals = measure(stage, m.elements, listed, fates, sizes);
	findSeen(eye);
	paint();
	const count = new Array(FATES.length).fill(0);
	for (const f of fates) count[f]++;
	const all = stage.regions.filter(r => r.used).length;
	const used = listed ? stage.regions.filter((r, i) => r.used && listed.has(i)).length : all;
	const row = (name, value, colour) => `<tr><td>${colour ? `<i style="background:${colour}"></i>` : ''}${name}</td><td>${value.toLocaleString()}</td></tr>`;
	$('frame').innerHTML = `<tr><td>region</td><td>${region >= 0 ? region : 'none: all listed'}</td></tr>`
		+ row(`regions the game lists, of ${all}`, used)
		+ '<tr><th>triangles</th><th></th></tr>' + FATES.map((f, i) => row(f, count[i], FATE_COLOURS[i])).join('')
		+ '<tr><th>vertices</th><th></th></tr><tbody class="big">' + row('transformed by the SH4', totals.placed) + row('sent to the PVR', totals.sent) + '</tbody>'
		+ row('groups of 128 gone through', totals.groups);
}


// ---- tables ----

const percent = (a, b) => `${Math.round(100 * a / b)}%`;

function fillWhole() {
	const { blocks, lineKinds } = stage.arrays;
	let vertices = 0;
	for (let i = 2; i < blocks.length; i += 4) vertices += blocks[i];
	const line = (name, value) => `<tr><td>${name}</td><td>${value.toLocaleString()}</td></tr>`;
	$('whole').innerHTML = line('triangles', stage.triangles) + line('vertices', vertices) + line('vertices a triangle', (vertices / stage.triangles).toFixed(2))
		+ line('strips', stage.strips) + line('triangles a strip', (stage.triangles / stage.strips).toFixed(2))
		+ line('groups', blocks.length / 4) + line('objects', stage.objects.length) + line('draws (texture parts)', stage.parts.length)
		+ line('shadow volumes, left out: triangles', stage.shadows);
	const kinds = SEAMS.map(() => 0);
	for (const k of lineKinds) kinds[k]++;
	$('edges').innerHTML = SEAMS.map(([name, colour], i) => `<tr><td><i style="background:${colour}"></i>${name}</td><td>${kinds[i].toLocaleString()}</td><td>${percent(kinds[i], lineKinds.length)}</td></tr>`).join('');
	const names = { now: 'as it is', shade: 'shade seams gone', textures: '+ textures joined', places: 'all coordinates joined' };
	$('joined').innerHTML = '<tr><th></th><th>vertices</th><th>strips</th><th>tri / strip</th></tr>' + Object.entries(names).map(([key, name]) => {
		const j = stage.joined[key];
		return `<tr><td>${name}</td><td>${j.vertices.toLocaleString()}</td><td>${j.strips.toLocaleString()}</td><td>${(j.triangles / j.strips).toFixed(2)}</td></tr>`;
	}).join('');
}

let sortBy = 'triangles';
function fillTextures() {
	const rows = stage.textures.map((t, i) => ({ ...t, i, triangles: 0, tiled: 0, strips: 0, draws: 0 }));
	for (const p of stage.parts) {
		const row = rows[p.texture], strip = stage.arrays.strip;
		row.triangles += p.count;
		row.tiled += p.tiled;
		row.draws++;
		row.strips += strip[p.first + p.count - 1] - strip[p.first] + 1;
	}
	for (const r of rows) r.each = r.triangles / r.strips;
	rows.sort((a, b) => b[sortBy] - a[sortBy]);
	const heads = [['side', 'side'], ['triangles', 'tris'], ['each', 'tri/strip'], ['draws', 'draws'], ['tiled', 'tiled']];
	$('texturecount').textContent = `${rows.length}: click to find one`;
	$('textures').innerHTML = `<tr><th></th>${heads.map(([key, name]) => `<th data-sort="${key}">${name}</th>`).join('')}</tr>` + rows.map(r => `
		<tr data-texture="${r.i}" title="${r.id}" class="${r.i === pickedTexture ? 'sel' : ''}"><td>${r.side ? `<img loading="lazy" src="/texture/${stage.name}/${r.id}">` : 'none'}</td>
		<td>${r.side || ''}</td><td>${r.triangles.toLocaleString()}</td><td>${r.each.toFixed(1)}</td><td>${r.draws}</td><td>${percent(r.tiled, r.triangles)}</td></tr>`).join('');
}
$('textures').onclick = event => {
	const sort = event.target.dataset.sort, row = event.target.closest('[data-texture]');
	if (sort) sortBy = sort;
	if (row) {
		pickedTexture = pickedTexture === +row.dataset.texture ? -1 : +row.dataset.texture;
		picked = -1;
	}
	fillTextures();
	paint();
};

function showPicked() {
	if (picked < 0) return $('picked').textContent = 'click a surface';
	const { part, block, blocks, strip } = stage.arrays;
	const p = stage.parts[part[picked]], object = stage.objects[p.object], texture = stage.textures[p.texture], b = block[picked] * 4;
	const lines = [['texture', `${texture.id}, ${texture.side} x ${texture.side}`], ['strip', `${stripLength[strip[picked]]} triangles`],
		['size from here', `${sizes[picked].toFixed(1)} pixels`], ['group', `${blocks[b + 1]} triangles, ${blocks[b + 2]} vertices`],
		['this texture here', `${p.count} triangles`], ['model', object.model], ['region', object.region],
		['drawn', ['in place', 'sorted', 'with its matrix', 'blended'][object.type]]];
	$('picked').innerHTML = `${texture.side ? `<img src="/texture/${stage.name}/${texture.id}" width="128">` : ''}<table>${lines.map(([a, c]) => `<tr><td>${a}</td><td>${c}</td></tr>`).join('')}</table>`;
}

function fillRegions() {
	for (const o of stage.objects) stage.regions[o.region].used = true;
	$('region').innerHTML = '<option value="">…</option>' + stage.regions.map((r, i) => r.subs.length ? `<option value="${i}">${i}: lists ${r.visible.length}</option>` : '').join('');
}


// ---- the camera ----

// A place and a direction as the game has them
function go(x, y, z, dx, dy, dz) {
	camera.position.set(x, y, -z);
	yawPitch.yaw = Math.atan2(-dx, dz);
	yawPitch.pitch = Math.atan2(dy, Math.hypot(dx, dz));
	turn();
}
function turn() {
	yawPitch.pitch = Math.max(-1.55, Math.min(1.55, yawPitch.pitch));
	camera.rotation.set(yawPitch.pitch, yawPitch.yaw, 0, 'YXZ');
}
function goToRegion(i) {
	const volume = stage.regions[i].subs[0], middle = [0, 1, 2].map(axis => {
		const all = [0, 1, 2, 3, 4, 5].map(k => volume[k * 3 + axis]);
		return (Math.min(...all) + Math.max(...all)) / 2;
	});
	go(...middle, 1, -0.1, 0);
}
function start() {
	const home = MISSION_STARTS[+stage.name];
	$('home').hidden = !home;
	if (home) return go(...home);
	goToRegion(stage.regions.findIndex(r => r.subs.length));
}
function fly(seconds) {
	const along = (keys.has('KeyD') - keys.has('KeyA')), up = (keys.has('KeyE') - keys.has('KeyQ')), ahead = (keys.has('KeyW') - keys.has('KeyS'));
	const step = seconds * speed * (keys.has('ShiftLeft') || keys.has('ShiftRight') ? 5 : 1);
	camera.position.add(new THREE.Vector3(along, up, -ahead).multiplyScalar(step).applyQuaternion(camera.quaternion));
}

let dragged = 0;
canvas.onpointerdown = event => {
	canvas.setPointerCapture(event.pointerId);
	canvas.focus();
	dragged = 0;
};
canvas.onpointermove = event => {
	if (!event.buttons) return;
	dragged += Math.abs(event.movementX) + Math.abs(event.movementY);
	yawPitch.yaw -= event.movementX * 0.003;
	yawPitch.pitch -= event.movementY * 0.003;
	turn();
};
canvas.onpointerup = event => {
	if (dragged > 4 || !stage) return;
	const box = canvas.getBoundingClientRect(), x = (event.clientX - box.left) / box.width * 2 - 1, y = 1 - (event.clientY - box.top) / box.height * 2;
	picked = triangleAt(x, y);
	pickedTexture = -1;
	fillTextures();
	paint();
	showPicked();
};
canvas.onwheel = event => {
	event.preventDefault();
	speed = Math.max(20, Math.min(10000, speed * (event.deltaY < 0 ? 1.2 : 1 / 1.2)));
	$('status').textContent = `speed ${speed.toFixed(0)}`;
};
// What is shown at a place of the picture
function triangleAt(x, y) {
	shared.numbers.value = 1;
	const background = scene.background, showLines = lines.visible, showGame = gameView.visible;
	scene.background = null;
	lines.visible = gameView.visible = false;
	renderer.setRenderTarget(numbers);
	renderer.setClearColor(0, 0);
	renderer.render(scene, camera);
	const one = new Uint8Array(4);
	renderer.readRenderTargetPixels(numbers, Math.floor((x + 1) / 2 * WIDTH), Math.floor((y + 1) / 2 * HEIGHT), 1, 1, one);
	renderer.setRenderTarget(null);
	scene.background = background;
	lines.visible = showLines;
	gameView.visible = showGame;
	shared.numbers.value = 0;
	return (one[0] | one[1] << 8 | one[2] << 16) - 1;
}

window.onkeydown = event => {
	if (event.target.tagName === 'SELECT' || event.ctrlKey) return;
	const toggles = { KeyT: 'wire', KeyG: 'seams', KeyF: 'frozen' };
	if (toggles[event.code]) $(toggles[event.code]).click();
	else keys.add(event.code);
};
window.onkeyup = event => keys.delete(event.code);
window.onblur = () => keys.clear();


// ---- the page ----

function options() {
	stale = true;
	shared.textured.value = $('colour').value === 'texture' ? 1 : 0;
	shared.wire.value = $('wire').checked ? 1 : 0;
	if ($('frozen').checked && !frozen) {
		gameCamera.position.copy(camera.position);
		gameCamera.quaternion.copy(camera.quaternion);
		frozen = gameCamera;
	}
	if (!$('frozen').checked) frozen = null;
	gameView.visible = !!frozen;
	if (lines) lines.visible = $('seams').checked;
	fillKey();
}
for (const id of ['colour', 'show', 'wire', 'seams', 'frozen']) $(id).onchange = event => {
	options();
	event.target.blur();
};
$('stage').onchange = event => {
	location.hash = event.target.value;
	event.target.blur();
};
$('region').onchange = event => {
	if (event.target.value !== '') goToRegion(+event.target.value);
	event.target.blur();
};
$('home').onclick = start;
$('colour').innerHTML = Object.entries(MODES).map(([key, name]) => `<option value="${key}">${name}</option>`).join('');
$('show').innerHTML = SHOWS.map(name => `<option>${name}</option>`).join('');

function resize() {
	const space = canvas.parentElement, width = Math.floor(Math.min(space.clientWidth, space.clientHeight * WIDTH / HEIGHT));
	renderer.setPixelRatio(devicePixelRatio);
	renderer.setSize(width, Math.floor(width * HEIGHT / WIDTH));
}
window.onresize = resize;

let before = 0, measured = 0;
const measuredFrom = new THREE.Matrix4();
renderer.setAnimationLoop(now => {
	fly(Math.min(now - before, 100) / 1000);
	before = now;
	if (!stage || !solid) return;
	camera.updateMatrixWorld();
	const moved = !frozen && !measuredFrom.equals(camera.matrixWorld);
	if ((stale || moved) && now - measured > 200) {
		stale = false;
		measuredFrom.copy(camera.matrixWorld);
		look();
		measured = performance.now();
	}
	gameCamera.updateMatrixWorld();
	gameView.update();
	renderer.render(scene, camera);
});

async function fromAddress() {
	const [name, colour] = location.hash.slice(1).split('/');
	$('stage').value = name || '12';
	if (MODES[colour]) $('colour').value = colour;
	try {
		await open($('stage').value);
	} catch (error) {
		$('status').textContent = `stage ${$('stage').value} cannot be shown: ${error.message}`;
		throw error;
	}
}
window.onhashchange = fromAddress;
const names = await (await fetch('/stages')).json();
$('stage').innerHTML = names.map(n => `<option>${n}</option>`).join('');
resize();
await fromAddress();
window.viewer = { camera, look, go, get stage() { return stage; } };   // for tests
