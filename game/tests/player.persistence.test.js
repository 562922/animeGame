import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import test from "node:test";
import { loadPlayer, savePlayer } from "../src/logic/javascript/player/player.js";

const saveDirectory = path.join(process.cwd(), "saves");

test("loads legacy player assets and round-trips versioned runtime state", () => {
	fs.rmSync(saveDirectory, { recursive: true, force: true });

	const assetPlayer = loadPlayer(0);
	assert.equal(assetPlayer.stats.HP, 100);
	assert.equal(assetPlayer.inventory.equipment.weapons[0].itemID, 0);

	assetPlayer.stats.HP = 73;
	assetPlayer.currentObjective = "reach-town";
	assert.equal(savePlayer(assetPlayer), true);

	const savedPlayer = loadPlayer(0);
	assert.equal(savedPlayer.saveVersion, 1);
	assert.equal(savedPlayer.stats.HP, 73);
	assert.equal(savedPlayer.currentObjective, "reach-town");

	fs.rmSync(saveDirectory, { recursive: true, force: true });
});