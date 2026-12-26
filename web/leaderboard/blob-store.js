import { BlobPreconditionFailedError, get, put } from '@vercel/blob';

const FILE = 'leaderboard.json';

/** Keeps the list as one private JSON file in Vercel Blob. */
export const blobStore = {
  async load() {
    const file = await get(FILE, { access: 'private', useCache: false });
    if (!file) return { players: [], version: null };
    return { players: await new Response(file.stream).json(), version: file.blob.etag };
  },

  // The write only goes through if nobody saved since load()
  async save(players, version) {
    try {
      await put(FILE, JSON.stringify(players), {
        access: 'private',
        contentType: 'application/json',
        addRandomSuffix: false,
        ...(version ? { allowOverwrite: true, ifMatch: version } : { allowOverwrite: false }),
      });
      return true;
    } catch (error) {
      if (error instanceof BlobPreconditionFailedError || (!version && /already exists/i.test(error.message))) return false;
      throw error;
    }
  },
};
