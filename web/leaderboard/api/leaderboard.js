import { blobStore } from '../blob-store.js';
import { createHandler } from '../handler.js';

const handle = createHandler(blobStore);

export { handle as GET, handle as POST, handle as OPTIONS };
