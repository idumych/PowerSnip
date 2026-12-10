<!-- Copyright 2026, Ian Dumych, idumych@gmail.com. SPDX-License-Identifier: MIT -->
# PowerSnip

A screenshot tool for [Renku OS](https://github.com/RenkuOS/Source) and Haiku,
written against the native BeAPI. Capture a region, a window or the whole
screen, then save it, copy it, print it, open it in another app, or annotate
it in PowerSnip's own editor.

PowerSnip follows the workflow of [Greenshot](https://getgreenshot.org/)
(a Windows screenshot tool): a tray icon, Print Screen hotkeys, a frozen
screen to select on with a magnifier, and a menu of destinations after each
capture. It is a **clean-room reimplementation**: written from scratch from
Greenshot's documented behaviour and screenshots, with none of its code or
artwork. PowerSnip is **not affiliated with or endorsed by the Greenshot
project**.

## Status

| Component | State |
|---|---|
| Portable core (`src/core/`: settings, file-name patterns, region maths, undo stack) | Working; unit tests on the host (`make test`) |
| Deskbar item and its menu | In progress |
| Print Screen hotkeys (input_server filter, `src/filter/`) | In progress |
| Region capture (frozen screen, magnifier, window snapping) | In progress |
| Window capture (active window, from a list) | In progress |
| Full-screen and last-region capture | In progress |
| After-capture destinations (save, clipboard, print, other apps) | In progress |
| Preferences window | In progress |
| Image editor (`src/editor/`) | Stub: shows the capture; being written |
| Upload plug-ins | Not planned for the first version |

## Platforms

| Platform | State |
|---|---|
| Renku OS x86_64 | Target; tested in a VM |
| Haiku R1/beta6 x86_64 | Target (same `.hpkg`) |
| VitruvianOS, Linux (Cosmoe) | Later. Capturing needs a backend per system (grabbing the screen, the window list, a global hotkey); the editor and `src/core/` are portable already. |

## Using it

- Click the PowerSnip icon in the Deskbar's tray to capture a region; its
  menu (secondary click) has every other command.
- **Print Screen** keys, once the input_server filter is loaded (it loads
  when input_server starts: restart it once after installing, from
  Preferences → Keyboard, or log out and back in):

  | Keys | Capture |
  |---|---|
  | PrtScr | Region (select on a frozen picture of the screen) |
  | Alt+PrtScr | The active window |
  | Ctrl+PrtScr | The whole screen |
  | Shift+PrtScr | The last region again |

  While PowerSnip has the key, the system's Screenshot doesn't open on
  PrtScr. Turn "Use the Print Screen key" off in the preferences to give it
  back.
- Selecting a region: drag a rectangle, or click to take the window under
  the pointer. Arrow keys move one pixel (Ctrl: ten), Enter or Space
  captures, Esc cancels.

## Building

On Haiku or Renku, with `gcc`, `make` and `haiku_devel` installed:

    make            # ./PowerSnip and ./PowerSnipFilter
    make test       # unit tests of the portable core (any OS)
    make hpkg       # powersnip-<version>-<revision>-x86_64.hpkg

On a Linux host, `make test` runs the core tests and
`sh tools/haiku-typecheck.sh` checks the BeAPI sources against Haiku's
headers.

`make install` copies the app to `~/config/non-packaged/apps` and the filter
to `~/config/non-packaged/add-ons/input_server/filters`.

## Design

[docs/design.md](docs/design.md): the components, the messages between
them, and how the editor gets a capture.

## Licence

MIT, see [LICENSE](LICENSE). Copyright 2026, Ian Dumych.
