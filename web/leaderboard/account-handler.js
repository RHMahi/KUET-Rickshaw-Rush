import {
  createSessions, hashOf, keyOf, newAccount, NEW_PROGRESS, readBoard, readName, readPassword, readProgress, same, withStars,
} from './accounts.js';
import { reply } from './reply.js';

const MAX_BODY = 2000;
const WINDOW = 10 * 60 * 1000;
const WRONG_TRIES = 10;     // per account
const NEW_ACCOUNTS = 20;    // per address

/** Counts per key over ten minutes. Each server instance has its own, so it only slows guessing down. */
function createLimit(most, now) {
  const seen = new Map();
  const current = (key) => {
    const entry = seen.get(key);
    if (entry && entry.until > now()) return entry;
    if (seen.size > 5000) seen.clear();
    const fresh = { count: 0, until: now() + WINDOW };
    seen.set(key, fresh);
    return fresh;
  };
  return { reached: (key) => current(key).count >= most, add: (key) => { current(key).count++; }, clear: (key) => seen.delete(key) };
}

/**
 * POST { action, name, ... }:
 *   register  password, board          a new account; 409 when the name is taken
 *   login     password, progress       200 with the account; 401 wrong password; 404 no such account.
 *             "progress" is that of the same account in the player's browser: accounts
 *             from before this server are created with it.
 *   save      session, progress, board
 * `store` has load(key) -> { account, version } (account null when there is none) and
 * save(key, account, version) -> false when someone else saved in between.
 */
export function createAccountHandler(store, secret, now = Date.now) {
  const sessions = createSessions(secret, now);
  const wrong = createLimit(WRONG_TRIES, now);
  const created = createLimit(NEW_ACCOUNTS, now);
  const open = (request, status, account) =>
    reply(request, status, { name: account.name, progress: account.progress, board: account.board, session: sessions.open(account) });

  async function create(request, name, password, progress, board) {
    const address = request.headers.get('x-forwarded-for')?.split(',')[0].trim() ?? '';
    if (created.reached(address)) return reply(request, 429, { error: 'Too many new accounts. Try again in a few minutes.' });
    const account = await newAccount(name, password, progress, board, now());
    if (!await store.save(keyOf(name), account, null)) return reply(request, 409, { error: 'That username is taken.' });
    created.add(address);
    return open(request, 201, account);
  }

  async function register(request, input) {
    const name = readName(input.name), password = readPassword(input.password), board = readBoard(input.board);
    const { account } = await store.load(keyOf(name));
    if (account) return reply(request, 409, { error: 'That username is taken.' });
    return create(request, name, password, NEW_PROGRESS, board);
  }

  async function login(request, input) {
    const name = readName(input.name), password = readPassword(input.password), key = keyOf(name);
    if (wrong.reached(key)) return reply(request, 429, { error: 'Too many tries. Wait a few minutes.' });
    const { account } = await store.load(key);
    if (!account) {
      if (!input.progress) return reply(request, 404, { error: 'There is no such account.' });
      return create(request, name, password, readProgress(input.progress), readBoard(input.board));
    }
    if (!same(await hashOf(password, account.salt), account.hash)) {
      wrong.add(key);
      return reply(request, 401, { error: 'Wrong password.' });
    }
    wrong.clear(key);
    return open(request, 200, account);
  }

  async function save(request, input) {
    const key = keyOf(readName(input.name)), progress = readProgress(input.progress), board = readBoard(input.board);
    for (let i = 0; i < 3; i++) {
      const { account, version } = await store.load(key);
      if (!account || !sessions.isOpen(account, input.session)) return reply(request, 401, { error: 'Log in again.' });
      const next = { ...account, progress: withStars(progress, account.progress), board: board ?? account.board, saved: now() };
      if (JSON.stringify([account.progress, account.board]) === JSON.stringify([next.progress, next.board])
        || await store.save(key, next, version)) return reply(request, 200, { saved: true });
    }
    return reply(request, 503, { error: 'Busy. Try again in a moment.' });
  }

  const actions = { register, login, save };
  return async function handle(request) {
    try {
      if (request.method === 'OPTIONS') {
        return reply(request, 204, null, {
          'Access-Control-Allow-Methods': 'POST', 'Access-Control-Allow-Headers': 'Content-Type', 'Access-Control-Max-Age': '86400',
        });
      }
      if (request.method !== 'POST') return reply(request, 405, { error: 'Use POST.' });
      const text = await request.text();
      let input = null;
      try { input = text.length <= MAX_BODY ? JSON.parse(text) : null; } catch { /* answered below */ }
      const action = Object.hasOwn(actions, input?.action ?? '') ? actions[input.action] : null;
      if (!action) return reply(request, 400, { error: 'That request could not be read.' });
      return await action(request, input);
    } catch (error) {
      if (error instanceof RangeError) return reply(request, 400, { error: 'That request could not be read.' });
      console.error('[accounts]', error.name, error.message); // never the request: it holds a password
      return reply(request, 503, { error: 'Accounts are not available right now.' });
    }
  };
}
