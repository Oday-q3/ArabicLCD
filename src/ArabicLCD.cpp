// ArabicLCD - implementation. MIT licence, see LICENSE.

#include "ArabicLCD.h"
#include <avr/pgmspace.h>  // PROGMEM, memcpy_P: keep tables in flash, not RAM
#include <string.h>

// ---------------------------------------------------------------------------
// 1. Glyph bitmaps
// ---------------------------------------------------------------------------
// Each glyph is one normal LCD cell: 8 rows of 5 dots.
//   * one line below = one row, top row first
//   * 1 = dot on, 0 = dot off, the left-most digit is the left-most dot
//
// Shared layout so neighbouring letters line up:
//   rows 0-1 : dots and hamza above the letter
//   rows 2-4 : body of the letter (alef, lam, kaf, tah are taller)
//   row  5   : BASELINE - the joining line between letters
//   rows 6-7 : below the line (dots of beh/jeem/yeh, tails of reh, meem...)
//
// Joining rule (extras/preview.py checks it):
//   * a form that joins the letter on its RIGHT (final, medial) has a dot in
//     the right-most column of row 5
//   * a form that joins the letter on its LEFT (initial, medial) has a dot in
//     the left-most column of row 5
//
// Some letters use one glyph for two forms (for example seen isolated and
// seen final). That saves custom slots on the screen.
//
// PROGMEM means "store this table in the 32 KB flash memory instead of the
// 2 KB RAM". A glyph is copied into a small 8-byte RAM buffer only at the
// moment it is sent to the LCD.
//
// You may edit these patterns to change how a letter looks.

enum GlyphId {
  G_HAMZA,
  G_ALEF_MADDA_ISOLATED,
  G_ALEF_MADDA_FINAL,
  G_ALEF_HAMZA_ISOLATED,
  G_ALEF_HAMZA_FINAL,
  G_WAW_HAMZA,
  G_ALEF_HAMZA_BELOW_ISOLATED,
  G_ALEF_HAMZA_BELOW_FINAL,
  G_YEH_HAMZA_ISOLATED,
  G_YEH_HAMZA_INITIAL,
  G_YEH_HAMZA_MEDIAL,
  G_YEH_HAMZA_FINAL,
  G_ALEF_ISOLATED,
  G_ALEF_FINAL,
  G_BEH_ISOLATED,
  G_BEH_INITIAL,
  G_BEH_MEDIAL,
  G_BEH_FINAL,
  G_TEH_MARBUTA_ISOLATED,
  G_TEH_MARBUTA_FINAL,
  G_TEH_ISOLATED,
  G_TEH_INITIAL,
  G_TEH_MEDIAL,
  G_TEH_FINAL,
  G_THEH_ISOLATED,
  G_THEH_INITIAL,
  G_THEH_MEDIAL,
  G_THEH_FINAL,
  G_JEEM_ISOLATED,
  G_JEEM_INITIAL,
  G_JEEM_FINAL,
  G_HAH_ISOLATED,
  G_HAH_INITIAL,
  G_HAH_FINAL,
  G_KHAH_ISOLATED,
  G_KHAH_INITIAL,
  G_KHAH_FINAL,
  G_DAL_ISOLATED,
  G_DAL_FINAL,
  G_THAL_ISOLATED,
  G_THAL_FINAL,
  G_REH_ISOLATED,
  G_REH_FINAL,
  G_ZAIN_ISOLATED,
  G_ZAIN_FINAL,
  G_SEEN_START,
  G_SEEN_END,
  G_SHEEN_START,
  G_SHEEN_END,
  G_SAD_START,
  G_SAD_END,
  G_DAD_START,
  G_DAD_END,
  G_TAH_START,
  G_TAH_END,
  G_ZAH_START,
  G_ZAH_END,
  G_AIN_ISOLATED,
  G_AIN_INITIAL,
  G_AIN_MEDIAL,
  G_AIN_FINAL,
  G_GHAIN_ISOLATED,
  G_GHAIN_INITIAL,
  G_GHAIN_MEDIAL,
  G_GHAIN_FINAL,
  G_TATWEEL,
  G_FEH_INITIAL,
  G_FEH_MEDIAL,
  G_FEH_END,
  G_QAF_INITIAL,
  G_QAF_MEDIAL,
  G_QAF_END,
  G_KAF_START,
  G_KAF_END,
  G_LAM_ISOLATED,
  G_LAM_INITIAL,
  G_LAM_MEDIAL,
  G_LAM_FINAL,
  G_MEEM_ISOLATED,
  G_MEEM_INITIAL,
  G_MEEM_MEDIAL,
  G_MEEM_FINAL,
  G_NOON_ISOLATED,
  G_NOON_INITIAL,
  G_NOON_MEDIAL,
  G_NOON_FINAL,
  G_HEH_ISOLATED,
  G_HEH_INITIAL,
  G_HEH_MEDIAL,
  G_HEH_FINAL,
  G_WAW,
  G_ALEF_MAKSURA_ISOLATED,
  G_DOTLESS_TOOTH_INITIAL,
  G_DOTLESS_TOOTH_MEDIAL,
  G_ALEF_MAKSURA_FINAL,
  G_YEH_ISOLATED,
  G_YEH_INITIAL,
  G_YEH_MEDIAL,
  G_YEH_FINAL,
  G_LAM_ALEF_ISOLATED,
  G_LAM_ALEF_FINAL,
  G_LAM_ALEF_HAMZA_ISOLATED,
  G_LAM_ALEF_HAMZA_FINAL,
  G_LAM_ALEF_HAMZA_BELOW_ISOLATED,
  G_LAM_ALEF_HAMZA_BELOW_FINAL,
  G_LAM_ALEF_MADDA_ISOLATED,
  G_LAM_ALEF_MADDA_FINAL,
  G_COMMA,
  G_QUESTION,
  GLYPH_COUNT
};

