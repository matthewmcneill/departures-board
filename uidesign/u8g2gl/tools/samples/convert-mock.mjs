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
 * Module: uidesign/u8g2gl/tools/samples/convert-mock.mjs
 * Description: Converts layoutsim mock data (tools/layoutsim/mock_data/*.json) into U8G2GL
 *              sample sets (uidesign/u8g2gl/samples/<set>.json, ui_spec §11.1), so the
 *              designer and the parity harness show the same data layoutsim renders.
 *
 *              The conversion reads a mock file exactly as layoutsim's MockDataManager::parse()
 *              does (tools/layoutsim/src/mockDataManager.hpp): the same defaults, the same
 *              strlcpy() truncation (field buffers of 8 and 128 bytes), the same
 *              configModifiers. It then hands each value to the element that shows it, as
 *              layoutsim's syncData() does (tools/layoutsim/src/main.cpp):
 *              - row0 gets the first service, services the rest (the legacy layouts give
 *                servicesWidget skipRows=1 and row0Widget maxRows=1);
 *              - each service row is five cells: ordinal, time, destination, platform,
 *                status. A layout with four columns draws the first four;
 *              - messages are the message carousel's, one row each, text only, in the order
 *                to show them, and on TfL and Bus the data's attribution last (quirk 27);
 *                the first service's calling points are a subject
 *                (first_service_calling), interleaved between them;
 *              - formation is the first service's coaches, on the SWR screen only.
 *              Rows go only to the board's screens that exist in the project when the
 *              converter runs: re-run it after adding a screen.
 *
 *              With --all (the default with no files), it converts the four mock files and
 *              derives two National Rail variants from nationalRailBoard.json, writing their
 *              mock JSON beside this script (mock/) so layoutsim can render them too:
 *              - nationalRailBoard-no-services: no services, no formation, no calling points;
 *              - nationalRailBoard-disruption: the 2nd service cancelled, the 4th delayed, and
 *                an alert first in the messages;
 *              - nationalRailBoard-long-filters: filters wider than the header, so they scroll;
 *              - tflBoard-no-services and busBoard-no-services: as nationalRailBoard-no-services.
 *
 * Usage (from the repository root):
 *   node uidesign/u8g2gl/tools/samples/convert-mock.mjs            # --all
 *   node uidesign/u8g2gl/tools/samples/convert-mock.mjs <mock.json> [--name <set>]
 *        [--board nr|tfl|bus] [--clock HH:MM:SS] [--out <dir>] [--cells board|layoutsim]
 *   --cells layoutsim writes TfL and Bus rows as layoutsim fills them (for parity probes).
 *
 * Exported Functions:
 * - parseMock(doc): The mock as layoutsim's MockDataManager holds it
 * - toSampleSet(mock, options): The U8G2GL sample set for it
 * - deriveNoServices(doc), deriveDisruption(doc), deriveLongFilters(doc): The derived mocks
 * - BOARD_SCREENS, DEFAULT_CLOCK: The screens each board kind fills, and each file's clock
 */

import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { basename, dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = dirname(fileURLToPath(import.meta.url));
const PROJECT = resolve(HERE, '..', '..');
const REPO = resolve(PROJECT, '..', '..');
const MOCK_DIR = join(REPO, 'tools', 'layoutsim', 'mock_data');
const DERIVED_MOCK_DIR = join(HERE, 'mock');
const SAMPLES_DIR = join(PROJECT, 'samples');

// MockDataManager's buffers (mockDataManager.hpp): MOCK_MAX_STR, the 8-byte service
// fields, the 16-byte platform, and the coach and service limits it parses up to.
const MOCK_MAX_STR = 128;
const SHORT_FIELD = 8;
const PLATFORM_FIELD = 16;
const MOCK_MAX_SERVICES = 16;
const MOCK_MAX_MSGS = 10;
const NR_MAX_COACHES = 12;

/** The screens each board kind's rows go to, when the project has them. */
export const BOARD_SCREENS = {
  nr: ['screens/screen_nr_default.xml', 'screens/screen_nr_gadec.xml', 'screens/screen_nr_replica.xml', 'screens/screen_nr_swr.xml'],
  tfl: ['screens/screen_tfl_default.xml'],
  bus: ['screens/screen_bus_default.xml'],
};

/**
 * The TfL and Bus data's attribution, which their screens show first (the carousel's `text`)
 * and which the data layer lists again as the last message, so it comes round each cycle
 * (quirk 27, fixed in DB-2 WO6b: the board showed it once, tflBoard.cpp:88, busBoard.cpp:92).
 */
const ATTRIBUTION = { tfl: 'Powered by TfL Open Data', bus: 'Powered by bustimes.org' };

/** What each board kind's no-data label says once data has loaded (the board .cpp files). */
const NO_DATA_TEXT = { nr: 'No services found.', tfl: 'No arrivals scheduled.', bus: 'No scheduled services.' };

/**
 * The clock each mock file is shown at: the mock data carries no time, and layoutsim reads
 * the host's, so a fixed time is chosen near the services' own. The date is Good Friday
 * 2026, which the National Rail messages mention. UTC.
 */
export const DEFAULT_CLOCK = {
  nationalRailBoard: '19:37:00',
  man: '19:35:00',
  tflBoard: '11:14:00',
  busBoard: '11:14:00',
};
const CLOCK_DATE_UTC = Date.UTC(2026, 3, 3) / 1000;

// strlcpy(dst, src, size): at most size-1 bytes of UTF-8, never splitting a character.
function strlcpy(text, size) {
  const bytes = Buffer.from(text, 'utf8');
  if (bytes.length <= size - 1) return text;
  let end = size - 1;
  while (end > 0 && (bytes[end] & 0xc0) === 0x80) end--;
  return bytes.subarray(0, end).toString('utf8');
}

// ArduinoJson's `value | ""`: a string stays, anything else (null, absent) is "".
function str(value) {
  return typeof value === 'string' ? value : '';
}

/**
 * @brief Reads a mock document as layoutsim's MockDataManager::parse() does, starting from
 *        its constructor's defaults.
 * @param doc The parsed mock JSON.
 * @return { title, calling, platform, firstCalling, services[], messages[], coaches[], weather }
 */
export function parseMock(doc) {
  // --- Step 1: The constructor's defaults ---
  const mock = {
    title: 'London Euston',
    calling: 'via Birmingham',
    platform: '1',
    firstCalling: '',
    services: [],
    messages: [],
    coaches: [],
    // No mock weather: layoutsim's SystemState default (test/mocks/SystemState.hpp), which is
    // what layoutsim draws whatever the mock says.
    weather: { present: true, id: 800, isNight: false },
  };

  // --- Step 2: The header ---
  const header = doc.header;
  if (header && typeof header === 'object') {
    if (header.title != null) mock.title = strlcpy(str(header.title), MOCK_MAX_STR);
    if (header.callingPoint != null) mock.calling = strlcpy(str(header.callingPoint), MOCK_MAX_STR);
    if (header.platform != null) mock.platform = strlcpy(str(header.platform), PLATFORM_FIELD);
    if (header.firstServiceCalling != null) mock.firstCalling = strlcpy(str(header.firstServiceCalling), MOCK_MAX_STR);
    if (Array.isArray(header.firstServiceFormation)) {
      mock.coaches = header.firstServiceFormation.slice(0, NR_MAX_COACHES).map((c) => {
        const classType = typeof c.classType === 'string' ? c.classType : 'standard';
        return {
          number: Number.isInteger(c.number) ? c.number : 0,
          first: classType[0] === 'f' || classType[0] === 'F',
          wheelchair: c.hasWheelchair === true,
          bike: c.hasBike === true,
          // atoi(loading): the leading integer of "30%".
          loadingPct: Number.parseInt(typeof c.loading === 'string' ? c.loading : '0', 10) || 0,
        };
      });
    }
  }

  // --- Step 3: Services (rows of fewer than five fields are skipped), weather, messages ---
  if (Array.isArray(doc.services)) {
    mock.services = doc.services
      .filter((s) => Array.isArray(s) && s.length >= 5)
      .slice(0, MOCK_MAX_SERVICES)
      .map((s) => ({
        ordinal: strlcpy(str(s[0]), SHORT_FIELD),
        time: strlcpy(str(s[1]), SHORT_FIELD),
        destination: strlcpy(str(s[2]), MOCK_MAX_STR),
        platform: strlcpy(str(s[3]), SHORT_FIELD),
        status: strlcpy(str(s[4]), MOCK_MAX_STR),
      }));
  }
  if (doc.weather && typeof doc.weather === 'object') {
    mock.weather = { present: true, id: Number.isInteger(doc.weather.id) ? doc.weather.id : 800, isNight: doc.weather.isNight === true };
  }
  if (Array.isArray(doc.messages)) {
    mock.messages = doc.messages
      .filter((m) => typeof m === 'string')
      .slice(0, MOCK_MAX_MSGS)
      .map((m) => strlcpy(m, MOCK_MAX_STR));
  }

  // --- Step 4: configModifiers, in parse()'s order ---
  const mods = doc.configModifiers;
  if (mods && typeof mods === 'object') {
    const filter = typeof mods.filter === 'string' ? mods.filter : '';
    if (filter.length > 0) {
      mock.calling = strlcpy(`${mock.calling} [${filter}]`, MOCK_MAX_STR);
      mock.platform = filter.includes(',') || filter.length > 2 ? 'A' : strlcpy(filter, PLATFORM_FIELD);
    } else {
      mock.platform = '1';
    }
    if (mods.callingPoint === true) mock.calling = 'Calling at...';
    if (mods.ordinals === true) mock.services.forEach((s, i) => (s.ordinal = strlcpy(String(i + 1), SHORT_FIELD)));
    if (mods.lastSeen === true) {
      if (mock.messages.length === 0) mock.messages = ['[Last reported at 14:32]'];
      else mock.messages[0] = strlcpy(`${mock.messages[0]} [Last reported at 14:32]`, MOCK_MAX_STR);
    }
  }
  return mock;
}

/**
 * @brief An OpenWeather condition id as the weather_condition enum (docs/INTERFACES.md).
 * @param id The OpenWeather condition id.
 * @return The value's name; 'none' for an id in no group.
 */
export function weatherCondition(id) {
  if (id >= 200 && id < 300) return 'thunder';
  if ((id >= 300 && id < 400) || (id >= 500 && id < 600)) return 'rain';
  if (id >= 600 && id < 700) return 'snow';
  if (id >= 700 && id < 800) return 'mist';
  if (id === 800) return 'clear';
  if (id === 801 || id === 802) return 'partly_cloudy';
  if (id === 803 || id === 804) return 'cloudy';
  return 'none';
}

/**
 * @brief A WiFi reading in dBm as the wifi_signal level, 1 to 4 (docs/INTERFACES.md).
 * @param dbm The RSSI in dBm.
 * @return The level.
 */
export function wifiSignal(dbm) {
  if (dbm < -85) return 1;
  if (dbm < -75) return 2;
  if (dbm < -65) return 3;
  return 4;
}

/**
 * @brief The sample set for one parsed mock.
 * @param mock    parseMock()'s result.
 * @param options { board: 'nr'|'tfl'|'bus', clock: 'HH:MM:SS', screens: project-relative
 *                screen files to fill (those that exist) }
 * @return The set document (ui_spec §11.1).
 */
export function toSampleSet(mock, options) {
  const [h, m, s] = options.clock.split(':').map((n) => Number.parseInt(n, 10));
  const values = {
    station_name: mock.title,
    station_filters: mock.calling,
    clock_time: CLOCK_DATE_UTC + h * 3600 + m * 60 + s,
    platform: mock.platform,
    first_service_calling: mock.firstCalling,
    has_services: mock.services.length > 0,
    no_data_text: NO_DATA_TEXT[options.board],
    // The status icons take display-level values (docs/INTERFACES.md): the converter plays
    // the application's data layer and translates the provider's vocabulary.
    weather_condition: mock.weather.present ? weatherCondition(mock.weather.id) : 'none',
    weather_is_night: mock.weather.isNight,
    // layoutsim's SystemState defaults: connected, -50 dBm (four bars).
    wifi_connected: true,
    wifi_signal: wifiSignal(-50),
  };

  // National Rail rows are the NR board's (populateServices(): ordinal, time, destination,
  // platform, expected), which is also what layoutsim fills. The TfL and Bus boards fill four
  // cells of their own (tflBoard.cpp/busBoard.cpp updateData()): the ordinal when
  // showServiceOrdinals is on (off by default, configManager.hpp:72), the line or route, the
  // destination, the expected time. The mocks carry no TfL line name, and the bus route only
  // in the header's title; their first column is the countdown the boards show last.
  // options.cells === 'layoutsim' writes layoutsim's own five cells instead, for probes.
  const route = options.board === 'bus' ? (/^\s*(\S+)/.exec(mock.title)?.[1] ?? '') : '';
  const cells =
    options.board === 'nr' || options.cells === 'layoutsim'
      ? (svc) => ({ cells: [svc.ordinal, svc.time, svc.destination, svc.platform, svc.status] })
      : (svc) => ({ cells: ['', route, svc.destination, svc.ordinal] });
  const elementRows = {
    row0: mock.services.slice(0, 1).map(cells),
    services: mock.services.slice(1).map(cells),
    // In the order to show them (docs/INTERFACES.md): layoutsim's one pool, g_msgPool, then
    // on TfL and Bus the attribution, so it comes round each cycle (quirk 27).
    messages: [...mock.messages, ...(ATTRIBUTION[options.board] ? [ATTRIBUTION[options.board]] : [])].map((text) => ({ text })),
  };
  if (options.board === 'nr') {
    elementRows.formation = mock.coaches.map((c) => ({
      number: c.number,
      class_type: c.first ? 'first' : 'standard',
      wheelchair: c.wheelchair,
      bike: c.bike,
      loading_pct: c.loadingPct,
    }));
  }
  const rows = {};
  for (const screen of options.screens) {
    // The formation is drawn only by the SWR layout (layoutSWR.json's formationWidget).
    const { formation, ...others } = elementRows;
    rows[screen] = screen.endsWith('_swr.xml') && formation !== undefined ? elementRows : others;
  }
  return { u8g2gl_samples: 1, values, rows };
}

/** @brief nationalRailBoard.json with nothing running: no services, coaches or calling points. */
export function deriveNoServices(doc) {
  const out = structuredClone(doc);
  out.services = [];
  out.header.firstServiceCalling = '';
  out.header.firstServiceFormation = [];
  return out;
}

/** @brief nationalRailBoard.json with filters too wide for the header, so they scroll. */
export function deriveLongFilters(doc) {
  const out = structuredClone(doc);
  out.header.callingPoint = 'via Crewe, Stoke-on-Trent, Macclesfield and Stockport [Plat 9]';
  return out;
}

/** @brief nationalRailBoard.json on a bad day: one cancellation, one delay, an alert first. */
export function deriveDisruption(doc) {
  const out = structuredClone(doc);
  out.services[1][4] = 'Cancelled';
  out.services[3][4] = 'Delayed';
  out.messages = ['Disruption between Stockport and Crewe: trains may be cancelled or delayed by up to 30 minutes.', ...out.messages];
  return out;
}

// The board kind a mock file name implies: tflBoard, busBoard, else National Rail.
function boardOf(name) {
  if (/tfl/i.test(name)) return 'tfl';
  if (/bus/i.test(name)) return 'bus';
  return 'nr';
}

// Writes one set: two-space JSON with a final newline, as the designer writes it.
function writeSet(name, doc, board, clock, outDir = SAMPLES_DIR, cellsShape = 'board') {
  const screens = BOARD_SCREENS[board].filter((file) => existsSync(join(PROJECT, file)));
  const set = toSampleSet(parseMock(doc), { board, clock, screens, cells: cellsShape });
  mkdirSync(outDir, { recursive: true });
  const path = join(outDir, `${name}.json`);
  writeFileSync(path, `${JSON.stringify(set, null, 2)}\n`);
  console.log(`${name}: ${board}, clock ${clock}, rows for ${screens.length} screen(s) -> ${path}`);
}

// --- Main ---
function main(argv) {
  const files = [];
  const opts = {};
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--name' || a === '--board' || a === '--clock' || a === '--out' || a === '--cells') opts[a.slice(2)] = argv[++i];
    else if (a === '--all') opts.all = true;
    else files.push(a);
  }

  if (files.length === 0 || opts.all) {
    for (const stem of Object.keys(DEFAULT_CLOCK)) {
      const doc = JSON.parse(readFileSync(join(MOCK_DIR, `${stem}.json`), 'utf8'));
      writeSet(stem, doc, boardOf(stem), DEFAULT_CLOCK[stem]);
    }
    const derived = [
      ['nationalRailBoard', 'no-services', deriveNoServices],
      ['nationalRailBoard', 'disruption', deriveDisruption],
      ['nationalRailBoard', 'long-filters', deriveLongFilters],
      ['tflBoard', 'no-services', deriveNoServices],
      ['busBoard', 'no-services', deriveNoServices],
    ];
    mkdirSync(DERIVED_MOCK_DIR, { recursive: true });
    for (const [stem, suffix, derive] of derived) {
      const name = `${stem}-${suffix}`;
      const doc = derive(JSON.parse(readFileSync(join(MOCK_DIR, `${stem}.json`), 'utf8')));
      writeFileSync(join(DERIVED_MOCK_DIR, `${name}.json`), `${JSON.stringify(doc, null, 2)}\n`);
      writeSet(name, doc, boardOf(stem), DEFAULT_CLOCK[stem]);
    }
    return;
  }

  for (const file of files) {
    const stem = basename(file, '.json');
    const board = opts.board ?? boardOf(stem);
    const clock = opts.clock ?? DEFAULT_CLOCK[stem] ?? '12:00:00';
    writeSet(opts.name ?? stem, JSON.parse(readFileSync(file, 'utf8')), board, clock, opts.out ?? SAMPLES_DIR, opts.cells ?? 'board');
  }
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  main(process.argv.slice(2));
}
