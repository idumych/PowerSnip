<!-- Copyright 2026, Ian Dumych, idumych@gmail.com. SPDX-License-Identifier: MIT -->
# PowerSnip design

## Components

| Part | Where it runs | Source |
|---|---|---|
| **PowerSnip** (the app, `application/x-vnd.idumych-PowerSnip`, single launch) | its own team | `src/app/`, `src/editor/`, `src/core/` |
| **Deskbar item** (tray icon and menu) | inside Deskbar; the class lives in the app binary, Deskbar loads it through `instantiate_deskbar_item()` | `src/app/DeskbarItem.*` |
| **PowerSnipFilter** (input_server filter add-on) | inside input_server | `src/filter/` |
| **Editor** | windows of the app | `src/editor/` |
| **Core** | linked into the app; portable C++, no BeAPI headers, unit-tested on any host | `src/core/` |

The replicant and the filter never capture anything themselves. They only
send commands to the app with `be_roster->Launch(kAppSignature, &message)`,
which starts PowerSnip with that message or hands it to the running instance.
So the app need not run all the time, and a crash in capture code can't take
Deskbar or input_server down.

## Messages

All `what` codes and field names are in `src/app/Protocol.h`.

| Message | From → to | Fields |
|---|---|---|
| `kMsgCaptureRegion` | Deskbar item (left click, menu), filter (PrtScr), CLI → app | `ps:trigger` |
| `kMsgCaptureLastRegion` | Deskbar menu, filter (Shift+PrtScr) → app | `ps:trigger` |
| `kMsgCaptureWindow` | Deskbar "Capture window from list", filter (Alt+PrtScr) → app | `ps:token` (a window from the list) or none (the active window) |
| `kMsgCaptureScreen` | Deskbar menu, filter (Ctrl+PrtScr) → app | `ps:trigger` |
| `kMsgOpenClipboard` (→ `EditorWindow::OpenClipboard()`), `kMsgOpenFile` (→ a file panel, then `EditorWindow::OpenFile()`), `kMsgOpenLastLocation`, `kMsgShowPreferences`, `kMsgShowHelp`, `B_ABOUT_REQUESTED`, `B_QUIT_REQUESTED` | Deskbar menu → app | `refs` for `kMsgOpenFile` from a file panel |
| `kMsgSetSetting` | Deskbar "Quick preferences" → app | `ps:name` (a `psnip::kKey*`), `ps:value` (bool or int32) |
| `kMsgSettingsChanged` | app → its open windows | none |
| `kMsgGrab` | app → itself, after the capture delay | the original request |
| `kMsgRegionSelected` | selection window → app | `ps:frame` (BRect) or `ps:cancel` |
| `kMsgDestination` | after-capture menu → app | `ps:capture`, `ps:destination`, `ps:signature` |

Command-line equivalents (`powersnip --region`, `--window`, `--screen`,
`--last-region`, `--clipboard`, `--preferences`) go through `ArgvReceived`
into the same messages; `--edit FILE…` (paths relative to the caller's
`cwd`) and files dropped on the app (`RefsReceived`) open in the editor
with `EditorWindow::OpenFile()`.

## A capture, step by step

1. A command arrives. Captures started from the Deskbar menu wait 250 ms so
   the menu has closed; every capture then waits the "delay" setting
   (`kMsgGrab` through a `BMessageRunner`, so the app keeps running).
2. The app takes the picture: `BScreen::GetBitmap()` of the whole screen,
   with or without the mouse pointer (the setting; menu captures never show
   it, as in Greenshot).
3. Region captures show it frozen in a full-screen borderless window on all
   workspaces (`RegionWindow`), which returns a frame or a cancel. Window
   captures look the window up with the private window-info API (below).
   Both crop the screen picture: what you see is what you get, including
   anything lying over a window.
4. The cropped `BBitmap` plus a **capture info** `BMessage` (`kInfoSource`,
   `kInfoTitle`, `kInfoFrame`, `kInfoWhen`, `kInfoToken`) go to the
   after-capture step: the destination menu at the pointer (run by
   `BPopUpMenu::Go()` in a thread of its own, the answer comes back as
   `kMsgDestination`), or straight to the destination chosen in the
   settings. "Save directly" and "Copy to clipboard" confirm with a
   `BNotification`.

## Hand-off to the editor

