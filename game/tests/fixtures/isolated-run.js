import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { spawnSync } from 'node:child_process';

const sourceAssets = fileURLToPath(new URL('../../assets/', import.meta.url));

// The runtime resolves some paths at import time. Set cwd before loading it.
// Never copy or remove the checkout's saves; own exactly one temporary tree.
export function runIsolated(entry, args = [], verify = () => {}) {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'animegame-test-'));
  try {
    fs.cpSync(sourceAssets, path.join(root, 'game', 'assets'), {
      recursive: true,
      dereference: false,
      filter: (source) => !fs.lstatSync(source).isSymbolicLink()
    });
    const result = spawnSync(process.execPath, [fileURLToPath(entry), ...args], {
      cwd: root, encoding: 'utf8', timeout: 60_000, maxBuffer: 4 * 1024 * 1024
    });
    if (result.error) throw result.error;
    if (result.status !== 0) {
      throw new Error(`Isolated process failed (${result.status ?? result.signal}):\n${result.stderr}\n${result.stdout}`);
    }
    verify(root, result);
    return result;
  } finally {
    fs.rmSync(root, { recursive: true, force: true });
  }
}
