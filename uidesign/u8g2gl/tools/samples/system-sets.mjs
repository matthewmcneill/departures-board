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
 * Module: uidesign/u8g2gl/tools/samples/system-sets.mjs
 * Description: The system screens' sample sets, and the firmware reference's input for each.
 *              Each state is written once, as the inputs the firmware gives its board (the
 *              setters displayManager.cpp and appContext.cpp call). From it this script derives
 *              - the U8G2GL set (samples/<set>.json): the screen it is for (`screens`), and the
 *                subjects the application sets, holding
 *                the sentences the board composes (FirmwareUpdateBoard::render(),
 *                WizardBoard::render(), LoadingBoard::render(), SleepingBoard::render()), each cut
 *                where the board's buffer cuts it (strlcpy into the board's char arrays);
 *              - the reference input (system/states.json), which tools/parity/firmware-ref drives
 *                the legacy board with.
 *              The texts are the firmware's own where it has them (the error screens, the help,
 *              the boot progress messages).
 *
 * Usage (from the repository root): node uidesign/u8g2gl/tools/samples/system-sets.mjs
 *
 * Exported Functions:
 * - SYSTEM_SETS: every set: { name, screen, board inputs }
 * - subjectValues(set): the set's subject values
 */

import { mkdirSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const HERE = dirname(fileURLToPath(import.meta.url));
const PROJECT = resolve(HERE, '..', '..');

/** 2026-04-03 19:37:00 UTC, the departures sets' National Rail clock. */
const EPOCH = Date.UTC(2026, 3, 3, 19, 37, 0) / 1000;

// strlcpy() into a board's char[size].
const cut = (text, size) => (text.length > size - 1 ? text.slice(0, size - 1) : text);

const HELP_LINES = ['To configure this display,', 'connect to the same WiFi', 'and navigate to:', 'Browse: http://192.168.1.50', 'Settings -> Displays'];
// The build serial, BUILD_TIME's value (scripts/build_timestamp.py: "B" + YYYYmmddHHMMSS + "-" +
// the git hash). The firmware never shows it: BUILD_TIME is a variable, so #ifdef BUILD_TIME is
// false and the loading board shows __DATE__ " " __TIME__ (displayManager.cpp:318-323) and then
// appContext::getBuildTime()'s YYMMDDHHMM (appContext.cpp:291, 450-460). Quirk 36, fixed in
// DB-2 WO6b as a contract: the application publishes the serial (docs/INTERFACES.md); the
// reference is given the same string, so its board draws it too.
const BUILD_TIME = 'B20261202100000-1a2b3c4';

/** The states: screen, the reference input (the board's setters), and one line on what it shows. */
export const SYSTEM_SETS = [
  { name: 'splash', screen: 'splash', input: { board: 'splash' }, what: 'the boot logo; no caller sets a notice' },
  { name: 'splash-notice', screen: 'splash', input: { board: 'splash', notice: 'Resetting WiFi settings...' }, what: 'the logo with a notice (SplashBoard::setNotice())' },
  {
    name: 'loading',
    screen: 'loading',
    input: {
      board: 'loading',
      heading: 'Departures Board',
      build_time: BUILD_TIME,
      progress: [
        { message: 'Initializing...', percent: 0 },
        { message: 'Loading system configuration...', percent: 30, duration: 600 },
      ],
    },
    what: "boot at 30%, moving there from 0 over 600 ms (appContext.cpp:112, 122, 231-236)",
  },
  {
    name: 'message-comms-error',
    screen: 'message',
    input: { board: 'message', header: '** COMMS ERROR **', title: 'NO DEPARTURE DATA', line1: 'UNABLE TO GET DATA FOR', line2: 'STATION.' },
    what: 'SYS_ERROR_NO_DATA (displayManager.cpp:370-372)',
  },
  {
    name: 'message-auth-error',
    screen: 'message',
    input: {
      board: 'message',
      header: '** AUTHORISATION **',
      title: 'INVALID API KEY',
      line1: 'CHECK YOUR TOKEN AND',
      line2: 'TFL CREDENTIALS VIA',
      line3: 'THE WEB SETUP WIZARD.',
      warning: true,
    },
    what: 'SYS_ERROR_TOKEN (displayManager.cpp:378-381), its third line at y 58, with the warning glyph (setWarningIcon(), which no firmware code calls)',
  },
  { name: 'sleeping', screen: 'sleeping', input: { board: 'sleeping', epoch: EPOCH }, offset: [0, 0], what: 'the sleep clock before its first bounce' },
  {
    name: 'sleeping-bounced',
    screen: 'sleeping',
    input: { board: 'sleeping', epoch: EPOCH },
    offset: [13, 6],
    clockShift: 60,
    what: 'after the first bounce (t > 60 s): the reference picks random(20), random(10) = 13, 6',
  },
  { name: 'wizard', screen: 'wizard', input: { board: 'wizard', ssid: '', ip: [192, 168, 4, 1] }, what: "the access point's address" },
  { name: 'wizard-no-ip', screen: 'wizard', input: { board: 'wizard', ssid: '', ip: [0, 0, 0, 0] }, what: 'before the access point has an address' },
  { name: 'help', screen: 'help', input: { board: 'help', title: 'Setup Guide', lines: HELP_LINES }, what: 'SYS_SETUP_HELP (displayManager.cpp:346-352)' },
  {
    name: 'firmware-update-warning',
    screen: 'firmware_update',
    input: { board: 'firmware', state: 'WARNING', countdown: 30, version: 'v3.1.0' },
    what: 'the countdown before an update (appContext.cpp:181-193)',
  },
  {
    name: 'firmware-update-downloading',
    screen: 'firmware_update',
    input: { board: 'firmware', state: 'DOWNLOADING', percent: 45, build_time: BUILD_TIME },
    what: 'the download at 45% (appContext.cpp:171-179), with the build line: quirk 37, fixed in DB-2 WO6b as a contract (the firmware board is given no context, displayManager.cpp:398-403, so it never draws one; the reference keeps that)',
  },
  {
    name: 'firmware-update-failed',
    screen: 'firmware_update',
    input: { board: 'firmware', state: 'FAILED', countdown: 0, error: 'Download failed: HTTP error 404' },
    what: 'an update error (appContext.cpp:195-203)',
  },
  {
    name: 'firmware-update-success',
    screen: 'firmware_update',
    input: { board: 'firmware', state: 'SUCCESS', countdown: 10 },
    what: 'after a successful update: the title whole (quirk 32) and the restart countdown, the third body line, whole on the panel (quirk 33); both fixed in DB-2 WO6c',
  },
];

// The message board's six texts, as MessageBoard::setContent() stores them.
function messageValues(h, t, m1 = '', m2 = '', m3 = '', m4 = '') {
  return {
    message_header: cut(h, 32),
    // The title is whole: the board's 32-byte buffer cut it (quirk 32, fixed in DB-2 WO6c as a
    // contract: message_title holds up to 47 bytes and the application does not cut it).
    message_title: cut(t, 48),
    message_line_1: cut(m1, 48),
    message_line_2: cut(m2, 48),
    message_line_3: cut(m3, 48),
    message_line_4: cut(m4, 48),
  };
}

// The loading board's texts for one setProgress() sequence: the last message and percent.
function loadingValues(heading, buildTime, progress) {
  const last = progress[progress.length - 1];
  return {
    loading_heading: cut(heading, 32),
    build_label: buildTime ? cut(`Build: ${buildTime}`, 32) : '',
    progress_text: cut(last.message, 256),
    progress_percent: Math.max(0, Math.min(100, last.percent)),
  };
}

/** @brief The subject values a state's board would draw. */
export function subjectValues(set) {
  const i = set.input;
  switch (set.screen) {
    case 'splash':
      return { splash_notice: cut(i.notice ?? '', 64) };
    case 'loading':
      return loadingValues(i.heading, i.build_time, i.progress);
    case 'message':
      return { ...messageValues(i.header, i.title, i.line1, i.line2, i.line3, i.line4), message_warning: i.warning === true };
    case 'sleeping': {
      // sprintf("%02d:%02d") and strftime("%d %b %Y") of the local time (here UTC).
      const d = new Date((i.epoch + (set.clockShift ?? 0)) * 1000);
      const p = (n) => String(n).padStart(2, '0');
      const months = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
      return {
        clock_time: i.epoch + (set.clockShift ?? 0),
        sleep_time_text: `${p(d.getUTCHours())}:${p(d.getUTCMinutes())}`,
        sleep_date_text: `${p(d.getUTCDate())} ${months[d.getUTCMonth()]} ${d.getUTCFullYear()}`,
        sleep_offset_x: set.offset[0],
        sleep_offset_y: set.offset[1],
      };
    }
    case 'wizard': {
      const ssid = cut(`Join WiFi: ${i.ssid || 'Departures-Board'}`, 64);
      const ip = i.ip.every((b) => b === 0) ? 'Connect to configure...' : `Browse: http://${i.ip.join('.')}`;
      return { wizard_join_line: ssid, wizard_browse_line: cut(ip, 48) };
    }
    case 'help': {
      const v = { help_title: cut(i.title, 32) };
      i.lines.slice(0, 5).forEach((l, n) => (v[`help_line_${n + 1}`] = l));
      return v;
    }
    case 'firmware_update': {
      // FirmwareUpdateBoard::render()'s sentences; snprintf into countdownStr[60] and versionStr[64].
      const count = (s) => cut(s, 60);
      if (i.state === 'DOWNLOADING') {
        return { firmware_downloading: true, ...loadingValues('Departures Board', i.build_time, [{ message: 'Downloading Firmware', percent: i.percent }]) };
      }
      const base = { firmware_downloading: false };
      if (i.state === 'WARNING') {
        return { ...base, ...messageValues('Firmware Update Available', 'A new version of the Departures Board firmware',
          count(`will be installed in ${i.countdown} seconds. This provides:`), cut(`"${i.version}"`, 64), '* DO NOT REMOVE THE POWER DURING THE UPDATE *') };
      }
      if (i.state === 'FAILED') return { ...base, ...messageValues('Firmware Update', cut(i.error ?? '', 64), 'Update process encountered an error.', '') };
      if (i.state === 'NO_UPDATES') return { ...base, ...messageValues('Firmware Update', '', 'No firmware updates were available.', '') };
      return { ...base, ...messageValues('Firmware Update', 'The firmware update has completed successfully.', 'For more information visit the URL below:',
        'github.com/gadec-uk/departures-board/releases', count(`The board will restart in ${i.countdown} seconds...`)) };
    }
    default:
      throw new Error(`no subjects for screen ${set.screen}`);
  }
}

function main() {
  const states = {};
  for (const set of SYSTEM_SETS) {
    // No rows say which screen a system set is for, so it names its screen (DB1-GAPS G13);
    // without `screens` a set with no rows fits every screen.
    const doc = { u8g2gl_samples: 1, screens: [`screens/screen_${set.screen}.xml`], values: subjectValues(set), rows: {} };
    writeFileSync(join(PROJECT, 'samples', `${set.name}.json`), `${JSON.stringify(doc, null, 2)}\n`);
    states[set.name] = { screen: set.screen, what: set.what, epoch: set.input.epoch ?? EPOCH, input: set.input };
    console.log(`${set.name}: ${set.screen}`);
  }
  mkdirSync(join(HERE, 'system'), { recursive: true });
  writeFileSync(join(HERE, 'system', 'states.json'), `${JSON.stringify(states, null, 2)}\n`);
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) main();
