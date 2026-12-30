import assert from 'node:assert/strict';
import { loadPlayer, savePlayer } from '../../src/logic/javascript/player/player.js';

const initial = loadPlayer(0);
assert.equal(initial.stats.HP, 100);
assert.equal(initial.inventory.equipment.weapons[0].itemID, 0);
initial.stats.HP = 73;
initial.currentObjective = 'reach-town';
assert.equal(savePlayer(initial), true);
const saved = loadPlayer(0);
assert.equal(saved.saveVersion, 1);
assert.equal(saved.stats.HP, 73);
assert.equal(saved.currentObjective, 'reach-town');
