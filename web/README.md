# Browser version

**Play: https://kuet-rickshaw-rush.vercel.app** (also at https://rhmahi.github.io/KUET-Rickshaw-Rush/)

Builds the game for the web, so anyone can play it from a link without installing anything. It lives on the `web-version` branch; the built site is on the `gh-pages` branch.

The game itself is not changed: `src/` and `include/` are the same as on `main`, except that `main.cpp` here also prints the time of a finished mission for the leaderboard and leaves the PAUSE button to the page. SFML has no official browser support, so this folder supplies the missing parts:

| Path | Purpose |
|---|---|
| `backend/RenderTarget.cpp`, `Texture.cpp`, `Renderer.hpp` | Drawing with WebGL 2 |
| `backend/Window.cpp` | Canvas, keyboard, mouse and touch, and the 60 FPS frame limit |
| `backend/Audio.cpp`, `include/SFML/Audio.hpp` | Sound effects and music |
| `backend/Storage.cpp` | File flushing (nothing to do in a browser) |
| `backend/Player.cpp` | Tells the page the username, for the leaderboard |
| `include/` | Headers that GCC or SFML provide on the desktop but not here |
| `index.html` | The page: loading screen, scaling, saving accounts, F12 downloads |
| `theme.css`, `petals.svg`, `fringe.svg`, `fonts/` | Rickshaw-art colours, borders and letters, the same as in the game. `galada-lettering.woff2` holds only the letters of the painted Bangla words, so new words need a new subset. `share.jpg` is the picture shown when the link is shared |
| `controller.js`, `controller.css` | On-screen controller for players without a keyboard, and the Pause button for those with one |
| `bg music.mp3` | The game's music at 128 kbit/s, 10 MB instead of 24 |
| `leaderboard.js`, `leaderboard.css` | Leaderboard button, list and messages |
| `leaderboard/` | The Vercel project: the leaderboard's server and the settings that host the site |

SFML's own code still does the shapes, text, fonts and images, so the picture matches the desktop game.

## Build

Install the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) (tested with 7.0.5) and activate it, then:

```bash
cd web
make          # downloads SFML and libsodium the first time, builds dist/
make serve    # http://localhost:8000
```

`dist/` is a plain static site and works on any static host.

## Publish

1. Copy the contents of `dist/` over the `gh-pages` branch and push it. GitHub Pages updates in about a minute.
2. In `web/leaderboard`, run `npx vercel deploy --prod`. The build there downloads the `gh-pages` branch, so both addresses serve the same files.

Accounts and best times are kept per address: an account made on one doesn't show up on the other. The leaderboard is shared.

## Differences from the desktop game

- Accounts and progress are stored in the player's own browser. They don't move between browsers or devices, and clearing site data deletes them. The login screen says so.
- Menus use the whole browser window or phone screen and follow it when it is resized or turned. Missions are laid out for a window of at least 1900 x 1000 and scaled down to fit, with the HUD enlarged on small screens so it stays readable.
- A tap works like a mouse click on every menu.
- Music starts after the first key press or click, because browsers block sound before that. Sound pauses while the tab is hidden.
- `F12` downloads the screenshot.
- The Pause button is in the page's top bar. It is there in missions while the on-screen controller is off; the controller has its own.
- Quitting shows a "Play again" button.
- An on-screen controller can be switched on with the button in the top right corner. On phones and tablets the page offers it before the game starts. It shows a keyboard for the login and a steering wheel with the driving keys for missions, and stays out of the way in the other menus, which are tapped. The page follows the `[SCREEN]` lines the game prints to its console.

## Leaderboard

The list shows rank, username and average time. The average is taken over a player's best time in each of the 5 missions, and the lowest is first. Players appear once they have finished all 5. A mission's clock starts at the pickup, and custom rides don't count.

- The game prints `[COMPLETE] Mission 1 completed! ... | Time: 13.32s`. `leaderboard.js` reads that line, keeps the best times in the browser and sends them when all 5 are there. Times that could not be sent are sent the next time the dashboard or the list opens.
- Accounts exist only in the browser, so a player is recognised by a random key made in that browser. The server stores a hash of it. The same person on two devices is listed twice, and two people can have the same name.
- The server checks that times are possible, but it can't check that they were really driven. Someone who knows how can send made-up times.

`leaderboard/` is one Vercel function, `/api/leaderboard`, which keeps the list as a JSON file in a private Vercel Blob store. The rules are in `board.js`.

```bash
cd web/leaderboard
npm install
npm test
npx vercel deploy --prod   # project "kuet-rickshaw-rush", with the Blob store connected to it; also publishes the site
```

To remove a player, edit or delete `leaderboard.json` in the Blob store in the Vercel dashboard.
