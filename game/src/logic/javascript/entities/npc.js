import path from "path";
import { loadJSON } from "../utils.js";
import { loadPlayer, savePlayer } from "../player/player.js";
import { loadQuest, rewardQuest } from "../player/quest.js";

const NPCS_FILE = path.join(process.cwd(), "game", "assets", "NPC", "npcs.json");
const DIALOGUE_DIR = path.join(process.cwd(), "game", "assets", "NPC", "dialogue");

export function startDialogue(npcID, playerID) {
	const npcs = loadJSON(NPCS_FILE) || [];
	const npc = npcs.find((n) => n.npcID === npcID) || null;
	const tree = getDialogueTree(npcID);
	return { npc, tree };
}

export function advanceDialogue(dialogueID, choice) {
	// for now just return the node if present
	// dialogueID format: "Npc Name.path.to.node" or just "NpcName.key"
	const parts = String(dialogueID).split(".");
	if (parts.length === 0) return null;
	const npcName = parts.shift();
	const safeName = String(npcName).replace(/\s+/g, "_");
	const filePath = path.join(DIALOGUE_DIR, `${safeName}.json`);
	const dialogData = loadJSON(filePath) || {};
	let node = dialogData.dialogue || dialogData;
	for (const p of parts) {
		if (node[p] === undefined) return null;
		node = node[p];
	}
	return node;
}

export function endDialogue() {
	return true;
}

export function assignQuest(npcID, playerID) {
	const questList = loadQuest ? loadQuest() : null;
	const player = loadPlayer(playerID);
	if (!player) return false;
	player.quests = player.quests || { main: {}, side: {}, daily: {} };
	// naive: assign first quest from NPC's related quests in quests.json
	// We'll search quests.json for relatedNPCs containing the NPC name
	const quests = loadJSON(path.join(process.cwd(), "game", "assets", "PLAY", "quests.json")) || [];
	const npcs = loadJSON(NPCS_FILE) || [];
	const npc = npcs.find((n) => n.npcID === npcID);
	if (!npc) return false;
	const name = npc.npcName;
	const first = quests.find((q) => Array.isArray(q.relatedNPCs) && q.relatedNPCs.includes(name));
	if (!first) return false;
	const key = `q_${first.questID}`;
	player.quests.side[key] = { progress: 0, completed: false };
	savePlayer(player);
	return true;
}

//Event handlers
export function onDialogueStart() {}
export function onDialogueChoice() {}
export function onQuestAccepted() {}
export function onQuestCompleted() {}

export function getDialogueTree(npcID) {
	const npcs = loadJSON(NPCS_FILE) || [];
	const npc = npcs.find((n) => n.npcID === npcID);
	if (!npc) return null;
	const safeName = String(npc.npcName).replace(/\s+/g, "_");
	const filePath = path.join(DIALOGUE_DIR, `${safeName}.json`);
	const data = loadJSON(filePath) || null;
	if (!data) return null;
	return data.dialogue || data;
}

export function checkQuestCompletion(playerID, questID) {
	const player = loadPlayer(playerID);
	if (!player) return false;
	const key = `q_${questID}`;
	const has = (player.quests && player.quests.side && player.quests.side[key]) || null;
	return has && has.completed;
}