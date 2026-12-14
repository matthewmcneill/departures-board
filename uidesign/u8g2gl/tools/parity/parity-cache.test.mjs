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
 * Module: uidesign/u8g2gl/tools/parity/parity-cache.test.mjs
 * Description: The probe cache key sees the U8G2GL tree. A probe's cached verdict was once
 *              reused after the runtime changed, because the key hashed only the probe and
 *              this project. These tests build a scratch U8G2GL-shaped tree in
 *              tmp/parity/cache-test/ (git-ignored), never touching a real one, and check that
 *              an uncommitted one-line runtime change moves the key and reverting it restores
 *              the key, for a git checkout and for a plain copy.
 *
 * Usage (from the repository root; needs git, no Emscripten, no built CLI):
 *   node --test uidesign/u8g2gl/tools/parity/parity-cache.test.mjs
 */

import { execFileSync } from 'node:child_process';
import { mkdirSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { dirname, join, resolve } from 'node:path';
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { fileURLToPath } from 'node:url';

import { fingerprint, u8g2glTreeState } from './parity.mjs';

const HERE = dirname(fileURLToPath(import.meta.url));
const REPO = resolve(HERE, '..', '..', '..', '..');
const SCRATCH = join(REPO, 'tmp', 'parity', 'cache-test');
const PROBE = JSON.parse(readFileSync(join(HERE, 'probes', 'bus-credit.json'), 'utf8'));

// The files a U8G2GL tree's key reads, and one (docs/) it does not.
const FILES = {
  'src/u8g2gl_label.cpp': 'int label_width() {\n  return 1;\n}\n',
  'include/u8g2gl/label.h': 'int label_width();\n',
  'cli/src/generate.ts': 'export const generate = () => 1;\n',
  'wasm/harness.cpp': 'int main() { return 0; }\n',
  'docs/notes.md': 'Not an input.\n',
};

/** Writes a fresh scratch tree; a git checkout with one commit when asked. */
function makeTree(name, { git }) {
  const root = join(SCRATCH, name);
  rmSync(root, { recursive: true, force: true });
  for (const [file, text] of Object.entries(FILES)) {
    mkdirSync(dirname(join(root, file)), { recursive: true });
    writeFileSync(join(root, file), text);
  }
  if (git) {
    run(root, 'init', '-q');
    run(root, 'add', '-A');
    commit(root, 'scratch tree');
  }
  return root;
}

function run(root, ...args) {
  return execFileSync('git', ['-C', root, ...args], { encoding: 'utf8' });
}

function commit(root, message) {
  run(root, '-c', 'user.name=parity-test', '-c', 'user.email=parity-test@example.invalid', '-c', 'commit.gpgsign=false', 'commit', '-q', '--no-verify', '-m', message);
}

/** Applies an edit, returns the key with it, then reverts it and returns the key again. */
function withEdit(root, file, edit, key) {
  const path = join(root, file);
  const original = readFileSync(path, 'utf8');
  writeFileSync(path, edit(original));
  const changed = key();
  writeFileSync(path, original);
  return { changed, restored: key() };
}

const oneLine = (text) => text.replace('return 1;', 'return 2;');

for (const git of [true, false]) {
  const kind = git ? 'a git checkout' : 'a plain copy';

  test(`${kind}: a one-line runtime change moves the probe key; reverting restores it`, () => {
    const root = makeTree(git ? 'git' : 'copy', { git });
    const key = () => fingerprint(PROBE, root);
    const before = key();
    const { changed, restored } = withEdit(root, 'src/u8g2gl_label.cpp', oneLine, key);
    assert.notEqual(changed, before);
    assert.equal(restored, before);
  });

  test(`${kind}: each input directory is in the key, docs/ is not`, () => {
    const root = makeTree(git ? 'git-dirs' : 'copy-dirs', { git });
    const state = () => u8g2glTreeState(root);
    const before = state();
    for (const file of ['include/u8g2gl/label.h', 'cli/src/generate.ts', 'wasm/harness.cpp']) {
      const { changed, restored } = withEdit(root, file, (t) => `${t}// edited\n`, state);
      assert.notEqual(changed, before, file);
      assert.equal(restored, before, file);
    }
    const docs = withEdit(root, 'docs/notes.md', (t) => `${t}More.\n`, state);
    assert.equal(docs.changed, before);
  });

  test(`${kind}: a new file in an input directory moves the key`, () => {
    const root = makeTree(git ? 'git-new' : 'copy-new', { git });
    const before = u8g2glTreeState(root);
    const added = join(root, 'src', 'u8g2gl_new.cpp');
    writeFileSync(added, 'int added;\n');
    assert.notEqual(u8g2glTreeState(root), before);
    rmSync(added);
    assert.equal(u8g2glTreeState(root), before);
  });
}

test('a git checkout: committing the same change still moves the key (the commit is in it)', () => {
  const root = makeTree('git-commit', { git: true });
  const before = u8g2glTreeState(root);
  writeFileSync(join(root, 'docs', 'notes.md'), 'Changed, then committed.\n');
  run(root, 'add', '-A');
  commit(root, 'docs only');
  assert.notEqual(u8g2glTreeState(root), before);
});
