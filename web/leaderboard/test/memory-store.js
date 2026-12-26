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

export function memoryAccounts() {
  const files = new Map();
  let version = 0;
  return {
    files,
    saves: 0,
    async load(key) { await null; const file = files.get(key); return file ? { account: structuredClone(file.account), version: file.version } : { account: null, version: null }; },
    async save(key, account, from) {
      await null;
      if ((files.get(key)?.version ?? null) !== from) return false;
      files.set(key, { account: structuredClone(account), version: ++version });
      this.saves++;
      return true;
    },
  };
}
