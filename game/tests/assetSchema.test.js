import assert from "node:assert/strict";
import test from "node:test";
import { validateAssets } from "../src/logic/javascript/assetSchema.js";
import { loadAssets, validateAssetSchemas } from "../src/logic/javascript/main.js";

test("loaded project assets satisfy the canonical runtime schema", () => {
	loadAssets();
	assert.equal(validateAssetSchemas(), true);
});

test("reports missing required asset fields", () => {
	const result = validateAssets({
		items: [{ itemID: 1 }],
		skills: [],
		npcs: [],
		enemies: [],
		maps: [],
		quests: [],
		dungeon: []
	});

	assert.equal(result.valid, false);
	assert.ok(result.errors.includes("items[0] is missing itemName"));
});
