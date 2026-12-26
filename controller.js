// On-screen controller for players without a keyboard. Every button sends the
// same key events a real keyboard would, so the game itself knows nothing of it.
const Controller = (() => {
  const PREFERENCE = 'kuet-rickshaw-rush/controller';
  const SHIFTED_DIGITS = ')!@#$%^&*(';
  // Held keys that a keyboard would repeat (typing, moving the builder's cursor)
  const REPEATS = /^(Arrow.*|Backspace|Key[WASD]|Minus|Equal|Bracket.*)$/;

  const root = document.createElement('div');
  root.id = 'controls';
  root.hidden = true;
  root.innerHTML = `
    <div class="controls-bar">
      <button type="button" class="key" id="controls-pause" aria-label="Pause the game" hidden>
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M8.5 5.5v13M15.5 5.5v13"/></svg>
        <span>Pause</span>
      </button>
      <button type="button" class="key" id="controls-pad" hidden></button>
      <button type="button" class="key" id="controls-toggle" aria-pressed="false">
        <svg viewBox="0 0 24 24" aria-hidden="true"><path d="M7 7h10a5 5 0 0 1 4.8 6.3l-.8 3a2.4 2.4 0 0 1-4.2.8L15 15H9l-1.8 2.1a2.4 2.4 0 0 1-4.2-.8l-.8-3A5 5 0 0 1 7 7zM7 10v3M5.5 11.5h3M15.5 11.5h.01M18 11.5h.01"/></svg>
        <span></span>
      </button>
    </div>
    <p class="turn-hint">Turn your phone sideways for a bigger picture.</p>
    <div class="drive" hidden>
      <div class="stick" aria-label="Steer">
        <svg viewBox="-74 -74 148 148" aria-hidden="true">
          <circle class="base" r="73"/>
          <circle class="rim" r="68"/><circle class="dots" r="68"/>
          <path class="arrow" d="M-7-47 0-54 7-47M-7 47 0 54 7 47M-47-7-54 0-47 7M47-7 54 0 47 7"/>
          <g class="wheel">
            <circle class="tyre" r="33"/>
            <circle class="chrome" r="29"/>
            <path d="M0-29V29M-29 0H29M-20.5-20.5 20.5 20.5M-20.5 20.5 20.5-20.5M-11-27 11 27M11-27-11 27M-27-11 27 11M-27 11 27-11"/>
            <circle class="hub" r="7"/>
          </g>
        </svg>
      </div>
      <div class="actions"></div>
    </div>
    <div class="typing" hidden><div class="half"></div><div class="half"></div></div>`;
  document.body.append(root);

  const find = (selector) => root.querySelector(selector);
  const toggle = find('#controls-toggle');
  const padSwitch = find('#controls-pad');
  const pause = find('#controls-pause');
  let on = false;
  let screen = 'Login';
  let pad = 'typing'; // typing, drive or none
  let shift = false;
  let special = false; // in a special ride: no turbo, and its own time of day
  let driving = true; // false on the pause menu and the result panels

  // ---- Key events ----
  const held = new Map(); // code -> { key, timer }

  function send(type, code, key) {
    dispatchEvent(new KeyboardEvent(type, { code, key, bubbles: true, cancelable: true }));
  }
  function press(code, key) {
    if (held.has(code)) return;
    const entry = { key, timer: 0 };
    held.set(code, entry);
    send('keydown', code, key);
    if (!REPEATS.test(code)) return;
    const repeat = () => {
      send('keydown', code, key);
      entry.timer = setTimeout(repeat, 45);
    };
    entry.timer = setTimeout(repeat, 400);
  }
  function release(code) {
    const entry = held.get(code);
    if (!entry) return;
    clearTimeout(entry.timer);
    held.delete(code);
    send('keyup', code, entry.key);
  }

  // ---- Buttons ----
  const letGo = new Set(); // releases every button and the stick

  function addKey(parent, label, code, key, className = '') {
    const button = document.createElement('button');
    button.type = 'button';
    button.tabIndex = -1; // a real keyboard already has these keys
    button.className = `key ${className}`;
    button.textContent = label;
    button.dataset.code = code;
    let pointer = null;
    const up = (event) => {
      if (pointer === null || (event && event.pointerId !== pointer)) return;
      pointer = null;
      button.classList.remove('down');
      release(code);
    };
    button.addEventListener('pointerdown', (event) => {
      event.preventDefault();
      if (pointer !== null) return;
      pointer = event.pointerId;
      button.setPointerCapture(pointer);
      button.classList.add('down');
      press(code, typeof key === 'function' ? key() : key);
      if (code !== 'ShiftLeft') setShift(false);
    });
    for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) button.addEventListener(type, up);
    letGo.add(up);
    parent.append(button);
    return button;
  }

  const actions = find('.actions');
  const action = {
    pause: addKey(actions, 'Pause', 'KeyP', 'p'),
    help: addKey(actions, 'Help', 'KeyH', 'h'),
    time: addKey(actions, 'Day/night', 'KeyU', 'u'),
    menu: addKey(actions, 'Dashboard', 'KeyB', 'b', 'wide'),
    quit: addKey(actions, 'Quit', 'KeyQ', 'q', 'wide'),
    exit: addKey(actions, 'Dashboard', 'Escape', 'Escape', 'wide'),
    next: addKey(actions, 'Next', 'Enter', 'Enter'),
    repair: addKey(actions, 'Repair', 'KeyR', 'r'),
    turbo: addKey(actions, 'Turbo', 'KeyT', 't'),
    pickUp: addKey(actions, 'Pick up', 'Space', ' ', 'big'),
    boost: addKey(actions, 'Boost', 'ShiftLeft', 'Shift', 'big boost'),
  };

  // ---- Steering: the wheel holds down one or two arrow keys ----
  const stick = find('.stick');
  const wheel = find('.wheel');
  let steering = null;

  function steer(x, y) {
    const length = Math.hypot(x, y);
    const active = length > 0.22;
    // Each arrow covers a little over a quarter turn, so diagonals press two
    const wanted = {
      ArrowLeft: active && x / length < -0.38,
      ArrowRight: active && x / length > 0.38,
      ArrowUp: active && y / length < -0.38,
      ArrowDown: active && y / length > 0.38,
    };
    for (const [code, down] of Object.entries(wanted)) down ? press(code, code) : release(code);
    const pull = 38 / Math.max(1, length);
    wheel.setAttribute('transform', `translate(${x * pull} ${y * pull}) rotate(${x * pull * 2})`);
  }
  function steerTo(event) {
    const box = stick.firstElementChild.getBoundingClientRect();
    const reach = box.width * 0.35;
    steer((event.clientX - box.x - box.width / 2) / reach, (event.clientY - box.y - box.height / 2) / reach);
  }
  function centre(event) {
    if (steering === null || (event && event.pointerId !== steering)) return;
    steering = null;
    steer(0, 0);
  }
  stick.addEventListener('pointerdown', (event) => {
    event.preventDefault();
    if (steering !== null) return;
    steering = event.pointerId;
    stick.setPointerCapture(steering);
    steerTo(event);
  });
  stick.addEventListener('pointermove', (event) => { if (event.pointerId === steering) steerTo(event); });
  for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) stick.addEventListener(type, centre);
  letGo.add(centre);

  // ---- Typing keys ----
  const characters = []; // buttons whose label follows Shift

  function addCharacter(half, code, plain, shifted) {
    const button = addKey(half, plain, code, () => (shift ? shifted : plain));
    characters.push({ button, plain, shifted });
  }
  function addCharacters(half, text) {
    const symbols = { '-': ['Minus', '_'], '+': ['Equal', '='], '[': ['BracketLeft', '{'], ']': ['BracketRight', '}'], '.': ['Period', '>'] };
    for (const c of text) {
      if (/\d/.test(c)) addCharacter(half, `Digit${c}`, c, SHIFTED_DIGITS[c]);
      else if (symbols[c]) addCharacter(half, symbols[c][0], c, symbols[c][1]);
      else addCharacter(half, `Key${c.toUpperCase()}`, c, c.toUpperCase());
    }
  }
  function setShift(active) {
    if (shift === active) return;
    shift = active;
    shiftKey.classList.toggle('active', shift);
    shiftKey.setAttribute('aria-pressed', shift);
    for (const { button, plain, shifted } of characters) button.textContent = shift ? shifted : plain;
  }

  const [left, right] = root.querySelectorAll('.half');
  addCharacters(left, '12345qwertasdfg');
  const shiftKey = document.createElement('button');
  shiftKey.type = 'button';
  shiftKey.tabIndex = -1;
  shiftKey.className = 'key word shift';
  shiftKey.textContent = 'Shift';
  shiftKey.addEventListener('pointerdown', (event) => { event.preventDefault(); setShift(!shift); });
  left.append(shiftKey);
  addCharacters(left, 'zxcv');
  addKey(left, 'Esc', 'Escape', 'Escape', 'word');
  addKey(left, 'Tab', 'Tab', 'Tab', 'word tab');
  addKey(left, 'Space', 'Space', ' ', 'word space');
  addCharacters(right, '67890yuiophjkl');
  addKey(right, 'Enter', 'Enter', 'Enter', 'word enter');
  addCharacters(right, 'bnm.');
  addKey(right, '⌫', 'Backspace', 'Backspace').setAttribute('aria-label', 'Backspace');
  addCharacters(right, '-+[]');
  addKey(right, 'Photo', 'F12', 'F12', 'word');

  // ---- What is shown ----
  function releaseAll() {
    for (const release of letGo) release();
  }
  // Only for keyboard players: the controller has a pause key of its own
  function updatePause() { pause.hidden = on || screen !== 'Mission' || !driving; }
  function update() {
    root.classList.toggle('on', on);
    root.dataset.screen = screen;
    toggle.setAttribute('aria-pressed', on);
    toggle.lastElementChild.textContent = on ? 'Hide' : 'Controller';
    toggle.setAttribute('aria-label', on ? 'Hide the on-screen controller' : 'Show the on-screen controller');
    padSwitch.hidden = !on || screen !== 'Mission';
    updatePause();
    padSwitch.textContent = pad === 'drive' ? 'Keyboard' : 'Drive';
    find('.drive').hidden = !on || pad !== 'drive';
    find('.typing').hidden = !on || pad !== 'typing';
    dispatchEvent(new Event('controllerchange'));
  }
  // The login needs typing and a mission needs driving; the other menus are tapped
  function homePad() {
    return screen === 'Login' ? 'typing' : screen === 'Mission' ? 'drive' : 'none';
  }
  function showPad(name) {
    releaseAll();
    pad = name;
    update();
  }
  function setOn(value) {
    releaseAll();
    on = value;
    try { localStorage.setItem(PREFERENCE, on ? 'on' : 'off'); } catch { /* storage blocked: only this visit */ }
    update();
  }
  // Only offer what the current moment can use, and light up the way forward
  function setMoment(moment) {
    const paused = moment === 'paused', briefing = moment === 'briefing';
    driving = moment === 'driving';
    updatePause();
    const ended = !['driving', 'paused'].includes(moment);
    action.menu.hidden = action.quit.hidden = !paused;
    action.repair.hidden = moment !== 'driving' && moment !== 'failed' && !(special && moment === 'complete');
    action.turbo.hidden = special || moment !== 'driving';
    action.pickUp.hidden = action.boost.hidden = moment !== 'driving';
    action.pause.hidden = action.help.hidden = ended;
    action.time.hidden = ended || special;
    action.next.hidden = !(special ? ended : moment === 'complete' || moment === 'all done');
    action.exit.hidden = !ended;
    action.pause.textContent = paused ? 'Resume' : 'Pause';
    action.repair.textContent = ended ? (moment === 'failed' ? 'Retry' : 'Again') : 'Repair';
    action.next.textContent = briefing ? 'Start' : moment === 'all done' ? 'Special rides' : special ? 'Rides' : 'Next';
    action.exit.textContent = briefing ? 'Back' : 'Dashboard';
    action.next.classList.toggle('next-step', briefing || moment === 'complete' || moment === 'all done');
    action.repair.classList.toggle('next-step', moment === 'failed');
    action.exit.classList.toggle('next-step', moment === 'finished');
  }

  toggle.addEventListener('click', () => { setOn(!on); document.getElementById('canvas').focus(); });
  pause.addEventListener('click', () => { send('keydown', 'KeyP', 'p'); send('keyup', 'KeyP', 'p'); document.getElementById('canvas').focus(); });
  padSwitch.addEventListener('click', () => { showPad(pad === 'drive' ? 'typing' : 'drive'); document.getElementById('canvas').focus(); });
  root.addEventListener('contextmenu', (event) => event.preventDefault());
  addEventListener('blur', releaseAll);
  document.addEventListener('visibilitychange', releaseAll);

  // The game reports what happens on its console; use that to show the right keys
  function onGameLog(line) {
    if (/^\[(BRIEFING|MISSION|CUSTOM)\]/.test(line)) special = line.includes('] Special ride ');
    if (line.startsWith('[BRIEFING]')) setMoment('briefing');
    else if (/^\[MISSION\]|^\[CUSTOM\]|^\[PAUSE\] Game resumed/.test(line)) setMoment('driving');
    else if (line.startsWith('[PAUSE] Game paused')) setMoment('paused');
    else if (/^\[COMPLETE\] Mission 5/.test(line)) setMoment('all done');
    else if (/^\[COMPLETE\] Custom/.test(line)) setMoment('finished');
    else if (line.startsWith('[COMPLETE]')) setMoment('complete');
    else if (line.startsWith('[FAILED]')) setMoment('failed');
  }
  function onScreen(name) {
    screen = name;
    showPad(homePad());
  }

  setMoment('driving');
  try { on = localStorage.getItem(PREFERENCE) === 'on'; } catch { /* storage blocked */ }
  update();

  return {
    get on() { return on; },
    setOn,
    onGameLog,
    onScreen,
    // Held upright, menus stay above the top bar and the keyboard
    heightBelow() {
      if (!on || innerHeight <= innerWidth) return 0;
      const keys = find('.typing').hidden ? 0 : left.offsetHeight;
      return 56 + keys + (keys ? 10 : 0);
    },
    show() { root.hidden = false; },
    hide() { releaseAll(); root.hidden = true; },
    // Keeps the top bar off the picture when the picture doesn't fill the screen
    setTop(pixels) { root.style.setProperty('--bar-top', `${pixels}px`); },
  };
})();
