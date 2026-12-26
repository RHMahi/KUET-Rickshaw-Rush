// Player accounts, so that a username and password work in every browser.
//
// One account: { name, salt, hash, progress, board, created, saved }
//   progress  the numbers of the game's users.txt line, as text; accounts saved
//             before the special rides have eight, without the stars at the end
//   board     { token, times } of the leaderboard, or null
// Passwords are never stored, only a salted scrypt hash.
import { createHmac, randomBytes, scrypt, timingSafeEqual } from 'node:crypto';
import { promisify } from 'node:util';
import { MISSIONS } from './board.js';

const COST = { N: 32768, r: 8, p: 1, maxmem: 64 * 1024 * 1024 };
const SESSION = 24 * 60 * 60 * 1000;
export const NEW_PROGRESS = '0 1 0 0 0 0 0 0 0';
// Highest TK, unlocked mission, score, gears, tank, body, turbo, paint and the
// stars of the six special rides (two bits each)
const HIGHEST = [1e8, 6, 1e8, 3, 3, 3, 1, 4, 4095];

const stretch = promisify(scrypt);
export const hashOf = async (password, salt) => (await stretch(password, Buffer.from(salt, 'hex'), 32, COST)).toString('hex');
export const same = (a, b) => a.length === b.length && timingSafeEqual(Buffer.from(a), Buffer.from(b));

export const readName = (name) => {
  if (typeof name !== 'string' || !/^[A-Za-z0-9_.-]{3,20}$/.test(name)) throw new RangeError('bad name');
  return name;
};
export const keyOf = (name) => name.toLowerCase(); // "Rahat" and "rahat" are one account

export function readPassword(password) {
  if (typeof password !== 'string' || !password || password.length > 200) throw new RangeError('bad password');
  return password;
}

/** Eight or nine whole numbers in their ranges, or a RangeError. */
export function readProgress(text) {
  const numbers = typeof text === 'string' && /^\d{1,9}( \d{1,9}){7,8}$/.test(text) ? text.split(' ').map(Number) : [];
  if (!numbers.length || numbers.some((n, i) => n > HIGHEST[i]) || numbers[1] < 1) throw new RangeError('bad progress');
  return numbers.join(' ');
}
/** A page from before the special rides sends no stars: the account keeps those it has. */
export const withStars = (progress, stored) =>
  (progress.split(' ').length < HIGHEST.length ? [...progress.split(' '), ...stored.split(' ').slice(HIGHEST.length - 1)].join(' ') : progress);

export function readBoard(board) {
  if (board === null || board === undefined) return null;
  const { token, times } = board;
  if (typeof token !== 'string' || !/^[0-9a-f]{32}$/.test(token)) throw new RangeError('bad token');
  if (!Array.isArray(times) || times.length !== MISSIONS) throw new RangeError('bad times');
  if (times.some((t) => t !== null && !(typeof t === 'number' && t > 0 && t < 1000))) throw new RangeError('bad times');
  return { token, times };
}

export async function newAccount(name, password, progress, board, now) {
  const salt = randomBytes(16).toString('hex');
  return { name, salt, hash: await hashOf(password, salt), progress, board, created: now, saved: now };
}

/** Sessions are signed instead of stored: logging in must not cost a write. */
export function createSessions(secret, now) {
  const sign = (text) => createHmac('sha256', secret).update(`session:${text}`).digest('hex');
  return {
    open(account) {
      const until = now() + SESSION;
      return `${until}.${sign(`${keyOf(account.name)}:${account.salt}:${until}`)}`;
    },
    isOpen(account, session) {
      const [until, signature] = typeof session === 'string' ? session.split('.') : [];
      return Number(until) > now() && !!signature && same(signature, sign(`${keyOf(account.name)}:${account.salt}:${until}`));
    },
  };
}
