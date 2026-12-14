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
 *   node uidesign/u8g2gl/tools/parity/parity.mjs --u8g2gl <dir> [--screen nr_default]
 *        [--set <name>] [--t <ms>[,<ms>...]] [--step <ms>] [--scale <n>] [--u8g2 <dir>]
 *   --u8g2gl (a U8G2GL tree with its CLI built) is required in every mode.
 *   An ad hoc comparison against another project, layout or mock:
 *        --project <dir> --screen <name> --layout <legacy layout JSON> [--mock <mock JSON>]
 *   The committed probes (probes/<name>.json), one or all:
 *        --probe <name> | --probes
 *   Everything: every screen with each of its board's sets, then every probe:
 *        --all
 *
 *              A set may have a time window (windows.json): the times at which its state is
 *              the one the reference draws (the bounced sleep clock exists only after 60 s).
 *              A compared time outside it is skipped, and reported as skipped with the reason,
 *              never as a mismatch.
 *
 *              Screens with no layout JSON (the system boards) are compared with the firmware
 *              reference (firmware-ref/): the legacy boards' own drawing code, compiled with
 *              stubs, driven with the set's state from tools/samples/system/states.json.
 *
 *              An expected entry may name a probe ("probe"): a committed harness case that
 *              shows the entry's region is otherwise identical. The entry accounts for pixels
 *              only while that probe is at parity (its result is cached, keyed by every input,
 *              and re-run when stale); otherwise the entry is refused and its pixels count as
 *              unexplained.
 *
 * Exported Functions:
 * - SCREENS, SET_MOCKS: The screen and sample-set tables (README.md mirrors them)
 * - writePng(path, width, height, rgb, scale): A minimal PNG encoder
 * - u8g2glTreeState(root): The U8G2GL tree's part of a probe's cache key
 * - fingerprint(def, u8g2gl): A probe's cache key
 */

import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { cpSync, existsSync, mkdirSync, readFileSync, readdirSync, realpathSync, rmSync, statSync, writeFileSync } from 'node:fs';
import { createRequire } from 'node:module';
import { homedir } from 'node:os';
import { dirname, join, relative, resolve } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { deflateSync } from 'node:zlib';

// The legacy clock reads localtime(): pin the zone before any Date is made.
process.env.TZ = 'UTC';

const HERE = dirname(fileURLToPath(import.meta.url));
const DEFAULT_PROJECT = resolve(HERE, '..', '..');
const REPO = resolve(DEFAULT_PROJECT, '..', '..');
const EXPECTED_DIR = join(HERE, 'expected');
const PROBES_DIR = join(HERE, 'probes');
const WINDOWS_FILE = join(HERE, 'windows.json');
const STATES_FILE = join(DEFAULT_PROJECT, 'tools', 'samples', 'system', 'states.json');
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
  // No layout JSON: compared with the firmware reference (firmware-ref/).
  splash: { file: 'screens/screen_splash.xml', ref: 'firmware', set: 'splash' },
  loading: { file: 'screens/screen_loading.xml', ref: 'firmware', set: 'loading' },
  message: { file: 'screens/screen_message.xml', ref: 'firmware', set: 'message-comms-error' },
  sleeping: { file: 'screens/screen_sleeping.xml', ref: 'firmware', set: 'sleeping' },
  wizard: { file: 'screens/screen_wizard.xml', ref: 'firmware', set: 'wizard' },
  help: { file: 'screens/screen_help.xml', ref: 'firmware', set: 'help' },
  firmware_update: { file: 'screens/screen_firmware_update.xml', ref: 'firmware', set: 'firmware-update-warning' },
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

/** Parses a times list: "500", "0-59000/1000" (from-to/step), comma-separated. */
export function parseTimes(text) {
  const out = new Set();
  for (const part of String(text).split(',')) {
    const m = /^(\d+)-(\d+)\/(\d+)$/.exec(part.trim());
    if (m) {
      for (let t = Number(m[1]); t <= Number(m[2]); t += Number(m[3])) out.add(t);
    } else if (part.trim() !== '') {
      out.add(Number(part));
    }
  }
  return [...out].sort((a, b) => a - b);
}

