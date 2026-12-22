// ArabicLCD - Arabic text on an I2C character LCD (HD44780 + PCF8574 backpack).
//
// Use it exactly like LiquidCrystal_I2C:
//
//   #include <ArabicLCD.h>
//   ArabicLCD lcd(0x27, 20, 4);
//
//   lcd.init();
//   lcd.backlight();
//   lcd.setCursor(0, 0);
//   lcd.print("مرحبا");      // Arabic: joined letter forms, right to left
//   lcd.setCursor(0, 1);
//   lcd.print("Hello");      // Latin: exactly as before
//
// How Arabic is placed (automatic alignment, on by default):
//   * text that contains Arabic ends at the RIGHT edge of the current row
//     (the row of your last setCursor). The column you gave is not used.
//   * the next prints on the same row, without setCursor()/clear() in
//     between, continue that line, exactly as if you had printed the whole
//     text at once. Latin words and numbers inside it stay readable:
//     lcd.print("عندي "); lcd.print(25);  shows 25 to the left of عندي.
//   * your next setCursor(), clear() or home() ends the line.
//   * Latin-only text on any other row prints at the cursor and
//     goes right, exactly as before.
// lcd.setAutoAlign(false) switches this off: then Arabic text takes the cells
// from the cursor to the right, like Latin text (its letters still read
// right to left inside those cells).
//
// The hardware limit: the LCD has only 8 custom-character slots. Each
// different Arabic letter FORM that is visible needs one slot. The library
// reuses slots for repeated forms and frees a slot as soon as its form is no
// longer visible anywhere (after lcd.clear() or when the cells are
// overwritten). If a word would need a 9th form, that whole word is shown as
// '?' and lastArabicError() reports ARABIC_ERR_NO_FREE_SLOTS. Nothing already
// on the screen is ever changed by this.
//
// MIT licence - see the LICENSE file in the library folder.

#ifndef ARABIC_LCD_H
#define ARABIC_LCD_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

// The LCD has exactly 8 custom-character slots (numbers 0..7).
#define ARABIC_LCD_SLOT_COUNT 8

// Longest text (in cells) that is put in reading order as one piece. An
// automatically aligned line is never longer than one row anyway.
#define ARABIC_LCD_MAX_RUN 40

// What went wrong most recently (see lastArabicError()).
enum ArabicResult {
  ARABIC_OK = 0,
  ARABIC_ERR_BAD_UTF8,          // broken UTF-8 bytes (shown as '?')
  ARABIC_ERR_UNSUPPORTED_CHAR,  // a character with no glyph (shown as '?')
  ARABIC_ERR_NO_FREE_SLOTS,     // would need more than 8 letter forms on screen (shown as '?')
  ARABIC_ERR_BAD_POSITION,      // the cursor was outside the LCD memory
  ARABIC_ERR_TOO_LONG           // an Arabic line was longer than the row: its end is not shown
};

class ArabicLCD : public LiquidCrystal_I2C {
public:
  // Same three numbers as LiquidCrystal_I2C: I2C address, columns, rows.
  ArabicLCD(uint8_t address, uint8_t columns, uint8_t rows);

  // These work exactly like in LiquidCrystal_I2C. They are listed here
  // because ArabicLCD also has to keep track of the cursor and the screen.
  void init();
  void begin(uint8_t columns, uint8_t rows, uint8_t charsize = LCD_5x8DOTS);
  void clear();
  void home();
  void setCursor(uint8_t column, uint8_t row);
  void leftToRight();
  void rightToLeft();

  // Your own custom characters still work. A slot you fill with createChar()
  // is never used for Arabic again (until lcd.init()).
  void createChar(uint8_t slot, uint8_t pattern[]);
  void load_custom_character(uint8_t slot, uint8_t *pattern);

  // print() accepts normal text, numbers and String objects as always.
  // Text in F("...") also works with Arabic (up to 80 bytes per piece).
  // println() works too, but its line break is not shown (an LCD has no
  // new line; use setCursor for the next row).
  using Print::print;
  size_t print(const __FlashStringHelper *text);
  size_t print(int number, int base = DEC);
  size_t print(long number, int base = DEC);
  size_t print(double number, int digits = 2);

