# ArabicLCD

Arabic text on a 20x4 (or 16x2) HD44780 character LCD with a PCF8574 I2C backpack, used exactly like `LiquidCrystal_I2C`:

```cpp
#include <ArabicLCD.h>

ArabicLCD lcd(0x27, 20, 4);

void setup() {
  lcd.init();
  lcd.backlight();
}

void loop() {
  lcd.setCursor(0, 0);
  lcd.print("مرحبا");
  lcd.setCursor(0, 2);
  lcd.print("Hello");
  delay(3000);
  lcd.clear();
}
```

Each letter form uses one normal 5x8 cell, the same size as a Latin letter. It needs the **LiquidCrystal I2C** library (tested with 1.1.2). `ArabicLCD` is that same class with Arabic added, so `init()`, `backlight()`, `setCursor()`, `print()`, `clear()`, `createChar()` and the rest work as before.

## Install

**Library Manager:** in the Arduino IDE, open **Tools → Manage Libraries…**, search for `ArabicLCD` and click **Install**. Accept the offer to install LiquidCrystal I2C too.

**ZIP:** if the search does not find it yet, download the ZIP from the [releases page](https://github.com/Oday-q3/ArabicLCD/releases) and use **Sketch → Include Library → Add .ZIP Library…**. Install `LiquidCrystal I2C` from the Library Manager as well.

Then open **File → Examples → ArabicLCD → Marhaba**.

## Wiring

| LCD pin | Arduino Uno |
|---|---|
| GND | GND |
| VCC | 5V |
| SDA | A4 |
| SCL | A5 |

Unplug USB before you move any wire. The examples use address `0x27`. If your display stays empty, try `0x3F`.

## What is supported

- **All 28 letters:** ا ب ت ث ج ح خ د ذ ر ز س ش ص ض ط ظ ع غ ف ق ك ل م ن ه و ي
- **Extra letters:** ء آ أ إ ؤ ئ ة ى and the stretch line ـ
- **Lam-alef:** ل followed by ا أ إ آ automatically becomes one lam-alef glyph (لا لأ لإ لآ), as in normal Arabic writing.
- **Joining forms:** every letter becomes isolated, initial, medial or final depending on its neighbours. ا د ذ ر ز و (and ء) never join the next letter, as in real Arabic.
- **Vowel marks** (ـَ ـِ ـُ ـّ ـْ, tanween): accepted but not drawn. There is no room in a 5x8 cell. `مَرْحَبًا` shows as `مرحبا`.
- **Arabic digits** ٠١٢٣٤٥٦٧٨٩ are shown with the LCD's own 0–9.
- **Arabic punctuation** ، ؛ ؟ ٪ and the Arabic decimal and thousands marks.
- **The degree sign** `°`, in one print (`"23°C"`) or as `lcd.write(0xDF)`. It uses the LCD's own font (the common ROM A00).
- **Latin** letters, digits and signs print exactly as before.

## Where text goes on the screen

### Automatic alignment (the default)

Text that contains Arabic ends at the **right edge of the current row** by itself. The current row is the one from your last `lcd.setCursor()`, or row 0 after `lcd.clear()`/`lcd.home()`. The column you gave to `setCursor` is not used for Arabic.

```
lcd.setCursor(0, 0);  lcd.print("مرحبا");
column:  0 ... 14 15 16 17 18 19
                  ا  ب  ح  ر  م     <- read from the right: م ر ح ب ا
```

Latin-only text is not affected. It starts at the cursor column and goes right, exactly as before.

The library calculates the position and writes the cells left to right itself, so it does not use `lcd.rightToLeft()`. Even if your sketch has called `rightToLeft()`, Arabic still lands in the same place.

### Consecutive `print()` calls

Several prints on one row look exactly like one print of the whole text. The library remembers the line and adds to it, until your next `setCursor()`, `clear()` or `home()`.

| What you print | What the row shows (right edge) |
|---|---|
| `"مرحبا"` | مرحبا, ending at column 19. The column you gave to `setCursor` is ignored. |
| then `" "` and `"بك"` | مرحبا بك |
| `"الوقت "` then `12`, `':'`, `30` | الوقت, with `12:30` to its left |
| `"الحرارة: "` then `23`, `"°C"` | الحرارة, a colon, then `23°C` to the left |
| `"Temp:"` then `"مرحبا"` | `Temp:` stays at columns 0-4, because it was printed before the Arabic line began. مرحبا goes to the right edge. |

- **Letters join across prints:** `"با"` then `"ب"` shows باب. Print a space if you want separate words.
- **Too long:** a line is at most one row. What does not fit at its end is not shown, and `lastArabicError()` returns `ARABIC_ERR_TOO_LONG`.
- **Redrawing** the same text after `setCursor` lands in the same cells, so it does not flicker. If the new text is shorter, the left end of the old one stays visible, as with Latin text. Print spaces over it, or call `clear()`.

### Numbers, Latin words and signs in Arabic text

An Arabic line is read from the right. Latin words and numbers inside it still read left to right: `"عندي 25 كتب"` shows عندي on the right, then `25`, then كتب.

- Latin letters and digits, and whatever stands between them, stay together: `12:30`, `-5%`, `Hi 5 cm`.
- Other signs follow the Arabic: the `!` of `"مرحبا!"` is at the left end, and brackets are mirrored so they still enclose their text.
- If a text **starts** with a Latin word, it keeps left-to-right order: `"Hi مرحبا"` shows `Hi` on the left.

### Manual positioning

```cpp
lcd.setAutoAlign(false);   // manual
lcd.setCursor(3, 1);
lcd.print("مرحبا");        // columns 3-7, read right to left inside them
lcd.setAutoAlign(true);    // automatic again
```

With automatic alignment off, Arabic text takes the cells from the cursor to the right, just like Latin text. The letters inside still read right to left: `م` ends up in column 7 and `ا` in column 3. The cursor then moves on to column 8, so the next print goes to the right of it. Each print is put in order on its own. `lcd.autoAlign()` tells you which mode is on. `lcd.textWidth("...")` gives the number of cells a text needs, if you want to calculate positions yourself.

### `println`

`println()` works, but its line break is not shown: an LCD has no new line, so use `setCursor` for the next row.

## The one real limit: 8 forms per screen

The LCD has only **8 custom-character slots**. Software cannot add more. Every *different* Arabic letter form that is visible at the same time needs one slot:

- **Repeats are free.** The same form appearing again reuses its slot, so `بكر بكر` needs only 3 slots.
- **Slots are freed automatically.** A slot is free again as soon as its form is no longer visible anywhere: after `lcd.clear()`, or when you overwrite those cells with other text or spaces.
- **Overflow shows `?`.** If a word would need a 9th form, that whole word is shown as `?`, and `lcd.lastArabicError()` returns `ARABIC_ERR_NO_FREE_SLOTS`. Nothing already on the screen changes.

Most words and short phrases fit easily: مرحبا needs 5, شكرا 4, أهلا وسهلا 6, مع السلامة 7. Longer phrases can need more: السلام عليكم needs 10, so on one screen the second word would show as `?????`. Split such text across screens with `lcd.clear()` in between, as in the Marhaba example.

**Check a screen before uploading:** if you have Python on your PC, run this from the library folder:

```
python extras/preview.py "السلام عليكم" "Hello"
```

It prints how many forms the screen needs, and writes `extras/preview.svg`, a picture of the letter shapes. It is only a preview, not a photo of the LCD.

## Extra functions

| Call | What it does |
|---|---|
| `lcd.setAutoAlign(on)` | `true` (default): Arabic goes to the right edge. `false`: Arabic starts at the cursor column. |
| `lcd.autoAlign()` | Which mode is on. |
| `lcd.textWidth(text)` | Number of cells `text` will use (vowel marks count 0, لا counts 1). |
| `lcd.usedSlots()` / `lcd.freeSlots()` | How many of the 8 custom slots are visible right now. |
| `lcd.lastArabicError()` | The last problem since `clearArabicError()`, or `ARABIC_OK`. |
| `lcd.clearArabicError()` | Reset that to `ARABIC_OK`. |
| `lcd.lastUnsupported()` | The Unicode number of the last character that had no glyph. |
| `ArabicLCD::resultText(code)` | A short English text for a code, for `Serial.println`. |

| Code | Meaning | Shown as |
|---|---|---|
| `ARABIC_OK` | no problem | |
| `ARABIC_ERR_UNSUPPORTED_CHAR` | a character with no glyph (e.g. Persian پ, Cyrillic, é) | `?` |
| `ARABIC_ERR_BAD_UTF8` | broken text bytes | `?` |
| `ARABIC_ERR_NO_FREE_SLOTS` | a word needed a 9th form | the word as `?` |
| `ARABIC_ERR_BAD_POSITION` | `setCursor` column far outside the LCD (manual mode) | `?` |
| `ARABIC_ERR_TOO_LONG` | an Arabic line was longer than the row | its end is missing |

## Notes

- **Your own `createChar()`** still works, also after `lcd.rightToLeft()`. A slot you fill yourself is never used for Arabic until the next `lcd.init()`, but it leaves one slot fewer for Arabic.
- **`setAutoAlign(false)`** is a setting of yours: `lcd.init()` and `lcd.clear()` do not switch it back on.
- **RAM:** text in quotes uses RAM, and each Arabic letter takes 2 bytes. For long sketches, use `lcd.print(F("مرحبا"))` to keep the text in flash. Arabic inside `F()` works for up to 80 bytes per piece.
- **Joining gaps:** the LCD leaves a gap of about one dot between cells, so joining lines look slightly broken. The glyphs are a 5x8 approximation, not printed typography.
- **Scrolling** (`scrollDisplayLeft()`, `autoscroll()`) works. The library tracks the LCD's memory, not just what is visible.
- **Changing a letter's shape:** edit its pattern in `src/ArabicLCD.cpp`. Each `0b00100` line is one row of the cell, and each `1` is a lit dot. Keep row 5 (the baseline) touching the right edge for forms that join the letter on their right, and the left edge for forms that join on their left. `extras/preview.py` checks this.

## Examples

- **Marhaba** shows four screens (مرحبا, أهلا وسهلا, شكرا, مع السلامة), each with English underneath, written the same way as a normal LCD sketch. A fifth screen shows consecutive prints (`مرحبا` + `" "` + `بك`) and manual placement.
- **SlotTest** runs 16 checks: slot reuse, freeing by erasing, a word that does not fit, unsupported letters, broken text, vowel marks, lam-alef, `textWidth`, text that is too long, and a final screen with automatic, consecutive and manual placement. It reports on the Serial Monitor at 9600 baud and shows `PASS … of …` on the LCD. The top of `SlotTest.ino` shows what each screen should look like.

- **Alphabet** shows every letter on 21 pages of 4 seconds each, with `lcd.clear()` between pages and at most 8 forms per page. Pages 1–4 show the 28 isolated letters. Pages 5–15 show each two-way-joining letter as isolated plus initial–medial–final (`ب ببب`). Pages 16–17 show the letters that do not join forward (`ا ـا`). Pages 18–19 show the hamza forms, lam-alef, ة and ى. Page 20 shows the words مرحبا and شكرا. Page 21 shows a sentence with a number and a line made of several prints. Use it to check the shapes on your own LCD.

## Test status

| Check | Status |
|---|---|
| Compiles for Arduino Uno (ATmega328P) | Built from the command line with the IDE's avr-gcc 7.3.0, AVR core 1.8.8 and the Uno flags. `-Wall -Wextra` gave no warnings from ArabicLCD or the examples. |
| Marhaba memory | 9,446 bytes flash (29%), 571 bytes static RAM (27%) |
| SlotTest memory | 12,740 bytes flash (39%), 782 bytes static RAM (38%) |
| Alphabet memory | 12,610 bytes flash (39%), 630 bytes static RAM (30%) |
| On a real LCD | 0.3.0: مرحبا, right alignment and the 28 isolated letters were seen on a Maker UNO with a 20x4 LCD. The shapes redrawn in 0.3.2 (ك initial/medial, ح ج خ) and the order of mixed lines are checked on a PC only, not yet on the LCD. |

## Licence

MIT. See `LICENSE`.
