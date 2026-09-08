const assetPaths = {
  items: '../assets/ITEM/items.json',
  enemies: '../assets/PLAY/enemies.json',
  maps: '../assets/PLAY/maps.json',
  dungeons: '../assets/ROOMS/dungeon.json'
};

export async function loadFloorOneContent() {
  const entries = await Promise.all(Object.entries(assetPaths).map(async ([key, url]) => {
    const response = await fetch(url);
    if (!response.ok) throw new Error(`${key} asset failed: ${response.status}`);
    return [key, await response.json()];
  }));
  return Object.fromEntries(entries);
}

export function createEquipmentModel(items = []) {
  const byId = new Map(items.map((item) => [item.itemID, item]));
  return {
    byId,
    stats(equipment = {}) {
      return Object.values(equipment).reduce((total, itemId) => {
        const item = byId.get(itemId);
        for (const [key, value] of Object.entries(item?.itemStats || {})) total[key] = (total[key] || 0) + value;
        return total;
      }, {});
    }
  };
}

export function createDungeonProgression(dungeons = []) {
  return {
    floor: 1,
    rooms: dungeons[0]?.rooms || [],
    roomIndex: 0,
    bossUnlocked: false,
    bossDefeated: false,
    advance() { this.roomIndex = Math.min(this.rooms.length - 1, this.roomIndex + 1); return this.rooms[this.roomIndex]; },
    enterBoss() { this.bossUnlocked = true; return this.bossUnlocked; }
  };
}
