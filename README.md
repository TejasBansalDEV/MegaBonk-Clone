# Meowbonk

A cozy 3D browser game about a cat with a very big sword and a deep dislike of vacuum cleaners. It is inspired by Megabonk and made for the end of a long day: short runs, silly weapons, nothing competitive about it.

Everything you see and hear comes from C++: the renderer, the low-poly models, the animation, the menus, the music and the sound effects. There are no image, model or audio files. Emscripten compiles it to a single HTML page.

## Play

Open `docs/index.html` in a recent version of Chrome, Edge, Firefox or Safari. It is the finished game in one file, so a double-click is enough.

To give it a web address, turn on GitHub Pages for this repository: Settings, Pages, "Deploy from a branch", folder `/docs`.

## What is in it

- **Adventure**, for one cat or two on the same screen. Four waves of vacuums, cucumbers, pug knights, spray-bottle wizards, hair dryers and balloons, then Lord Vacuum, driven by King Snorts the pug. After that the waves go on for as long as you like.
- **Cat duels**: bonk your friend off a floating island. Play on one keyboard, with gamepads, against the computer, or online.
- **Avatar changer**: 8 coats, 8 hats, 8 scarves and 6 swords, including a frozen tuna and a baguette. Everything is unlocked.
- **Power-ups**: 8 weapons and 10 perks to mix, plus catnip frenzy, giant sword, fish magnet, nap time and bell shield.
- **Three moods**: Cozy (9 lives), Normal (3 lives) and Spicy (1 life).

## Controls

| | Player 1 | Player 2 | Gamepad |
|---|---|---|---|
| Move | W A S D | Arrow keys | Left stick |
| Look (solo) | Mouse | | Right stick |
| Jump, again in the air | Space | Right Shift | A |
| Slide | Left Shift | . | B or trigger |
| Blade Storm | E | Enter | Y |
| Bonk (duels) | F or click | / | X |

In the adventure your sword swings by itself. P or Esc pauses, M mutes, and holding R starts over. Phones and tablets get touch controls.

## Online duels

Click Cat Duel, Online friend, then "Get a code". Your friend picks "I have a code" and types the 6 numbers, and the duel starts. If the game is on a web page, "Copy link" gives a link that fills the code in. A code works for one duel, while its window is open.

Three outside services help the two browsers find each other. None of them needs an account:

- The public [PeerJS](https://peerjs.com) server matches the code and passes one message each way. Like any connection service, it sees both players' internet addresses.
- Public STUN servers from Google and Cloudflare find a route.

After that the browsers talk directly to each other. Some strict networks block direct connections, and there is no relay server to fall back on. If the PeerJS server is down, "Use long codes instead" does the same job by copy and paste.

## Build

Install [Emscripten](https://emscripten.org/docs/getting_started/downloads.html), then:

```bash
./build.sh
```

This writes `dist/index.html`. Copy it over `docs/index.html` to update the playable copy. `./build.sh dev` makes a faster build with test hooks.

The rules, the enemies and the sound can be tested without a browser. You only need a C++20 compiler:

```bash
./test.sh
```

It plays whole runs with a scripted cat, checks that the game behaves the same at different frame rates, and makes sure broken network data is refused.

## Where things are

| Folder | What it does |
|---|---|
| `src/core` | Maths and the mesh builder every model is made with |
| `src/game` | World, cats, enemies, waves, duels. No graphics or browser code |
| `src/art` | Models, animation, scenery and effects |
| `src/gfx` | WebGL 2 renderer: shadows, glow, water, text |
| `src/audio` | Synthesizer for the music and sound effects |
| `src/ui`, `src/app` | Buttons, screens, cameras and the main loop |
| `src/platform` | Input, sound output, saved settings and the online link |

Fonts: [Lilita One](https://fonts.google.com/specimen/Lilita+One) and [Fredoka](https://fonts.google.com/specimen/Fredoka), both under the SIL Open Font License (see `assets/fonts`). Text is drawn with [stb_truetype](https://github.com/nothings/stb), which is in the public domain.
