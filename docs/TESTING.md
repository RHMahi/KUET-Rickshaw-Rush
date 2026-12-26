# Manual test checklist

Run `make test` first; it must pass. Then play through this list before a release or after any gameplay change. It takes about 25 minutes and covers what the unit tests can't: feel, visuals, audio and screen flow.

Use a **copy** of the game folder (or `make dist`) so your real `users.txt` isn't touched. Tick each line.

## Start-up

- [ ] `make run` (or `dist/game.exe`) opens the window; the console shows `[OK] Font loaded: assets/fonts/LiberationSans-Regular.ttf`, with no `[WARN] Menu font missing` line
- [ ] Background music plays (if `assets/bg music.mp3` is present)
- [ ] No password ever appears in the console

## Accounts

- [ ] Register tab, new username (e.g. `tester_1`), password twice, Create account: the label shows "Signing up...", then "Signed up", and the dashboard says "Welcome, tester_1"
- [ ] Two different passwords: "The two passwords are different." and no account
- [ ] Log in tab with an unknown name: "There is no account named ..." and nothing is created; the link (or Enter) opens Register with the name still there
- [ ] Register with a name that is taken: offers to log in instead
- [ ] Show / Hide in the password box works
- [ ] All of this works with the mouse alone (apart from typing) and with the keyboard alone (Tab, Left/Right, Enter)
- [ ] LOG OUT on the dashboard returns to an empty login form
- [ ] `users.txt` now has a line starting `tester_1 $argon2id$`; the password text is nowhere in the file
- [ ] Restart, log in with the right password: works, and the dashboard says "Welcome back"
- [ ] Wrong password for an existing name: "Wrong password. Please try again."
- [ ] Username with a space or only 2 letters: shows the username rules, no account created
- [ ] **Old account migration:** with a `users.txt` from the previous release, log in to an old account. Progress (balance, unlocked missions, upgrades) is unchanged, the line now starts with `$argon2id$`, and logging in again still works
- [ ] After a save, `users.txt.bak` holds the previous version and no `users.txt.tmp` is left behind

## Menus

- [ ] On the login screen hold arrow keys and Space, then sign in and start mission 1: the rickshaw is at the main gate and Rahim is still waiting
- [ ] Pressing `U` on the dashboard opens the garage and doesn't change the time of day
- [ ] Every menu at a normal window, a small one and a tall narrow one: nothing is cut off, the Bangla lettering shows and the text is sharp
- [ ] Mouse only: start mission 1, pause (the Pause button), then click through every button of the pause and help panels, the garage and the mission builder, and back to the dashboard with Back. The pointer turns into a hand over buttons and the button lights up
- [ ] Keyboard only: the same with the keys in the README, number pad included
- [ ] A locked mission, clicked or by key, says which mission to finish first and doesn't start
- [ ] Set the desktop to 1366 x 768 or use a small laptop: every button of every menu is on screen
- [ ] No riding sound on menus, the pause menu or result panels
- [ ] In a mission, drive, stop, then drive again: the riding sound comes back every time

## Driving

- [ ] Hold a drive key: the rickshaw builds up speed; let go: it rolls to a stop and the driver stops pedalling
- [ ] Drive right, then hold left: it slows down and makes a U-turn. It never flips upside down or turns on the spot
- [ ] Drive in all 8 directions: the rickshaw, driver and passenger look right in each
- [ ] Along a road it keeps to the middle; hold two keys to go around a pothole
- [ ] Off the road it is slower, shakes and leaves dust and wheel marks
- [ ] Hit a pothole: the rickshaw jumps, the view shakes and it loses speed
- [ ] Drive into a building and a pond: it stops, and you can turn away again
- [ ] After pickup the passenger sits on the back seat with the hood folded back
- [ ] Press `U` twice: at night the headlight shows on the road and turns with the rickshaw

## Story missions

For each mission, pass once and fail once on purpose.

