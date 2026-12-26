/** The same contract as blob-store.js, in memory. For tests and trying the page locally. */
export function memoryStore(players = []) {
  let version = 0;
  return {
    get players() { return players; },
    saves: 0,
    async load() { await null; return { players: structuredClone(players), version }; },
    async save(next, from) {
      await null;
      if (from !== version) return false;
      players = structuredClone(next);
      version++;
      this.saves++;
      return true;
    },
  };
}
