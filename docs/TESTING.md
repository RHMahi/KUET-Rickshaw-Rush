# Manual test checklist

Run `make test` first; it must pass. Then play through this list before a release or after any gameplay change. It takes about 15 minutes and covers what the unit tests can't: feel, visuals, audio and screen flow.

Use a **copy** of the game folder (or `make dist`) so your real `users.txt` isn't touched. Tick each line.

## Start-up

- [ ] `make run` (or `dist/game.exe`) opens the window; the console shows `[OK] Font loaded: assets/fonts/LiberationSans-Regular.ttf`
- [ ] Background music plays (if `assets/bg music.mp3` is present)
- [ ] No password ever appears in the console

## Accounts

- [ ] New username (e.g. `tester_1`) + password: "New account created!" and the dashboard greets you
- [ ] `users.txt` now has a line starting `tester_1 $argon2id$`; the password text is nowhere in the file
- [ ] Restart, log in with the right password: works
- [ ] Wrong password: "Invalid username or password."
- [ ] Username with a space or only 2 letters: shows the username rules, no account created
- [ ] **Old account migration:** with a `users.txt` from the previous release, log in to an old account. Progress (balance, unlocked missions, upgrades) is unchanged, the line now starts with `$argon2id$`, and logging in again still works
- [ ] After a save, `users.txt.bak` holds the previous version and no `users.txt.tmp` is left behind

## Story missions

For each mission, pass once and fail once on purpose.

- [ ] Mission 1: pick up at the Main Gate, deliver to CSE before 60 s; +50 TK, mission 2 unlocks
- [ ] Mission 1 fail: let the timer run out: game over, `R` retries
- [ ] Mission 2: hitting a pothole or speed breaker fails "No Damage"
- [ ] Mission 3: arrives with fuel >= 50 passes
- [ ] Mission 4: holding `Left Shift` fails "No Boost"; `T` turbo works
- [ ] Mission 5: all conditions; on success the "MISSION COMPLETE" panel appears
- [ ] After mission 5: press Enter: final panel shows "Missions Completed: 5 / 5" and "Press ESC to exit"; pressing `R` does nothing (no crash); `Esc` closes the game
- [ ] Running out of fuel: "Chacha, tel shesh!"; `R` refills fuel and hull

## Garage

- [ ] Buy each upgrade level with enough TK; "Not enough balance" when short; "MAX LEVEL" at level 3
- [ ] Buy Permanent Turbo; buying it again says it's already unlocked
- [ ] Buy a paint colour: the rickshaw uses it in the next mission
- [ ] Restart the game and log in: balance and upgrades are kept

## Custom Mission Builder

- [ ] `C` opens the builder; crosshair moves with WASD/arrows
- [ ] `Space` sets pickup, then destination (both snap to roads)
- [ ] `-`/`+` and `[`/`]` change fare and time within 20-1000 TK and 10-300 s
- [ ] `Enter` starts the ride; delivering shows "CUSTOM RIDE COMPLETE!", `Enter` returns to the dashboard; balance unchanged
- [ ] `Esc` returns to the dashboard without starting

## In-game controls

- [ ] `P` and `Esc` pause and resume; `H` toggles help; `B` (paused) returns to the dashboard; `Q` (paused) quits
- [ ] `U` cycles time of day; `F12` writes `kuet_rickshaw_shot_NN.png`
- [ ] Minimap and edge arrow point to the drop point; the gold diamond shows when it's on screen
- [ ] Gates, the library and monuments are drivable; other buildings block

## Packaging (Windows)

- [ ] `make dist`, then double-click `dist/game.exe` from Explorer (outside MSYS2): the game starts with no missing-DLL error, with fonts and music