function parseArgs(argv) {
  const opts = { screen: 'nr_default', t: '0', step: 1000 / 60, scale: 1 };
  for (let i = 0; i < argv.length; i++) {
    const key = argv[i].replace(/^--/, '');
    if (key === 'probes' || key === 'all') {
      opts[key] = true;
      continue;
    }
    if (!['screen', 'set', 't', 'step', 'scale', 'u8g2gl', 'u8g2', 'project', 'layout', 'mock', 'probe'].includes(key)) {
      throw new Error(`unknown option ${argv[i]}`);
    }
    opts[key] = argv[++i];
  }
  opts.times = parseTimes(opts.t);
  opts.step = Number(opts.step);
  opts.scale = Number(opts.scale);
  // No default tree: an old one gives verdicts for a runtime that is not the one under test.
  if (opts.u8g2gl === undefined) {
    throw new Error("--u8g2gl <dir> is required: a U8G2GL tree whose CLI is built ('npm ci && npm run build' in its cli/), for example --u8g2gl ../U8G2GL");
  }
  if (!opts.times.every((t) => t >= 0) || !(opts.step > 0) || !(opts.scale >= 1)) throw new Error('--t must be >= 0, --step > 0 and --scale >= 1');
  return opts;
}

/**
 * @brief A comparison's specification from the command line (not a probe).
 */