```cpp
// src/editor/EditorWindow.h
EditorWindow(BBitmap* capture, const BMessage& captureInfo);
```

- The editor takes ownership of `capture` (B_RGB32 from a screen grab;
  B_RGBA32 for window captures with the decorator, whose corners beside the
  tab are transparent, and for opened files).
- `captureInfo` carries the `kInfo*` fields of `Protocol.h`; the editor keeps
  a copy and can pass it to the destination helpers.
- The app does `(new EditorWindow(bitmap, info))->Show()`. Closing the
  editor doesn't quit the app.
- For saving, copying and printing the editor uses `src/app/Destinations.h`
  (`SaveBitmap`, `SaveDirectly`, `SuggestedFileName`, `CopyBitmapToClipboard`,
  `PrintBitmap`, `OpenBitmapWith`) and the settings through
  `static_cast<PowerSnipApp*>(be_app)->Settings()` (lock the app first).
- `src/core/UndoStack.h` is the undo stack, unit-tested on the host.

## The Print Screen key: the input_server filter

Renku and Haiku have no API for global hotkeys. Every `BWindow` handles
PrtScr in `BWindow::_HandleKeyDown()` and launches the system's Screenshot
(or `screenshot` for the CLI), so an app can't see the key unless one of
its own windows is active. An input_server filter add-on sees every key
before any window, so `PowerSnipFilter`:

- looks at `B_KEY_DOWN`/`B_UNMAPPED_KEY_DOWN` with `key` 0x0e (Print) or
  0x7e (SysRq: PS/2 keyboards send that for Alt+PrtScr);
- maps the modifiers (only Shift, Command, Control, Option, Menu count;
  lock keys don't): none → region, Command (Alt) → window, Control → screen,
  Shift → last region; anything else passes through (so e.g. Option+PrtScr
  still reaches the system Screenshot's area mode);
- reads `use_print_key` from PowerSnip's settings file on each press (a
  missing file means the default, on; an unreadable one means off), so it
  follows the app without any IPC;
- when on: posts the command from a short-lived thread (`Launch()` may block,
  input_server's filter thread must not) and swallows the key down, its
  repeats and its key up, so no window launches Screenshot as well.

input_server loads filters only at startup. After installing, it has to be
restarted once: `/system/servers/input_server -q` (it quits, and the
app_server starts it again). The preferences window offers that, after
asking.

None of the four combinations is a system shortcut on Renku or Haiku other
than the Screenshot launches the filter replaces (PrtScr, Ctrl+PrtScr =
Screenshot to the clipboard, Shift+PrtScr = Screenshot silently). Alt+SysRq
plus a letter is the kernel debugger's emergency key; the kernel sees it
before input_server, and Alt+PrtScr on its own doesn't trigger it.

## Window information

There is no public API for other teams' windows. The system Screenshot uses
the private one in `<private/interface/WindowInfo.h>`, which is in libbe and
in `haiku_devel` on R1/beta6 and on Renku, unchanged since 2008:

- `BPrivate::get_window_order(workspace, &tokens, &count)`: the windows of a
  workspace, front first (window snapping, the window list);
- `get_window_info(token)`: a `client_window_info` with the content frame,
  `border_size`, `tab_height`, feel, minimized state and title;
- `do_window_action(token, B_BRING_TO_FRONT, ...)`: raise a window picked
  from the list before grabbing it;
- the active window: `be_roster->GetActiveAppInfo()`, then the app's
  windows via scripting (`Active` of `Window n`), as Screenshot does.

The tab's width comes from the window's `TabFrame` scripting property (as in
Screenshot); with the decorator included, the pixels beside the tab are made
transparent. Renku's decorators draw no shadows outside the frame, so there
is no shadow option.

## Settings

`B_USER_SETTINGS_DIRECTORY/PowerSnip/settings`: a flattened `BMessage` with
the `psnip::kKey*` fields (`src/core/Settings.h`). Window frames are in
`…/PowerSnip/windows`.

## The Deskbar item across launches and updates

The app adds the item at every launch unless Deskbar has it already, so a
package update that drops it gets it back the next time PowerSnip starts.
Deskbar remembers items added by `entry_ref` across reboots and loads them
from the app binary, which stays at `/boot/system/apps/PowerSnip`. "Quit" in
the item's menu quits the app and removes the item, like quitting Greenshot
removes its tray icon; starting PowerSnip again (or pressing PrtScr) puts it
back.
