import assert from 'node:assert/strict';
import { test } from 'node:test';
import { createAccountHandler } from '../account-handler.js';
import { NEW_PROGRESS, readProgress } from '../accounts.js';
import { memoryAccounts } from './memory-store.js';

const SITE = 'https://rhmahi.github.io';
const BOARD = { token: 'a'.repeat(32), times: [12.5, null, null, null, null] };
function setUp(now = Date.now) {
  const store = memoryAccounts();
  const handle = createAccountHandler(store, 'secret', now);
  const call = async (body, headers = {}) => {
    const response = await handle(new Request('http://localhost/api/account', { method: 'POST', headers: { origin: SITE, ...headers }, body: typeof body === 'string' ? body : JSON.stringify(body) }));
    return { status: response.status, headers: response.headers, ...await response.json() };
  };
  return { store, handle, call };
}

test('an account opens anywhere with its name and password', async () => {
  const { store, call } = setUp();
  const made = await call({ action: 'register', name: 'Rahat', password: 'pw 1' });
  assert.equal(made.status, 201);
  assert.equal(made.progress, NEW_PROGRESS);
  assert.equal(made.headers.get('access-control-allow-origin'), SITE);
  const saved = await call({ action: 'save', name: 'Rahat', session: made.session, progress: '450 4 210 1 2 0 0 3', board: BOARD });
  assert.equal(saved.status, 200);
  const there = await call({ action: 'login', name: 'rahat', password: 'pw 1' });
  assert.deepEqual([there.status, there.name, there.progress, there.board], [200, 'Rahat', '450 4 210 1 2 0 0 3 0', BOARD]);
  assert.equal(store.saves, 2, 'logging in writes nothing');
});

test('the password is neither stored nor sent back', async () => {
  const { store, call } = setUp();
  const made = await call({ action: 'register', name: 'driver1', password: 'my-secret-word' });
  const kept = JSON.stringify([...store.files]);
  assert.doesNotMatch(kept, /my-secret-word/);
  assert.equal(made.hash, undefined);
  assert.equal(made.salt, undefined);
});

test('a taken name, a wrong password and an unknown name are told apart', async () => {
  const { call } = setUp();
  await call({ action: 'register', name: 'driver1', password: 'pw' });
  assert.equal((await call({ action: 'register', name: 'DRIVER1', password: 'other' })).status, 409);
  assert.equal((await call({ action: 'login', name: 'driver1', password: 'PW' })).status, 401);
  assert.equal((await call({ action: 'login', name: 'nobody', password: 'pw' })).status, 404);
});

test('an account from before the server is created with its progress', async () => {
  const { call } = setUp();
  const first = await call({ action: 'login', name: 'old.player', password: 'pw', progress: '120 3 90 0 0 1 0 2', board: BOARD });
  assert.deepEqual([first.status, first.progress, first.board], [201, '120 3 90 0 0 1 0 2', BOARD]);
  const again = await call({ action: 'login', name: 'old.player', password: 'pw' });
  assert.deepEqual([again.status, again.progress], [200, '120 3 90 0 0 1 0 2']);
});

test('stars of the special rides are kept, also when an older page saves without them', async () => {
  const { call } = setUp();
  const { session } = await call({ action: 'register', name: 'driver1', password: 'pw' });
  const save = (progress) => call({ action: 'save', name: 'driver1', session, progress });
  const stored = async () => (await call({ action: 'login', name: 'driver1', password: 'pw' })).progress;
  await save('900 6 415 1 0 0 0 0 3105');
  assert.equal(await stored(), '900 6 415 1 0 0 0 0 3105');
  await save('950 6 415 1 0 0 0 2');
  assert.equal(await stored(), '950 6 415 1 0 0 0 2 3105');
  assert.equal((await save('950 6 415 1 0 0 0 2 4096')).status, 400);
  assert.equal(await stored(), '950 6 415 1 0 0 0 2 3105');
});

test('two people registering one name at once: one gets it', async () => {
  const { call } = setUp();
  const answers = await Promise.all(['a', 'b'].map((password) => call({ action: 'register', name: 'driver1', password })));
  assert.deepEqual(answers.map((a) => a.status).sort(), [201, 409]);
});

test('saving needs a session of that account, for a day', async () => {
  let time = 1e12;
  const { call } = setUp(() => time);
  const one = await call({ action: 'register', name: 'driver1', password: 'pw' });
  await call({ action: 'register', name: 'driver2', password: 'pw' });
  const save = (name, session) => call({ action: 'save', name, session, progress: '9 1 9 0 0 0 0 0' });
  assert.equal((await save('driver2', one.session)).status, 401);
  assert.equal((await save('driver1', undefined)).status, 401);
  assert.equal((await save('driver1', `${time * 2}.${one.session.split('.')[1]}`)).status, 401);
  assert.equal((await save('nobody', one.session)).status, 401);
  assert.equal((await save('driver1', one.session)).status, 200);
  time += 25 * 60 * 60 * 1000;
  assert.equal((await save('driver1', one.session)).status, 401);
});

test('saving the same progress again writes nothing', async () => {
  const { store, call } = setUp();
  const { session } = await call({ action: 'register', name: 'driver1', password: 'pw' });
  await call({ action: 'save', name: 'driver1', session, progress: NEW_PROGRESS });
  assert.equal(store.saves, 1);
});

test('guessing is stopped after ten wrong passwords', async () => {
  let time = 1e12;
  const { call } = setUp(() => time);
  await call({ action: 'register', name: 'driver1', password: 'pw' });
  for (let i = 0; i < 10; i++) assert.equal((await call({ action: 'login', name: 'driver1', password: `no${i}` })).status, 401);
  assert.equal((await call({ action: 'login', name: 'driver1', password: 'pw' })).status, 429);
  time += 11 * 60 * 1000;
  assert.equal((await call({ action: 'login', name: 'driver1', password: 'pw' })).status, 200);
});

test('refuses anything else', async () => {
  const { store, handle, call } = setUp();
  const good = { action: 'register', name: 'driver1', password: 'pw' };
  for (const bad of ['', 'null', '[]', '{', 'x'.repeat(3000), {}, { ...good, action: 'constructor' }, { ...good, name: 'a/../b' }, { ...good, name: 'ab' },
    { ...good, password: '' }, { ...good, password: 5 }, { ...good, password: 'x'.repeat(201) }, { ...good, board: { token: 'x', times: [] } }]) {
    assert.equal((await call(bad)).status, 400, JSON.stringify(bad));
  }
  for (const bad of ['', '1 2 3', '0 1 0 0 0 0 0 0 0 0', '0 1 0 0 0 0 0 0 4096', '0 0 0 0 0 0 0 0', '0 1 0 4 0 0 0 0', '0 7 0 0 0 0 0 0', '-1 1 0 0 0 0 0 0', null]) assert.throws(() => readProgress(bad), RangeError);
  assert.equal(store.saves, 0);
  assert.equal((await handle(new Request('http://localhost/', { method: 'GET' }))).status, 405);
});

test('a store that fails is a clear 503', async () => {
  const handle = createAccountHandler({ load() { throw new Error('down'); } }, 'secret');
  const response = await handle(new Request('http://localhost/', { method: 'POST', body: JSON.stringify({ action: 'login', name: 'driver1', password: 'pw' }) }));
  assert.equal(response.status, 503);
});
