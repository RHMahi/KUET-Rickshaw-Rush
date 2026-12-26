import { BlobPreconditionFailedError, get, put } from '@vercel/blob';

async function read(path) {
  const file = await get(path, { access: 'private', useCache: false });
  return file ? { content: await new Response(file.stream).json(), version: file.blob.etag } : { content: null, version: null };
}

// The write only goes through if nobody saved since read(); without a version, only if the file is new
async function write(path, content, version) {
  try {
    await put(path, JSON.stringify(content), {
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
}

/** Keeps the leaderboard as one private JSON file in Vercel Blob. */
export const blobStore = {
  async load() {
    const { content, version } = await read('leaderboard.json');
    return { players: content ?? [], version };
  },
  save: (players, version) => write('leaderboard.json', players, version),
};

/** Keeps every account as a private JSON file of its own. */
export const accountStore = {
  async load(key) {
    const { content, version } = await read(`accounts/${key}.json`);
    return { account: content, version };
  },
  save: (key, account, version) => write(`accounts/${key}.json`, account, version),
};
