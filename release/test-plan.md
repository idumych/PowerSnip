<!-- Copyright 2026, Ian Dumych, idumych@gmail.com. SPDX-License-Identifier: MIT -->
# Test plan: PowerSnip

Self-contained: no fixture. Haiku/Renku only (PLATFORMS="haiku").

## Fresh state
Delete `~/config/settings/PowerSnip/` before launching. Install the .hpkg,
then restart input_server once (`/system/servers/input_server -q`) so the
filter loads.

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
