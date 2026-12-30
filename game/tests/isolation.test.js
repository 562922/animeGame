import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { runIsolated } from './fixtures/isolated-run.js';

test('temporary working directory is cleaned on success', () => {
  let root;
  runIsolated(new URL('./fixtures/persistence-roundtrip.js', import.meta.url), [], value => {
    root = value;
    assert.ok(fs.existsSync(path.join(root, 'saves/players/player_0000.json')));
  });
  assert.ok(!fs.existsSync(root));
});
test('child failure reaches caller and leaves no owned fixture', () => {
  assert.throws(() => runIsolated(new URL('./fixtures/failing-child.js', import.meta.url)), error => {
    assert.match(error.message, /failed \(7\)/);
    const ownedRoot = error.message.trim().split('\n').at(-1);
    assert.match(path.basename(ownedRoot), /^animegame-test-/);
    assert.ok(!fs.existsSync(ownedRoot));
    return true;
  });
});
test('verification failure still cleans up its fixture', () => {
  let root;
  assert.throws(() => runIsolated(new URL('./fixtures/persistence-roundtrip.js', import.meta.url), [], value => {
    root = value;
    throw new Error('forced verification failure');
  }), /forced verification failure/);
  assert.ok(!fs.existsSync(root));
});
