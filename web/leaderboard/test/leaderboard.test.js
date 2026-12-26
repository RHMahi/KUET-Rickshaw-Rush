import assert from 'node:assert/strict';
import { test } from 'node:test';
import { average, readSubmission, SHOWN, view, withResult } from '../board.js';
import { createHandler, idOf } from '../handler.js';
import { memoryStore } from './memory-store.js';

const URL_ = 'http://localhost/api/leaderboard';
const SITE = 'https://rhmahi.github.io';
const token = (n) => n.toString(16).padStart(32, '0');
const post = (body, origin = SITE) => new Request(URL_, {
  method: 'POST', headers: { origin }, body: typeof body === 'string' ? body : JSON.stringify(body),
});
const TIMES = [30, 20, 30, 25, 40]; // average 29

test('ranks by the average of the five times, lowest first', () => {
  let players = withResult([], 'a', 'Slow', [40, 40, 40, 39, 41], 1);
  players = withResult(players, 'b', 'Quick', TIMES, 2);
  const { players: rows, total } = view(players);
  assert.equal(total, 2);
  assert.deepEqual(rows.map((row) => [row.rank, row.name, row.average]), [[1, 'Quick', 29], [2, 'Slow', 40]]);
});

test('on a tie, whoever got there first stays ahead', () => {
  const players = withResult(withResult([], 'a', 'First', TIMES, 1), 'b', 'Second', TIMES, 2);
  assert.deepEqual(view(players).players.map((row) => row.name), ['First', 'Second']);
});

test('keeps the best time of every mission', () => {
  const players = withResult(withResult([], 'a', 'Mahi', TIMES, 1), 'a', 'Mahi', [20, 50, 30, 25, 39], 2);
  assert.deepEqual(players[0].times, [20, 20, 30, 25, 39]);
  assert.equal(average(players[0].times), 26.8);
  assert.equal(withResult(players, 'a', 'Mahi', TIMES, 3), players, 'a slower result changes nothing');
});

test('refuses anything that is not a real result', () => {
  const good = { token: token(1), name: 'Mahi', times: TIMES };
  assert.deepEqual(readSubmission(good), good);
  for (const bad of [
    null, {}, { ...good, token: 'short' }, { ...good, name: '' }, { ...good, name: '   ' }, { ...good, name: 'x'.repeat(21) },
    { ...good, name: '<b>hi</b>' }, { ...good, times: [30, 20, 30, 25] }, { ...good, times: [30, 20, 30, 25, '40'] },
    { ...good, times: [61, 20, 30, 25, 40] }, { ...good, times: [0, 20, 30, 25, 40] }, { ...good, times: [null, 20, 30, 25, 40] },
  ]) assert.throws(() => readSubmission(bad), RangeError, JSON.stringify(bad));
});

test('accepts the names of older accounts', () => {
  for (const name of ['রিকশা মামা', 'Gate er Guard', 'a']) assert.equal(readSubmission({ token: token(1), name, times: TIMES }).name, name);
});

test('POST adds a result and answers with the list and the own row', async () => {
  const store = memoryStore();
  const handle = createHandler(store);
  const response = await handle(post({ token: token(1), name: 'Mahi', times: TIMES }));
  assert.equal(response.status, 200);
  assert.equal(response.headers.get('access-control-allow-origin'), SITE);
  const body = await response.json();
  assert.equal(body.you.rank, 1);
  assert.equal(body.you.id, idOf(token(1)));
  assert.ok(!JSON.stringify([body, store.players]).includes(token(1)), 'the token stays secret');
  await handle(post({ token: token(1), name: 'Mahi', times: TIMES }));
  assert.equal(store.saves, 1, 'the same result is not saved twice');
});

test('nobody can change the row of another player with the same name', async () => {
  const store = memoryStore();
  const handle = createHandler(store);
  await handle(post({ token: token(1), name: 'Mahi', times: TIMES }));
  await handle(post({ token: token(2), name: 'Mahi', times: [50, 50, 50, 40, 60] }));
  assert.deepEqual(store.players.map((player) => player.times[0]), [30, 50]);
});

test('results sent at the same moment are all kept', async () => {
  const store = memoryStore();
  const handle = createHandler(store);
  const sent = await Promise.all([1, 2, 3, 4].map((n) => handle(post({ token: token(n), name: `P${n}`, times: [30 + n, 20, 30, 25, 40] }))));
  assert.deepEqual(sent.map((response) => response.status), [200, 200, 200, 200]);
  assert.equal(store.players.length, 4);
});

test('GET lists the top and the total', async () => {
  const many = Array.from({ length: SHOWN + 5 }, (_, i) => ({ id: `p${i}`, name: `P${i}`, times: [30 + i / 10, 20, 30, 25, 40], since: i }));
  const response = await createHandler(memoryStore(many))(new Request(URL_, { headers: { origin: SITE } }));
  const body = await response.json();
  assert.equal(body.players.length, SHOWN);
  assert.equal(body.total, SHOWN + 5);
  assert.match(response.headers.get('cache-control'), /s-maxage/);
  assert.equal(response.headers.get('access-control-allow-origin'), '*', 'the cached answer works for every visitor');
});

test('bad requests, other sites and a broken store get a clean answer', async (t) => {
  t.mock.method(console, 'error', () => {});
  const handle = createHandler(memoryStore());
  assert.equal((await handle(post('not json'))).status, 400);
  assert.equal((await handle(post('x'.repeat(5000)))).status, 400);
  assert.equal((await handle(post({}, 'https://example.com'))).headers.get('access-control-allow-origin'), null);
  assert.equal((await handle(new Request(URL_, { method: 'DELETE' }))).status, 405);
  assert.equal((await handle(new Request(URL_, { method: 'OPTIONS' }))).status, 204);
  const broken = createHandler({ load: async () => { throw new Error('secret detail'); } });
  const response = await broken(new Request(URL_));
  assert.equal(response.status, 503);
  assert.ok(!(await response.text()).includes('secret'));
});
