// The rules of the leaderboard, without any storage or network code.
//
// A player is ranked by the average of their best time in each of the five
// missions, lowest first. Only players who finished all five are listed.

export const MISSIONS = 5;
export const SHOWN = 100;   // rows the page gets
export const KEPT = 2000;   // rows the store keeps

// The game's own time limits, and times that not even a fully upgraded rickshaw
// could reach in a straight line. Anything outside is not a real result.
const LONGEST = [60, 50, 55, 40, 70];
const SHORTEST = [0.7, 0.4, 0.8, 0.7, 1.2];

const ROUND = (seconds) => Math.round(seconds * 100) / 100;

/** Checks one submission. Returns { token, name, times } or throws a RangeError. */
export function readSubmission(input) {
  const { token, name, times } = input ?? {};
  if (typeof token !== 'string' || !/^[0-9a-f]{32}$/.test(token)) throw new RangeError('bad token');
  if (typeof name !== 'string') throw new RangeError('bad name');
  const shown = name.normalize('NFC').trim();
  // New accounts allow A-Z a-z 0-9 _ . - only; older ones may hold other letters
  if (!/^[\p{L}\p{M}\p{N}_. -]{1,20}$/u.test(shown)) throw new RangeError('bad name');
  if (!Array.isArray(times) || times.length !== MISSIONS) throw new RangeError('bad times');
  times.forEach((seconds, i) => {
    if (typeof seconds !== 'number' || !(seconds >= SHORTEST[i] && seconds <= LONGEST[i])) throw new RangeError('bad times');
  });
  return { token, name: shown, times: times.map(ROUND) };
}

export function average(times) {
  return ROUND(times.reduce((sum, seconds) => sum + seconds, 0) / times.length);
}

const exact = (player) => player.times.reduce((sum, seconds) => sum + seconds, 0);

/** Fastest average first; on a tie, whoever got there first. */
export function sorted(players) {
  return [...players].sort((a, b) => exact(a) - exact(b) || a.since - b.since);
}

/**
 * Adds a result to the list, keeping the better time for every mission.
 * Returns the same list when nothing got better, so callers can skip saving.
 */
export function withResult(players, id, name, times, now) {
  const old = players.find((player) => player.id === id);
  if (!old) return sorted([...players, { id, name, times, since: now }]).slice(0, KEPT);
  const best = old.times.map((seconds, i) => Math.min(seconds, times[i]));
  if (best.every((seconds, i) => seconds === old.times[i])) return players;
  return sorted(players.map((player) => (player === old ? { id, name, times: best, since: now } : player)));
}

/** What the page shows: the top of the list and, further down, the player's own row. */
export function view(players, id) {
  const rows = sorted(players).map((player, i) => ({
    rank: i + 1, id: player.id, name: player.name, average: average(player.times), times: player.times,
  }));
  return { total: rows.length, players: rows.slice(0, SHOWN), you: rows.find((row) => row.id === id) ?? null };
}
