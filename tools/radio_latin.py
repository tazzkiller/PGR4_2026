# Makes src/radio_latin.inc: the characters of the other alphabets in Latin letters, for the titles of the player's
# own radios (src/pgr4_radios.cpp) that the game's fonts cannot draw. By Unicode's own rules (CLDR transliteration
# "Any-Latin; Latin-ASCII"), as the ICU of Windows 10 and later runs them. A table, not that ICU at run time: Proton
# (Steam Deck) does not have it for sure.
#   py -3 tools/radio_latin.py            on Windows; ends by comparing the table, read as the game does, with ICU
import ctypes as C, os, sys, unicodedata as U
from collections import Counter, defaultdict

icu = C.WinDLL('icu.dll')
icu.utrans_openU.restype = C.c_void_p
error = C.c_int(0)
RULES = icu.utrans_openU('Any-Latin; Latin-ASCII', -1, 0, None, 0, None, C.byref(error))
assert RULES and error.value <= 0


def latin(s):
    b = C.create_unicode_buffer(s, len(s) * 16 + 64)
    n, limit, e = C.c_int32(-1), C.c_int32(len(s.encode('utf-16-le')) // 2), C.c_int(0)
    icu.utrans_transUChars(C.c_void_p(RULES), b, C.byref(n), len(b), 0, C.byref(limit), C.byref(e))
    assert e.value <= 0, (s, e.value)
    return b.value


ascii_ = lambda t: all(0x20 <= ord(x) < 0x7F for x in t)
one = {}
for r in ((0xA1, 0x3000), (0x3001, 0xAC00), (0xF900, 0xFFF0)):  # without the Korean syllables: made of letters
    for c in range(*r):
        t = latin(chr(c))
        if t and t != chr(c) and ascii_(t): one[chr(c)] = t
HAN = lambda c: 0x3400 <= ord(c) < 0xA000 or 0xF900 <= ord(c) < 0xFB00

# Two characters that are not one after the other: Greek, Cyrillic, Armenian, Hebrew, Arabic, India's, Thai, Japanese.
# India's vowel signs take the place of the consonant's own "a": one rule instead of every pair.
two, said = {}, defaultdict(Counter)
INDIA = range(0x900, 0xD80, 0x80)
for a, b in ((0x386, 0x3CF), (0x400, 0x460), (0x531, 0x588), (0x5B0, 0x5EB), (0x621, 0x653),
             *((k, k + 0x80) for k in INDIA), (0xE01, 0xE5B), (0x3041, 0x30FF)):
    for x in map(chr, range(a, b)):
        for y in map(chr, range(a, b)):
            if not U.name(x, '') or not U.name(y, ''): continue
            if U.category(y) in ('Mc', 'Mn') and U.category(x) != 'Lo': continue  # a sign on nothing
            t, said_x = latin(x + y), one.get(x, '')
            if (0x900 <= ord(x) < 0xD80 and U.category(y) in ('Mc', 'Mn') and said_x[1:] and said_x[-1] == 'a' and
                    t.startswith(said_x[:-1])):
                said[y][t[len(said_x) - 1:]] += 1
            if ascii_(t): two[x + y] = t
signs = {y: c.most_common(1)[0][0] for y, c in said.items() if ascii_(c.most_common(1)[0][0])}


def read(s):  # as LatinWord, src/pgr4_radios.cpp
    out, piece, i = '', '', 0
    while i < len(s):
        c = s[i]
        if s[i:i + 2] in pairs:
            piece = pairs[s[i:i + 2]]
            i += 2
        else:
            if c in signs:
                if len(piece) > 1 and piece[-1] == 'a': out = out[:-1]
                piece = signs[c]
            elif 0xAC00 <= ord(c) < 0xD7A4:
                k = ord(c) - 0xAC00
                piece = LEAD[k // 588] + VOWEL[k % 588 // 28] + TAIL[k % 28]
            else: piece = one.get(c, c if ord(c) < 0x7F else '')
            if HAN(c) and i and HAN(s[i - 1]): out += ' '
            i += 1
        out += piece
    return out


syllable = lambda l, v, t: latin(chr(0xAC00 + (l * 21 + v) * 28 + t))
LEAD = [syllable(l, 0, 0)[:-1] for l in range(19)]
VOWEL = [syllable(11, v, 0) for v in range(21)]
TAIL = [syllable(11, 0, t)[1:] for t in range(28)]
pairs = {}
pairs = {k: t for k, t in two.items() if read(k) != t.replace("'", '')}  # "a'e": only where it is cut

quote = lambda s: s.replace('\\', '\\\\').replace('"', '\\"').replace('?', '\\?')
out = ['// Made by tools/radio_latin.py: characters of the other alphabets in Latin letters, by Unicode\'s own rules',
       '// (CLDR transliteration "Any-Latin; Latin-ASCII", Unicode License V3). kLatinRuns: characters that follow each',
       '// other from the first, the text of each and a line feed; \\1 first: a vowel sign of India, in the place of the',
       '// "a" before it. kLatinPairs: what two say together, in order. The Korean syllables are made of their letters.',
       '#pragma once', '', 'namespace pgr4 {', 'struct LatinRun {', '  char16_t first;', '  const char* texts;', '};',
       'inline constexpr LatinRun kLatinRuns[] = {']
runs = []
for c, t in sorted({**one, **{y: '\1' + t for y, t in signs.items()}}.items()):
    if runs and runs[-1][0] + len(runs[-1][1]) == ord(c): runs[-1][1].append(t)
    else: runs.append((ord(c), [t]))
for first, texts in runs:
    lines = ['']
    for t in texts:
        t = quote(t).replace('\1', '\\1""' if t[1:2].isdigit() else '\\1') + '\\n'
        if len(lines[-1]) + len(t) > 104: lines.append('')
        lines[-1] += t
    out += [('    {0x%04X, ' % first if i == 0 else '     ') + '"' + x + '"' + ('},' if i == len(lines) - 1 else '')
            for i, x in enumerate(lines)]
out += ['};', 'struct LatinPair {', '  char16_t first, second;', '  const char* text;', '};',
        'inline constexpr LatinPair kLatinPairs[] = {']
line = '   '
for k, t in sorted(pairs.items()):
    e = ' {0x%04X, 0x%04X, "%s"},' % (ord(k[0]), ord(k[1]), quote(t))
    if len(line) + len(e) > 112:
        out.append(line)
        line = '   '
    line += e
out += [line, '};']
for name, texts in (('Lead', LEAD), ('Vowel', VOWEL), ('Tail', TAIL)):
    out += ['inline constexpr const char* kKorean%s[] = {' % name, '    ' + ', '.join('"%s"' % x for x in texts) + '};']
out += ['}  // namespace pgr4', '']
path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src', 'radio_latin.inc')
with open(path, 'w', encoding='ascii', newline='\n') as f: f.write('\n'.join(out))
print(len(one), 'characters,', len(signs), 'signs,', len(pairs), 'pairs,', os.path.getsize(path), 'bytes')

WORDS = ('Ελλάδα Ουρανός Αύριο Ευχαριστώ Αγγελος Μπαμπάς さくら きょうと とうきょう ラーメン がっこう シャワー 東京 東京タワー 紅蓮華 '
         '周杰倫 아이유 방탄소년단 사랑해요 Привет Сталкер Їжак Ґанок שלום مرحبا فيروز ทดสอบ เพลงรัก नमस्ते हिन्दी বাংলা தமிழ் తెలుగు ਪੰਜਾਬੀ '
         'Հայաստան საქართველო Đorđe İstanbul … Ⅻ 夜に駆ける').split()
same = 0
for w in WORDS:
    a, b = latin(w), read(w)
    same += a == b
    if a != b: print('  ', w, ':', a, '/', b)
print(same, 'of', len(WORDS), 'as ICU')
if len(sys.argv) > 1:  # for the bench: every word and what the table makes of it
    with open(sys.argv[1], 'w', encoding='utf-8', newline='\n') as f: f.writelines(w + '\t' + read(w) + '\n' for w in WORDS)
