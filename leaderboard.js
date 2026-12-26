// Online leaderboard. The game prints the time of every finished mission on its
// console; the best ones are kept in this browser and sent to the server in
// leaderboard/ once all five missions have one.
const Leaderboard = (() => {
  const API = 'https://kuet-rickshaw-rush.vercel.app/api/leaderboard';
  const SAVE_KEY = 'kuet-rickshaw-rush/leaderboard';
  const MISSIONS = 5;

  // ---- What this browser remembers: { username: { token, times, sent, sentAt, you } } ----

  let saved = {};
  function readSaved(text) {
    try { saved = JSON.parse(text) ?? {}; } catch { saved = {}; }
  }
  try { readSaved(localStorage.getItem(SAVE_KEY)); } catch { /* storage blocked: only this visit */ }
  addEventListener('storage', (event) => { if (event.key === SAVE_KEY) readSaved(event.newValue); });

  function store() {
    try { localStorage.setItem(SAVE_KEY, JSON.stringify(saved)); } catch { /* storage blocked */ }
  }
  function username() {
    return Module._web_username ? Module.UTF8ToString(Module._web_username()) : '';
  }
  function entryOf(name) {
    if (!name || !Object.hasOwn(saved, name)) return null;
    return saved[name];
  }
  function newEntry(name) {
    const token = [...crypto.getRandomValues(new Uint8Array(16))].map((byte) => byte.toString(16).padStart(2, '0')).join('');
    saved[name] = { token, times: Array(MISSIONS).fill(null), sent: null, sentAt: 0, you: null };
    return saved[name];
  }
  const isComplete = (entry) => entry.times.every((time) => time !== null);
  const isUnsent = (entry) => isComplete(entry) && entry.sent !== entry.times.join();

  // ---- Server ----

  async function ask(url, options) {
    const response = await fetch(url, { ...options, signal: AbortSignal.timeout(12000) });
    if (!response.ok) throw new Error(`The leaderboard answered ${response.status}`);
    return response.json();
  }
  async function send(name, entry) {
    const times = [...entry.times];
    // Older accounts may have names the list doesn't take as they are
    const shown = name.normalize('NFC').replace(/[^\p{L}\p{M}\p{N}_. -]/gu, '').slice(0, 20).trim() || 'Player';
    const board = await ask(API, { method: 'POST', body: JSON.stringify({ token: entry.token, name: shown, times }) });
    entry.sent = times.join();
    entry.sentAt = Date.now();
    entry.you = board.you;
    store();
    return board;
  }
  function load(entry) {
    // The server's answers are cached for a few minutes; skip that right after sending a time
    const fresh = entry && Date.now() - entry.sentAt < 600000;
    return ask(fresh ? `${API}?after=${entry.sentAt}` : API);
  }

  // ---- Button, list and message ----

  const button = document.createElement('button');
  button.type = 'button';
  button.className = 'key';
  button.id = 'leaderboard-open';
  button.setAttribute('aria-label', 'Leaderboard');
  button.innerHTML = `
    <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M7 4h10v6a5 5 0 0 1-10 0zM7 5.5H3.5V7A3.5 3.5 0 0 0 7 10.5M17 5.5h3.5V7a3.5 3.5 0 0 1-3.5 3.5M12 15v4M8 20h8"/></svg>
    <span>Leaderboard</span>`;
  document.querySelector('.controls-bar').prepend(button);

  const dialog = document.createElement('dialog');
  dialog.id = 'leaderboard';
  dialog.className = 'plate';
  dialog.setAttribute('aria-labelledby', 'leaderboard-title');
  dialog.innerHTML = `
    <header>
      <h2 id="leaderboard-title">Leaderboard</h2>
      <svg class="lettering" viewBox="0 0 150 50" aria-hidden="true" font-size="33"><text x="7" y="37">সেরা চালক</text><text x="5" y="34">সেরা চালক</text></svg>
      <button type="button" class="close" aria-label="Close"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M6 6l12 12M18 6 6 18"/></svg></button>
      <p>Average of your best time in all 5 missions. The lowest average is first.</p>
    </header>
    <div class="list" tabindex="0">
      <table>
        <thead><tr><th scope="col">Rank</th><th scope="col">Player</th><th scope="col">Avg time</th></tr></thead>
        <tbody></tbody>
      </table>
      <p class="status" role="status"></p>
      <button type="button" class="enamel retry" hidden>Try again</button>
    </div>
    <footer>
      <ol></ol>
      <p></p>
    </footer>`;
  const toast = document.createElement('p');
  toast.id = 'leaderboard-toast';
  toast.setAttribute('role', 'status');
  toast.hidden = true;
  document.body.append(dialog, toast);

  const find = (selector) => dialog.querySelector(selector);
  const seconds = (time) => `${time.toFixed(2)} s`;

  function addRow(row, isYou) {
    const tr = document.createElement('tr');
    if (isYou) tr.className = 'you';
    if (row.rank <= 3) tr.dataset.rank = row.rank;
    for (const text of [row.rank, row.name, seconds(row.average)]) {
      const td = document.createElement('td');
      td.textContent = text; // names come from other players: never as HTML
      tr.append(td);
    }
    if (row.rank <= 3) {
      const flower = document.createElement('span');
      flower.className = 'flower';
      flower.textContent = row.rank;
      tr.firstChild.replaceChildren(flower);
    }
    if (isYou) {
      const tag = document.createElement('span');
      tag.className = 'tag';
      tag.textContent = 'You';
      tr.children[1].append(' ', tag);
    }
    find('tbody').append(tr);
    return tr;
  }

  function showBoard(board, you) {
    find('tbody').replaceChildren();
    let own = null;
    for (const row of board.players) {
      const tr = addRow(row, row.id === you?.id);
      if (row.id === you?.id) own = tr;
    }
    if (you && !own) own = addRow(you, true); // below the part of the list that is shown
    find('table').hidden = !board.players.length;
    find('.status').textContent = board.players.length ? '' : 'Nobody has finished all 5 missions yet. Be the first!';
    own?.scrollIntoView({ block: 'nearest' });
  }

  function showOwnTimes(name, entry) {
    const times = entry?.times ?? Array(MISSIONS).fill(null);
    find('ol').replaceChildren(...times.map((time, i) => {
      const li = document.createElement('li');
      li.classList.toggle('done', time !== null);
      const label = document.createElement('span');
      label.textContent = `Mission ${i + 1}`;
      const value = document.createElement('b');
      value.textContent = time === null ? '–' : seconds(time);
      li.append(label, value);
      return li;
    }));
    const left = times.flatMap((time, i) => (time === null ? [i + 1] : []));
    const missing = left.length === 1 ? `mission ${left[0]}` : `missions ${left.slice(0, -1).join(', ')} and ${left.at(-1)}`;
    find('footer p').textContent = !name ? 'Log in and finish all 5 missions to get a rank.'
      : left.length === MISSIONS ? 'Finish all 5 missions to get a rank. The clock starts at the pickup.'
      : left.length ? `Finish ${missing} to get a rank.`
      : 'Replay any mission to beat your time.';
  }

  async function refresh() {
    const name = username();
    const entry = entryOf(name);
    showOwnTimes(name, entry);
    find('.retry').hidden = true;
    if (!find('tbody').children.length) {
      find('table').hidden = true;
      find('.status').textContent = 'Loading…';
    }
    try {
      const board = entry && isUnsent(entry) ? await send(name, entry) : await load(entry);
      showBoard(board, board.you ?? board.players.find((row) => row.id === entry?.you?.id) ?? entry?.you);
    } catch (error) {
      console.warn('[leaderboard]', error);
      find('tbody').replaceChildren();
      find('table').hidden = true;
      find('.status').textContent = 'The leaderboard could not be loaded. Your times are safe in this browser.';
      find('.retry').hidden = false;
    }
  }

  let toastTimer = 0;
  function say(text) {
    toast.textContent = text;
    toast.hidden = false;
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => { toast.hidden = true; }, 6000);
  }

  // The game listens for keys on the whole window; this comes first and keeps
  // them from it while the list is open
  addEventListener('keydown', (event) => { if (dialog.open) event.stopImmediatePropagation(); }, true);

  button.addEventListener('click', () => { dialog.showModal(); refresh(); });
  find('.close').addEventListener('click', () => dialog.close());
  find('.retry').addEventListener('click', refresh);
  dialog.addEventListener('click', (event) => { if (event.target === dialog) dialog.close(); }); // outside the box
  dialog.addEventListener('close', () => document.getElementById('canvas').focus());

  // ---- What happens in the game ----

  async function onFinished(mission, time) {
    const name = username();
    if (!name) return;
    const entry = entryOf(name) ?? newEntry(name);
    const old = entry.times[mission - 1];
    const result = `Mission ${mission}: ${seconds(time)}`;
    if (old !== null && old <= time) {
      say(`${result}. Your best is ${seconds(old)}.`);
      return;
    }
    entry.times[mission - 1] = time;
    store();
    const left = entry.times.filter((t) => t === null).length;
    if (left) {
      say(`${result}. ${old === null ? `${left} more for a leaderboard rank.` : 'New best!'}`);
      return;
    }
    say(`${result}. ${old === null ? 'All 5 done!' : 'New best!'}`);
    try {
      const { you } = await send(name, entry);
      say(`${result}. Leaderboard rank: ${you.rank}.`);
    } catch (error) {
      console.warn('[leaderboard]', error); // sent again when the dashboard or the list opens
    }
  }

  return {
    username,
    say,
    // The times travel with the account, so that every device shows the same ones
    timesOf(name) {
      const entry = entryOf(name);
      return entry && { token: entry.token, times: entry.times };
    },
    adopt(name, board) {
      if (!board) return;
      const old = entryOf(name);
      const times = board.times.map((time, i) => Math.min(time ?? Infinity, old?.times[i] ?? Infinity)).map((time) => (time === Infinity ? null : time));
      saved[name] = old?.token === board.token ? { ...old, times } : { token: board.token, times, sent: null, sentAt: 0, you: null };
      store();
    },
    onGameLog(line) {
      const [, mission, time] = /^\[COMPLETE\] Mission ([1-5]) .*\| Time: ([\d.]+)s$/.exec(line) ?? [];
      if (mission) onFinished(Number(mission), Number(time));
    },
    onScreen(name) {
      button.hidden = name === 'Mission' || name === 'Builder';
      if (name !== 'Dashboard') return;
      const entry = entryOf(username());
      if (entry && isUnsent(entry)) send(username(), entry).catch((error) => console.warn('[leaderboard]', error));
    },
  };
})();
