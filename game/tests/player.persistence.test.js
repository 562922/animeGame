import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import { runIsolated } from './fixtures/isolated-run.js';

test('loads legacy assets and round-trips versioned state in an isolated save directory', () => {
  runIsolated(new URL('./fixtures/persistence-roundtrip.js', import.meta.url), [], root => {
    const saved = JSON.parse(fs.readFileSync(path.join(root, 'saves/players/player_0000.json'), 'utf8'));
    assert.equal(saved.stats.HP, 73);
    assert.equal(saved.saveVersion, 1);
    assert.equal(saved.currentObjective, 'reach-town');
  });
});
