import assert from 'node:assert/strict';
import fs from 'node:fs';
import test from 'node:test';

const catalog = JSON.parse(fs.readFileSync(new URL('../assets/LORE/aincrad-floors.json', import.meta.url), 'utf8'));
test('100 unique ordered floor IDs with sequential links and terminal floor', () => {
  assert.equal(catalog.floors.length, 100);
  assert.equal(new Set(catalog.floors.map(f => f.id)).size, 100);
  catalog.floors.forEach((f, i) => {
    assert.equal(f.number, i + 1);
    assert.equal(f.id, 'floor-' + String(i + 1).padStart(3, '0'));
    assert.equal(f.next, catalog.floors[i + 1]?.id ?? null);
  });
});
test('lore provenance and verification status cannot be silently promoted', () => {
  for (const floor of catalog.floors) {
    const verified = floor.lore.some(fact => fact.verification === 'primary_summary');
    assert.equal(floor.loreStatus, verified ? 'documented_partial' : floor.lore.length ? 'candidate_only' : 'undocumented');
    for (const fact of floor.lore) {
      assert.ok(catalog.sources[fact.sourceId]);
      assert.equal(catalog.sources[fact.sourceId].tier, fact.verification);
      assert.ok(fact.continuity && fact.value);
      if (fact.category === 'boss') assert.ok(['floor','field','event','quest','bonus'].includes(fact.encounterRole));
    }
    assert.equal(floor.design.origin, null);
    assert.equal(floor.design.status, 'unimplemented');
  }
  const floor35 = catalog.floors[34];
  assert.ok(floor35.lore.some(fact => fact.value === 'Nicholas the Renegade' && fact.encounterRole === 'event'));
  assert.equal(catalog.floors[74].lore.some(fact => fact.category === 'boss' && fact.value === 'The Skull Reaper'), true);
});
