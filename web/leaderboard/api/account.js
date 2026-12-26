import { createHash } from 'node:crypto';
import { accountStore } from '../blob-store.js';
import { createAccountHandler } from '../account-handler.js';

// Sessions are signed with a key made from the store's own secret, so there is no second one to manage
const secret = process.env.BLOB_READ_WRITE_TOKEN;
if (!secret) throw new Error('BLOB_READ_WRITE_TOKEN is missing');
const handle = createAccountHandler(accountStore, createHash('sha256').update(`accounts:${secret}`).digest());

export { handle as POST, handle as OPTIONS };
