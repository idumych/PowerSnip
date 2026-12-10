<!-- Copyright 2026, Ian Dumych, idumych@gmail.com. SPDX-License-Identifier: MIT -->
# Test plan: PowerSnip

Self-contained: no fixture. Haiku/Renku and VitruvianOS (PLATFORMS="haiku vos").

## Fresh state
Delete `~/config/settings/PowerSnip/` before launching. Install the .hpkg,
then restart input_server once (`/system/servers/input_server -q`) so the
filter loads. On VitruvianOS (`sudo apt install ./powersnip_*.deb`)
input_server loads the filter by itself: don't restart it (that strands
the pointer there).

## Feature checks

### region-capture
Steps: open a window with known content (e.g. ShowImage with a test
pattern) and take a reference screenshot from the host. Press PrtScr, drag
over part of the window, choose "Save directly" in the menu.
PASS when: the newest file in ~/Desktop is a PNG of the dragged size whose
pixels equal the same area of the host screenshot
(`magick compare -metric AE` prints 0); write PASS to
dist/V/evidence/haiku-region.txt.

### print-key
Steps: with "Use the Print Screen key" on, press PrtScr.
PASS when: PowerSnip's capture screen appears and no "Screenshot" window
opens (`hey Screenshot` finds no such app). With the setting off, PrtScr
opens the system Screenshot again.

## VitruvianOS differences
- The window hotkey is Super+PrtScr: Linux's SysRq handler takes
  Alt+PrtScr before input_server sees it. Ctrl+PrtScr is full screen.
- The Deskbar item comes from /system/add-ons/PowerSnip/PowerSnipDeskbar.
- print-key: with the setting off, PrtScr runs V\OS's `screenshot` CLI
  (no Screenshot window); check that PowerSnip's capture screen doesn't
  appear.
- Clipboard: only images whose PNG is 38 KB or less are copied (V\OS
  0.6.3's registrar crashes on larger clipboard data); a larger one shows
  the "Too large for the clipboard" alert with Save as…. Check the
  registrar survives: `journalctl -b | grep -c "registrar died"` stays 0.