  using Print::println;
  size_t println(const __FlashStringHelper *text);
  size_t println(int number, int base = DEC);
  size_t println(long number, int base = DEC);
  size_t println(double number, int digits = 2);

  // Every printed character and string passes through these two.
  virtual size_t write(uint8_t value);
  virtual size_t write(const uint8_t *buffer, size_t size);

  // Automatic right alignment of Arabic (see the top of this file).
  //   lcd.setAutoAlign(false);  // manual: text starts at the cursor column
  //   lcd.setAutoAlign(true);   // automatic again (the default)
  void setAutoAlign(bool on);
  bool autoAlign() const { return _autoAlign; }

  // How many cells a text will use (vowel marks 0, لا 1).
  uint8_t textWidth(const char *text);

  // How many of the 8 custom slots are showing something right now.
  uint8_t usedSlots();
  uint8_t freeSlots();

  // The most recent problem since the last clearArabicError() (or ARABIC_OK).
  ArabicResult lastArabicError() const { return _lastError; }
  void clearArabicError() { _lastError = ARABIC_OK; }

  // The character that caused ARABIC_ERR_UNSUPPORTED_CHAR (Unicode number).
  uint16_t lastUnsupported() const { return _lastUnsupported; }

  // A short English description of a result code, stored in flash.
  // Example: Serial.println(ArabicLCD::resultText(lcd.lastArabicError()));
  static const __FlashStringHelper *resultText(ArabicResult result);

private:
  void resetScreenMemory();
  void moveCursor(uint8_t column, uint8_t row);
  size_t putCode(uint8_t value);
  uint8_t lineLimit() const;
  void addToLine(const uint8_t *buffer, size_t size);
  void drawLine();
  void writeText(const uint8_t *buffer, size_t size);
  uint8_t cellIndex(uint8_t address) const;
  uint8_t nextAddress(uint8_t address) const;
  void restoreAddress();
  size_t readCells(const uint8_t *text, size_t size, uint16_t cells[],
                   uint8_t &count, uint8_t limit, bool recordErrors);
  void chooseForms(const uint16_t cells[], uint8_t count, uint8_t glyphs[]);
  void drawCells(const uint16_t cells[], uint8_t count, bool keepOuterSpaces);
  void countSlotUse(uint8_t uses[]);
  bool loadGlyphs(const uint8_t glyphs[], uint8_t first, uint8_t last, uint8_t count);
  uint8_t findSlot(uint8_t glyph) const;
  void uploadGlyph(uint8_t slot, uint8_t glyph);
  void sendPattern(uint8_t slot, uint8_t pattern[]);

  uint8_t _columnCount;
  uint8_t _rowCount;

  // What the LCD memory shows: for each of its 80 character cells, the
  // custom slot (0..7) displayed there, or "none". This is how the library
  // knows when a slot is no longer visible and can be reused.
  uint8_t _cells[80];
  bool _cellsKnown;        // false if text was written somewhere we could not follow

  uint8_t _address;        // where the next character goes (LCD memory address)
  bool _movesLeft;         // true after rightToLeft()
  bool _sendingPattern;    // true while createChar() sends its 8 pattern bytes

  // Automatic alignment
  bool _autoAlign;         // setAutoAlign()
  uint8_t _cursorRow;      // row of the last setCursor() / clear() / home()
  uint8_t _flowRow;        // the row that holds the current Arabic line, or none
  uint16_t _line[ARABIC_LCD_MAX_RUN];  // that line, in the order it was printed
  uint8_t _lineLength;     // how many cells of _line are used
  uint8_t _lineShown;      // how many cells it covers on the screen
  bool _lineFull;          // something did not fit: nothing more is added

  uint8_t _slotGlyph[ARABIC_LCD_SLOT_COUNT];  // which glyph is loaded in each slot

  ArabicResult _lastError;
  uint16_t _lastUnsupported;
};

#endif
