// SlotTest - checks custom-slot reuse, alignment and the error cases.
// Run this AFTER the Marhaba example works.
// Open Tools > Serial Monitor at 9600 baud to read each check.
//
// What you should see on the LCD (three screens):
//   first 5 seconds:
//     row 0 :                مرحبا        (columns 15-19)
//     row 1 :                             (empty: حب was printed and erased)
//     row 2 :              بكر بكر        (columns 13-19)
//     row 3 : PASS 10 of 10       مم      (مم in columns 18-19)
//   next 5 seconds:
//     row 0 :         ????? السلام        (عليكم does not fit -> ?????)
//     row 1 :  سلام سلام سلام سلام سلام   (a 6th سلام was cut off on the left)
//     row 3 : PASS 15 of 15
//   finally:
//     row 0 : Temp:          مرحبا        (Latin left, Arabic right)
//     row 1 :             -5 مرحبا        (three prints, placed right to left)
//     row 2 : مرحبا                       (automatic alignment off)
//     row 3 : PASS 16 of 16

#include <ArabicLCD.h>

ArabicLCD lcd(0x27, 20, 4);

int passed = 0;
int total = 0;

// Record one check and report it on Serial.
void report(const __FlashStringHelper *name, bool ok) {
  total = total + 1;
  if (ok) {
    passed = passed + 1;
    Serial.print(F("PASS  "));
  } else {
    Serial.print(F("FAIL  "));
  }
  Serial.print(name);
  Serial.print(F("  -> "));
  Serial.print(ArabicLCD::resultText(lcd.lastArabicError()));
  Serial.print(F(", slots used "));
  Serial.println(lcd.usedSlots());
}

// Check the last error and the number of slots in use, then reset the error.
void check(const __FlashStringHelper *name, ArabicResult expectedError, uint8_t expectedSlots) {
  bool ok = (lcd.lastArabicError() == expectedError) && (lcd.usedSlots() == expectedSlots);
  report(name, ok);
  lcd.clearArabicError();
}

void showSummary() {
  lcd.setCursor(0, 3);
  if (passed == total) {
    lcd.print(F("PASS "));
  } else {
    lcd.print(F("FAIL "));
  }
  lcd.print(passed);
  lcd.print(F(" of "));
  lcd.print(total);
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();

  // 1. Five different forms: م initial, ر final, ح initial, ب medial, ا final.
  //    Automatic alignment puts the word at the right edge (columns 15-19).
  lcd.setCursor(0, 0);
  lcd.print("مرحبا");
  check(F("1 marhaba uses 5 slots"), ARABIC_OK, 5);

  // 2. Same word in the same place: everything is reused.
  lcd.setCursor(0, 0);
  lcd.print("مرحبا");
  check(F("2 redraw reuses slots"), ARABIC_OK, 5);

  // 3. حب: ح initial is reused, ب final is new -> 6. (columns 18-19)
  lcd.setCursor(0, 1);
  lcd.print("حب");
  check(F("3 hubb adds 1 slot"), ARABIC_OK, 6);

  // 4. بكر بكر: ب initial + ك medial are new, ر final reused. The second
  //    word repeats the same forms, so no extra slots -> 8 (all used).
  lcd.setCursor(0, 2);
  lcd.print("بكر بكر");
  check(F("4 repeated word reuses"), ARABIC_OK, 8);

  // 5. All 8 slots are visible. مم needs م final (new), so it shows "??".
  //    Nothing else on the screen changes.
  lcd.setCursor(0, 3);
  lcd.print("مم");
  check(F("5 9th form shows ??"), ARABIC_ERR_NO_FREE_SLOTS, 8);

  // 6. Erase حب with two spaces (Latin text: it goes exactly to column 18).
  //    ب final is no longer visible -> 7 in use.
  lcd.setCursor(18, 1);
  lcd.print("  ");
  check(F("6 erasing frees a slot"), ARABIC_OK, 7);

  // 7. Now مم fits, using the freed slot -> 8.
  lcd.setCursor(0, 3);
  lcd.print("مم");
  check(F("7 freed slot reused"), ARABIC_OK, 8);

  // 8. Manual placement: پ (Persian pe, no glyph) becomes '?' in column 0.
  lcd.setAutoAlign(false);
  lcd.setCursor(0, 3);
  lcd.print("پ");
  check(F("8 unsupported letter"), ARABIC_ERR_UNSUPPORTED_CHAR, 8);
  Serial.print(F("      unsupported code point: 0x"));
  Serial.println(lcd.lastUnsupported(), HEX);  // expect 67E

  // 9. Half of a UTF-8 letter (only the first byte of م): '?' in column 1.
  lcd.print("\xD9");
  check(F("9 broken UTF-8"), ARABIC_ERR_BAD_UTF8, 8);
  lcd.setAutoAlign(true);

  // 10. textWidth: vowel marks take no cell, لا is one cell.
  bool widthsOk = (lcd.textWidth("مَرْحَبًا") == 5) && (lcd.textWidth("لا") == 1) &&
                  (lcd.textWidth("Hi مرحبا") == 8);
  report(F("10 textWidth"), widthsOk);

  showSummary();
  delay(5000);

  // 11. clear() empties the screen, so no slot is in use any more.
  lcd.clear();
  check(F("11 clear frees all"), ARABIC_OK, 0);

  // 12. Vowel marks are skipped: same 5 forms as مرحبا.
  lcd.setCursor(0, 0);
  lcd.print("مَرْحَبًا");
  check(F("12 harakat skipped"), ARABIC_OK, 5);

  // 13. ل + ا becomes the single lam-alef glyph.
  lcd.setCursor(0, 1);
  lcd.print("لا");
  check(F("13 lam-alef"), ARABIC_OK, 6);

  // 14. On a clear screen السلام fits (5 forms) but عليكم needs 5 more:
  //     السلام is shown, عليكم becomes ?????.
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("السلام عليكم");
  check(F("14 word that does not fit"), ARABIC_ERR_NO_FREE_SLOTS, 5);

  // 15. Six times سلام = 23 cells (سلام is 3 cells: س + لا + م). They do not
  //     fit in 20: the left-most 3 (the 6th word) are cut off. All its forms
  //     are already loaded, so still 5 slots.
  lcd.setCursor(0, 1);
  lcd.print("سلام سلام سلام سلام سلام سلام");
  check(F("15 too long is cut"), ARABIC_ERR_TOO_LONG, 5);

  showSummary();
  delay(5000);

  // 16. Look at the screen for this one (see the top of this file).
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp:");    // Latin: from column 0
  lcd.print("مرحبا");    // Arabic: right edge of the same row
  lcd.setCursor(0, 1);
  lcd.print("مرحبا");    // right edge
  lcd.print(" ");        // then to its left
  lcd.print(-5);         // then "-5" to the left of that
  lcd.setAutoAlign(false);
  lcd.setCursor(0, 2);
  lcd.print("مرحبا");    // manual: columns 0-4
  lcd.setAutoAlign(true);
  check(F("16 alignment screen"), ARABIC_OK, 5);

  showSummary();
  Serial.print(F("Done: "));
  Serial.print(passed);
  Serial.print(F(" of "));
  Serial.println(total);
  Serial.println(F("Now compare the LCD with the picture at the top of SlotTest.ino"));
}

void loop() {
}
