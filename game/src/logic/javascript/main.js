import path from "path";
import fs from "fs";
import { loadJSON, generateUUID as genUUID, deepClone } from "./utils.js";
import { loadPlayer } from "./player/player.js";
import { validateAssets } from "./assetSchema.js";

const ASSETS = {};

export function initGame() {
	loadAssets();
	return true;
}

export function loadAssets() {
	const base = path.join(process.cwd(), "game", "assets");
	const files = {
		items: path.join(base, "ITEM", "items.json"),
		skills: path.join(base, "ITEM", "skills.json"),
		mods: path.join(base, "ITEM", "mods.json"),
		npcs: path.join(base, "NPC", "npcs.json"),
		dialogue: path.join(base, "NPC", "dialogue"),
		enemies: path.join(base, "PLAY", "enemies.json"),
		maps: path.join(base, "PLAY", "maps.json"),
		quests: path.join(base, "PLAY", "quests.json"),
		dungeon: path.join(base, "ROOMS", "dungeon.json")
	};
	Object.entries(files).forEach(([k, v]) => {
		try {
			const stat = fs.statSync(v);
			if (stat.isDirectory()) {
				ASSETS[k] = {};
				const files = fs.readdirSync(v || "");
				files.forEach((f) => {
					if (!f.endsWith('.json')) return;
					const p = path.join(v, f);
					const name = f.replace(/\.json$/,'').replace(/_/g,' ');
					ASSETS[k][name] = loadJSON(p);
				});
			} else {
				ASSETS[k] = loadJSON(v);
			}
		} catch (e) {
			ASSETS[k] = loadJSON(v);
		}
	});

	// Normalize loaded assets to legacy shapes expected by existing code
	// NPCs: map npcStats -> stats, npcPosition -> position, npcInventory -> inventory, npcQuests -> quests, npcSkills -> skills
	if (Array.isArray(ASSETS.npcs)) {
		ASSETS.npcs = ASSETS.npcs.map((n) => {
			const out = { ...n };
			if (n.npcStats) out.stats = n.npcStats;
			if (n.npcPosition) out.position = n.npcPosition;
			if (n.npcInventory) out.inventory = n.npcInventory;
			if (n.npcQuests) out.quests = n.npcQuests;
			if (n.npcSkills) out.skills = n.npcSkills;
			if (n.npcShopType) out.shopType = n.npcShopType;
			return out;
		});
	}

	// Enemies: map enemyStats -> stats, enemyPosition -> position, enemyDrops -> deathDrops
	if (Array.isArray(ASSETS.enemies)) {
		ASSETS.enemies = ASSETS.enemies.map((e) => {
			const out = { ...e };
			if (e.enemyStats) out.stats = e.enemyStats;
			if (e.enemyPosition) out.position = e.enemyPosition;
			if (e.enemyDrops) out.deathDrops = e.enemyDrops;
			return out;
		});
	}

	// Dialogue: already loaded as ASSETS.dialogue[name]; ensure getDialogueTree still works
	return ASSETS;
}

export function connectToServer() {
	// placeholder for networking
	return true;
}

export function spawnPlayer(playerID) {
	const p = loadPlayer(playerID);
	if (!p) return null;
	p.instanceID = generateUUID();
	return p;
}

export function enterWorld(mapID) {
	// placeholder to set map-level state
	return true;
}

export function gameTick(deltaTime = 16) {
	// called periodically by engine
	return { tick: Date.now(), dt: deltaTime };
}

export function shutdownGame() {
	return true;
}

// Event handlers
export function onGameStart() {}
export function onPlayerJoin() {}
export function onPlayerLeave() {}
export function onServerDisconnect() {}
export function onWorldSync() {}

// Helpers
export function validateAssetSchemas() {
	return validateAssets(ASSETS).valid;
}

export function getAssetValidationErrors() {
	return validateAssets(ASSETS).errors;
}

export function deepCloneGameObject(obj) {
	return deepClone(obj);
}

export function generateUUID() {
	return genUUID();
}