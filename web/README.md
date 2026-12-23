# Browser version

Builds the game for the web, so anyone can play it from a link without installing anything. It lives on the `web-version` branch; the built site is on the `gh-pages` branch.

The game itself is not changed: `src/` and `include/` are compiled as they are. SFML has no official browser support, so this folder supplies the missing parts:

| Path | Purpose |
|---|---|
| `backend/RenderTarget.cpp`, `Texture.cpp`, `Renderer.hpp` | Drawing with WebGL 2 |
| `backend/Window.cpp` | Canvas, keyboard and the 60 FPS frame limit |
| `backend/Audio.cpp`, `include/SFML/Audio.hpp` | Sound effects and music |
| `backend/Storage.cpp` | File flushing (nothing to do in a browser) |
| `include/` | Headers that GCC or SFML provide on the desktop but not here |
| `index.html` | The page: loading screen, scaling, saving accounts, F12 downloads |

SFML's own code still does the shapes, text, fonts and images, so the picture matches the desktop game.

## Build

Install the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) (tested with 7.0.5) and activate it, then:

```bash
cd web
make          # downloads SFML and libsodium the first time, builds dist/
make serve    # http://localhost:8000
```

`dist/` is a plain static site and works on any static host.

## Differences from the desktop game

- Accounts and progress are stored in the player's own browser. They don't move between browsers or devices, and clearing site data deletes them.
- The picture is laid out for a window of at least 1900 x 1000 and scaled down to fit smaller screens.
- Music starts after the first key press, because browsers block sound before that. Sound pauses while the tab is hidden.
- `F12` downloads the screenshot.
- Quitting shows a "Play again" button.
- A keyboard is needed; there are no touch controls.
