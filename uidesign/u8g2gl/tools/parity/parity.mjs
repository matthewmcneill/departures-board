#!/usr/bin/env node
/*
 * Departures Board (c) 2025-2026 Gadec Software
 * Refactored for v3.0 by Matt McNeill 2026 CB Labs
 *
 * https://github.com/gadec-uk/departures-board
 *
 * This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
 * To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
 *
 * Module: uidesign/u8g2gl/tools/parity/parity.mjs
 * Description: The DB-1 pixel-parity harness. For one screen, one sample set and one time,
 *              it renders the legacy layout through layoutsim's Wasm engine and the U8G2GL
 *              screen through U8G2GL's test-run harness, writes both frames and their diff
 *              as PNG to tmp/parity/, and prints the number of differing pixels.
 *
 *              Legacy: tools/layoutsim/web/dist/layout_engine.js (built first if missing),
 *              driven as tools/layoutsim/test_wasm.js drives it: initEngine(),
 *              applyMockData(mock), applyLayout(layout), then renderFrame(ms) on a fixed
 *              step from 0 to t, because the legacy widgets are stepped by their callers
 *              (layoutsim's page calls renderFrame once per animation frame). The host clock
 *              is pinned to the sample set's clock_time + ms, in UTC, so the legacy clock
 *              shows what the U8G2GL clock shows.
 *
 *              U8G2GL: the test-run harness the designer's Run uses (wasm/harness.cpp):
 *              the project's generated firmware code, unmodified, with its compiled fonts
 *              and its widgets' C++, linked at -O3, run headless in Node. It is chosen over
 *              the editor Wasm because it is the firmware half (what the device would draw),
 *              it compiles C++ widgets and the project's <bdf> fonts in rather than having
 *              them injected by a browser page, it applies a sample set through the
 *              generated setters and collection facades as an application would, and it
 *              renders frames at chosen times. The CLI exposes no command for it, so this
 *              script imports the built CLI's own modules (dist/node/design/...).
 *
 *              Each compared frame's differing pixels are checked against the screen's
 *              expected-difference list (expected/<screen>.json): the differences from
 *              layoutsim the firmware reference justifies, each with its firmware source line.
 *              The verdict is parity when every differing pixel is accounted for.
 *
 * Usage (from the repository root, with Emscripten 5.0.3's em++ on PATH):
 *   node uidesign/u8g2gl/tools/parity/parity.mjs [--screen nr_default] [--set <name>]
 *        [--t <ms>[,<ms>...]] [--step <ms>] [--scale <n>] [--u8g2gl <dir>] [--u8g2 <dir>]
 *   A probe, for a widget no committed screen places yet:
 *        --project <dir> --screen <name> --layout <legacy layout JSON> [--mock <mock JSON>]
 *
 * Exported Functions:
 * - SCREENS, SET_MOCKS: The screen and sample-set tables (README.md mirrors them)
 * - writePng(path, width, height, rgb, scale): A minimal PNG encoder
 */