- [ ] Mission 1: pick up at the Main Gate, deliver to CSE before 60 s; +50 TK, mission 2 unlocks
- [ ] Mission 1 fail: let the timer run out: "Ride failed" with "Time's up!", `R` or Try again retries, `Esc` or Dashboard returns to the dashboard
- [ ] After mission 1, `Enter` or Next ride starts mission 2: no second reward, and the rider is waiting to be picked up
- [ ] Mission 2: hitting a pothole or speed breaker fails "No Damage"
- [ ] Mission 3: arrives with fuel >= 50% passes; with an upgraded tank the HUD never shows over 100%
- [ ] Mission 4: boosting (`Left Shift` + a drive key) fails "No Boost"; Shift alone while standing still doesn't; `T` turbo works
- [ ] Mission 5: all conditions; on success the "Passenger dropped" panel appears
- [ ] After mission 5: the panel says "All 5 rides done!"; `Esc` or Dashboard returns to the dashboard
- [ ] After mission 5 (again): `Enter` or Special rides opens the special rides page; the first time, the padlocks fall off one by one
- [ ] Running out of fuel: "Chacha, tel shesh!"; `R` refills fuel and body

## Special rides

- [ ] With fewer than 5 missions done, the special rides show chains and padlocks, and clicking one or pressing `1`-`6` doesn't start it
- [ ] An account from an earlier version with all 5 done has them open straight away
- [ ] Each ride shows its card first; `Enter` starts it, `Esc` goes back to the six rides
- [ ] 1 Exam: Tuhin remembers the admit card after the pickup; the hall gate closes with the clock; too late says "The exam gate is shut!"
- [ ] 2 Tea: the glass tilts when you turn or brake and spills when you do it hard; the fare follows the tea that is left
- [ ] 3 Rain: rain with sound, lightning and thunder; the rickshaw slides; bubbling puddles are potholes; the third one ends the ride
- [ ] 4 Mama vs Mama: nobody moves before "Go!"; the score follows who gets there first; losing 3 says so
- [ ] 5 Night: the headlight shows the potholes; the street lamps go off after the first hall
- [ ] 6 VIP: a flash and a shutter at each stop; a pothole or a wall ends the tour at once
- [ ] Stars and TK are kept after a restart; the best score and the story missions don't change; fewer stars than before don't replace the old ones
- [ ] After a special ride, a story mission has its normal weather, time of day, potholes and turbo
- [ ] `R` tries again, `Enter` returns to the six rides, `Esc` to the dashboard; pause and help work, and rain stops with them

## Garage

- [ ] With Stronger body level 3, a pothole costs 6% body instead of 15
- [ ] Buy each upgrade level with enough TK; "You need ... TK more" when short; "Top level" at level 3
- [ ] Buy Permanent Turbo; buying it again says it's already unlocked
- [ ] Click a colour: a BUY button appears; buying it marks it IN USE, and the rickshaw uses it in the next mission
- [ ] Choosing the colour in use again never costs TK
- [ ] Restart the game and log in: balance and upgrades are kept

## Custom Mission Builder

- [ ] `C` opens the builder; the marker moves with WASD/arrows
- [ ] `Space` or a click on the map sets pickup, then destination (both snap to roads)
- [ ] Double-clicking the map sets only the pickup: "Too close to the pickup point."
- [ ] Clear both points and `Backspace` clear both points; Start ride without them says what is missing
- [ ] `-`/`+`, `[`/`]` and the - / + buttons change fare and time within 20-1000 TK and 10-300 s
- [ ] `Enter` starts the ride; delivering shows "Passenger dropped" and "no TK added", `Enter` or Dashboard returns to the dashboard; balance unchanged
- [ ] `Esc` returns to the dashboard without starting

## In-game controls

- [ ] `P` and `Esc` pause and resume; `H` toggles help; `B` (paused) returns to the dashboard; `Q` (paused) quits
- [ ] `U` cycles morning (normal look) / afternoon (warm tint) / night (dark tint); passengers, markers and the rickshaw stay bright
- [ ] `F12` writes `kuet_rickshaw_shot_NN.png`; after a restart it continues numbering instead of overwriting
- [ ] The waiting passenger bobs, and waves when you're close
- [ ] Before pickup the edge arrow points to the passenger when they're off screen (missions 2, 3 and 5), and doesn't cover the panel in the top left corner
- [ ] After pickup the edge arrow points to the drop point; the bouncing "Drop here" marker shows when it's on screen
- [ ] Gates, the library and monuments are drivable; other buildings block

## Packaging (Windows)

- [ ] `make dist`, then double-click `dist/game.exe` from Explorer (outside MSYS2): the game starts with no missing-DLL error, with fonts and music
