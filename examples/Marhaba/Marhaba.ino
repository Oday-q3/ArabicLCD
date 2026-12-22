// Marhaba - Arabic and Latin text on a 20x4 I2C character LCD.
//
// Wiring (unplug USB before changing wires):
//   LCD GND -> GND    LCD VCC -> 5V    LCD SDA -> A4    LCD SCL -> A5
//
// Five screens, 3 seconds each:
//   مرحبا / Hello       أهلا وسهلا / Welcome     شكرا / Thank you
//   مع السلامة / Goodbye
//   and one screen showing consecutive prints and manual placement.

#include <ArabicLCD.h>

// I2C address (0x27 or 0x3F on most backpacks), columns, rows.
// ArabicLCD is LiquidCrystal_I2C with Arabic added, so init(), backlight(),
// setCursor(), print() and clear() work exactly as in that library.
ArabicLCD lcd(0x27, 20, 4);

void setup()
{
  lcd.init();
  lcd.backlight();
}

void loop()
{
  // Arabic text goes to the RIGHT edge of the row by itself.
  // setCursor only chooses the row here (the 0 for the column is ignored).
  // Latin text starts at the cursor column, as always.
  lcd.setCursor(0, 0);
  lcd.print("مرحبا");
  lcd.setCursor(0, 2);
  lcd.print("Hello");
  delay(3000);
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("أهلا وسهلا");
  lcd.setCursor(0, 2);
  lcd.print("Welcome");
  delay(3000);
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("شكرا");
  lcd.setCursor(0, 2);
  lcd.print("Thank you");
  delay(3000);
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("مع السلامة");
  lcd.setCursor(0, 2);
  lcd.print("Goodbye");
  delay(3000);
  lcd.clear();

  // Consecutive prints on the same row (no setCursor in between) are placed
  // one after another to the LEFT, the way Arabic is written. These three
  // prints make "مرحبا بك" at the right end of row 0.
  lcd.setCursor(0, 0);
  lcd.print("مرحبا");
  lcd.print(" ");
  lcd.print("بك");

  lcd.setCursor(0, 1);
  lcd.print("Auto: right edge");

  // Manual placement: switch automatic alignment off, and the Arabic word
  // starts at the cursor column like Latin text (here columns 0-4).
  lcd.setAutoAlign(false);
  lcd.setCursor(0, 3);
  lcd.print("مرحبا");
  lcd.setCursor(7, 3);
  lcd.print("<- manual");
  lcd.setAutoAlign(true);  // back to automatic for the next loop
  delay(3000);
  lcd.clear();
}
