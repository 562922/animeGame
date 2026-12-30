import fs from 'node:fs';
import path from 'node:path';
import { runIsolated } from './fixtures/isolated-run.js';

const result = runIsolated(new URL('../src/logic/javascript/engine.js', import.meta.url), [], (root, child) => {
  if (!child.stdout.includes('Simulation finished.')) throw new Error('Simulation did not complete');
  const save = JSON.parse(fs.readFileSync(path.join(root, 'saves/players/player_0000.json'), 'utf8'));
  if (save.saveVersion !== 1 || !Number.isFinite(save.stats?.HP)) throw new Error('Smoke simulation did not create a valid isolated save');
});
process.stdout.write(result.stdout);
process.stderr.write(result.stderr);
