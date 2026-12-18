<!-- Copyright 2026, Ian Dumych, idumych@gmail.com. SPDX-License-Identifier: MIT -->
# PowerSnip

![PowerSnip: snip the screen, mark it up. Screenshots of its preferences, Deskbar menu, region selection with the magnifier, and the image editor with annotations and pixelated text](docs/hero.png)

**Snip part of the screen and mark it up**, natively on
[Renku OS](https://github.com/RenkuOS/Source) and Haiku, and on
[VitruvianOS](https://v-os.dev) (V\OS), a BeOS-like OS based on Linux.

PowerSnip is a screenshot tool written against the BeAPI. You capture a region,
a window or the whole screen from a Deskbar icon or the Print Screen key. Then
you choose what happens to the picture: save it, copy it, print it, open it in
another app, or mark it up in PowerSnip's own editor with arrows, text, numbered
steps, highlights and pixelated secrets.

> **[Download PowerSnip 0.1.1](https://github.com/idumych/PowerSnip/releases/tag/v0.1.1)** for Renku OS and Haiku (x86_64)
> and VitruvianOS (amd64, arm64).
> On Renku and Haiku: `pkgman install ./powersnip-0.1.1-1-x86_64.hpkg`, then restart input_server once
> (PowerSnip's Preferences has a button) so the Print Screen keys work.
> On VitruvianOS: `sudo apt install ./powersnip_0.1.1-2_amd64.deb` (or `_arm64.deb`).
> [Status](#status) says what has been tested.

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

What the first version does.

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

## Screenshots

Taken on Renku OS in a VM, and the last two on VitruvianOS 0.6.3 (with the Power Theme look).

| | |
|---|---|
| ![The Deskbar menu: capture region, last region, window, full screen, window from list, open image, quick preferences](docs/screenshots/tray-menu.png) | ![Selecting a region on the frozen screen, with the size readout and the magnifier](docs/screenshots/region-select.png) |
| **The Deskbar menu**, with the Print Screen shortcuts | **Selecting a region** on the frozen screen, with the magnifier |
| ![The menu after a capture: save as, save directly, open in the editor, copy, print, open in another app](docs/screenshots/after-capture-menu.png) | ![The preferences window: output folder, file-name pattern, format, capture options, Print Screen key](docs/screenshots/preferences.png) |
| **After a capture**: where the picture goes | **Preferences** |
| ![The editor: numbered steps, a red box, an arrow and a speech bubble on a screenshot](docs/screenshots/editor-annotations.png) | ![The editor's highlight tools: a text marker and the area highlight dimming and blurring everything else](docs/screenshots/editor-highlight.png) |
| **Marking it up**: steps, boxes, arrows, speech bubbles | **Highlighting** a line and an area |
| ![The editor hiding text with pixelate and blur](docs/screenshots/editor-obfuscate.png) | ![The text tool's property bar: font, size, style, alignment, colours, border, shadow](docs/screenshots/editor-tools.png) |
| **Hiding secrets** with pixelate and blur | **The property bar** of the text tool |
| ![Hovering a window during a region capture highlights it; a click takes the whole window](docs/screenshots/window-snap.png) | ![A capture opened straight in the editor and annotated](docs/screenshots/capture-in-editor.png) |
| **Window snapping**: click to take a whole window | **From capture to editor** in one step |
| ![PowerSnip selecting a region on VitruvianOS](docs/screenshots/vos-region.png) | ![PowerSnip's editor on VitruvianOS](docs/screenshots/vos-editor.png) |
| **On VitruvianOS**: selecting a region | **On VitruvianOS**: the editor |

## Status

| Part | State |
|---|---|
| Portable core: settings, file-name patterns, region maths, undo, the editor's document model and `.powersnip` format | Done. 25 unit tests pass on the host (`make test`), also under ASan and UBSan |
| Image editor | Works on Renku: every tool, undo, the picture operations, saving and the clipboard tested, saved files checked pixel by pixel |
| Deskbar icon and its menu | Works on Renku, and survives a Deskbar restart |
| Print Screen keys (an input_server filter, `src/filter/`) | Works on Renku. PrtScr opens PowerSnip (starting it if needed), not the system Screenshot; with the setting off, PrtScr goes back to Screenshot |
| Region, window, window-from-list, full-screen and last-region capture | Work on Renku. A saved region matches the screen pixel for pixel |
| After-capture destinations | Work on Renku: save as, save directly, clipboard, open in the editor, open in another app |
| Preferences window | Works on Renku |
| `.hpkg` package | Builds and installs on Renku; not yet tested on Haiku R1/beta6 |
| `.deb` packages for VitruvianOS | Built in CI for amd64 and arm64; 0.1.1-2 installed and run on VitruvianOS 0.7.0 (0.1.1-1 was tested on 0.6.3) |
| Upload plug-ins (Imgur, Jira …) | Not planned for the first version |

**Known limits:** printing hasn't been tested yet (no printer in the test
machine); only the main screen is captured on a multi-monitor setup; a
window captured as JPEG shows black beside its tab, where PNG is
transparent; and the input_server filter needs input_server restarted once
after installing (Preferences has a button for it).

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
| VitruvianOS 0.7, amd64 and arm64 | Works, from `.deb` packages. 0.1.1-2 on 0.7.0 (amd64) and 0.7.0+git264 (emulated arm64): install, launch, the input_server filter loads, quit. 0.1.1-1 tested on 0.6.3: amd64 fully in QEMU/KVM; arm64 (emulated) for install, capture, Print Screen, the Deskbar menu and About. See [VitruvianOS](#on-vitruvianos) for the differences |
| Linux (through Hokku) | Later. Capturing needs its own code there: grabbing the screen, listing windows, a global hotkey. The editor and `src/core/` are portable already. |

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

### On VitruvianOS

Install the package for your machine:

    sudo apt install ./powersnip_0.1.1-2_amd64.deb    # or _arm64.deb

The keyboard filter is active straight away, with no restart. Three things
differ from Renku and Haiku:

- **Super+PrtScr** captures the active window. Linux's "magic SysRq" handler
  takes Alt+PrtScr before PowerSnip can see it.
- **The clipboard only takes small pictures**, up to about 38 KB as PNG. That's
  a bug in VitruvianOS 0.6.3: any message over 40 KB sent to another program
  crashes its registrar. A bigger capture offers **Save as…** instead.
- The Deskbar icon comes from a small separate add-on,
  `/system/add-ons/PowerSnip/PowerSnipDeskbar`.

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
