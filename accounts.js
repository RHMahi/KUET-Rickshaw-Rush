// Online accounts. The game keeps accounts in its users.txt; this sends them to
// the server in leaderboard/ too, so that a username and password work in every
// browser and on every device. The game asks through backend/Accounts.cpp.
const Accounts = (() => {
  const API = 'https://kuet-rickshaw-rush.vercel.app/api/account';
  const SAVE_KEY = 'kuet-rickshaw-rush/synced'; // { username: the progress the server had last }
  const SAVE_AFTER = 10000;                     // the server's free plan has few writes a month
  const RETRY_AFTER = 60000;

  // In the order of OnlineAccounts::Answer
  const Answer = { Waiting: 0, Ok: 1, WrongPassword: 2, NoAccount: 3, NameTaken: 4, TooManyTries: 5, Unreachable: 6 };
  const BY_STATUS = { 200: Answer.Ok, 201: Answer.Ok, 400: Answer.NoAccount, 401: Answer.WrongPassword, 404: Answer.NoAccount, 409: Answer.NameTaken, 429: Answer.TooManyTries };

  let answer = Answer.Waiting;
  let account = '';       // "username progress" of an Ok answer
  let session = null;     // { name, key, sent, entered } while someone is logged in online
  let timer = 0;

  let synced = {};
  try { synced = JSON.parse(localStorage.getItem(SAVE_KEY)) ?? {}; } catch { /* storage blocked */ }

  function remember(name, progress) {
    synced[name] = progress;
    try { localStorage.setItem(SAVE_KEY, JSON.stringify(synced)); } catch { /* storage blocked */ }
  }
  function post(body, options) {
    return fetch(API, { method: 'POST', body: JSON.stringify(body), signal: AbortSignal.timeout(15000), ...options });
  }

  // Progress from before the special rides has no stars at the end
  const full = (progress) => (progress.split(' ').length === 8 ? `${progress} 0` : progress);
  // The better of two results for each of the six rides, two bits each
  function bestStars(a, b) {
    let stars = 0;
    for (let ride = 0; ride < 12; ride += 2) stars |= Math.max((a >> ride) & 3, (b >> ride) & 3) << ride;
    return stars;
  }

  // Progress made here that never reached the server is added to what the server has
  function merge(here, there, name) {
    const known = full(synced[name] ?? '');
    if (!here || full(here) === known) return there;
    const mine = full(here).split(' ').map(Number), theirs = there.split(' ').map(Number);
    const best = theirs.map((n, i) => Math.max(n, mine[i]));
    if (known === there) best[0] = mine[0]; // the server has nothing new, so spent TK stay spent
    best[7] = mine[7]; // paint is a choice, not a level
    best[8] = bestStars(mine[8], theirs[8]);
    return best.join(' ');
  }

  async function ask(registering, name, password, progress) {
    const board = Leaderboard.timesOf(name);
    let response = null;
    try {
      response = await post(registering ? { action: 'register', name, password } : { action: 'login', name, password, progress, board });
      if (!response.ok) throw new Error(`The account server answered ${response.status}`);
      const found = await response.json();
      found.progress = full(found.progress);
      session = { name: found.name, key: found.session, sent: stateOf(found.progress, found.board?.times) };
      Leaderboard.adopt(found.name, found.board);
      account = `${found.name} ${merge(progress, found.progress, found.name)}`;
      remember(found.name, found.progress);
      return Answer.Ok;
    } catch (error) {
      console.warn('[accounts]', error.message);
      const why = BY_STATUS[response?.status] ?? Answer.Unreachable;
      if (response?.ok) return Answer.Unreachable;
      if (why === Answer.WrongPassword && progress) Leaderboard.say('Someone else has this username online. This account works only in this browser.');
      else if (why === Answer.Unreachable && (progress || registering)) Leaderboard.say('No connection to the account server. Your progress stays in this browser for now.');
      return why;
    }
  }

  // ---- Saving ----

  const stateOf = (progress, times) => `${progress}|${times ?? ''}`;

  function progressOf(name) {
    try {
      const line = FS.readFile('/game/users.txt', { encoding: 'utf8' }).split('\n').find((text) => text.startsWith(`${name} `));
      return line?.trim().split(/\s+/).slice(2).join(' ') ?? '';
    } catch { return ''; }
  }
  function unsaved() {
    if (!session?.entered) return null;
    const progress = progressOf(session.name), board = Leaderboard.timesOf(session.name);
    const state = stateOf(progress, board?.times);
    return progress && state !== session.sent ? { progress, board, state } : null;
  }
  async function save(options) {
    clearTimeout(timer);
    timer = 0;
    const mine = session, news = unsaved();
    if (!news) return;
    const before = mine.sent;
    mine.sent = news.state; // so that a second call doesn't send it again
    try {
      const response = await post({ action: 'save', name: mine.name, session: mine.key, progress: news.progress, board: news.board }, options);
      if (response.status === 401 && session === mine) session = null; // a day has passed: saved at the next login
      if (!response.ok) throw new Error(`The account server answered ${response.status}`);
      remember(mine.name, news.progress);
    } catch (error) {
      console.warn('[accounts]', error.message);
      mine.sent = before;
      if (session === mine) timer = setTimeout(save, RETRY_AFTER);
    }
  }

  // The page may be gone in a moment, or the phone locked
  function saveNow() { save({ keepalive: true, signal: undefined }); }
  addEventListener('pagehide', saveNow);
  document.addEventListener('visibilitychange', () => { if (document.hidden) saveNow(); });

  return {
    // For backend/Accounts.cpp
    ask(registering, name, password, progress) {
      answer = Answer.Waiting;
      ask(registering, name, password, progress).then((result) => { answer = result; });
    },
    get answer() { return answer; },
    get account() { return account; },
    // Called twice a second
    check() {
      if (!session) return;
      if (Leaderboard.username() === session.name) {
        session.entered = true;
        if (!timer && unsaved()) timer = setTimeout(save, SAVE_AFTER);
      } else if (session.entered) { // logged out
        save();
        session = null;
      }
    },
  };
})();
