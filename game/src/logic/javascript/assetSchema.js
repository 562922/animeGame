const COLLECTION_RULES = {
	items: ["itemID", "itemName"],
	skills: ["skillName"],
	npcs: ["npcID", "npcName", "stats", "position"],
	enemies: ["enemyID", "enemyName", "stats", "position"],
	maps: ["mapID", "mapName", "mapDimensions"],
	quests: ["questID", "questName", "questObjectives", "questRewards"],
	dungeon: ["dungeonID", "rooms"]
};

export function validateAssets(assets = {}) {
	const errors = [];

	for (const [collection, requiredFields] of Object.entries(COLLECTION_RULES)) {
		const entries = assets[collection];
		if (!Array.isArray(entries)) {
			errors.push(`${collection} must be an array`);
			continue;
		}

		entries.forEach((entry, index) => {
			if (!entry || typeof entry !== "object") {
				errors.push(`${collection}[${index}] must be an object`);
				return;
			}
			for (const field of requiredFields) {
				if (entry[field] === undefined || entry[field] === null) {
					errors.push(`${collection}[${index}] is missing ${field}`);
				}
			}
		});
	}

	return { valid: errors.length === 0, errors };
}
