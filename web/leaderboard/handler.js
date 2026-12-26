import { createHash } from 'node:crypto';
import { readSubmission, view, withResult } from './board.js';

const ORIGINS = /^(https:\/\/rhmahi\.github\.io|http:\/\/localhost(:\d+)?)$/;
const MAX_BODY = 1000;
const TRIES = 6;

// Players are listed under a one-way hash, so the list never gives a token away
export const idOf = (token) => createHash('sha256').update(token).digest('hex').slice(0, 24);

/**
 * GET lists the players; POST { token, name, times } adds a result.
 * `store` has load() -> { players, version } and save(players, version) -> false
 * when someone else saved in between.
 */
export function createHandler(store, now = Date.now) {
  function reply(request, status, body, headers = {}) {
    const origin = request.headers.get('origin');
    return new Response(body === null ? null : JSON.stringify(body), {
      status,
      headers: {
        'Content-Type': 'application/json; charset=utf-8',
        'X-Content-Type-Options': 'nosniff',
        'Cache-Control': 'no-store',
        ...(ORIGINS.test(origin ?? '') && { 'Access-Control-Allow-Origin': origin }),
        ...headers,
      },
    });
  }

  async function add(request) {
    const text = await request.text();
    let result;
    try {
      if (text.length > MAX_BODY) throw new RangeError('too long');
      result = readSubmission(JSON.parse(text));
    } catch {
      return reply(request, 400, { error: 'That result could not be read.' });
    }
    const id = idOf(result.token);
    for (let i = 0; i < TRIES; i++) {
      const { players, version } = await store.load();
      const next = withResult(players, id, result.name, result.times, now());
      if (next === players || await store.save(next, version)) return reply(request, 200, view(next, id));
      await new Promise((resolve) => setTimeout(resolve, 50 + Math.random() * 150 * (i + 1)));
    }
    return reply(request, 503, { error: 'The leaderboard is busy. Try again in a moment.' });
  }

  return async function handle(request) {
    try {
      if (request.method === 'OPTIONS') {
        return reply(request, 204, null, {
          'Access-Control-Allow-Methods': 'GET, POST', 'Access-Control-Allow-Headers': 'Content-Type', 'Access-Control-Max-Age': '86400',
        });
      }
      if (request.method === 'POST') return await add(request);
      if (request.method !== 'GET') return reply(request, 405, { error: 'Use GET or POST.' });
      const { players } = await store.load();
      // Vercel's CDN shares this answer between visitors for 30 s, so it must suit every origin
      return reply(request, 200, view(players), {
        'Access-Control-Allow-Origin': '*',
        'Cache-Control': 'public, max-age=0, s-maxage=30, stale-while-revalidate=300',
      });
    } catch (error) {
      console.error('[leaderboard]', error);
      return reply(request, 503, { error: 'The leaderboard is not available right now.' });
    }
  };
}
