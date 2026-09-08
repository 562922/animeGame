//imports
import fs from "fs";
import path from "path";

//Primary
export function loadJSON(filePath) {
  try {
    const raw = fs.readFileSync(filePath, "utf-8");
    const data = JSON.parse(raw);
    // Normalize common asset-prefixed fields to legacy shapes for compatibility
    function normalize(obj) {
      if (!obj || typeof obj !== 'object') return obj;
      // NPC normalization
      if (obj.npcStats) obj.stats = obj.npcStats;
      if (obj.npcPosition) obj.position = obj.npcPosition;
      if (obj.npcInventory) obj.inventory = obj.npcInventory;
      if (obj.npcQuests) obj.quests = obj.npcQuests;
      if (obj.npcSkills) obj.skills = obj.npcSkills;
      if (obj.npcShopType) obj.shopType = obj.npcShopType;
      if (obj.playerStats && !obj.stats) obj.stats = obj.playerStats;
      if (obj.playerInventory && !obj.inventory) obj.inventory = obj.playerInventory;
      if (obj.playerPosition && !obj.position) obj.position = obj.playerPosition;
      // Enemy normalization
      if (obj.enemyStats) obj.stats = obj.enemyStats;
      if (obj.enemyPosition) obj.position = obj.enemyPosition;
      if (obj.enemyDrops) obj.deathDrops = obj.enemyDrops;
      // Item normalization (keep existing keys but handle some variants)
      if (obj.itemStats && !obj.itemStats && obj.stats) obj.itemStats = obj.stats;
      return obj;
    }
    if (Array.isArray(data)) return data.map(normalize);
    return normalize(data);
  } catch (err) {
    console.error(`[JS] Failed to load JSON: ${filePath}`, err);
    return null;
  }
}
export function saveJSON(filePath, data) {
  try {
    const dir = path.dirname(filePath);
    fs.mkdirSync(dir, { recursive: true });

    fs.writeFileSync(
      filePath,
      JSON.stringify(data, null, 2),
      "utf-8"
    );
    return true;
  } catch (err) {
    console.error(`[JS] Failed to save JSON: ${filePath}`, err);
    return false;
  }
}


//Helpers
export function getTimeMS() {
  return Date.now();
}
export function generateUUID() {
  return crypto.randomUUID();
}
export function randomInt(min, max) {
  return Math.floor(Math.random() * (max - min + 1)) + min;
}
export function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}
export function deepClone(obj) {
  return JSON.parse(JSON.stringify(obj));
}