static const uint8_t GLYPHS[GLYPH_COUNT][8] PROGMEM = {
  // G_HAMZA  ء
  { 0b00000,
    0b00000,
    0b00110,
    0b01000,
    0b00111,
    0b01100,
    0b00000,
    0b00000 },
  // G_ALEF_MADDA_ISOLATED  آ
  { 0b01101,
    0b10010,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00000,
    0b00000 },
  // G_ALEF_MADDA_FINAL  ـآ
  { 0b01101,
    0b10010,
    0b00100,
    0b00100,
    0b00100,
    0b00111,
    0b00000,
    0b00000 },
  // G_ALEF_HAMZA_ISOLATED  أ
  { 0b00011,
    0b00010,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00000,
    0b00000 },
  // G_ALEF_HAMZA_FINAL  ـأ
  { 0b00011,
    0b00010,
    0b00100,
    0b00100,
    0b00100,
    0b00111,
    0b00000,
    0b00000 },
  // G_WAW_HAMZA  ؤ / ـؤ
  { 0b00011,
    0b00010,
    0b00000,
    0b00111,
    0b00101,
    0b00111,
    0b01000,
    0b10000 },
  // G_ALEF_HAMZA_BELOW_ISOLATED  إ
  { 0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00011,
    0b00010 },
  // G_ALEF_HAMZA_BELOW_FINAL  ـإ
  { 0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00111,
    0b11000,
    0b10000 },
  // G_YEH_HAMZA_ISOLATED  ئ
  { 0b01100,
    0b01000,
    0b00001,
    0b00001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_YEH_HAMZA_INITIAL  ئـ
  { 0b00011,
    0b00010,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00000 },
  // G_YEH_HAMZA_MEDIAL  ـئـ
  { 0b00110,
    0b00100,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_YEH_HAMZA_FINAL  ـئ
  { 0b00000,
    0b00110,
    0b00100,
    0b10000,
    0b10001,
    0b01111,
    0b00000,
    0b00000 },
  // G_ALEF_ISOLATED  ا
  { 0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00000,
    0b00000 },
  // G_ALEF_FINAL  ـا
  { 0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00111,
    0b00000,
    0b00000 },
  // G_BEH_ISOLATED  ب
  { 0b00000,
    0b00000,
    0b00000,
    0b10001,
    0b10001,
    0b01110,
    0b00000,
    0b00100 },
  // G_BEH_INITIAL  بـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00010 },
  // G_BEH_MEDIAL  ـبـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00100 },
  // G_BEH_FINAL  ـب
  { 0b00000,
    0b00000,
    0b00000,
    0b10000,
    0b10000,
    0b01111,
    0b00000,
    0b00100 },
  // G_TEH_MARBUTA_ISOLATED  ة
  { 0b01010,
    0b00000,
    0b01110,
    0b10001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_TEH_MARBUTA_FINAL  ـة
  { 0b00000,
    0b01010,
    0b00000,
    0b01100,
    0b10010,
    0b01111,
    0b00000,
    0b00000 },
  // G_TEH_ISOLATED  ت
  { 0b00000,
    0b01010,
    0b00000,
    0b10001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_TEH_INITIAL  تـ
  { 0b00000,
    0b00101,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00000 },
  // G_TEH_MEDIAL  ـتـ
  { 0b00000,
    0b01010,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_TEH_FINAL  ـت
  { 0b00000,
    0b01010,
    0b00000,
    0b10000,
    0b10000,
    0b01111,
    0b00000,
    0b00000 },
  // G_THEH_ISOLATED  ث
  { 0b00100,
    0b01010,
    0b00000,
    0b10001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_THEH_INITIAL  ثـ
  { 0b00010,
    0b00101,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00000 },
  // G_THEH_MEDIAL  ـثـ
  { 0b00100,
    0b01010,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_THEH_FINAL  ـث
  { 0b00100,
    0b01010,
    0b00000,
    0b10000,
    0b10000,
    0b01111,
    0b00000,
    0b00000 },
  // G_JEEM_ISOLATED  ج
  { 0b00000,
    0b00000,
    0b11110,
    0b00100,
    0b01000,
    0b10010,
    0b10000,
    0b01111 },
  // G_JEEM_INITIAL  جـ / ـجـ  (also medial)
  { 0b00000,
    0b00000,
    0b11100,
    0b00010,
    0b00001,
    0b11111,
    0b00000,
    0b00100 },
  // G_JEEM_FINAL  ـج
  { 0b00000,
    0b00000,
    0b11110,
    0b00100,
    0b01000,
    0b10111,
    0b10010,
    0b01100 },
  // G_HAH_ISOLATED  ح
  { 0b00000,
    0b00000,
    0b11110,
    0b00100,
    0b01000,
    0b10000,
    0b10000,
    0b01111 },
  // G_HAH_INITIAL  حـ / ـحـ  (also medial)
  { 0b00000,
    0b00000,
    0b11100,
    0b00010,
    0b00001,
    0b11111,
    0b00000,
    0b00000 },
  // G_HAH_FINAL  ـح
  { 0b00000,
    0b00000,
    0b11110,
    0b00100,
    0b01000,
    0b10111,
    0b10000,
    0b01100 },
  // G_KHAH_ISOLATED  خ
  { 0b00100,
    0b00000,
    0b11110,
    0b00100,
    0b01000,
    0b10000,
    0b10000,
    0b01111 },
  // G_KHAH_INITIAL  خـ / ـخـ  (also medial)
  { 0b00100,
    0b00000,
    0b11100,
    0b00010,
    0b00001,
    0b11111,
    0b00000,
    0b00000 },
  // G_KHAH_FINAL  ـخ
  { 0b00100,
    0b00000,
    0b11110,
    0b00100,
    0b01000,
    0b10111,
    0b10000,
    0b01100 },
  // G_DAL_ISOLATED  د
  { 0b00000,
    0b00000,
    0b00100,
    0b00010,
    0b00010,
    0b01110,
    0b00000,
    0b00000 },
  // G_DAL_FINAL  ـد
  { 0b00000,
    0b00000,
    0b00100,
    0b00010,
    0b00010,
    0b01111,
    0b00000,
    0b00000 },
  // G_THAL_ISOLATED  ذ
  { 0b00100,
    0b00000,
    0b00100,
    0b00010,
    0b00010,
    0b01110,
    0b00000,
    0b00000 },
  // G_THAL_FINAL  ـذ
  { 0b00100,
    0b00000,
    0b00100,
    0b00010,
    0b00010,
    0b01111,
    0b00000,
    0b00000 },
  // G_REH_ISOLATED  ر
  { 0b00000,
    0b00000,
    0b00000,
    0b00001,
    0b00001,
    0b00010,
    0b00100,
    0b11000 },
  // G_REH_FINAL  ـر
  { 0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00010,
    0b00011,
    0b00100,
    0b11000 },
  // G_ZAIN_ISOLATED  ز
  { 0b00000,
    0b00001,
    0b00000,
    0b00001,
    0b00001,
    0b00010,
    0b00100,
    0b11000 },
  // G_ZAIN_FINAL  ـز
  { 0b00000,
    0b00000,
    0b00010,
    0b00000,
    0b00010,
    0b00011,
    0b00100,
    0b11000 },
  // G_SEEN_START  سـ / ـسـ
  { 0b00000,
    0b00000,
    0b00000,
    0b10101,
    0b10101,
    0b11111,
    0b00000,
    0b00000 },
  // G_SEEN_END  س / ـس
  { 0b00000,
    0b00000,
    0b00000,
    0b00101,
    0b10101,
    0b10111,
    0b01100,
    0b00000 },
  // G_SHEEN_START  شـ / ـشـ
  { 0b00100,
    0b01010,
    0b00000,
    0b10101,
    0b10101,
    0b11111,
    0b00000,
    0b00000 },
  // G_SHEEN_END  ش / ـش
  { 0b00010,
    0b00101,
    0b00000,
    0b00101,
    0b10101,
    0b10111,
    0b01100,
    0b00000 },
  // G_SAD_START  صـ / ـصـ
  { 0b00000,
    0b00000,
    0b00000,
    0b01111,
    0b10001,
    0b11111,
    0b00000,
    0b00000 },
  // G_SAD_END  ص / ـص
  { 0b00000,
    0b00000,
    0b00000,
    0b00111,
    0b10101,
    0b10111,
    0b01100,
    0b00000 },
  // G_DAD_START  ضـ / ـضـ
  { 0b00000,
    0b00100,
    0b00000,
    0b01111,
    0b10001,
    0b11111,
    0b00000,
    0b00000 },
  // G_DAD_END  ض / ـض
  { 0b00000,
    0b00010,
    0b00000,
    0b00111,
    0b10101,
    0b10111,
    0b01100,
    0b00000 },
  // G_TAH_START  طـ / ـطـ
  { 0b01000,
    0b01000,
    0b01000,
    0b01111,
    0b01001,
    0b11111,
    0b00000,
    0b00000 },
  // G_TAH_END  ط / ـط
  { 0b01000,
    0b01000,
    0b01000,
    0b01111,
    0b01001,
    0b01111,
    0b00000,
    0b00000 },
  // G_ZAH_START  ظـ / ـظـ
  { 0b01000,
    0b01010,
    0b01000,
    0b01111,
    0b01001,
    0b11111,
    0b00000,
    0b00000 },
  // G_ZAH_END  ظ / ـظ
  { 0b01000,
    0b01010,
    0b01000,
    0b01111,
    0b01001,
    0b01111,
    0b00000,
    0b00000 },
  // G_AIN_ISOLATED  ع
  { 0b00000,
    0b00000,
    0b01100,
    0b10000,
    0b01100,
    0b01000,
    0b10000,
    0b01111 },
  // G_AIN_INITIAL  عـ
  { 0b00000,
    0b00000,
    0b01110,
    0b10000,
    0b10000,
    0b11110,
    0b00000,
    0b00000 },
  // G_AIN_MEDIAL  ـعـ
  { 0b00000,
    0b00000,
    0b01110,
    0b01010,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_AIN_FINAL  ـع
  { 0b00000,
    0b00000,
    0b01110,
    0b01010,
    0b00100,
    0b01011,
    0b10000,
    0b01111 },
  // G_GHAIN_ISOLATED  غ
  { 0b00100,
    0b00000,
    0b01100,
    0b10000,
    0b01100,
    0b01000,
    0b10000,
    0b01111 },
  // G_GHAIN_INITIAL  غـ
  { 0b00100,
    0b00000,
    0b01110,
    0b10000,
    0b10000,
    0b11110,
    0b00000,
    0b00000 },
  // G_GHAIN_MEDIAL  ـغـ
  { 0b00100,
    0b00000,
    0b01110,
    0b01010,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_GHAIN_FINAL  ـغ
  { 0b00100,
    0b00000,
    0b01110,
    0b01010,
    0b00100,
    0b01011,
    0b10000,
    0b01111 },
  // G_TATWEEL  ـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b00000,
    0b11111,
    0b00000,
    0b00000 },
  // G_FEH_INITIAL  فـ
  { 0b00100,
    0b00000,
    0b01110,
    0b01010,
    0b01110,
    0b11110,
    0b00000,
    0b00000 },
  // G_FEH_MEDIAL  ـفـ
  { 0b00100,
    0b00000,
    0b01110,
    0b01010,
    0b01110,
    0b11111,
    0b00000,
    0b00000 },
  // G_FEH_END  ف / ـف
  { 0b00010,
    0b00000,
    0b00111,
    0b00101,
    0b10111,
    0b01111,
    0b00000,
    0b00000 },
  // G_QAF_INITIAL  قـ
  { 0b01010,
    0b00000,
    0b01110,
    0b01010,
    0b01110,
    0b11110,
    0b00000,
    0b00000 },
  // G_QAF_MEDIAL  ـقـ
  { 0b01010,
    0b00000,
    0b01110,
    0b01010,
    0b01110,
    0b11111,
    0b00000,
    0b00000 },
  // G_QAF_END  ق / ـق
  { 0b00101,
    0b00000,
    0b00111,
    0b00101,
    0b10111,
    0b10001,
    0b01110,
    0b00000 },
  // G_KAF_START  كـ / ـكـ
  { 0b00011,
    0b00110,
    0b01100,
    0b00110,
    0b00011,
    0b11111,
    0b00000,
    0b00000 },
  // G_KAF_END  ك / ـك
  { 0b00001,
    0b00001,
    0b01101,
    0b01001,
    0b10001,
    0b01111,
    0b00000,
    0b00000 },
  // G_LAM_ISOLATED  ل
  { 0b00010,
    0b00010,
    0b00010,
    0b00010,
    0b10010,
    0b10010,
    0b01100,
    0b00000 },
  // G_LAM_INITIAL  لـ
  { 0b00010,
    0b00010,
    0b00010,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00000 },
  // G_LAM_MEDIAL  ـلـ
  { 0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_LAM_FINAL  ـل
  { 0b00010,
    0b00010,
    0b00010,
    0b00010,
    0b10010,
    0b10011,
    0b01100,
    0b00000 },
  // G_MEEM_ISOLATED  م
  { 0b00000,
    0b00000,
    0b00000,
    0b01110,
    0b01010,
    0b01110,
    0b01000,
    0b01000 },
  // G_MEEM_INITIAL  مـ
  { 0b00000,
    0b00000,
    0b00000,
    0b01110,
    0b01010,
    0b11110,
    0b00000,
    0b00000 },
  // G_MEEM_MEDIAL  ـمـ
  { 0b00000,
    0b00000,
    0b00000,
    0b01110,
    0b01010,
    0b11111,
    0b00000,
    0b00000 },
  // G_MEEM_FINAL  ـم
  { 0b00000,
    0b00000,
    0b00000,
    0b01110,
    0b01010,
    0b01111,
    0b01000,
    0b01000 },
  // G_NOON_ISOLATED  ن
  { 0b00100,
    0b00000,
    0b10001,
    0b10001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_NOON_INITIAL  نـ
  { 0b00000,
    0b00010,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00000 },
  // G_NOON_MEDIAL  ـنـ
  { 0b00000,
    0b00100,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_NOON_FINAL  ـن
  { 0b00100,
    0b00000,
    0b10000,
    0b10000,
    0b10000,
    0b01111,
    0b00000,
    0b00000 },
  // G_HEH_ISOLATED  ه
  { 0b00000,
    0b00000,
    0b01110,
    0b10001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_HEH_INITIAL  هـ
  { 0b00000,
    0b00000,
    0b00100,
    0b01010,
    0b01010,
    0b11110,
    0b00000,
    0b00000 },
  // G_HEH_MEDIAL  ـهـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00100,
    0b01010,
    0b11111,
    0b01010,
    0b00100 },
  // G_HEH_FINAL  ـه
  { 0b00000,
    0b00000,
    0b00000,
    0b01100,
    0b10010,
    0b01111,
    0b00000,
    0b00000 },
  // G_WAW  و / ـو
  { 0b00000,
    0b00000,
    0b00000,
    0b00111,
    0b00101,
    0b00111,
    0b01000,
    0b10000 },
  // G_ALEF_MAKSURA_ISOLATED  ى
  { 0b00110,
    0b01000,
    0b00110,
    0b00001,
    0b10001,
    0b01110,
    0b00000,
    0b00000 },
  // G_DOTLESS_TOOTH_INITIAL  ىـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00000 },
  // G_DOTLESS_TOOTH_MEDIAL  ـىـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b00000 },
  // G_ALEF_MAKSURA_FINAL  ـى
  { 0b00000,
    0b00000,
    0b00000,
    0b10000,
    0b10001,
    0b01111,
    0b00000,
    0b00000 },
  // G_YEH_ISOLATED  ي
  { 0b00110,
    0b01000,
    0b00110,
    0b00001,
    0b10001,
    0b01110,
    0b00000,
    0b01010 },
  // G_YEH_INITIAL  يـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00010,
    0b00010,
    0b11110,
    0b00000,
    0b00101 },
  // G_YEH_MEDIAL  ـيـ
  { 0b00000,
    0b00000,
    0b00000,
    0b00100,
    0b00100,
    0b11111,
    0b00000,
    0b01010 },
  // G_YEH_FINAL  ـي
  { 0b00000,
    0b00000,
    0b00000,
    0b10000,
    0b10001,
    0b01111,
    0b00000,
    0b01010 },
  // G_LAM_ALEF_ISOLATED  لا
  { 0b10001,
    0b01001,
    0b01001,
    0b00101,
    0b00101,
    0b01110,
    0b00000,
    0b00000 },
  // G_LAM_ALEF_FINAL  ـلا
  { 0b10001,
    0b01001,
    0b01001,
    0b00101,
    0b00101,
    0b00111,
    0b00000,
    0b00000 },
  // G_LAM_ALEF_HAMZA_ISOLATED  لأ
  { 0b11001,
    0b10001,
    0b00001,
    0b01001,
    0b00101,
    0b01110,
    0b00000,
    0b00000 },
  // G_LAM_ALEF_HAMZA_FINAL  ـلأ
  { 0b11001,
    0b10001,
    0b00001,
    0b01001,
    0b00101,
    0b00111,
    0b00000,
    0b00000 },
  // G_LAM_ALEF_HAMZA_BELOW_ISOLATED  لإ
  { 0b10001,
    0b01001,
    0b01001,
    0b00101,
    0b00101,
    0b01110,
    0b11000,
    0b10000 },
  // G_LAM_ALEF_HAMZA_BELOW_FINAL  ـلإ
  { 0b10001,
    0b01001,
    0b01001,
    0b00101,
    0b00101,
    0b00111,
    0b11000,
    0b10000 },
  // G_LAM_ALEF_MADDA_ISOLATED  لآ
  { 0b01001,
    0b10101,
    0b00001,
    0b01001,
    0b00101,
    0b01110,
    0b00000,
    0b00000 },
  // G_LAM_ALEF_MADDA_FINAL  ـلآ
  { 0b01001,
    0b10101,
    0b00001,
    0b01001,
    0b00101,
    0b00111,
    0b00000,
    0b00000 },
  // G_COMMA  ،
  { 0b00000,
    0b00000,
    0b00000,
    0b00010,
    0b00100,
    0b00110,
    0b00110,
    0b00000 },
  // G_QUESTION  ؟
  { 0b01110,
    0b10001,
    0b10000,
    0b01000,
    0b00100,
    0b00000,
    0b00100,
    0b00000 }
};

// ---------------------------------------------------------------------------
// 2. Letters
// ---------------------------------------------------------------------------
// joinType says how a letter connects to its neighbours:
//   JOIN_DUAL  : joins the letter before AND the letter after (ب ج س ...)
//   JOIN_RIGHT : joins only the letter before it (ا د ذ ر ز و ...). The next
//                letter starts a new connected group. This is why ر in
//                مرحبا does not join to ح.
//   JOIN_NONE  : joins nothing (ء and punctuation)
// The four glyphs are: isolated, initial, medial, final.
// The 0xFEF5..0xFEFB entries are the lam-alef ligatures (لا لأ لإ لآ). The
// library builds them itself when ل is followed by an alef.

enum JoinType {
  JOIN_NONE,
  JOIN_RIGHT,
  JOIN_DUAL
};

struct ArabicLetter {
  uint16_t codePoint;  // Unicode number, e.g. 0x0645 for م
  uint8_t joinType;
  uint8_t isolated;
  uint8_t initial;
  uint8_t medial;
  uint8_t final;
};

static const ArabicLetter LETTERS[] PROGMEM = {
  { 0x060C, JOIN_NONE, G_COMMA, G_COMMA, G_COMMA, G_COMMA },  // ، comma
  { 0x061F, JOIN_NONE, G_QUESTION, G_QUESTION, G_QUESTION, G_QUESTION },  // ؟ question mark
  { 0x0621, JOIN_NONE, G_HAMZA, G_HAMZA, G_HAMZA, G_HAMZA },  // ء hamza
  { 0x0622, JOIN_RIGHT, G_ALEF_MADDA_ISOLATED, G_ALEF_MADDA_ISOLATED, G_ALEF_MADDA_FINAL, G_ALEF_MADDA_FINAL },  // آ alef madda
  { 0x0623, JOIN_RIGHT, G_ALEF_HAMZA_ISOLATED, G_ALEF_HAMZA_ISOLATED, G_ALEF_HAMZA_FINAL, G_ALEF_HAMZA_FINAL },  // أ alef hamza above
  { 0x0624, JOIN_RIGHT, G_WAW_HAMZA, G_WAW_HAMZA, G_WAW_HAMZA, G_WAW_HAMZA },  // ؤ waw hamza
  { 0x0625, JOIN_RIGHT, G_ALEF_HAMZA_BELOW_ISOLATED, G_ALEF_HAMZA_BELOW_ISOLATED, G_ALEF_HAMZA_BELOW_FINAL, G_ALEF_HAMZA_BELOW_FINAL },  // إ alef hamza below
  { 0x0626, JOIN_DUAL, G_YEH_HAMZA_ISOLATED, G_YEH_HAMZA_INITIAL, G_YEH_HAMZA_MEDIAL, G_YEH_HAMZA_FINAL },  // ئ yeh hamza
  { 0x0627, JOIN_RIGHT, G_ALEF_ISOLATED, G_ALEF_ISOLATED, G_ALEF_FINAL, G_ALEF_FINAL },  // ا alef
  { 0x0628, JOIN_DUAL, G_BEH_ISOLATED, G_BEH_INITIAL, G_BEH_MEDIAL, G_BEH_FINAL },  // ب beh
  { 0x0629, JOIN_RIGHT, G_TEH_MARBUTA_ISOLATED, G_TEH_MARBUTA_ISOLATED, G_TEH_MARBUTA_FINAL, G_TEH_MARBUTA_FINAL },  // ة teh marbuta
  { 0x062A, JOIN_DUAL, G_TEH_ISOLATED, G_TEH_INITIAL, G_TEH_MEDIAL, G_TEH_FINAL },  // ت teh
  { 0x062B, JOIN_DUAL, G_THEH_ISOLATED, G_THEH_INITIAL, G_THEH_MEDIAL, G_THEH_FINAL },  // ث theh
  { 0x062C, JOIN_DUAL, G_JEEM_ISOLATED, G_JEEM_INITIAL, G_JEEM_INITIAL, G_JEEM_FINAL },  // ج jeem
  { 0x062D, JOIN_DUAL, G_HAH_ISOLATED, G_HAH_INITIAL, G_HAH_INITIAL, G_HAH_FINAL },  // ح hah
  { 0x062E, JOIN_DUAL, G_KHAH_ISOLATED, G_KHAH_INITIAL, G_KHAH_INITIAL, G_KHAH_FINAL },  // خ khah
  { 0x062F, JOIN_RIGHT, G_DAL_ISOLATED, G_DAL_ISOLATED, G_DAL_FINAL, G_DAL_FINAL },  // د dal
  { 0x0630, JOIN_RIGHT, G_THAL_ISOLATED, G_THAL_ISOLATED, G_THAL_FINAL, G_THAL_FINAL },  // ذ thal
  { 0x0631, JOIN_RIGHT, G_REH_ISOLATED, G_REH_ISOLATED, G_REH_FINAL, G_REH_FINAL },  // ر reh
  { 0x0632, JOIN_RIGHT, G_ZAIN_ISOLATED, G_ZAIN_ISOLATED, G_ZAIN_FINAL, G_ZAIN_FINAL },  // ز zain
  { 0x0633, JOIN_DUAL, G_SEEN_END, G_SEEN_START, G_SEEN_START, G_SEEN_END },  // س seen
  { 0x0634, JOIN_DUAL, G_SHEEN_END, G_SHEEN_START, G_SHEEN_START, G_SHEEN_END },  // ش sheen
  { 0x0635, JOIN_DUAL, G_SAD_END, G_SAD_START, G_SAD_START, G_SAD_END },  // ص sad
  { 0x0636, JOIN_DUAL, G_DAD_END, G_DAD_START, G_DAD_START, G_DAD_END },  // ض dad
  { 0x0637, JOIN_DUAL, G_TAH_END, G_TAH_START, G_TAH_START, G_TAH_END },  // ط tah
  { 0x0638, JOIN_DUAL, G_ZAH_END, G_ZAH_START, G_ZAH_START, G_ZAH_END },  // ظ zah
  { 0x0639, JOIN_DUAL, G_AIN_ISOLATED, G_AIN_INITIAL, G_AIN_MEDIAL, G_AIN_FINAL },  // ع ain
  { 0x063A, JOIN_DUAL, G_GHAIN_ISOLATED, G_GHAIN_INITIAL, G_GHAIN_MEDIAL, G_GHAIN_FINAL },  // غ ghain
  { 0x0640, JOIN_DUAL, G_TATWEEL, G_TATWEEL, G_TATWEEL, G_TATWEEL },  // ـ tatweel (stretch line)
  { 0x0641, JOIN_DUAL, G_FEH_END, G_FEH_INITIAL, G_FEH_MEDIAL, G_FEH_END },  // ف feh
  { 0x0642, JOIN_DUAL, G_QAF_END, G_QAF_INITIAL, G_QAF_MEDIAL, G_QAF_END },  // ق qaf
  { 0x0643, JOIN_DUAL, G_KAF_END, G_KAF_START, G_KAF_START, G_KAF_END },  // ك kaf
  { 0x0644, JOIN_DUAL, G_LAM_ISOLATED, G_LAM_INITIAL, G_LAM_MEDIAL, G_LAM_FINAL },  // ل lam
  { 0x0645, JOIN_DUAL, G_MEEM_ISOLATED, G_MEEM_INITIAL, G_MEEM_MEDIAL, G_MEEM_FINAL },  // م meem
  { 0x0646, JOIN_DUAL, G_NOON_ISOLATED, G_NOON_INITIAL, G_NOON_MEDIAL, G_NOON_FINAL },  // ن noon
  { 0x0647, JOIN_DUAL, G_HEH_ISOLATED, G_HEH_INITIAL, G_HEH_MEDIAL, G_HEH_FINAL },  // ه heh
  { 0x0648, JOIN_RIGHT, G_WAW, G_WAW, G_WAW, G_WAW },  // و waw
  { 0x0649, JOIN_DUAL, G_ALEF_MAKSURA_ISOLATED, G_DOTLESS_TOOTH_INITIAL, G_DOTLESS_TOOTH_MEDIAL, G_ALEF_MAKSURA_FINAL },  // ى alef maksura
  { 0x064A, JOIN_DUAL, G_YEH_ISOLATED, G_YEH_INITIAL, G_YEH_MEDIAL, G_YEH_FINAL },  // ي yeh
  { 0xFEF5, JOIN_RIGHT, G_LAM_ALEF_MADDA_ISOLATED, G_LAM_ALEF_MADDA_ISOLATED, G_LAM_ALEF_MADDA_FINAL, G_LAM_ALEF_MADDA_FINAL },  // لآ lam + alef madda
  { 0xFEF7, JOIN_RIGHT, G_LAM_ALEF_HAMZA_ISOLATED, G_LAM_ALEF_HAMZA_ISOLATED, G_LAM_ALEF_HAMZA_FINAL, G_LAM_ALEF_HAMZA_FINAL },  // لأ lam + alef hamza above
  { 0xFEF9, JOIN_RIGHT, G_LAM_ALEF_HAMZA_BELOW_ISOLATED, G_LAM_ALEF_HAMZA_BELOW_ISOLATED, G_LAM_ALEF_HAMZA_BELOW_FINAL, G_LAM_ALEF_HAMZA_BELOW_FINAL },  // لإ lam + alef hamza below
  { 0xFEFB, JOIN_RIGHT, G_LAM_ALEF_ISOLATED, G_LAM_ALEF_ISOLATED, G_LAM_ALEF_FINAL, G_LAM_ALEF_FINAL }   // لا lam + alef
};

static const uint8_t LETTER_COUNT = sizeof(LETTERS) / sizeof(LETTERS[0]);

// Special values used in the small working buffers.
static const uint8_t NOT_FOUND = 0xFF;
static const uint8_t NOT_A_LETTER = 0xFE;  // in glyphs[]: a character of the LCD's own font
static const uint8_t DOES_NOT_FIT = 0xFD;  // in glyphs[]: no free slot, shown as '?'
static const uint8_t NO_GLYPH = 0xFF;      // in _slotGlyph: slot is empty
static const uint8_t USER_GLYPH = 0xFE;    // in _slotGlyph: slot filled by your own createChar
static const uint8_t NO_SLOT = 0xFF;       // in _cells: no custom character here
static const uint8_t ADDRESS_UNKNOWN = 0xFF;
static const uint8_t NO_ROW = 0xFF;        // no row holds an Arabic line

// A text is first turned into cells, one 16-bit number per LCD cell:
//   0..255              a character of the LCD's own font, or your slot 0..7
//   LETTER_CELL + index an Arabic letter (index into LETTERS)
//   UNKNOWN_CELL        an Arabic character without a glyph, shown as '?'
static const uint16_t LETTER_CELL = 0x0100;
static const uint16_t UNKNOWN_CELL = 0x0200;

// Start of each row in the LCD memory (the same table LiquidCrystal_I2C uses).
static const uint8_t ROW_OFFSETS[4] = { 0x00, 0x40, 0x14, 0x54 };

// Copy one letter entry from flash into RAM.
static void readLetter(uint8_t index, ArabicLetter &letter) {
  memcpy_P(&letter, &LETTERS[index], sizeof(ArabicLetter));
}

// Find a Unicode number in the letter table. Returns its index or NOT_FOUND.
static uint8_t findLetter(uint16_t codePoint) {
  for (uint8_t i = 0; i < LETTER_COUNT; i++) {
    if (pgm_read_word(&LETTERS[i].codePoint) == codePoint) {
      return i;
    }
  }
  return NOT_FOUND;
}

static bool isLetterCell(uint16_t cell) {
  return (cell & LETTER_CELL) != 0;
}

// ---------------------------------------------------------------------------
// 3. Reading UTF-8 text
// ---------------------------------------------------------------------------
// In UTF-8 each Arabic letter is TWO bytes, e.g. م = 0xD9 0x85. This reads one
// whole character and returns how many bytes it used (1 to 4), or 0 if the
// bytes are broken. "remaining" stops it from reading past the end.
// Characters above 0xFFFF (emoji etc.) are reported as 0xFFFF.

static bool isContinuation(uint8_t b) {
  return (b & 0xC0) == 0x80;  // continuation bytes look like 10xxxxxx
}

static uint8_t decodeUtf8(const uint8_t *text, size_t remaining, uint16_t &codePoint) {
  uint8_t b0 = text[0];

  if (b0 < 0x80) {  // 1 byte: plain ASCII
    codePoint = b0;
    return 1;
  }

  if (b0 >= 0xC2 && b0 <= 0xDF) {  // 2 bytes: Arabic lives here
    if (remaining < 2 || !isContinuation(text[1])) {
      return 0;
    }
    codePoint = ((uint16_t)(b0 & 0x1F) << 6) | (text[1] & 0x3F);
    return 2;
  }

  if (b0 >= 0xE0 && b0 <= 0xEF) {  // 3 bytes
    if (remaining < 3 || !isContinuation(text[1]) || !isContinuation(text[2])) {
      return 0;
    }
    codePoint = ((uint16_t)(b0 & 0x0F) << 12) | ((uint16_t)(text[1] & 0x3F) << 6) | (text[2] & 0x3F);
    if (codePoint < 0x0800) {
      return 0;  // "overlong" encoding, not valid UTF-8
    }
    if (codePoint >= 0xD800 && codePoint <= 0xDFFF) {
      return 0;  // UTF-16 surrogate halves are not characters
    }
    return 3;
  }

  if (b0 >= 0xF0 && b0 <= 0xF4) {  // 4 bytes
    if (remaining < 4) {
      return 0;
    }
    for (uint8_t i = 1; i < 4; i++) {
      if (!isContinuation(text[i])) {
        return 0;
      }
    }
    if (b0 == 0xF0 && text[1] < 0x90) {
      return 0;  // "overlong": a character below U+10000 written in 4 bytes
    }
    if (b0 == 0xF4 && text[1] > 0x8F) {
      return 0;  // above U+10FFFF, the last Unicode character
    }
    codePoint = 0xFFFF;
    return 4;
  }

  return 0;  // a stray continuation byte or an impossible lead byte
}

// Vowel marks (fatha, kasra, shadda, sukun, tanween ...). They have no room
// in a 5x8 cell, so they are skipped. Joining is not affected.
static bool isHaraka(uint16_t codePoint) {
  return (codePoint >= 0x064B && codePoint <= 0x065F) || codePoint == 0x0670;
}

// Marks that only steer how text is laid out on a computer screen. They are
// often copied along with Arabic text and take no cell.
static bool isInvisible(uint16_t codePoint) {
  return (codePoint >= 0x200B && codePoint <= 0x200F) ||
         (codePoint >= 0x202A && codePoint <= 0x202E) ||
         (codePoint >= 0x2066 && codePoint <= 0x2069) ||
         codePoint == 0x061C || codePoint == 0xFEFF;
}

// Common signs that the LCD's own font has under another number.
// Returns 0 for every other character.
static uint8_t romSign(uint16_t codePoint) {
  if (codePoint == 0x00B0) {
    return 0xDF;  // degree sign
  } else if (codePoint == 0x00A0) {
    return ' ';   // no-break space
  } else if (codePoint == 0x066A) {
    return '%';   // Arabic percent sign
  } else if (codePoint == 0x066B) {
    return '.';   // Arabic decimal mark
  } else if (codePoint == 0x066C) {
    return ',';   // Arabic thousands mark
  } else if (codePoint == 0x061B) {
    return ';';   // Arabic semicolon
  } else if (codePoint == 0x2013 || codePoint == 0x2014 || codePoint == 0x2212) {
    return '-';   // long dashes, minus sign
  } else if (codePoint == 0x2018 || codePoint == 0x2019) {
    return '\'';
  } else if (codePoint == 0x201C || codePoint == 0x201D || codePoint == 0x00AB || codePoint == 0x00BB) {
    return '"';
  }
  return 0;
}

// Arabic-Indic digits ٠..٩ (and Persian ۰..۹) are shown with the LCD's own
// 0..9, left to right like any number. Returns -1 for other characters.
static int8_t arabicDigit(uint16_t codePoint) {
  if (codePoint >= 0x0660 && codePoint <= 0x0669) {
    return codePoint - 0x0660;
  }
  if (codePoint >= 0x06F0 && codePoint <= 0x06F9) {
    return codePoint - 0x06F0;
  }
  return -1;
}

// Is this character part of Arabic text (written right to left)?
static bool isArabic(uint16_t codePoint) {
  if (arabicDigit(codePoint) >= 0) {
    return false;
  }
  return (codePoint >= 0x0600 && codePoint <= 0x06FF) ||
         (codePoint >= 0x0750 && codePoint <= 0x077F) ||
         (codePoint >= 0xFB50 && codePoint <= 0xFDFF) ||
         (codePoint >= 0xFE70 && codePoint <= 0xFEFF);
}

// ل followed by one of these alefs becomes a single lam-alef glyph.
static uint16_t lamAlefFor(uint16_t alef) {
  if (alef == 0x0627) {
    return 0xFEFB;  // لا
  } else if (alef == 0x0623) {
    return 0xFEF7;  // لأ
  } else if (alef == 0x0625) {
    return 0xFEF9;  // لإ
  } else if (alef == 0x0622) {
    return 0xFEF5;  // لآ
  }
  return 0;
}

// Does this text contain Arabic letters or Arabic digits?
static bool containsArabic(const uint8_t *text, size_t size) {
  size_t pos = 0;
  while (pos < size) {
    if (text[pos] < 0x80) {
      pos++;
      continue;
    }
    uint16_t codePoint = 0;
    uint8_t length = decodeUtf8(&text[pos], size - pos, codePoint);
    if (length == 0) {
      pos++;
      continue;
    }
    if (isArabic(codePoint) || arabicDigit(codePoint) >= 0) {
      return true;
    }
    pos += length;
  }
  return false;
}

// ---------------------------------------------------------------------------
// 3b. Reading order
// ---------------------------------------------------------------------------
// Arabic runs right to left. Latin words and numbers inside it still run left
// to right: in  عندي 25 كتب  the number stays 25. The rules:
//   * the first letter of a text decides its direction (Arabic: from the right)
//   * in Arabic text, Latin letters and digits, and whatever stands between
//     them ("12:30", "Hi 5 cm"), form one piece that reads left to right
//   * spaces, brackets and other signs next to Arabic follow the Arabic

enum CellKind {
  KIND_SIGN,
  KIND_LATIN,
  KIND_NUMBER,
  KIND_ARABIC
};

static bool isDigitCell(uint16_t cell) {
  return cell >= '0' && cell <= '9';
}

static uint8_t kindOf(const uint16_t cells[], uint8_t count, uint8_t i) {
  uint16_t cell = cells[i];
  if (cell >= LETTER_CELL) {
    return KIND_ARABIC;
  }
  if ((cell >= 'A' && cell <= 'Z') || (cell >= 'a' && cell <= 'z')) {
    return KIND_LATIN;
  }
  if (isDigitCell(cell)) {
    return KIND_NUMBER;
  }
  // -5  +5  $5  #5  and  5%  5(degree) belong to the number.
  if ((cell == '-' || cell == '+' || cell == '$' || cell == '#') &&
      i + 1 < count && isDigitCell(cells[i + 1])) {
    return KIND_NUMBER;
  }
  if ((cell == '%' || cell == 0xDF) && i > 0 && isDigitCell(cells[i - 1])) {
    return KIND_NUMBER;
  }
  return KIND_SIGN;
}

// Brackets are mirrored in right-to-left text: ( opens on the right.
static uint16_t mirrored(uint16_t cell) {
  static const char PAIRS[] PROGMEM = "()[]{}<>";
  for (uint8_t i = 0; i < 8; i++) {
    if (cell == (uint8_t)pgm_read_byte(&PAIRS[i])) {
      return pgm_read_byte(&PAIRS[i ^ 1]);
    }
  }
  return cell;
}

static const uint8_t MIRROR = 0x80;  // flag in order[]: show the mirrored bracket

// Put cells first..last (an Arabic piece) into order[], left to right.
static void orderArabic(const uint16_t cells[], uint8_t count, uint8_t first, uint8_t last,
                        uint8_t order[], uint8_t &used) {
  int8_t i = last;
  while (i >= (int8_t)first) {
    uint8_t kind = kindOf(cells, count, i);
    if (kind == KIND_LATIN || kind == KIND_NUMBER) {
      // Find where this left-to-right piece starts and copy it unchanged.
      int8_t start = i;
      for (int8_t j = i; j >= (int8_t)first; j--) {
        uint8_t other = kindOf(cells, count, j);
        if (other == KIND_ARABIC) {
          break;
        }
        if (other != KIND_SIGN) {
          start = j;
        }
      }
      for (int8_t j = start; j <= i; j++) {
        order[used] = j;
        used++;
      }
      i = start - 1;
    } else {
      order[used] = i | MIRROR;
      used++;
      i--;
    }
  }
}

// order[k] = which cell is shown at place k, counted from the left.
static void orderCells(const uint16_t cells[], uint8_t count, uint8_t order[], bool keepOuterSpaces) {
  uint8_t first = 0;
  uint8_t last = count;
  if (keepOuterSpaces) {
    while (first < last && cells[first] == ' ') {
      first++;
    }
    while (last > first && cells[last - 1] == ' ') {
      last--;
    }
  }

  uint8_t direction = KIND_ARABIC;
  for (uint8_t i = first; i < last; i++) {
    uint8_t kind = kindOf(cells, count, i);
    if (kind == KIND_LATIN || kind == KIND_ARABIC) {
      direction = kind;
      break;
    }
  }

  uint8_t used = 0;
  while (used < first) {
    order[used] = used;
    used++;
  }
  if (direction == KIND_ARABIC && last > first) {
    orderArabic(cells, count, first, last - 1, order, used);
  }
  while (used < count) {
    uint8_t i = used;
    if (i < last && kindOf(cells, count, i) == KIND_ARABIC) {
      // An Arabic phrase inside Latin text: up to its last Arabic letter.
      uint8_t end = i;
      for (uint8_t j = i; j < last; j++) {
        uint8_t kind = kindOf(cells, count, j);
        if (kind == KIND_LATIN) {
          break;
        }
        if (kind == KIND_ARABIC) {
          end = j;
        }
      }
      orderArabic(cells, count, i, end, order, used);
    } else {
      order[used] = i;
      used++;
    }
  }
}

// ---------------------------------------------------------------------------
// 4. Normal LCD functions, plus keeping track of the cursor and the screen
// ---------------------------------------------------------------------------
// Each function calls the original LiquidCrystal_I2C version (that is what
// "LiquidCrystal_I2C::name(...)" means) and then updates our records.
//
// The LCD memory has 80 character cells: addresses 0x00-0x27 and 0x40-0x67.
// On a 20x4 display, row 0 = 0x00.., row 1 = 0x40.., row 2 = 0x14..,
// row 3 = 0x54.. (see ROW_OFFSETS). When text runs past the end of a row
// the LCD carries on in this memory order, and so do we.

ArabicLCD::ArabicLCD(uint8_t address, uint8_t columns, uint8_t rows)
  : LiquidCrystal_I2C(address, columns, rows),
    _columnCount(columns), _rowCount(rows),
    _autoAlign(true), _lineLength(0), _lineShown(0), _lineFull(false),
    _lastError(ARABIC_OK), _lastUnsupported(0) {
  for (uint8_t slot = 0; slot < ARABIC_LCD_SLOT_COUNT; slot++) {
    _slotGlyph[slot] = NO_GLYPH;
  }
  _movesLeft = false;
  _sendingPattern = false;
  resetScreenMemory();
}

// The screen is empty and the cursor is at the top-left corner.
void ArabicLCD::resetScreenMemory() {
  for (uint8_t i = 0; i < sizeof(_cells); i++) {
    _cells[i] = NO_SLOT;
  }
  _cellsKnown = true;
  _address = 0;
  _cursorRow = 0;
  _flowRow = NO_ROW;
}

void ArabicLCD::init() {
  LiquidCrystal_I2C::init();
  // After a new init we do not know what is in the 8 slots any more.
  for (uint8_t slot = 0; slot < ARABIC_LCD_SLOT_COUNT; slot++) {
    _slotGlyph[slot] = NO_GLYPH;
  }
  _movesLeft = false;
  resetScreenMemory();
}

void ArabicLCD::begin(uint8_t columns, uint8_t rows, uint8_t charsize) {
  LiquidCrystal_I2C::begin(columns, rows, charsize);
  _columnCount = columns;
  _rowCount = rows;
  _movesLeft = false;
  resetScreenMemory();
}

// After clear() no Arabic is visible, so every Arabic slot can be reused.
// The glyphs stay loaded, so the same letters next time cost nothing.
void ArabicLCD::clear() {
  LiquidCrystal_I2C::clear();
  resetScreenMemory();
}

void ArabicLCD::home() {
  LiquidCrystal_I2C::home();
  _address = 0;
  _cursorRow = 0;
  _flowRow = NO_ROW;
}

// Your setCursor() also ends the Arabic line of this row (see addToLine()).
void ArabicLCD::setCursor(uint8_t column, uint8_t row) {
  _flowRow = NO_ROW;
  moveCursor(column, row);
}

void ArabicLCD::setAutoAlign(bool on) {
  _autoAlign = on;
  _flowRow = NO_ROW;
}

// Move the cursor (used by setCursor() and by the library itself).
void ArabicLCD::moveCursor(uint8_t column, uint8_t row) {
  // The original library reads past the end of its row table for a row that
  // does not exist, so use the last row instead.
  if (row >= _rowCount) {
    row = _rowCount - 1;
  }
  LiquidCrystal_I2C::setCursor(column, row);
  _cursorRow = row;

  uint8_t address = column + ROW_OFFSETS[row & 3];
  if (cellIndex(address) == NOT_FOUND) {
    _address = ADDRESS_UNKNOWN;  // a column far outside the LCD memory
  } else {
    _address = address;
  }
}

void ArabicLCD::leftToRight() {
  LiquidCrystal_I2C::leftToRight();
  _movesLeft = false;
}

void ArabicLCD::rightToLeft() {
  LiquidCrystal_I2C::rightToLeft();
  _movesLeft = true;
}

void ArabicLCD::createChar(uint8_t slot, uint8_t pattern[]) {
  slot = slot & 7;
  sendPattern(slot, pattern);
  _slotGlyph[slot] = USER_GLYPH;  // yours now: Arabic will not use it
  restoreAddress();
}

// Send the 8 rows of a glyph to a slot. The LCD stores them in the direction
// it is set to write in, so after rightToLeft() the rows would land upside
// down. Force left-to-right while sending, then put the direction back.
// (The caller then points the LCD back at the cursor with restoreAddress().)
void ArabicLCD::sendPattern(uint8_t slot, uint8_t pattern[]) {
  bool wasMovingLeft = _movesLeft;
  if (wasMovingLeft) {
    LiquidCrystal_I2C::leftToRight();
  }
  _sendingPattern = true;
  LiquidCrystal_I2C::createChar(slot, pattern);
  _sendingPattern = false;
  if (wasMovingLeft) {
    LiquidCrystal_I2C::rightToLeft();
  }
}

void ArabicLCD::load_custom_character(uint8_t slot, uint8_t *pattern) {
  createChar(slot, pattern);
}

// LCD memory address -> position in _cells (0..79), or NOT_FOUND.
uint8_t ArabicLCD::cellIndex(uint8_t address) const {
  if (_rowCount == 1) {  // one-line mode: one block of 80 cells
    if (address < 80) {
      return address;
    }
    return NOT_FOUND;
  }
  if (address < 0x28) {
    return address;
  }
  if (address >= 0x40 && address < 0x68) {
    return address - 0x40 + 40;
  }
  return NOT_FOUND;
}

// The address the LCD moves to after writing one character.
uint8_t ArabicLCD::nextAddress(uint8_t address) const {
  if (address == ADDRESS_UNKNOWN) {
    return ADDRESS_UNKNOWN;
  }
  if (_rowCount == 1) {
    if (_movesLeft) {
      if (address == 0) {
        return 79;
      }
      return address - 1;
    }
    if (address >= 79) {
      return 0;
    }
    return address + 1;
  }
  if (_movesLeft) {
    if (address == 0x00) {
      return 0x67;
    }
    if (address == 0x40) {
      return 0x27;
    }
    return address - 1;
  }
  if (address == 0x27) {
    return 0x40;
  }
  if (address == 0x67) {
    return 0x00;
  }
  return address + 1;
}

// createChar leaves the LCD pointing into its glyph memory. Point it back
// at the cursor position so the next character lands in the right place.
void ArabicLCD::restoreAddress() {
  if (_address != ADDRESS_UNKNOWN) {
    command(LCD_SETDDRAMADDR | _address);
  }
}

// Write one character at the cursor and remember what the LCD now shows.
size_t ArabicLCD::putCode(uint8_t value) {
  size_t written = LiquidCrystal_I2C::write(value);

  uint8_t index = cellIndex(_address);
  if (index == NOT_FOUND) {
    _cellsKnown = false;  // written somewhere we cannot follow
  } else if (value < 16) {
    _cells[index] = value & 7;  // codes 0-7 and 8-15 both show slots 0-7
  } else {
    _cells[index] = NO_SLOT;
  }
  _address = nextAddress(_address);
  return written;
}

// ---------------------------------------------------------------------------
// 5. Printing text that may contain Arabic
// ---------------------------------------------------------------------------

// A single character: lcd.print('x'), lcd.write(0).
size_t ArabicLCD::write(uint8_t value) {
  if (_sendingPattern) {
    return LiquidCrystal_I2C::write(value);  // a byte of a glyph pattern
  }
  if (!_autoAlign || _flowRow != _cursorRow) {
    return putCode(value);
  }
  // This row holds an Arabic line: the character continues it.
  if (_lineLength >= lineLimit()) {
    _lineFull = true;
  }
  if (_lineFull) {
    _lastError = ARABIC_ERR_TOO_LONG;
  } else {
    _line[_lineLength] = value;
    _lineLength++;
    drawLine();
  }
  return 1;
}

// lcd.print("...") and lcd.print(someString) end up here.
// With automatic alignment on, text containing Arabic starts an Arabic line,
// and anything printed after it on the same row continues that line.
// Everything else is written at the cursor.
size_t ArabicLCD::write(const uint8_t *buffer, size_t size) {
  if (_autoAlign && (_flowRow == _cursorRow || containsArabic(buffer, size))) {
    addToLine(buffer, size);
  } else {
    writeText(buffer, size);
  }
  return size;
}

// An Arabic line can be as long as one row.
uint8_t ArabicLCD::lineLimit() const {
  if (_columnCount < ARABIC_LCD_MAX_RUN) {
    return _columnCount;
  }
  return ARABIC_LCD_MAX_RUN;
}

// Automatic alignment. The library keeps the whole line of the current row in
// _line[]. Each print adds to the end of it and the line is drawn again,
// ending at the right edge. So several prints look exactly like one print of
// the whole text: letters join, "12" ":" "30" gives 12:30, and "km" stands
// after its number. Your next setCursor(), clear() or home() ends the line.
void ArabicLCD::addToLine(const uint8_t *buffer, size_t size) {
  if (_flowRow != _cursorRow) {
    _flowRow = _cursorRow;
    _lineLength = 0;
    _lineShown = 0;
    _lineFull = false;
  }
  if (_lineFull) {
    _lastError = ARABIC_ERR_TOO_LONG;
    return;
  }
  size_t used = readCells(buffer, size, _line, _lineLength, lineLimit(), true);
  if (used < size) {
    _lineFull = true;  // the rest is not shown, and later prints would not
    _lastError = ARABIC_ERR_TOO_LONG;  // belong directly after what is shown
  }
  drawLine();
}

void ArabicLCD::drawLine() {
  uint8_t row = _cursorRow;
  bool wasMovingLeft = _movesLeft;
  if (wasMovingLeft) {
    leftToRight();  // positions are calculated, so always write left to right
  }

  // The line gets one cell shorter when an alef joins a lam printed before it.
  if (_lineShown > _lineLength) {
    moveCursor(_columnCount - _lineShown, row);
    while (_lineShown > _lineLength) {
      putCode(' ');
      _lineShown--;
    }
  }
  _lineShown = _lineLength;

  uint8_t left = _columnCount - _lineLength;
  if (_lineLength > 0) {
    moveCursor(left, row);
    drawCells(_line, _lineLength, false);
  }
  if (left > 0) {
    left--;
  }
  moveCursor(left, row);  // the next free cell

  if (wasMovingLeft) {
    rightToLeft();
  }
}

// Write text at the cursor.
void ArabicLCD::writeText(const uint8_t *buffer, size_t size) {
  size_t pos = 0;
  while (pos < size) {
    uint16_t cells[ARABIC_LCD_MAX_RUN];
    uint8_t count = 0;
    pos += readCells(&buffer[pos], size - pos, cells, count, ARABIC_LCD_MAX_RUN, true);

    bool hasArabic = false;
    for (uint8_t i = 0; i < count; i++) {
      if (cells[i] >= LETTER_CELL) {
        hasArabic = true;
      }
    }
    if (hasArabic) {
      drawCells(cells, count, true);
    } else {
      for (uint8_t i = 0; i < count; i++) {
        putCode(cells[i]);
      }
    }
  }
}

// F("...") text lives in flash. Copy it into RAM in pieces, cutting only
// after a Latin character so that manually placed Arabic is not split.
size_t ArabicLCD::print(const __FlashStringHelper *text) {
  PGM_P flash = reinterpret_cast<PGM_P>(text);
  uint8_t buffer[80];
  size_t total = 0;

  while (true) {
    uint8_t length = 0;
    while (length < sizeof(buffer)) {
      uint8_t c = pgm_read_byte(flash + length);
      if (c == 0) {
        break;
      }
      buffer[length] = c;
      length++;
    }
    if (length == 0) {
      break;
    }

    uint8_t use = length;
    if (length == sizeof(buffer) && pgm_read_byte(flash + length) != 0) {
      // More text follows. Cut after the last Latin letter, digit or sign.
      uint8_t cut = length;
      while (cut > 0 && (buffer[cut - 1] >= 0x80 || buffer[cut - 1] == ' ')) {
        cut--;
      }
      if (cut > 0) {
        use = cut;
      } else {
        // Only Arabic: at least do not cut a letter in half.
        while (use > 1 && isContinuation(pgm_read_byte(flash + use))) {
          use--;
        }
      }
    }

    write(buffer, use);
    total += use;
    flash += use;
  }
  return total;
}

// Numbers. The core Print class sends a minus sign, or each digit after the
// decimal point, as a separate piece. Building the whole number first means
// an Arabic line is drawn once per number instead of once per digit.
size_t ArabicLCD::print(long number, int base) {
  if (base == 0) {
    return write((uint8_t)number);  // same as Print: base 0 = raw byte
  }
  char text[34];
  if (base == 10) {
    ltoa(number, text, 10);
  } else {
    ultoa((unsigned long)number, text, base);  // Print shows these unsigned
  }
  return write((const uint8_t *)text, strlen(text));
}

size_t ArabicLCD::print(int number, int base) {
  return print((long)number, base);
}

size_t ArabicLCD::print(double number, int digits) {
  char text[24];
  if (isnan(number)) {
    strcpy(text, "nan");
  } else if (isinf(number)) {
    strcpy(text, "inf");
  } else if (number > 4294967040.0 || number < -4294967040.0) {
    strcpy(text, "ovf");  // same limits as Print
  } else {
    if (digits < 0) {
      digits = 0;
    }
    if (digits > 7) {
      digits = 7;
    }
    dtostrf(number, 1, digits, text);
  }
  return write((const uint8_t *)text, strlen(text));
}

// println() versions of the prints above. The ones inherited from Print would
// call Print's own print() and skip the fixes above. The line break itself
// is not shown (see writeText).
size_t ArabicLCD::println(const __FlashStringHelper *text) {
  size_t n = print(text);
  return n + println();
}

size_t ArabicLCD::println(int number, int base) {
  size_t n = print(number, base);
  return n + println();
}

size_t ArabicLCD::println(long number, int base) {
  size_t n = print(number, base);
  return n + println();
}

size_t ArabicLCD::println(double number, int digits) {
  size_t n = print(number, digits);
  return n + println();
}

// Turn UTF-8 text into cells and add them to cells[count...]. Stops when
// "limit" cells are full. Returns how many bytes were used.
size_t ArabicLCD::readCells(const uint8_t *text, size_t size, uint16_t cells[],
                            uint8_t &count, uint8_t limit, bool recordErrors) {
  uint16_t lam = LETTER_CELL + findLetter(0x0644);
  size_t pos = 0;

  while (pos < size) {
    uint16_t codePoint = 0;
    uint8_t length = decodeUtf8(&text[pos], size - pos, codePoint);
    uint8_t error = ARABIC_OK;
    uint16_t cell = '?';

    if (length == 0) {
      length = 1;  // broken byte
      error = ARABIC_ERR_BAD_UTF8;
    } else if (codePoint == '\r' || codePoint == '\n' || isHaraka(codePoint) || isInvisible(codePoint)) {
      pos += length;  // nothing to show (println() line breaks, vowel marks)
      continue;
    } else if (codePoint < 0x80) {
      cell = codePoint;
    } else if (arabicDigit(codePoint) >= 0) {
      cell = '0' + arabicDigit(codePoint);
    } else if (romSign(codePoint) != 0) {
      cell = romSign(codePoint);
    } else {
      // lam + alef -> one lam-alef cell
      uint16_t ligature = lamAlefFor(codePoint);
      if (ligature != 0 && count > 0 && cells[count - 1] == lam) {
        cells[count - 1] = LETTER_CELL + findLetter(ligature);
        pos += length;
        continue;
      }
      uint8_t index = findLetter(codePoint);
      if (index != NOT_FOUND) {
        cell = LETTER_CELL + index;
      } else {
        error = ARABIC_ERR_UNSUPPORTED_CHAR;  // e.g. é or Cyrillic
        if (isArabic(codePoint)) {
          cell = UNKNOWN_CELL;
        }
      }
    }

    if (count >= limit) {
      break;
    }
    cells[count] = cell;
    count++;
    pos += length;
    if (error != ARABIC_OK && recordErrors) {
      _lastError = (ArabicResult)error;
      if (error == ARABIC_ERR_UNSUPPORTED_CHAR) {
        _lastUnsupported = codePoint;
      }
    }
  }
  return pos;
}

// Choose the joining form of each letter from its neighbours.
//   joinsPrevious: I join backwards, and the letter before me joins forwards
//   joinsNext:     I join forwards, and the letter after me joins backwards
//   both -> medial, only previous -> final, only next -> initial, none -> isolated
void ArabicLCD::chooseForms(const uint16_t cells[], uint8_t count, uint8_t glyphs[]) {
  for (uint8_t i = 0; i < count; i++) {
    if (!isLetterCell(cells[i])) {
      glyphs[i] = NOT_A_LETTER;
      continue;
    }

    ArabicLetter me;
    readLetter(cells[i] - LETTER_CELL, me);

    bool joinsPrevious = false;
    if (me.joinType != JOIN_NONE && i > 0 && isLetterCell(cells[i - 1])) {
      ArabicLetter before;
      readLetter(cells[i - 1] - LETTER_CELL, before);
      joinsPrevious = (before.joinType == JOIN_DUAL);
    }

    bool joinsNext = false;
    if (me.joinType == JOIN_DUAL && i + 1 < count && isLetterCell(cells[i + 1])) {
      ArabicLetter after;
      readLetter(cells[i + 1] - LETTER_CELL, after);
      joinsNext = (after.joinType != JOIN_NONE);
    }

    if (joinsPrevious && joinsNext) {
      glyphs[i] = me.medial;
    } else if (joinsPrevious) {
      glyphs[i] = me.final;
    } else if (joinsNext) {
      glyphs[i] = me.initial;
    } else {
      glyphs[i] = me.isolated;
    }
  }
}

// Shape the cells of a text, put them in reading order and write them into
// the next "count" cells from the cursor.
void ArabicLCD::drawCells(const uint16_t cells[], uint8_t count, bool keepOuterSpaces) {
  uint8_t glyphs[ARABIC_LCD_MAX_RUN];
  chooseForms(cells, count, glyphs);

  // Load the glyphs word by word. A word that does not fit in the free
  // slots is shown as '?' (the other words still appear).
  uint8_t wordStart = 0;
  for (uint8_t i = 0; i <= count; i++) {
    if (i < count && glyphs[i] != NOT_A_LETTER) {
      continue;  // still inside a word
    }
    if (i > wordStart) {
      bool loaded = false;
      if (_address == ADDRESS_UNKNOWN) {
        _lastError = ARABIC_ERR_BAD_POSITION;
      } else if (loadGlyphs(glyphs, wordStart, i, count)) {
        loaded = true;
      } else {
        _lastError = ARABIC_ERR_NO_FREE_SLOTS;
      }
      if (!loaded) {
        for (uint8_t j = wordStart; j < i; j++) {
          glyphs[j] = DOES_NOT_FIT;
        }
      }
    }
    wordStart = i + 1;
  }

  uint8_t order[ARABIC_LCD_MAX_RUN];
  orderCells(cells, count, order, keepOuterSpaces);

  for (uint8_t k = 0; k < count; k++) {
    // After lcd.rightToLeft() the LCD moves left, so start with the right end.
    uint8_t place = k;
    if (_movesLeft) {
      place = count - 1 - k;
    }
    uint8_t i = order[place] & ~MIRROR;

    if (cells[i] == UNKNOWN_CELL || glyphs[i] == DOES_NOT_FIT) {
      putCode('?');
    } else if (isLetterCell(cells[i])) {
      putCode(findSlot(glyphs[i]));  // slot number 0..7 = custom character
    } else if (order[place] & MIRROR) {
      putCode(mirrored(cells[i]));
    } else {
      putCode(cells[i]);
    }
  }
}

// ---------------------------------------------------------------------------
// 6. Custom slots
// ---------------------------------------------------------------------------

// For each slot, count the screen cells that show it right now.
void ArabicLCD::countSlotUse(uint8_t uses[]) {
  for (uint8_t slot = 0; slot < ARABIC_LCD_SLOT_COUNT; slot++) {
    uses[slot] = 0;
  }
  for (uint8_t i = 0; i < sizeof(_cells); i++) {
    if (_cells[i] < ARABIC_LCD_SLOT_COUNT && uses[_cells[i]] < 255) {
      uses[_cells[i]]++;
    }
  }
}

uint8_t ArabicLCD::usedSlots() {
  uint8_t uses[ARABIC_LCD_SLOT_COUNT];
  countSlotUse(uses);
  uint8_t used = 0;
  for (uint8_t slot = 0; slot < ARABIC_LCD_SLOT_COUNT; slot++) {
    bool inUse = (uses[slot] > 0) || (_slotGlyph[slot] == USER_GLYPH);
    if (!_cellsKnown && _slotGlyph[slot] != NO_GLYPH) {
      inUse = true;  // cannot tell, so play safe
    }
    if (inUse) {
      used++;
    }
  }
  return used;
}

uint8_t ArabicLCD::freeSlots() {
  return ARABIC_LCD_SLOT_COUNT - usedSlots();
}

// Make sure every glyph of one word (glyphs[first] .. glyphs[last - 1]) is
// loaded in some slot. glyphs[0 .. count - 1] is the whole text, which is
// about to be written from the cursor on.
// All or nothing: if the word does not fit, nothing is changed.
bool ArabicLCD::loadGlyphs(const uint8_t glyphs[], uint8_t first, uint8_t last, uint8_t count) {
  // a) How often each slot is visible, NOT counting the cells this text is
  //    about to cover (those will be overwritten anyway).
  uint8_t uses[ARABIC_LCD_SLOT_COUNT];
  countSlotUse(uses);
  uint8_t address = _address;
  for (uint8_t k = 0; k < count; k++) {
    uint8_t index = cellIndex(address);
    if (index != NOT_FOUND && _cells[index] < ARABIC_LCD_SLOT_COUNT && uses[_cells[index]] > 0) {
      uses[_cells[index]]--;
    }
    address = nextAddress(address);
  }

  // b) The glyphs of this word that are not loaded yet (each one once).
  uint8_t missing[ARABIC_LCD_SLOT_COUNT];
  uint8_t missingCount = 0;
  for (uint8_t i = first; i < last; i++) {
    uint8_t glyph = glyphs[i];
    if (findSlot(glyph) != NOT_FOUND) {
      continue;  // already loaded: reuse it
    }
    bool listed = false;
    for (uint8_t m = 0; m < missingCount; m++) {
      if (missing[m] == glyph) {
        listed = true;
      }
    }
    if (listed) {
      continue;
    }
    if (missingCount == ARABIC_LCD_SLOT_COUNT) {
      return false;  // more than 8 new forms in one word
    }
    missing[missingCount] = glyph;
    missingCount++;
  }
  if (missingCount == 0) {
    return true;
  }

  // c) Pick slots: empty ones first, then Arabic slots that are not visible
  //    anywhere and not needed by this text (so earlier words keep theirs).
  uint8_t chosen[ARABIC_LCD_SLOT_COUNT];
  uint8_t chosenCount = 0;
  for (uint8_t pass = 0; pass < 2; pass++) {
    for (uint8_t slot = 0; slot < ARABIC_LCD_SLOT_COUNT; slot++) {
      if (chosenCount == missingCount) {
        break;
      }
      uint8_t loadedGlyph = _slotGlyph[slot];
      bool canUse = false;
      if (pass == 0) {
        canUse = (loadedGlyph == NO_GLYPH);
      } else if (_cellsKnown && loadedGlyph != NO_GLYPH && loadedGlyph != USER_GLYPH && uses[slot] == 0) {
        canUse = true;
        for (uint8_t i = 0; i < count; i++) {
          if (glyphs[i] == loadedGlyph) {
            canUse = false;  // this text needs it
          }
        }
      }
      for (uint8_t c = 0; c < chosenCount; c++) {
        if (chosen[c] == slot) {
          canUse = false;  // picked in the first pass already
        }
      }
      if (canUse) {
        chosen[chosenCount] = slot;
        chosenCount++;
      }
    }
  }
  if (chosenCount < missingCount) {
    return false;
  }

  // d) Everything fits: send the new glyphs to the LCD.
  for (uint8_t m = 0; m < missingCount; m++) {
    uploadGlyph(chosen[m], missing[m]);
  }
  restoreAddress();
  return true;
}

uint8_t ArabicLCD::findSlot(uint8_t glyph) const {
  for (uint8_t slot = 0; slot < ARABIC_LCD_SLOT_COUNT; slot++) {
    if (_slotGlyph[slot] == glyph) {
      return slot;
    }
  }
  return NOT_FOUND;
}

// Copy a glyph from flash to an 8-byte RAM buffer and send it to the LCD.
void ArabicLCD::uploadGlyph(uint8_t slot, uint8_t glyph) {
  uint8_t pattern[8];
  memcpy_P(pattern, GLYPHS[glyph], 8);
  sendPattern(slot, pattern);
  _slotGlyph[slot] = glyph;
}

// ---------------------------------------------------------------------------
// 7. Small helpers
// ---------------------------------------------------------------------------

uint8_t ArabicLCD::textWidth(const char *text) {
  const uint8_t *bytes = (const uint8_t *)text;
  size_t size = strlen(text);
  size_t pos = 0;
  uint16_t width = 0;
  while (pos < size) {
    uint16_t cells[ARABIC_LCD_MAX_RUN];
    uint8_t count = 0;
    pos += readCells(&bytes[pos], size - pos, cells, count, ARABIC_LCD_MAX_RUN, false);
    width += count;
  }
  if (width > 255) {
    width = 255;
  }
  return width;
}

// Every text is at most 12 characters so "Error: " + text fits on a 20-column row.
const __FlashStringHelper *ArabicLCD::resultText(ArabicResult result) {
  if (result == ARABIC_OK) {
    return F("OK");
  } else if (result == ARABIC_ERR_BAD_UTF8) {
    return F("bad UTF-8");
  } else if (result == ARABIC_ERR_UNSUPPORTED_CHAR) {
    return F("unsupported");
  } else if (result == ARABIC_ERR_NO_FREE_SLOTS) {
    return F("no free slot");
  } else if (result == ARABIC_ERR_BAD_POSITION) {
    return F("bad position");
  } else if (result == ARABIC_ERR_TOO_LONG) {
    return F("too long");
  }
  return F("unknown");
}
