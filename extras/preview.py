"""PC-side preview for ArabicLCD (not part of the Arduino build).

Usage (from the ArabicLCD folder):
    python extras/preview.py                       built-in example screen
    python extras/preview.py "مرحبا" "Hello"        your own lines, row 0, 1, ...
    python extras/preview.py --manual "مرحبا"       as with lcd.setAutoAlign(false)

Each line is one row, printed after lcd.setCursor(0, row). Lines with Arabic
are right-aligned, as the library does by default.

For each line it shows which letter forms are used and how many of the 8
custom slots the whole screen needs, so you can check a screen BEFORE
uploading. It also checks the glyph table and writes extras/preview.svg.

The glyph and letter tables are READ from src/ArabicLCD.cpp, so the picture
matches the patterns you edit. The text handling below is a Python copy of
the C++ logic: a preview, not a test of the code running on the Uno.
"""
import os
import re
import sys

sys.stdout.reconfigure(encoding="utf-8")  # Windows consoles default to another code page

HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, "..", "src", "ArabicLCD.cpp"), encoding="utf-8").read()

# ---- read the tables from the C++ source ---------------------------------
enum_body = re.search(r"enum GlyphId \{(.*?)\};", src, re.S).group(1)
glyph_names = re.findall(r"(G_\w+),", enum_body)
table = re.search(r"GLYPHS\[GLYPH_COUNT\]\[8\] PROGMEM = \{(.*?)\n\};", src, re.S).group(1)
blocks = re.findall(r"\{([^{}]*)\}", table)
glyphs = {}
for name, block in zip(glyph_names, blocks):
    rows = re.findall(r"0b([01]{5})", block)
    assert len(rows) == 8, name
    glyphs[name] = rows

letters = {}
for m in re.finditer(r"\{ 0x([0-9A-F]{4}), (JOIN_\w+), (G_\w+), (G_\w+), (G_\w+), (G_\w+) \}", src):
    letters[int(m.group(1), 16)] = dict(join=m.group(2), forms=m.groups()[2:])

# ---- check the joining rule on row 5 -------------------------------------
problems = 0
for cp, letter in letters.items():
    iso, ini, med, fin = letter["forms"]
    if letter["join"] != "JOIN_NONE":
        for f in (med, fin):
            if glyphs[f][5][4] != "1":
                print("needs a dot at the right end of row 5:", f)
                problems += 1
    if letter["join"] == "JOIN_DUAL":
        for f in (ini, med):
            if glyphs[f][5][0] != "1":
                print("needs a dot at the left end of row 5:", f)
                problems += 1
print("glyphs: %d  letters: %d  joining-rule problems: %d" % (len(glyphs), len(letters), problems))

# ---- Python copy of ArabicLCD's text handling ----------------------------
LAM_ALEF = {0x0627: 0xFEFB, 0x0623: 0xFEF7, 0x0625: 0xFEF9, 0x0622: 0xFEF5}
UNKNOWN = "?"
SIGNS = {0xB0: "°", 0xA0: " ", 0x66A: "%", 0x66B: ".", 0x66C: ",", 0x61B: ";", 0x2013: "-", 0x2014: "-", 0x2212: "-",
         0x2018: "'", 0x2019: "'", 0x201C: '"', 0x201D: '"', 0xAB: '"', 0xBB: '"'}
MIRROR = dict(zip("()[]{}<>", ")(][}{><"))


def is_skipped(cp):
    """Vowel marks, line breaks and invisible direction marks take no cell."""
    return (0x064B <= cp <= 0x065F or 0x200B <= cp <= 0x200F or 0x202A <= cp <= 0x202E or
            0x2066 <= cp <= 0x2069 or cp in (0x0670, 0x061C, 0xFEFF, 10, 13))


def digit(cp):
    if 0x0660 <= cp <= 0x0669:
        return cp - 0x0660
    if 0x06F0 <= cp <= 0x06F9:
        return cp - 0x06F0
    return None


def is_arabic(cp):
    if digit(cp) is not None:
        return False
    return (0x0600 <= cp <= 0x06FF or 0x0750 <= cp <= 0x077F or
            0xFB50 <= cp <= 0xFDFF or 0xFE70 <= cp <= 0xFEFF)


def read_cells(text):
    """Text -> cells: a number is an Arabic letter, "ar?" an unknown one, else a character."""
    cells = []
    for ch in text:
        cp = ord(ch)
        if is_skipped(cp):
            continue
        if cp < 0x80:
            cells.append(ch)
        elif digit(cp) is not None:
            cells.append(str(digit(cp)))
        elif cp in SIGNS:
            cells.append(SIGNS[cp])
        elif cp in LAM_ALEF and cells and cells[-1] == 0x0644:
            cells[-1] = LAM_ALEF[cp]
        elif cp in letters:
            cells.append(cp)
        else:
            cells.append("ar?" if is_arabic(cp) else UNKNOWN)
    return cells


def shape(cells):
    out = []
    for i, c in enumerate(cells):
        if not isinstance(c, int):
            out.append(None)
            continue
        me = letters[c]
        before = cells[i - 1] if i > 0 else None
        after = cells[i + 1] if i + 1 < len(cells) else None
        prev = me["join"] != "JOIN_NONE" and isinstance(before, int) and letters[before]["join"] == "JOIN_DUAL"
        nxt = me["join"] == "JOIN_DUAL" and isinstance(after, int) and letters[after]["join"] != "JOIN_NONE"
        iso, ini, med, fin = me["forms"]
        out.append(med if prev and nxt else fin if prev else ini if nxt else iso)
    return out