function specFromArgs(opts) {
  const project = opts.project !== undefined ? resolve(opts.project) : DEFAULT_PROJECT;
  if (opts.layout !== undefined) {
    return { project, screen: opts.screen, set: opts.set ?? null, ref: 'layoutsim', layout: resolve(opts.layout), mock: opts.mock === undefined ? null : resolve(opts.mock), times: opts.times };
  }
  if (!(opts.screen in SCREENS)) throw new Error(`unknown screen '${opts.screen}'; one of ${Object.keys(SCREENS).join(', ')}`);
  const screen = SCREENS[opts.screen];
  const set = opts.set === undefined ? screen.set : opts.set;
  if (screen.ref === 'firmware') {
    return { project, screen: opts.screen, set, ref: 'firmware', times: opts.times };
  }
  if (set !== null && !(set in SET_MOCKS)) throw new Error(`unknown set '${set}'; one of ${Object.keys(SET_MOCKS).join(', ')}`);
  const mock = opts.mock !== undefined ? resolve(opts.mock) : set === null ? null : join(REPO, SET_MOCKS[set]);
  return { project, screen: opts.screen, set, ref: 'layoutsim', layout: join(REPO, screen.layout), mock, times: opts.times };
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
// The firmware reference: the legacy system boards' own code (firmware-ref/)
// =====================================================================================

/** The state a system-screen set gives its board (tools/samples/system-sets.mjs). */
function firmwareState(set) {
  const states = JSON.parse(readFileSync(STATES_FILE, 'utf8'));
  if (!(set in states)) throw new Error(`no firmware state for set '${set}' in ${STATES_FILE}`);
  return states[set];
}

/**
 * @brief The firmware reference's frames at the compared times.
 * @param state { epoch, input }: the board and its setters' arguments
 * @return Map of time -> 1 byte per pixel, row-major, 1 lit.
 */
async function renderFirmwareRef(state, times, compared) {
  const { buildFirmwareRef } = await import(pathToFileURL(join(HERE, 'firmware-ref', 'build.mjs')).href);
  const loader = buildFirmwareRef({ log: () => {} });
  const require = createRequire(import.meta.url);
  delete require.cache[loader];
  const engine = await require(loader)({ print: () => {}, printErr: () => {} });
  engine._refInit();
  const ok = engine.ccall('refCall', 'number', ['string'], [JSON.stringify({ ...state.input, epoch: state.epoch })]);
  if (!ok) throw new Error(`firmware reference refused the state: ${engine.ccall('refLastError', 'string', [], [])}`);
  const wanted = new Set(compared.map(Math.round));
  const frames = new Map();
  for (const ms of times) {
    const ptr = engine._refRenderFrame(ms);
    if (!wanted.has(ms)) continue;
    const rgba = engine.HEAPU8.subarray(ptr, ptr + WIDTH * HEIGHT * 4);
    const bits = new Uint8Array(WIDTH * HEIGHT);
    for (let i = 0; i < bits.length; i++) bits[i] = rgba[i * 4] > 0 ? 1 : 0;
    frames.set(ms, bits);
  }
  return frames;
}

// =====================================================================================
// U8G2GL: the test-run harness
// =====================================================================================

// The U8G2GL tree whose built CLI and runtime sources are used.
function locateU8g2gl(opt) {
  const root = resolve(opt);
  if (!existsSync(join(root, 'cli', 'dist', 'node', 'design', 'test-run', 'test-run-build.js'))) {
    throw new Error(`no built U8G2GL CLI at ${root}/cli/dist: pass --u8g2gl <a U8G2GL tree>, and run 'npm ci && npm run build' in its cli/`);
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
      // An enum subject is an int subject whose set value is a value's name (design_spec §8.1),
      // which the harness sets through its typed setter.
      const ok = stage.enumValues?.has(subject) ? typeof value === 'string' : typeOk[type]?.(value);
      if (type !== undefined && ok) values[subject] = value;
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
async function renderU8g2gl(opts, screenName, times, compared, set) {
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
  const run = await harness.run(screenName, times, set ?? undefined);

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
// Expected differences, probes and comparisons
// =====================================================================================

/**
 * @brief The screen's expected differences that apply to a set and time.
 * Each entry: { id, cause, what, firmware, probe?, sets: "*" | [names], times: "*" | [from, to]
 * (ms, inclusive), region: [x, y, w, h], kind: "legacy-only" | "u8g2gl-only" | "either" }.
 */
function expectedFor(entries, set, ms) {
  return entries.filter(
    (e) =>
      (e.sets === '*' || e.sets.includes(set ?? 'none')) &&
      (e.times === '*' || (ms >= e.times[0] && ms <= e.times[1])),
  );
}

function screenEntries(screen) {
  const file = join(EXPECTED_DIR, `${screen}.json`);
  return existsSync(file) ? (JSON.parse(readFileSync(file, 'utf8')).entries ?? []) : [];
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

/**
 * @brief Runs one comparison: the reference's frames and U8G2GL's at the spec's times.
 * @param spec { project, screen, set, ref: 'layoutsim' | 'firmware', layout?, mock?, times, entries }
 * @return { results: [{ ms, a, b, counts, unexplained }], info }
 */
/** @brief A set's time window from windows.json, or undefined. */
function windowFor(set) {
  if (set === null || !existsSync(WINDOWS_FILE)) return undefined;
  return JSON.parse(readFileSync(WINDOWS_FILE, 'utf8')).windows?.[set];
}

async function compare(spec, opts) {
  const previous = PROJECT;
  PROJECT = spec.project;
  try {
    // --- A set's time window: compared times outside it are skipped, not judged ---
    const window = windowFor(spec.set);
    const skipped = window ? spec.times.filter((t) => t < window.from || t > window.to) : [];
    spec = { ...spec, times: spec.times.filter((t) => !skipped.includes(t)) };
    if (spec.times.length === 0) return { results: [], skipped, window, info: { frames: 0, clock: FALLBACK_CLOCK, ours: null } };
    const times = frameTimes(spec.times, opts.step);
    let clock = FALLBACK_CLOCK;
    if (spec.set !== null) {
      const value = JSON.parse(readFileSync(join(PROJECT, 'samples', `${spec.set}.json`), 'utf8')).values?.clock_time;
      if (Number.isInteger(value)) clock = value;
    }
    const reference =
      spec.ref === 'firmware'
        ? await renderFirmwareRef(firmwareState(spec.set), times, spec.times)
        : await renderLegacy(spec.layout, spec.mock, clock, times, spec.times);
    const ours = await renderU8g2gl(opts, spec.screen, times, spec.times, spec.set);
    const results = spec.times.map(Math.round).map((ms) => {
      const a = reference.get(ms);
      const b = ours.frames.get(ms);
      return { ms, a, b, ...judge(a, b, expectedFor(spec.entries, spec.set, ms)) };
    });
    return { results, skipped, window, info: { frames: times.length, clock, ours } };
  } finally {
    PROJECT = previous;
  }
}

// --- Probes ---

// The U8G2GL directories a probe's verdict depends on: the runtime, the CLI that generates
// and builds, and the harness.
const U8G2GL_INPUTS = ['src', 'include', join('cli', 'src'), 'wasm'];

/**
 * @brief The U8G2GL tree's part of a probe's cache key.
 *
 * A git checkout: its commit, the uncommitted changes to U8G2GL_INPUTS and their untracked
 * files. Anything else (a copy, an export): every file in U8G2GL_INPUTS. A tree inside
 * another repository's work tree is not its own checkout, so it is hashed as files.
 */
export function u8g2glTreeState(root) {
  const hash = createHash('sha256');
  const git = (...args) => execFileSync('git', ['-C', root, ...args], { encoding: 'buffer', maxBuffer: 1 << 28, stdio: ['ignore', 'pipe', 'ignore'] });

  // --- Step 1: A checkout of its own: the commit and what differs from it ---
  let top = '';
  try {
    top = git('rev-parse', '--show-toplevel').toString().trim();
  } catch {
    // Not in a git work tree.
  }
  if (top !== '' && realpathSync(top) === realpathSync(root)) {
    hash.update(`git ${git('rev-parse', 'HEAD').toString().trim()}\n`);
    hash.update(git('diff', 'HEAD', '--binary', '--', ...U8G2GL_INPUTS));
    const untracked = git('ls-files', '--others', '--exclude-standard', '-z', '--', ...U8G2GL_INPUTS).toString().split('\0').filter(Boolean).sort();
    for (const file of untracked) hash.update(`untracked ${file}\n`).update(readFileSync(join(root, file)));
    return hash.digest('hex');
  }

  // --- Step 2: Not a checkout: every file, by its path in the tree ---
  const walk = (dir) =>
    readdirSync(dir)
      .sort()
      .flatMap((n) => {
        const p = join(dir, n);
        return statSync(p).isDirectory() ? walk(p) : [p];
      });
  for (const part of U8G2GL_INPUTS) {
    const dir = join(root, part);
    if (!existsSync(dir)) continue;
    for (const file of walk(dir)) hash.update(`file ${relative(root, file)}\n`).update(readFileSync(file));
  }
  return hash.digest('hex');
}

/**
 * @brief A probe's cache key: every input its verdict depends on.
 *
 * Its definition, the project's sources (not the generated code), the harness, the
 * converters and the firmware reference, and the U8G2GL tree (--u8g2gl) it is run with.
 */
export function fingerprint(def, u8g2gl) {
  const hash = createHash('sha256').update(JSON.stringify(def));
  hash.update(`u8g2gl ${u8g2glTreeState(u8g2gl)}\n`);
  const walk = (dir) =>
    readdirSync(dir)
      .sort()
      .flatMap((n) => {
        const p = join(dir, n);
        if (statSync(p).isDirectory()) return n === 'generated' || n === 'docs' ? [] : walk(p);
        return [p];
      });
  for (const file of walk(DEFAULT_PROJECT)) hash.update(file).update(readFileSync(file));
  return hash.digest('hex');
}

function probeDef(name) {
  const file = join(PROBES_DIR, `${name}.json`);
  if (!existsSync(file)) throw new Error(`no probe '${name}' (${file})`);
  return JSON.parse(readFileSync(file, 'utf8'));
}

// A layout or mock override: a path, or { from, ... } with the edits to make to a copy.
function override(value, dir, label) {
  if (value === undefined || value === null) return value;
  if (typeof value === 'string') return join(REPO, value);
  const doc = JSON.parse(readFileSync(join(REPO, value.from), 'utf8'));
  for (const [id, props] of Object.entries(value.widgets ?? {})) {
    const w = (doc.widgets ?? []).find((x) => x.id === id);
    if (w === undefined) throw new Error(`${label}: no widget '${id}' in ${value.from}`);
    Object.assign(w, props);
  }
  if (value.keepWidgets) doc.widgets = (doc.widgets ?? []).filter((w) => value.keepWidgets.includes(w.id));
  for (const [id, geometry] of Object.entries(value.geometry ?? {})) {
    doc.widgets.find((x) => x.id === id).geometry = geometry;
  }
  if (value.keepPrimitives === false) doc.primitives = [];
  if (value.primitives) doc.primitives = value.primitives;
  if (value.prependMessages) doc.messages = [...value.prependMessages, ...(doc.messages ?? [])];
  const out = join(dir, `${label}.json`);
  writeFileSync(out, `${JSON.stringify(doc, null, 2)}\n`);
  return out;
}

/**
 * @brief Builds a probe's project: a copy of this one with the probe's edits, files and sets.
 */
function buildProbeProject(def, dir) {
  const project = join(dir, 'project');
  rmSync(dir, { recursive: true, force: true });
  mkdirSync(dir, { recursive: true });
  cpSync(DEFAULT_PROJECT, project, { recursive: true, filter: (src) => !src.startsWith(join(DEFAULT_PROJECT, 'generated')) && !src.startsWith(join(DEFAULT_PROJECT, 'docs')) });
  const p = def.project ?? {};
  for (const edit of p.edits ?? []) {
    const file = join(project, edit.file);
    let text = readFileSync(file, 'utf8');
    for (const [from, to] of edit.replace) {
      if (!text.includes(from)) throw new Error(`probe ${def.name}: '${from}' is not in ${edit.file}`);
      text = text.split(from).join(to);
    }
    writeFileSync(file, text);
  }
  for (const [file, text] of Object.entries(p.files ?? {})) writeFileSync(join(project, file), text);
  for (const c of p.convert ?? []) {
    const args = [join(DEFAULT_PROJECT, 'tools', 'samples', 'convert-mock.mjs'), join(REPO, c.mock), '--out', join(project, 'samples')];
    for (const k of ['name', 'board', 'clock', 'cells']) if (c[k] !== undefined) args.push(`--${k}`, String(c[k]));
    execFileSync(process.execPath, args, { stdio: 'ignore' });
  }
  for (const e of p.setEdits ?? []) {
    const file = join(project, 'samples', `${e.set}.json`);
    const doc = JSON.parse(readFileSync(file, 'utf8'));
    Object.assign(doc.values, e.values ?? {});
    // A row list may be "@rows:<screen file>:<element>": that element's rows in the same set.
    for (const [screen, elements] of Object.entries(e.rows ?? {})) {
      doc.rows[screen] = Object.fromEntries(
        Object.entries(elements).map(([element, rows]) => {
          if (typeof rows !== 'string') return [element, rows];
          const [, from, name] = /^@rows:([^:]+):(.+)$/.exec(rows) ?? [];
          if (!from) throw new Error(`probe ${def.name}: bad row reference '${rows}'`);
          return [element, doc.rows[from]?.[name] ?? []];
        }),
      );
    }
    writeFileSync(file, `${JSON.stringify(doc, null, 2)}\n`);
  }
  return project;
}

/**
 * @brief Runs a probe, or returns its cached verdict when nothing it depends on changed.
 * @return { name, parity, frames, worst, cached }
 */
async function runProbe(name, opts, { force = false, log = console.log } = {}) {
  const def = probeDef(name);
  const dir = join(OUT_DIR, 'probes', name);
  const key = fingerprint(def, locateU8g2gl(opts.u8g2gl));
  const cacheFile = join(dir, 'result.json');
  if (!force && existsSync(cacheFile)) {
    const cached = JSON.parse(readFileSync(cacheFile, 'utf8'));
    if (cached.key === key) return { ...cached, cached: true };
  }
  if ((def.expected ?? []).some((e) => e.probe)) throw new Error(`probe ${name}: its own expected entries may not name probes`);
  const project = buildProbeProject(def, dir);
  let frames = 0;
  let worst = 0;
  const lines = [];
  for (const [i, run] of def.runs.entries()) {
    const screen = SCREENS[run.screen];
    const spec = {
      project,
      screen: run.screen,
      set: run.set ?? null,
      ref: 'layoutsim',
      layout: override(run.layout ?? screen?.layout, dir, `run${i}-layout`),
      mock: override(run.mock ?? (run.set ? SET_MOCKS[run.set] : null), dir, `run${i}-mock`),
      times: parseTimes(run.times),
      entries: def.expected ?? [],
    };
    const { results } = await compare(spec, opts);
    const bad = results.filter((r) => r.counts.unexplained > 0);
    frames += results.length;
    worst = Math.max(worst, ...results.map((r) => r.counts.unexplained));
    const raw = Math.max(...results.map((r) => r.counts.raw));
    lines.push(`  ${run.screen} / ${run.set ?? 'no set'}: ${results.length} frame(s), largest raw ${raw}, unexplained ${bad.length ? `${worst} at ${bad[0].ms} ms` : 0}`);
    for (const r of bad.slice(0, 3)) {
      const stem = join(dir, `${run.screen}__t${r.ms}`);
      writePng(`${stem}-ref.png`, WIDTH, HEIGHT, toRgb(r.a), opts.scale);
      writePng(`${stem}-u8g2gl.png`, WIDTH, HEIGHT, toRgb(r.b), opts.scale);
      writePng(`${stem}-diff.png`, WIDTH, HEIGHT, diffRgb(r.a, r.b, r.unexplained), opts.scale);
    }
  }
  const result = { key, name, parity: worst === 0, frames, worst, lines };
  mkdirSync(dir, { recursive: true });
  writeFileSync(cacheFile, `${JSON.stringify(result, null, 2)}\n`);
  log(`probe ${name}: ${result.parity ? 'PARITY' : 'MISMATCH'} (${frames} frames)`);
  for (const l of lines) log(l);
  return { ...result, cached: false };
}

// --- Main ---

async function main() {
  const opts = parseArgs(process.argv.slice(2));

  // --- Probes: one, or all ---
  if (opts.probe !== undefined || opts.probes) {
    const names = opts.probes ? readdirSync(PROBES_DIR).filter((n) => n.endsWith('.json')).map((n) => n.replace(/\.json$/, '')).sort() : [opts.probe];
    let failed = 0;
    for (const name of names) {
      const r = await runProbe(name, opts, { force: true });
      if (!r.parity) failed++;
    }
    console.log(`${names.length} probe(s): ${failed === 0 ? 'all at PARITY' : `${failed} not at parity`}`);
    if (failed) process.exitCode = 2;
    return;
  }

  // --- Everything ---
  if (opts.all) {
    await runAll(opts);
    return;
  }

  // --- A comparison ---
  const spec = { ...specFromArgs(opts), entries: screenEntries(opts.screen) };
  const summary = await runComparison(spec, opts, console.log);
  if (!summary.parity) process.exitCode = 2;
}

/**
 * @brief Runs one comparison and its probe checks, logging each frame.
 * @return { parity, frames, compared, skipped, maxRaw, maxUnexplained, refused }
 */
async function runComparison(spec, opts, log) {
  const { results, info, skipped, window } = await compare(spec, opts);
  if (skipped.length > 0) {
    log(`skipped ${skipped.length} time(s) outside set ${spec.set}'s window [${window.from}, ${window.to}] ms (${skipped.slice(0, 5).join(', ')}${skipped.length > 5 ? ', ...' : ''}): ${window.why}`);
  }
  if (results.length === 0) {
    log(`no compared time lies in set ${spec.set}'s window: nothing compared`);
    return { parity: true, frames: 0, compared: 0, skipped: skipped.length, maxRaw: 0, maxUnexplained: 0, refused: [] };
  }
  const { ours } = info;
  log(`screen ${spec.screen} | set ${spec.set ?? '(none)'} | reference ${spec.ref} | ${info.frames} frame(s) at ${opts.step.toFixed(2)} ms | clock ${new Date(info.clock * 1000).toISOString()}`);
  log(`U8G2GL harness: ${ours.build}, ${ours.warnings} warning(s), Emscripten ${ours.toolchain.version} (${ours.toolchain.source})`);
  if (ours.skipped.length > 0) log(`left out of the sets (not in the project yet): ${ours.skipped.length}, e.g. ${ours.skipped.slice(0, 3).join('; ')}`);

  // --- The probes behind the entries that accounted for pixels ---
  const used = new Set(results.flatMap((r) => [...r.counts.byEntry.keys()]));
  const refused = new Map();
  for (const entry of spec.entries.filter((e) => used.has(e.id) && e.probe)) {
    for (const name of [].concat(entry.probe)) {
      let r;
      try {
        r = await runProbe(name, opts, { log: () => {} });
      } catch (error) {
        r = { parity: false };
        log(`probe ${name} could not run: ${error.message}`);
      }
      if (!r.parity) refused.set(entry.id, name);
      else log(`entry ${entry.id}: backed by probe ${name} (PARITY, ${r.frames} frames${r.cached ? ', cached' : ''})`);
    }
  }
  for (const [id, name] of refused) log(`entry ${id} REFUSED: its probe ${name} is not at parity (tmp/parity/probes/${name}/)`);

  mkdirSync(OUT_DIR, { recursive: true });
  const lit = (bits) => bits.reduce((n, b) => n + b, 0);
  let allParity = true;
  let maxRaw = 0;
  let maxUnexplained = 0;
  for (const r of results) {
    // A refused entry's pixels are unexplained.
    let { unexplained } = r;
    let count = r.counts.unexplained;
    if (refused.size > 0) {
      const again = judge(r.a, r.b, expectedFor(spec.entries.filter((e) => !refused.has(e.id)), spec.set, r.ms));
      unexplained = again.unexplained;
      count = again.counts.unexplained;
    }
    if (results.length <= 20 || count > 0) {
      const stem = join(OUT_DIR, `${spec.screen}__${spec.set ?? 'none'}__t${r.ms}`);
      writePng(`${stem}-legacy.png`, WIDTH, HEIGHT, toRgb(r.a), opts.scale);
      writePng(`${stem}-u8g2gl.png`, WIDTH, HEIGHT, toRgb(r.b), opts.scale);
      writePng(`${stem}-diff.png`, WIDTH, HEIGHT, diffRgb(r.a, r.b, unexplained), opts.scale);
    }
    const explained = [...r.counts.byEntry].filter(([id]) => !refused.has(id)).map(([id, n]) => `${id} ${n}`).join(', ');
    if (count !== 0) allParity = false;
    maxRaw = Math.max(maxRaw, r.counts.raw);
    maxUnexplained = Math.max(maxUnexplained, count);
    log(
      `t=${r.ms} ms: lit reference ${lit(r.a)}, U8G2GL ${lit(r.b)} | raw ${r.counts.raw} (reference only ${r.counts.legacyOnly}, U8G2GL only ${r.counts.oursOnly})` +
        ` | expected ${r.counts.raw - count}${explained ? ` [${explained}]` : ''} | unexplained ${count} | ${count === 0 ? 'PARITY' : 'MISMATCH'}`,
    );
  }
  log(`${results.length} compared frame(s): ${allParity ? 'PARITY at every one' : 'MISMATCH at some'}`);
  log(`PNGs: ${join(OUT_DIR, `${spec.screen}__${spec.set ?? 'none'}__t<ms>`)}-{legacy,u8g2gl,diff}.png`);
  return { parity: allParity, frames: info.frames, compared: results.length, skipped: skipped.length, maxRaw, maxUnexplained, refused: [...refused.keys()] };
}

/** The sets each screen is checked with by --all: its own board's (gap 13: sets are project-wide). */
function allRuns() {
  const nrSets = ['nationalRailBoard', 'man', 'nationalRailBoard-no-services', 'nationalRailBoard-disruption', 'nationalRailBoard-long-filters'];
  const states = JSON.parse(readFileSync(STATES_FILE, 'utf8'));
  const runs = [];
  const sweep = '0-59000/1000,500,999';
  const paging = '4900-6300/100,10900-12300/100';
  for (const screen of ['nr_default', 'nr_gadec', 'nr_replica', 'nr_swr']) {
    for (const set of nrSets) runs.push({ screen, set, times: `${sweep},${paging},5500,6100,38000,47400,48300` });
  }
  for (const [screen, board] of [['tfl_default', 'tflBoard'], ['bus_default', 'busBoard']]) {
    for (const set of [board, `${board}-no-services`]) runs.push({ screen, set, times: `${sweep},${paging}` });
  }
  runs.push({ screen: 'diagnostic', set: null, times: sweep });
  for (const [set, state] of Object.entries(states)) {
    // A windowed set is swept over its own window.
    const w = windowFor(set);
    const times = w ? `${w.from}-${w.to}/1000` : `${sweep},0-1000/50`;
    runs.push({ screen: state.screen, set, times });
  }
  return runs;
}

/**
 * @brief --all: every screen with each of its board's sets, then every probe; one line each
 *        and a total.
 */
async function runAll(opts) {
  // performance.now(): the legacy renderer pins Date.now() while it draws.
  const started = performance.now();
  let frames = 0;
  let bad = 0;
  const quiet = () => {};
  const runs = allRuns();
  console.log('screen            set                              compared  skipped  max raw  max unexplained  verdict');
  for (const run of runs) {
    const spec = { ...specFromArgs({ ...opts, screen: run.screen, set: run.set, times: parseTimes(run.times), project: undefined, layout: undefined, mock: undefined }), entries: screenEntries(run.screen) };
    const r = await runComparison(spec, opts, quiet);
    frames += r.compared;
    if (!r.parity) bad++;
    console.log(
      `${run.screen.padEnd(17)} ${String(run.set ?? '(none)').padEnd(32)} ${String(r.compared).padStart(8)} ${String(r.skipped).padStart(8)} ${String(r.maxRaw).padStart(8)} ${String(r.maxUnexplained).padStart(16)}  ${r.parity ? 'PARITY' : 'MISMATCH'}${r.refused.length ? ` (refused: ${r.refused.join(', ')})` : ''}`,
    );
  }
  const names = readdirSync(PROBES_DIR).filter((n) => n.endsWith('.json')).map((n) => n.replace(/\.json$/, '')).sort();
  let probeFrames = 0;
  let probesBad = 0;
  for (const name of names) {
    const r = await runProbe(name, opts, { force: true, log: quiet });
    probeFrames += r.frames;
    if (!r.parity) probesBad++;
    console.log(`probe ${name.padEnd(28)} ${String(r.frames).padStart(5)} frame(s)  ${r.parity ? 'PARITY' : 'MISMATCH'}`);
  }
  const minutes = ((performance.now() - started) / 60000).toFixed(1);
  console.log(`ALL: ${runs.length} comparison(s), ${frames} compared frame(s), ${bad === 0 ? '0 unexplained' : `${bad} not at parity`}; ${names.length} probe(s), ${probeFrames} frame(s), ${probesBad === 0 ? 'all at PARITY' : `${probesBad} not at parity`}; ${minutes} min`);
  if (bad || probesBad) process.exitCode = 2;
}

// Run only as a command: parity-cache.test.mjs imports the cache key.
if (process.argv[1] !== undefined && realpathSync(process.argv[1]) === realpathSync(fileURLToPath(import.meta.url))) {
  main().catch((error) => {
    console.error(`parity: ${error.message}`);
    process.exit(1);
  });
}