import { execFileSync } from 'node:child_process';
import { cpSync, existsSync, mkdirSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { homedir } from 'node:os';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { deflateSync } from 'node:zlib';

// The legacy clock reads localtime(): pin the zone before any Date is made.
process.env.TZ = 'UTC';

const HERE = dirname(fileURLToPath(import.meta.url));
const DEFAULT_PROJECT = resolve(HERE, '..', '..');
const REPO = resolve(DEFAULT_PROJECT, '..', '..');
const EXPECTED_DIR = join(HERE, 'expected');
// The project compared: this one, or a probe copy (--project).
let PROJECT = DEFAULT_PROJECT;
const OUT_DIR = join(REPO, 'tmp', 'parity');
const LAYOUTSIM_DIST = join(REPO, 'tools', 'layoutsim', 'web', 'dist', 'layout_engine.js');
const WIDTH = 256;
const HEIGHT = 64;

/**
 * Each screen: its U8G2GL file, the legacy layout it replicates, and the sample set it is
 * compared with by default. Mirrored by the table in README.md.
 */
export const SCREENS = {
  nr_default: { file: 'screens/screen_nr_default.xml', layout: 'modules/displayManager/boards/nationalRailBoard/layouts/layoutDefault.json', set: 'nationalRailBoard' },
  nr_gadec: { file: 'screens/screen_nr_gadec.xml', layout: 'modules/displayManager/boards/nationalRailBoard/layouts/layoutGadec.json', set: 'nationalRailBoard' },
  nr_replica: { file: 'screens/screen_nr_replica.xml', layout: 'modules/displayManager/boards/nationalRailBoard/layouts/layoutReplica.json', set: 'nationalRailBoard' },
  nr_swr: { file: 'screens/screen_nr_swr.xml', layout: 'modules/displayManager/boards/nationalRailBoard/layouts/layoutSWR.json', set: 'nationalRailBoard' },
  tfl_default: { file: 'screens/screen_tfl_default.xml', layout: 'modules/displayManager/boards/tflBoard/layouts/layoutDefault.json', set: 'tflBoard' },
  bus_default: { file: 'screens/screen_bus_default.xml', layout: 'modules/displayManager/boards/busBoard/layouts/layoutDefault.json', set: 'busBoard' },
  diagnostic: { file: 'screens/screen_diagnostic.xml', layout: 'modules/displayManager/boards/systemBoard/layouts/layoutDiagnostic.json', set: null },
};

/** Each sample set's mock file, which layoutsim renders. */
export const SET_MOCKS = {
  nationalRailBoard: 'tools/layoutsim/mock_data/nationalRailBoard.json',
  man: 'tools/layoutsim/mock_data/man.json',
  tflBoard: 'tools/layoutsim/mock_data/tflBoard.json',
  busBoard: 'tools/layoutsim/mock_data/busBoard.json',
  'nationalRailBoard-no-services': 'uidesign/u8g2gl/tools/samples/mock/nationalRailBoard-no-services.json',
  'nationalRailBoard-disruption': 'uidesign/u8g2gl/tools/samples/mock/nationalRailBoard-disruption.json',
  'nationalRailBoard-long-filters': 'uidesign/u8g2gl/tools/samples/mock/nationalRailBoard-long-filters.json',
  'tflBoard-no-services': 'uidesign/u8g2gl/tools/samples/mock/tflBoard-no-services.json',
  'busBoard-no-services': 'uidesign/u8g2gl/tools/samples/mock/busBoard-no-services.json',
};

// The clock when a set gives none (or for no set): 2026-04-03 12:00:00 UTC.
const FALLBACK_CLOCK = Date.UTC(2026, 3, 3, 12) / 1000;

// --- Arguments ---
function parseArgs(argv) {
  const opts = { screen: 'nr_default', t: '0', step: 1000 / 60, scale: 1 };
  for (let i = 0; i < argv.length; i++) {
    const key = argv[i].replace(/^--/, '');
    if (!['screen', 'set', 't', 'step', 'scale', 'u8g2gl', 'u8g2', 'project', 'layout', 'mock'].includes(key)) {
      throw new Error(`unknown option ${argv[i]}`);
    }
    opts[key] = argv[++i];
  }
  opts.times = String(opts.t).split(',').map(Number).sort((a, b) => a - b);
  opts.step = Number(opts.step);
  opts.scale = Number(opts.scale);
  if (opts.project !== undefined) PROJECT = resolve(opts.project);
  if (opts.layout !== undefined) {
    // A probe: the screen is the project's, the layout and mock are given.
    opts.layout = resolve(opts.layout);
    opts.mockFile = opts.mock === undefined ? null : resolve(opts.mock);
    if (opts.set === undefined) opts.set = null;
  } else {
    if (!(opts.screen in SCREENS)) throw new Error(`unknown screen '${opts.screen}'; one of ${Object.keys(SCREENS).join(', ')}`);
    opts.layout = join(REPO, SCREENS[opts.screen].layout);
    if (opts.set === undefined) opts.set = SCREENS[opts.screen].set;
    if (opts.set !== null && !(opts.set in SET_MOCKS)) throw new Error(`unknown set '${opts.set}'; one of ${Object.keys(SET_MOCKS).join(', ')}`);
    opts.mockFile = opts.mock !== undefined ? resolve(opts.mock) : opts.set === null ? null : join(REPO, SET_MOCKS[opts.set]);
  }
  if (!opts.times.every((t) => t >= 0) || !(opts.step > 0) || !(opts.scale >= 1)) throw new Error('--t must be >= 0, --step > 0 and --scale >= 1');
  return opts;
}

// The frame times from 0 to the last compared time on the step, in whole milliseconds,
// with every compared time included exactly.
function frameTimes(compared, step) {
  const last = compared[compared.length - 1];
  const times = [];
  for (let i = 0; i * step < last; i++) times.push(Math.round(i * step));
  return [...new Set([...times, ...compared.map(Math.round)])].sort((a, b) => a - b);
}

// =====================================================================================
// Legacy: layoutsim
// =====================================================================================

// Builds layoutsim when its dist/ is missing. Its build needs the PlatformIO library
// copies of U8g2 and ArduinoJson (.pio/libdeps/esp32dev/) and the generated fonts.cpp.
function ensureLayoutsim() {
  if (existsSync(LAYOUTSIM_DIST)) return;
  for (const lib of ['U8g2/src', 'ArduinoJson/src']) {
    if (!existsSync(join(REPO, '.pio', 'libdeps', 'esp32dev', lib))) {
      throw new Error(
        `layoutsim is not built and .pio/libdeps/esp32dev/${lib} is missing. Install the firmware's ` +
          `libraries first (pio pkg install -e esp32dev, which downloads them), then re-run.`,
      );
    }
  }
  if (!existsSync(join(REPO, 'modules', 'displayManager', 'fonts', 'fonts.cpp'))) {
    console.log('Generating modules/displayManager/fonts/fonts.cpp (scripts/build_fonts.py)...');
    execFileSync('python3', ['scripts/build_fonts.py'], { cwd: REPO, stdio: 'inherit' });
  }
  console.log('Building layoutsim (tools/layoutsim/scripts/build_wasm.py)...');
  execFileSync('python3', ['tools/layoutsim/scripts/build_wasm.py'], { cwd: REPO, stdio: ['ignore', 'ignore', 'inherit'] });
}

/**
 * @brief The legacy frames at the compared times.
 * @return Map of time -> 1 byte per pixel, row-major, 1 lit.
 */
async function renderLegacy(layoutFile, mockFile, clockSeconds, times, compared) {
  ensureLayoutsim();
  const require = createRequire(import.meta.url);
  const createLayoutEngine = require(LAYOUTSIM_DIST);

  // --- Step 1: Pin the host clock (time() reads Date.now()) ---
  const realNow = Date.now;
  let now = clockSeconds * 1000;
  Date.now = () => now;
  try {
    const engine = await createLayoutEngine({ print: () => {}, printErr: () => {} });
    const initEngine = engine.cwrap('initEngine', 'void', []);
    const applyMockData = engine.cwrap('applyMockData', 'void', ['string']);
    const applyLayout = engine.cwrap('applyLayout', 'string', ['string']);
    const renderFrame = engine.cwrap('renderFrame', 'number', ['number']);

    // --- Step 2: The order test_wasm.js uses ---
    initEngine();
    if (mockFile !== null) applyMockData(readFileSync(mockFile, 'utf8'));
    const result = applyLayout(readFileSync(layoutFile, 'utf8'));
    if (result) throw new Error(`layoutsim refused ${layoutFile}: ${result}`);

    // --- Step 3: Step the frames, keeping the compared ones ---
    const wanted = new Set(compared.map(Math.round));
    const frames = new Map();
    for (const ms of times) {
      now = clockSeconds * 1000 + ms;
      const ptr = renderFrame(ms);
      if (ptr === 0) throw new Error('layoutsim returned no frame');
      if (!wanted.has(ms)) continue;
      const rgba = engine.HEAPU8.subarray(ptr, ptr + WIDTH * HEIGHT * 4);
      const bits = new Uint8Array(WIDTH * HEIGHT);
      for (let i = 0; i < bits.length; i++) bits[i] = rgba[i * 4] > 0 ? 1 : 0;
      frames.set(ms, bits);
    }
    return frames;
  } finally {
    Date.now = realNow;
  }
}

// =====================================================================================
// U8G2GL: the test-run harness
// =====================================================================================

// The U8G2GL tree whose built CLI and runtime sources are used.
function locateU8g2gl(opt) {
  const root = resolve(opt ?? process.env.U8G2GL_ROOT ?? join(REPO, '..', 'U8G2GL-db1cli'));
  if (!existsSync(join(root, 'cli', 'dist', 'node', 'design', 'test-run', 'test-run-build.js'))) {
    throw new Error(`no built U8G2GL CLI at ${root}/cli/dist: pass --u8g2gl <tree> (or U8G2GL_ROOT), and run 'npm ci && npm run build' in its cli/`);
  }
  return root;
}

/**
 * @brief The framework root the harness compiles against.
 *
 * The U8G2GL tree itself when its extern/u8g2 submodule is checked out; otherwise a copy
 * in tmp/parity/framework of the runtime sources the build reads, with U8G2 taken from
 * --u8g2 (or U8G2_SRC), a U8G2 checkout that should be at the submodule's pinned commit.
 */
function frameworkRoot(u8g2gl, u8g2Opt) {
  if (existsSync(join(u8g2gl, 'extern', 'u8g2', 'csrc', 'u8g2.h'))) return u8g2gl;
  const u8g2 = u8g2Opt ?? process.env.U8G2_SRC;
  if (u8g2 === undefined || !existsSync(join(u8g2, 'csrc', 'u8g2.h'))) {
    throw new Error(`${u8g2gl}/extern/u8g2 is not checked out: pass --u8g2 <a U8G2 source tree> (or U8G2_SRC)`);
  }

  // --- Step 1: Warn when U8G2 is not the commit the submodule pins ---
  let pinned = '';
  let actual = '';
  try {
    pinned = execFileSync('git', ['-C', u8g2gl, 'ls-tree', 'HEAD', 'extern/u8g2'], { encoding: 'utf8' }).split(/\s+/)[2] ?? '';
    actual = execFileSync('git', ['-C', u8g2, 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim();
  } catch {
    // Not git trees: nothing to compare.
  }
  if (pinned && actual && pinned !== actual) {
    console.warn(`warning: ${u8g2} is at ${actual.slice(0, 8)}, but U8G2GL pins U8G2 at ${pinned.slice(0, 8)}`);
  }

  // --- Step 2: Copy what the build reads, once per pair of sources ---
  const dest = join(OUT_DIR, 'framework');
  const stamp = `${resolve(u8g2gl)}\n${resolve(u8g2)}\n${actual}\n${execGitHead(u8g2gl)}\n`;
  const stampFile = join(dest, '.parity-stamp');
  if (existsSync(stampFile) && readFileSync(stampFile, 'utf8') === stamp) return dest;
  rmSync(dest, { recursive: true, force: true });
  for (const part of ['CMakeLists.txt', 'wasm', 'include', 'src', join('test', 'real_u8g2'), join('test', 'editor_host')]) {
    cpSync(join(u8g2gl, part), join(dest, part), { recursive: true });
  }
  for (const part of ['csrc', 'cppsrc', 'LICENSE']) {
    cpSync(join(u8g2, part), join(dest, 'extern', 'u8g2', part), { recursive: true });
  }
  writeFileSync(stampFile, stamp);
  return dest;
}

function execGitHead(dir) {
  try {
    return execFileSync('git', ['-C', dir, 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim();
  } catch {
    return '';
  }
}

// Imports one of the built CLI's modules.
function cliModule(u8g2gl, path) {
  return import(pathToFileURL(join(u8g2gl, 'cli', 'dist', 'node', path)).href);
}

/**
 * @brief The project's sample sets as the test run takes them: each set's values for the
 *        subjects the project has, and its rows by screen name for the elements that exist
 *        and declare a <data>. The rest is left out, as the designer leaves out a set's
 *        problems (ui_spec §11.1), and reported.
 */
function testRunSets(stage) {
  const screenNames = new Map();
  for (const file of readdirSync(join(PROJECT, 'screens'))) {
    const name = /<screen\b[^>]*\bname="([^"]+)"/.exec(readFileSync(join(PROJECT, 'screens', file), 'utf8'))?.[1];
    if (name) screenNames.set(`screens/${file}`, name);
  }
  const typeOk = { string: (v) => typeof v === 'string', int: Number.isInteger, time: Number.isInteger, bool: (v) => typeof v === 'boolean' };
  const sets = [];
  const skipped = [];
  for (const file of readdirSync(join(PROJECT, 'samples')).filter((f) => f.endsWith('.json')).sort()) {
    const name = file.replace(/\.json$/, '');
    const doc = JSON.parse(readFileSync(join(PROJECT, 'samples', file), 'utf8'));
    const values = {};
    for (const [subject, value] of Object.entries(doc.values ?? {})) {
      const type = stage.subjects.get(subject);
      if (type !== undefined && typeOk[type]?.(value)) values[subject] = value;
      else skipped.push(`${name}: values.${subject}`);
    }
    const rows = {};
    for (const [screenFile, elements] of Object.entries(doc.rows ?? {})) {
      const screen = screenNames.get(screenFile);
      const objects = screen === undefined ? undefined : stage.objects.get(screen);
      for (const [element, elementRows] of Object.entries(elements)) {
        const found = objects?.find((o) => o.name === element);
        const data = found === undefined ? [] : (stage.manifests.get(found.tag)?.api.data ?? []);
        if (data.length !== 1) {
          skipped.push(`${name}: rows["${screenFile}"].${element}`);
          continue;
        }
        ((rows[screen] ??= {})[element] ??= {})[data[0].name] = elementRows;
      }
    }
    sets.push({ name, values, rows });
  }
  return { sets, skipped };
}

/**
 * @brief The U8G2GL frames at the compared times.
 * @return Map of time -> 1 byte per pixel, row-major, 1 lit; and what of the sets was left out.
 */
async function renderU8g2gl(opts, screenName, times, compared) {
  const u8g2gl = locateU8g2gl(opts.u8g2gl);
  const framework = frameworkRoot(u8g2gl, opts.u8g2);
  const { buildTestRunHarness } = await cliModule(u8g2gl, 'design/test-run/test-run-build.js');
  const { readSampleStage } = await cliModule(u8g2gl, 'design/test-run/sample-set-unit.js');
  const { loadHarness } = await cliModule(u8g2gl, 'design/test-run/harness-runner.js');
  const { prepareBuild } = await cliModule(u8g2gl, 'design/build/prepare-build.js');
  const { detectToolchain } = await cliModule(u8g2gl, 'toolchain/detect-toolchain.js');
  const { nodeToolchainHost } = await cliModule(u8g2gl, 'toolchain/toolchain-host.js');
  const { toolchainCacheRoot } = await cliModule(u8g2gl, 'toolchain/toolchain-paths.js');

  // --- Step 1: Emscripten 5.0.3, on PATH or the CLI's managed install ---
  const host = nodeToolchainHost();
  const status = await detectToolchain(host, toolchainCacheRoot(process.platform, process.env, homedir()));
  if (status.selected === undefined) {
    throw new Error(`no Emscripten the U8G2GL CLI accepts:\n  ${status.notes.join('\n  ')}\nSource an Emscripten 5.0.3 emsdk_env.sh first.`);
  }

  // --- Step 2: Generate into the cache, then stage the sets against the scene ---
  const cacheRoot = join(OUT_DIR, 'cache');
  const prepared = await prepareBuild(PROJECT, cacheRoot, framework);
  if (!prepared.ok) throw new Error(`generation failed:\n${prepared.diagnostics.map((d) => `  ${d.file}:${d.line} ${d.message}`).join('\n')}`);
  const stage = readSampleStage(PROJECT, readFileSync(join(prepared.editorDir, 'ui_scene.json'), 'utf8'));
  const { sets, skipped } = testRunSets(stage);

  // --- Step 3: Build (or reuse) the harness and run the screen ---
  const build = await buildTestRunHarness({ projectRoot: PROJECT, cacheRoot, frameworkRoot: framework, toolchain: status.selected, host, sets });
  if (build.status === 'failed') {
    throw new Error(`harness build failed:\n${build.diagnostics.map((d) => `  ${d.file}:${d.line}:${d.column} ${d.message}`).join('\n')}`);
  }
  const warnings = build.diagnostics.filter((d) => d.severity === 'warning');
  for (const d of warnings.slice(0, 5)) console.warn(`warning: ${d.file}:${d.line}:${d.column} ${d.message}`);
  const harness = await loadHarness(build.harnessDir);
  if (!harness.screens.includes(screenName)) {
    throw new Error(`the project has no screen '${screenName}' (it has ${harness.screens.join(', ')})`);
  }
  const run = await harness.run(screenName, times, opts.set ?? undefined);

  // --- Step 4: U8G2's vertical_top_lsb buffer to one byte per pixel ---
  const frames = new Map();
  for (const ms of compared.map(Math.round)) {
    const frame = run.frames[times.indexOf(ms)];
    const bits = new Uint8Array(WIDTH * HEIGHT);
    for (let y = 0; y < HEIGHT; y++) {
      for (let x = 0; x < WIDTH; x++) bits[y * WIDTH + x] = (frame[(y >> 3) * WIDTH + x] >> (y & 7)) & 1;
    }
    frames.set(ms, bits);
  }
  return { frames, skipped, build: build.status, warnings: warnings.length, toolchain: status.selected };
}

// =====================================================================================
// Output
// =====================================================================================

const CRC_TABLE = Array.from({ length: 256 }, (_, n) => {
  let c = n;
  for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
  return c >>> 0;
});
function crc32(buf) {
  let c = 0xffffffff;
  for (const b of buf) c = CRC_TABLE[(c ^ b) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}
function chunk(type, data) {
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length);
  const body = Buffer.concat([Buffer.from(type, 'ascii'), data]);
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(body));
  return Buffer.concat([len, body, crc]);
}

/**
 * @brief Writes an 8-bit RGB PNG, each pixel scaled to a scale x scale square.
 * @param rgb width * height * 3 bytes.
 */
export function writePng(path, width, height, rgb, scale = 1) {
  const w = width * scale;
  const h = height * scale;
  const raw = Buffer.alloc((w * 3 + 1) * h);
  for (let y = 0; y < h; y++) {
    raw[y * (w * 3 + 1)] = 0;
    for (let x = 0; x < w; x++) {
      const src = (Math.floor(y / scale) * width + Math.floor(x / scale)) * 3;
      rgb.copy(raw, y * (w * 3 + 1) + 1 + x * 3, src, src + 3);
    }
  }
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(w, 0);
  ihdr.writeUInt32BE(h, 4);
  ihdr[8] = 8; // bit depth
  ihdr[9] = 2; // RGB
  writeFileSync(path, Buffer.concat([Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), chunk('IHDR', ihdr), chunk('IDAT', deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
}

// Lit pixels white; in the diff, both lit grey, unexplained legacy-only red and U8G2GL-only
// green, and differences an expected entry accounts for in dim blue.
function toRgb(bits) {
  const rgb = Buffer.alloc(bits.length * 3);
  bits.forEach((b, i) => rgb.fill(b ? 255 : 0, i * 3, i * 3 + 3));
  return rgb;
}
function diffRgb(legacy, ours, unexplained) {
  const rgb = Buffer.alloc(legacy.length * 3);
  for (let i = 0; i < legacy.length; i++) {
    const differs = legacy[i] !== ours[i];
    const colour =
      legacy[i] && ours[i] ? [96, 96, 96]
      : differs && !unexplained[i] ? [48, 96, 200]
      : legacy[i] ? [255, 48, 48]
      : ours[i] ? [48, 255, 48]
      : [0, 0, 0];
    rgb.set(colour, i * 3);
  }
  return rgb;
}

// =====================================================================================
// Main
// =====================================================================================

/**
 * @brief The screen's expected differences that apply to a set and time.
 * Each entry: { id, what, firmware, sets: "*" | [names], times: "*" | [from, to] (ms, inclusive),
 * region: [x, y, w, h], kind: "legacy-only" | "u8g2gl-only" | "either" }.
 */
function expectedFor(screen, set, ms) {
  const file = join(EXPECTED_DIR, `${screen}.json`);
  if (!existsSync(file)) return [];
  const entries = JSON.parse(readFileSync(file, 'utf8')).entries ?? [];
  return entries.filter(
    (e) =>
      (e.sets === '*' || e.sets.includes(set ?? 'none')) &&
      (e.times === '*' || (ms >= e.times[0] && ms <= e.times[1])),
  );
}

// Splits a frame's differing pixels into those an expected entry accounts for and the rest.
function judge(legacy, ours, entries) {
  const counts = { raw: 0, legacyOnly: 0, oursOnly: 0, unexplained: 0, byEntry: new Map() };
  const unexplained = new Uint8Array(legacy.length);
  for (let i = 0; i < legacy.length; i++) {
    if (legacy[i] === ours[i]) continue;
    counts.raw++;
    const kind = legacy[i] ? 'legacy-only' : 'u8g2gl-only';
    if (legacy[i]) counts.legacyOnly++;
    else counts.oursOnly++;
    const x = i % WIDTH;
    const y = Math.floor(i / WIDTH);
    const entry = entries.find(
      (e) => (e.kind === 'either' || e.kind === kind) && x >= e.region[0] && y >= e.region[1] && x < e.region[0] + e.region[2] && y < e.region[1] + e.region[3],
    );
    if (entry) {
      counts.byEntry.set(entry.id, (counts.byEntry.get(entry.id) ?? 0) + 1);
    } else {
      counts.unexplained++;
      unexplained[i] = 1;
    }
  }
  return { counts, unexplained };
}

async function main() {
  const opts = parseArgs(process.argv.slice(2));
  const times = frameTimes(opts.times, opts.step);

  // --- Step 1: The set's clock, so both clocks show the same time ---
  let clock = FALLBACK_CLOCK;
  if (opts.set !== null) {
    const value = JSON.parse(readFileSync(join(PROJECT, 'samples', `${opts.set}.json`), 'utf8')).values?.clock_time;
    if (Number.isInteger(value)) clock = value;
  }

  // --- Step 2: Both sides' frames ---
  const legacy = await renderLegacy(opts.layout, opts.mockFile, clock, times, opts.times);
  const ours = await renderU8g2gl(opts, opts.screen, times, opts.times);

  console.log(`screen ${opts.screen} | set ${opts.set ?? '(none)'} | ${times.length} frame(s) at ${opts.step.toFixed(2)} ms | clock ${new Date(clock * 1000).toISOString()}`);
  console.log(`U8G2GL harness: ${ours.build}, ${ours.warnings} warning(s), Emscripten ${ours.toolchain.version} (${ours.toolchain.source})`);
  if (ours.skipped.length > 0) console.log(`left out of the sets (not in the project yet): ${ours.skipped.length}, e.g. ${ours.skipped.slice(0, 3).join('; ')}`);

  // --- Step 3: Per compared time: the diff, the expected differences, the PNGs ---
  mkdirSync(OUT_DIR, { recursive: true });
  const lit = (bits) => bits.reduce((n, b) => n + b, 0);
  let allParity = true;
  for (const ms of opts.times.map(Math.round)) {
    const a = legacy.get(ms);
    const b = ours.frames.get(ms);
    const { counts, unexplained } = judge(a, b, expectedFor(opts.screen, opts.set, ms));
    // PNGs for every frame of a short run, and for any frame that is not at parity.
    if (opts.times.length <= 20 || counts.unexplained > 0) {
      const stem = join(OUT_DIR, `${opts.screen}__${opts.set ?? 'none'}__t${ms}`);
      writePng(`${stem}-legacy.png`, WIDTH, HEIGHT, toRgb(a), opts.scale);
      writePng(`${stem}-u8g2gl.png`, WIDTH, HEIGHT, toRgb(b), opts.scale);
      writePng(`${stem}-diff.png`, WIDTH, HEIGHT, diffRgb(a, b, unexplained), opts.scale);
    }
    const explained = [...counts.byEntry].map(([id, n]) => `${id} ${n}`).join(', ');
    const verdict = counts.unexplained === 0 ? 'PARITY' : 'MISMATCH';
    if (counts.unexplained !== 0) allParity = false;
    console.log(
      `t=${ms} ms: lit legacy ${lit(a)}, U8G2GL ${lit(b)} | raw ${counts.raw} (legacy only ${counts.legacyOnly}, U8G2GL only ${counts.oursOnly})` +
        ` | expected ${counts.raw - counts.unexplained}${explained ? ` [${explained}]` : ''} | unexplained ${counts.unexplained} | ${verdict}`,
    );
  }
  console.log(`${opts.times.length} compared frame(s): ${allParity ? 'PARITY at every one' : 'MISMATCH at some'}`);
  console.log(`PNGs: ${join(OUT_DIR, `${opts.screen}__${opts.set ?? 'none'}__t<ms>`)}-{legacy,u8g2gl,diff}.png`);
  if (!allParity) process.exitCode = 2;
}

main().catch((error) => {
  console.error(`parity: ${error.message}`);
  process.exit(1);
});
