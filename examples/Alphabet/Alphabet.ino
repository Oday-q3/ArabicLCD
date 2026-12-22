// Alphabet - every Arabic letter and its joined forms, one page at a time,
// for checking the shapes on the real LCD.
//
// 21 pages, 4 seconds each, then it starts again. Every page begins with
// lcd.clear() and uses at most 8 different letter forms (the LCD has only
// 8 custom-character slots). Row 3 shows the page number; Tools > Serial
// Monitor (9600 baud) lists what each page shows.
//
// How to read the pages (Arabic is right-aligned, read from the right):
//   pages 1-4   : the 28 letters, isolated, 7 per page
//   pages 5-15  : two letters per page, each as  "X XXX"
//                 = isolated, then initial + medial + final joined
//   pages 16-17 : letters that never join forward, each as "X ـX"
//                 = isolated, then final (after a stretch line ـ)
//   pages 18-19 : hamza forms, lam-alef, teh marbuta, alef maksura
//   page 20     : the words مرحبا and شكرا
//   page 21     : a sentence with a number, and a line made of four prints

#include <ArabicLCD.h>

ArabicLCD lcd(0x27, 20, 4);

const int PAGE_COUNT = 21;
const unsigned long PAGE_TIME = 4000;  // milliseconds per page

int page = 0;
unsigned long pageStart = 0;

// Print one line on a row. Arabic lines go to the right edge by themselves.
void printRow(uint8_t row, const __FlashStringHelper *text) {
  lcd.setCursor(0, row);
  lcd.print(text);
}

// Draw page number 0..PAGE_COUNT-1.
void showPage(int number) {
  lcd.clear();
  lcd.clearArabicError();

  if (number == 0) {
    printRow(0, F("ا ب ت ث ج ح خ"));
    printRow(2, F("isolated 1-7"));
  } else if (number == 1) {
    printRow(0, F("د ذ ر ز س ش ص"));
    printRow(2, F("isolated 8-14"));
  } else if (number == 2) {
    printRow(0, F("ض ط ظ ع غ ف ق"));
    printRow(2, F("isolated 15-21"));
  } else if (number == 3) {
    printRow(0, F("ك ل م ن ه و ي"));
    printRow(2, F("isolated 22-28"));
  } else if (number == 4) {
    printRow(0, F("ب ببب"));
    printRow(1, F("ت تتت"));
    printRow(2, F("beh  teh"));
  } else if (number == 5) {
    printRow(0, F("ث ثثث"));
    printRow(1, F("ج ججج"));
    printRow(2, F("theh  jeem"));
  } else if (number == 6) {
    printRow(0, F("ح ححح"));
    printRow(1, F("خ خخخ"));
    printRow(2, F("hah  khah"));
  } else if (number == 7) {
    printRow(0, F("س سسس"));
    printRow(1, F("ش ششش"));
    printRow(2, F("seen  sheen"));
  } else if (number == 8) {
    printRow(0, F("ص صصص"));
    printRow(1, F("ض ضضض"));
    printRow(2, F("sad  dad"));
  } else if (number == 9) {
    printRow(0, F("ط ططط"));
    printRow(1, F("ظ ظظظ"));
    printRow(2, F("tah  zah"));
  } else if (number == 10) {
    printRow(0, F("ع ععع"));
    printRow(1, F("غ غغغ"));
    printRow(2, F("ain  ghain"));
  } else if (number == 11) {
    printRow(0, F("ف ففف"));
    printRow(1, F("ق ققق"));
    printRow(2, F("feh  qaf"));
  } else if (number == 12) {
    printRow(0, F("ك ككك"));
    printRow(1, F("ل للل"));
    printRow(2, F("kaf  lam"));
  } else if (number == 13) {
    printRow(0, F("م ممم"));
    printRow(1, F("ن ننن"));
    printRow(2, F("meem  noon"));
  } else if (number == 14) {
    printRow(0, F("ه ههه"));
    printRow(1, F("ي ييي"));
    printRow(2, F("heh  yeh"));
  } else if (number == 15) {
    printRow(0, F("ا ـا د ـد ذ ـذ"));
    printRow(2, F("alef dal thal"));
  } else if (number == 16) {
    printRow(0, F("ر ـر ز ـز و ـو"));
    printRow(2, F("reh zain waw"));
  } else if (number == 17) {
    printRow(0, F("ء آ أ إ ؤ لا"));
    printRow(1, F("ـلا"));
    printRow(2, F("hamza, lam-alef"));
  } else if (number == 18) {
    printRow(0, F("ة ـة ى ـى ئ"));
    printRow(1, F("ـآ ـأ"));
    printRow(2, F("extra forms"));
  } else if (number == 19) {
    printRow(0, F("مرحبا"));
    printRow(1, F("شكرا"));
    printRow(2, F("words"));
  } else {
    printRow(0, F("عندي 5 كتب!"));  // from the right: the word, 5, the word, !
    printRow(1, F("عندي "));          // the next prints continue this line
    lcd.print(12);
    lcd.print(':');
    lcd.print(30);                    // reads 12:30, left of the word
    printRow(2, F("mixed lines"));
  }

  lcd.setCursor(0, 3);
  lcd.print(F("Page "));
  lcd.print(number + 1);
  lcd.print(F("/"));
  lcd.print(PAGE_COUNT);

  Serial.print(F("Page "));
  Serial.print(number + 1);
  Serial.print(F(": slots used "));
  Serial.print(lcd.usedSlots());
  Serial.print(F(", "));
  Serial.println(ArabicLCD::resultText(lcd.lastArabicError()));
  if (lcd.lastArabicError() != ARABIC_OK) {
    lcd.print(F(" ERR"));  // something did not fit or was not recognised
  }
}

void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  showPage(page);
  pageStart = millis();
}

void loop() {
  // millis() - pageStart is how long the current page has been showing.
  if (millis() - pageStart >= PAGE_TIME) {
    page = page + 1;
    if (page >= PAGE_COUNT) {
      page = 0;
    }
    showPage(page);
    pageStart = millis();
  }
}
