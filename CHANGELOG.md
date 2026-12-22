# Changelog

## 0.3.2

First public release.

- Full Arabic alphabet with joining forms, hamza letters and lam-alef, one normal 5x8 cell per letter.
- Arabic lines are right-aligned automatically. `setAutoAlign(false)` switches to manual placement.
- Numbers and Latin words inside Arabic lines stay readable, and consecutive prints continue the same line.
- The 8 custom-character slots of the display are reused and freed automatically.
- Tested on a PC against a simulated display and compiled for the Arduino Uno. The letter shapes redrawn in this version still have to be confirmed on a real display.
