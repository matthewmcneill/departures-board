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
 * Module: uidesign/u8g2gl/tools/parity/firmware-ref/build.mjs
 * Description: Builds the DB-1 firmware reference: the legacy system boards' own drawing code
 *              (modules/displayManager/boards/systemBoard/*.cpp, unmodified), with the widgets
 *              and fonts they use, U8g2 and stubs (stubs/) for what they reach outside drawing,
 *              compiled with Emscripten into tools/layoutsim/build/firmware-ref/ref_engine.js
 *              (git-ignored), beside layoutsim. src/ref_main.cpp is the entry point the parity
 *              harness drives. Needs the same prerequisites as layoutsim's build: Emscripten
 *              5.0.3 on PATH, .pio/libdeps/esp32dev/{U8g2,ArduinoJson} and fonts.cpp.
 *
 * Usage: node uidesign/u8g2gl/tools/parity/firmware-ref/build.mjs
 *
 * Exported Functions:
 * - buildFirmwareRef(): build if any input is newer than the output; returns the loader path
 * - REF_OUTPUT: the loader path
 */

import { execFileSync } from 'node:child_process';
import { existsSync, mkdirSync, readdirSync, statSync } from 'node:fs';
import { basename, dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = dirname(fileURLToPath(import.meta.url));
const REPO = resolve(HERE, '..', '..', '..', '..', '..');
const BUILD = join(REPO, 'tools', 'layoutsim', 'build', 'firmware-ref');
export const REF_OUTPUT = join(BUILD, 'ref_engine.js');

const U8G2 = join(REPO, '.pio', 'libdeps', 'esp32dev', 'U8g2', 'src');
const BOARDS = join(REPO, 'modules', 'displayManager', 'boards', 'systemBoard');
const WIDGETS = join(REPO, 'modules', 'displayManager', 'widgets');

/** The legacy units compiled as they are: the seven boards without a layout JSON, and what they draw with. */
const LEGACY_UNITS = [
  ...['splashBoard', 'loadingBoard', 'messageBoard', 'sleepingBoard', 'wizardBoard', 'helpBoard', 'firmwareUpdateBoard'].map((b) => join(BOARDS, `${b}.cpp`)),
  join(WIDGETS, 'drawingPrimitives.cpp'),
  join(WIDGETS, 'progressBarWidget.cpp'),
  join(WIDGETS, 'imageWidget.cpp'),
  join(REPO, 'modules', 'displayManager', 'fonts', 'fonts.cpp'),
  join(U8G2, 'U8g2lib.cpp'),
  join(U8G2, 'U8x8lib.cpp'),
];
const REF_UNITS = [join(HERE, 'src', 'ref_main.cpp')];

// Include order: the stubs first, so <Arduino.h>, <appContext.hpp>, <timeManager.hpp>,
// <logger.hpp>, <otaUpdater.hpp> and <WiFi.h> are the reference's; then the firmware's own
// headers; last, layoutsim's mocks for the rest of the Arduino surface (Print.h, SPI.h,
// Wire.h, ...), read only.
function includes() {
  const dirs = [join(HERE, 'stubs'), U8G2, join(U8G2, 'clib'),
    join(REPO, '.pio', 'libdeps', 'esp32dev', 'ArduinoJson', 'src'), join(REPO, 'src'), WIDGETS,
    join(REPO, 'modules', 'displayManager', 'fonts'), join(REPO, 'modules')];
  const walk = (dir) => [dir, ...readdirSync(dir).map((n) => join(dir, n)).filter((p) => statSync(p).isDirectory()).flatMap(walk)];
  dirs.push(...walk(join(REPO, 'modules')).slice(1));
  // Last, so the firmware's own headers (displayManager.hpp among them) win over its mocks.
  dirs.push(join(REPO, 'tools', 'layoutsim', 'src'));
  return dirs.map((d) => `-I${d}`);
}

const DEFINES = ['-D__EMSCRIPTEN__', '-DARDUINO=100', '-DARDUINOJSON_ENABLE_ARDUINO_STRING=0', '-DARDUINOJSON_ENABLE_ARDUINO_STREAM=0', '-DARDUINOJSON_ENABLE_ARDUINO_PRINT=0'];

function newer(src, obj) {
  return !existsSync(obj) || statSync(src).mtimeMs > statSync(obj).mtimeMs;
}

/**
 * @brief Compiles what changed and links the reference.
 * @return The loader's path.
 */
export function buildFirmwareRef({ log = console.log } = {}) {
  mkdirSync(BUILD, { recursive: true });
  const inc = includes();
  const stubTime = Math.max(...readdirSync(join(HERE, 'stubs')).map((n) => statSync(join(HERE, 'stubs', n)).mtimeMs));
  const objects = [];
  const cSources = readdirSync(join(U8G2, 'clib')).filter((n) => n.endsWith('.c')).map((n) => join(U8G2, 'clib', n));
  for (const src of cSources) {
    const obj = join(BUILD, `${basename(src)}.o`);
    if (newer(src, obj)) execFileSync('emcc', ['-std=gnu99', '-O2', ...DEFINES, ...inc, '-c', src, '-o', obj], { stdio: 'inherit' });
    objects.push(obj);
  }
  for (const src of [...LEGACY_UNITS, ...REF_UNITS]) {
    const obj = join(BUILD, `${basename(src)}.o`);
    if (newer(src, obj) || (existsSync(obj) && stubTime > statSync(obj).mtimeMs)) {
      log(`firmware-ref: compiling ${src.slice(REPO.length + 1)}`);
      execFileSync('em++', ['-std=c++17', '-O2', ...DEFINES, ...inc, '-c', src, '-o', obj], { stdio: 'inherit' });
    }
    objects.push(obj);
  }
  if (!existsSync(REF_OUTPUT) || objects.some((o) => statSync(o).mtimeMs > statSync(REF_OUTPUT).mtimeMs)) {
    log('firmware-ref: linking');
    execFileSync('em++', ['-O2', '-o', REF_OUTPUT, '-sMODULARIZE=1', "-sEXPORT_NAME=createFirmwareRef",
      '-sEXPORTED_RUNTIME_METHODS=[ccall,cwrap,HEAPU8]',
      '-sEXPORTED_FUNCTIONS=[_refInit,_refCall,_refRenderFrame,_refLastError,_malloc,_free]',
      '-sALLOW_MEMORY_GROWTH=1', ...objects], { stdio: 'inherit' });
  }
  return REF_OUTPUT;
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  buildFirmwareRef();
  console.log(`built ${REF_OUTPUT}`);
}
