<!-- Copyright 2026, Ian Dumych, idumych@gmail.com. SPDX-License-Identifier: MIT -->
# PowerSnip

**Snip part of the screen and mark it up**, natively on
[Renku OS](https://github.com/RenkuOS/Source) and Haiku.

PowerSnip is a screenshot tool written against the BeAPI. You capture a region,
a window or the whole screen from a Deskbar icon or the Print Screen key. Then
you choose what happens to the picture: save it, copy it, print it, open it in
another app, or mark it up in PowerSnip's own editor with arrows, text, numbered
steps, highlights and pixelated secrets.

> **Work in progress.** The first version is being written now. See [Status](#status)
> for what already works; there is no release yet.

## Where it comes from

PowerSnip follows the workflow of [Greenshot](https://getgreenshot.org/), the
Windows screenshot tool:

- a tray icon and Print Screen hotkeys;
- a frozen screen to select on, with a magnifier;
- a menu of destinations after each capture;
- an editor for annotating.

It is a **clean-room reimplementation**: written from scratch, in C++, from
Greenshot's documented behaviour and screenshots, with none of its code or
artwork. PowerSnip is **not affiliated with or endorsed by the Greenshot
project**. It looks and behaves like a Haiku app, following the
[Haiku Human Interface Guidelines](https://www.haiku-os.org/community/getting-involved/designing/).

## Features

What the first version does. [Status](#status) says which parts work already.

**Capturing**
- **A region:** drag a rectangle on a frozen picture of the screen, with a
  magnifier and a pixel readout. Or click a window to take just that window.
  Arrow keys move one pixel (Ctrl: ten). Enter or Space captures, Esc cancels.
- **The active window**, or one picked from a list, with or without its frame.
- **The whole screen**, or **the last region again**.
- An optional delay, and the mouse pointer in the picture or not.

**After each capture**, a menu at the pointer, or the destination you chose
once in the preferences:
- Save as…, or save straight away with a file-name pattern such as
  `${YYYY}-${MM}-${DD} ${hh}_${mm}_${ss}`. PNG, JPEG and any other format
  the system's Translation Kit can write.
- Open in the editor.
- Copy to the clipboard.
- Print.
- Open in another app: any app that handles images.

**The editor**
- **Shapes:** rectangle, ellipse, line, arrow (a head at either end, both or
  none), freehand.
- **Words:** text boxes and speech bubbles, with font, size, style,
  alignment and colours.
- **Steps:** numbered counters that renumber themselves when one is removed.
- **Highlight:** a text marker, or everything outside an area dimmed and
  blurred, greyed or magnified.
- **Obfuscate:** pixelate or blur passwords, names and faces.
- **The picture itself:** crop, cut out a horizontal or vertical strip,
  auto crop, resize, rotate and flip. Add a border, a drop shadow or torn
  edges, or make it grey or inverted.
- Every object stays editable: select, move, resize, recolour, reorder or
  delete it at any time. Undo and redo everything.
- One-key tools, as in Greenshot: R rectangle, E ellipse, L line, A arrow,
  F freehand, T text, S speech bubble, I step counter, H highlight,
  O obfuscate, C crop, Esc back to selecting. Arrow keys nudge.
- Zoom from 5% to 1600%. Save as PNG, JPEG, WebP or BMP, or keep it
  editable as a `.powersnip` document. Copy to the clipboard, or print.

## Status

| Part | State |
|---|---|
| Portable core: settings, file-name patterns, region maths, undo, the editor's document model and `.powersnip` format | Done. 25 unit tests pass on the host (`make test`), also under ASan and UBSan |
| Image editor | Works on Renku: every tool, undo, the picture operations, saving and the clipboard tested in a VM, saved files checked pixel by pixel. Printing and dropping files on the window not tested yet. On the `editor` branch until the capture side is merged |
| Deskbar icon and its menu | In progress |
| Print Screen keys (an input_server filter, `src/filter/`) | In progress |
| Region, window, full-screen and last-region capture | In progress |
| After-capture destinations | In progress |
| Preferences window | In progress |
| Upload plug-ins (Imgur, Jira …) | Not planned for the first version |

**Where the editor differs from Greenshot's**, for now: effects use fixed
settings (Greenshot asks in a dialog) and change only the picture, not the
objects on it; pasting an image opens it in a new editor window instead of
adding it as an object; and saving takes the format from the file name's
extension.

## Platforms

| Platform | State |
|---|---|
| Renku OS x86_64 | The target; tested in a VM as it's built |
| Haiku R1/beta6 x86_64 | Target, with the same `.hpkg` |
| VitruvianOS, Linux (through Hokku) | Later. Capturing needs its own code on each system: grabbing the screen, listing windows, a global hotkey. The editor and `src/core/` are portable already. |

## Using it

- Click the PowerSnip icon in the Deskbar's tray to capture a region. Its menu
  (secondary click) has every other command.
- **Print Screen keys.** PowerSnip installs an input_server filter for them. It
  loads when input_server starts, so after installing, restart input_server once
  (or log out and back in).

  | Keys | Capture |
  |---|---|
  | PrtScr | A region |
  | Alt+PrtScr | The active window |
  | Ctrl+PrtScr | The whole screen |
  | Shift+PrtScr | The last region again |

  While PowerSnip has the key, the system's own Screenshot app doesn't open on
  PrtScr. Turn "Use the Print Screen key" off in the preferences to give it
  back.
- From a Terminal: `PowerSnip --region`, `--window`, `--screen`,
  `--last-region`, `--clipboard`, or `--edit FILE…` to open pictures in the
  editor.

## Building

On Haiku or Renku, with `gcc`, `make` and `haiku_devel` installed:

    make            # ./PowerSnip and ./PowerSnipFilter
    make test       # unit tests of the portable core (any OS)
    make hpkg       # powersnip-<version>-<revision>-x86_64.hpkg

On a Linux host, `make test` runs the core tests, and
`sh tools/haiku-typecheck.sh` checks the BeAPI sources against Haiku's headers.

`make install` copies the app to `~/config/non-packaged/apps` and the filter to
`~/config/non-packaged/add-ons/input_server/filters`.

## How it's built

[docs/design.md](docs/design.md) describes the parts, the messages between them,
and how a capture reaches the editor. In short:

- The Deskbar icon and the input_server filter never capture anything
  themselves. They send commands to the PowerSnip app, which starts on demand.
  So a crash in capture code can't take the Deskbar or input_server down.
- `src/core/` is plain C++ with no BeAPI headers, unit-tested on any host. It
  holds the logic: settings, file names, geometry, undo, and the editor's
  document model.

## Licence

MIT, see [LICENSE](LICENSE). Copyright 2026, Ian Dumych.