def kind(cells, i):
    c = cells[i]
    if isinstance(c, int) or c == "ar?":
        return "arabic"
    if c.isascii() and c.isalpha():
        return "latin"
    if c.isdigit():
        return "number"
    if c in "-+$#" and i + 1 < len(cells) and str(cells[i + 1]) in list("0123456789"):
        return "number"
    if c in "%°" and i > 0 and str(cells[i - 1]) in list("0123456789"):
        return "number"
    return "sign"


def order_arabic(cells, first, last):
    """Places of cells first..last from left to right: (index, mirrored)."""
    out, i = [], last
    while i >= first:
        if kind(cells, i) in ("latin", "number"):
            start = j = i
            while j >= first and kind(cells, j) != "arabic":
                if kind(cells, j) != "sign":
                    start = j
                j -= 1
            out += [(k, False) for k in range(start, i + 1)]
            i = start - 1
        else:
            out.append((i, True))
            i -= 1
    return out


def order_cells(cells):
    kinds = [kind(cells, i) for i in range(len(cells))]
    if next((k for k in kinds if k in ("latin", "arabic")), "arabic") == "arabic":
        return order_arabic(cells, 0, len(cells) - 1)
    out, i = [], 0
    while i < len(cells):
        if kinds[i] == "arabic":
            end = j = i
            while j < len(cells) and kinds[j] != "latin":
                if kinds[j] == "arabic":
                    end = j
                j += 1
            out += order_arabic(cells, i, end)
            i = end + 1
        else:
            out.append((i, False))
            i += 1
    return out


def layout(text, limit=None):
    """Cells left to right as drawn on the LCD: a glyph name, or ('rom', char)."""
    cells = read_cells(text)[:limit]
    if not any(isinstance(c, int) or c == "ar?" for c in cells):
        return [("rom", c) for c in cells]
    forms = shape(cells)
    out = []
    for i, mirrored in order_cells(cells):
        c = cells[i]
        if forms[i]:
            out.append(forms[i])
        elif c == "ar?":
            out.append(("rom", UNKNOWN))
        else:
            out.append(("rom", MIRROR.get(c, c) if mirrored else c))
    return out


# ---- show a screen -------------------------------------------------------
args = sys.argv[1:]
manual = "--manual" in args  # like lcd.setAutoAlign(false)
lines = [a for a in args if a != "--manual"] or ["مرحبا", "Hello", "شكرا", "Thank you"]
COLS = 20
screen = []
all_forms = set()
for row, text in enumerate(lines):
    cells = layout(text)
    has_arabic = any(is_arabic(ord(c)) or digit(ord(c)) is not None for c in text)
    if has_arabic and not manual:
        # automatic alignment: the line ends at the right edge; a line that
        # is too long loses its end
        cells = layout(text, COLS)
        cells = [("rom", " ")] * (COLS - len(cells)) + cells
    forms = [c for c in cells if isinstance(c, str)]
    all_forms.update(forms)
    print("row %d: %s | %d cells | forms (left to right): %s" % (
        row, text, len(layout(text)), " ".join(f[2:] for f in forms) or "-"))
    screen.append(cells[:COLS])
print("different forms on this screen: %d of 8 %s" % (
    len(all_forms), "OK" if len(all_forms) <= 8 else "-> TOO MANY: some letters will show as '?'"))

# ---- SVG picture ---------------------------------------------------------
DOT, GAP, CELLGAP = 6, 1, 5
cw = 5 * (DOT + GAP) + CELLGAP
ch = 8 * (DOT + GAP) + CELLGAP

svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" style="background:#3d6fd1">'
       % (COLS * cw + 20, len(screen) * ch + 40)]
for r, row in enumerate(screen):
    for c in range(COLS):
        cell = row[c] if c < len(row) else ("rom", " ")
        rows = glyphs[cell] if isinstance(cell, str) else None
        x0, y0 = 10 + c * cw, 10 + r * ch
        for y in range(8):
            for x in range(5):
                on = rows is not None and rows[y][x] == "1"
                svg.append('<rect x="%d" y="%d" width="%d" height="%d" fill="%s"/>' % (
                    x0 + x * (DOT + GAP), y0 + y * (DOT + GAP), DOT, DOT, "#0b1a3a" if on else "#7fa6e8"))
        if rows is None and cell[1] != " ":  # Latin letter from the LCD's own font
            letter = cell[1].replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
            svg.append('<text x="%d" y="%d" font-family="monospace" font-size="44" fill="#0b1a3a">%s</text>'
                       % (x0 + 4, y0 + 46, letter))
svg.append('<text x="10" y="%d" font-family="monospace" font-size="12" fill="white">'
           'PREVIEW ONLY - not a photo of the real LCD</text>' % (len(screen) * ch + 28))
svg.append("</svg>")
out = os.path.join(HERE, "preview.svg")
open(out, "w", encoding="utf-8").write("".join(svg))
print("wrote", out)
sys.exit(1 if problems else 0)
