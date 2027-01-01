"""Joins the parts in page/ into one page.

  python make_page.py          writes homepage.html, the preview
  python make_page.py board    also packs it into menorah_page.h, for the board, and writes effect_starts.h, chanukah.h and license_text.h. Run it before every build
  python make_page.py check    writes nothing, only says whether all of them are up to date
  python make_page.py sim DIR  writes DIR/index.html: the board's own page for the simulated menorah online, see sim/README.md. The homepage bot does it
"""
import datetime, gzip, json, os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
def read(*path):
    with open(os.path.join(here, *path), encoding='utf-8') as f: return f.read()

def join(text):
    text = re.sub(r'(?:/\*|<!--) include (\S+) (?:\*/|-->)\n', lambda m: join(read('page', m[1])), text)
    def data(m):    # one entry per line in the file. Read it, so that a mistake in it shows up here
        return '[' + ',\n'.join(json.dumps(e, ensure_ascii=False, separators=(',', ':')) for e in json.loads(read('page', m[1]))) + ']'
    return re.sub(r'/\* data (\S+) \*/', data, text)

page = join(read('page', 'page.html'))
effects, words = json.loads(read('page', 'effects.json')), json.loads(read('page', 'lang', 'words.json'))
for what, L in (('number', [e['no'] for e in effects]), ('id', [e['id'] for e in effects]), ('text', [w[0] for w in words]),
                ('id on the page', re.findall(r' id="(\w+)"', page))):
    twice = {x for x in L if L.count(x) > 1}
    if twice: sys.exit(f'The same {what} is there twice: {twice}')
assert page.count('const DEV=0;') == 1 and ' include ' not in re.sub(r'[^/<]*', '', page)

def board_page():    # the page as the board serves it: it knows which effects its firmware has
    table = re.search(r'EFFECTS\[\] = \{(.*?)\n\};', read('firmware', 'effect_table.h'), re.S)[1]
    ids = [int(n) for n in re.findall(r'\{(\d+), mode_', table)]    # the effects this firmware has
    gone = sorted(set(ids) - {e['no'] for e in effects})
    if gone: sys.exit(f'Not packed: the firmware still has effects {gone}, and the homepage does not. Bring the firmware up to date first.')
    return page.replace('const DEV=0;', 'const DEV=[' + ','.join(map(str, ids)) + '];'), ids

def board():
    text, ids = board_page()
    data = gzip.compress(text.encode(), 9, mtime=0)
    out = ['// Made by make_page.py from page/. Do not edit.\n#pragma once\n',
           f'constexpr size_t PAGE_MENORAH_LENGTH = {len(data)};\nstatic const uint8_t PAGE_MENORAH[] PROGMEM = {{\n']
    out += [','.join(map(str, data[i:i + 32])) + ',\n' for i in range(0, len(data), 32)]
    print(len(ids), 'effects on the board,', len(data), 'bytes')
    return ''.join(out) + '};\n'

def starts():
    n = lambda e, i, has: (e['start'][i] * 51 + 10) // 20 if e[has] else 0
    suits = {'classy': 'CLASSY', 'fun': 'FUN', 'themed': 'FULL', 'Two colors': 'TWO_COLORS', 'Fire and ice': 'FIRE_ICE'}
    cycles = {'random': 'RANDOM', 'round': 'ITS_ROUND', 'stripes': 'ITS_STRIPES'}
    rows = [f"  {{{e['no']}, {float(e['top'])}f, {n(e, 0, 'speed')}, {n(e, 1, 'intensity')}, {'ITS_OWN' if e['color'] == 'fixed' else suits[e['demo']]}, {cycles.get(e['cycle']) or str(float(e['cycle'])) + 'f'}}}, // {e['en']}\n" for e in sorted(effects, key=lambda e: e['no'])]
    for e in effects:
        if any(p % 10 or not 10 <= p <= 100 for p in e['start']) or not 1 <= e['top'] <= 10: sys.exit(f"{e['en']}: start has to be 10, 20 ... 100, top 1 to 10")
        if e['cycle'] not in cycles and not 0.5 <= float(e['cycle']) <= 60: sys.exit(f"{e['en']}: cycle has to be seconds, random, round or stripes")
    return '''#pragma once
// Made by make_page.py from page/effects.json. Do not edit.
// How each effect starts, every time it is turned on: speed and intensity as WLED has them (128 = 50%), 0 = it has no such setting.
// top = how many times faster than normal it is at 100%. suits = which themes the demo shows it in, see demo.h
// cycle = seconds at normal speed until the picture starts over, for effect_draw.h. Or the round of the demo, or as long as its stripes take, or it never does: random
enum Suits : uint8_t { ITS_OWN, CLASSY, FUN, FULL, TWO_COLORS, FIRE_ICE };
constexpr float RANDOM = 0, ITS_ROUND = -1, ITS_STRIPES = -2;
struct Start { uint8_t id; float top; uint8_t speed, intensity; Suits suits; float cycle; };
static const Start STARTS[] = {
''' + ''.join(rows) + '};\n'

def chanukah():    # the evenings of the first candle, as days since January 1, 1970
    rows = read('..', '..', 'docs', 'chanukah-dates.csv').split('\n')[1:]
    days = [(datetime.date.fromisoformat(r.split(',')[1]) - datetime.date(1970, 1, 1)).days for r in rows if r]
    if days != sorted(days) or any(not 350 <= b - a <= 390 for a, b in zip(days, days[1:])): sys.exit('chanukah-dates.csv: these dates can\'t be right')
    return ('#pragma once\n// Made by make_page.py from docs/chanukah-dates.csv. Do not edit.\n// The evening of the first candle, in days since January 1, 1970. 2026 to 2125\n'
            'static const uint16_t FIRST_CANDLE[] = {\n' + ''.join('  ' + ', '.join(map(str, days[i:i + 10])) + ',\n' for i in range(0, len(days), 10)) + '};\n')

def license():    # goes on the board too: the licence asks for a copy with every copy of the firmware
    text = read('..', '..', 'NOTICE.md') + '\n\n' + '=' * 70 + '\n\n' + read('..', '..', 'LICENSE')
    data = gzip.compress(text.encode(), 9, mtime=0)
    return ('#pragma once\n// Made by make_page.py from NOTICE.md and LICENSE. Do not edit.\n'
            f'constexpr size_t TEXT_LICENSE_LENGTH = {len(data)};\nstatic const uint8_t TEXT_LICENSE[] PROGMEM = {{\n'
            + ''.join(','.join(map(str, data[i:i + 32])) + ',\n' for i in range(0, len(data), 32)) + '};\n')

def write(name, text):
    with open(os.path.join(here, name), 'w', encoding='utf-8', newline='\n') as f: f.write(text)

def same(file, text):    # the packed bytes can differ from one computer to the next, so compare what is in them
    def unpack(t):
        rest, n = re.subn(r'\{\n([\d,\n]+)\};', '', re.sub(r'_LENGTH = \d+', '', t))
        return rest, [gzip.decompress(bytes(map(int, re.findall(r'\d+', m)))) for m in re.findall(r'\{\n([\d,\n]+)\};', t)]
    a, b = unpack(file), unpack(text)
    return a == b and len(a[1]) == 1

mode = sys.argv[1] if len(sys.argv) > 1 else ''
if mode == 'check':
    if read('homepage.html') != page: sys.exit('homepage.html is out of date. Run make_page.py')
    print('homepage.html is up to date')
    if not same(read('menorah_page.h'), board()): sys.exit('menorah_page.h is out of date. Run make_page.py board')
    print('menorah_page.h is up to date')
    if read('firmware', 'effect_starts.h') != starts(): sys.exit('effect_starts.h is out of date. Run make_page.py board')
    print('effect_starts.h is up to date')
    if read('firmware', 'chanukah.h') != chanukah(): sys.exit('chanukah.h is out of date. Run make_page.py board')
    print('chanukah.h is up to date')
    if not same(read('firmware', 'license_text.h'), license()): sys.exit('license_text.h is out of date. Run make_page.py board')
    print('license_text.h is up to date')
else:
    write('homepage.html', page)
    print(len(effects), 'effects,', len(page.encode()), 'bytes')
    if mode == 'sim':    # the same page, with sim/glue.js first, so that it talks to the firmware in the browser
        text = board_page()[0]
        assert text.count('<meta charset="utf-8">') == 1
        text = text.replace('<meta charset="utf-8">', '<meta charset="utf-8">\n<meta name="robots" content="noindex">\n<script src="glue.js"></script>')
        os.makedirs(sys.argv[2], exist_ok=True)
        with open(os.path.join(sys.argv[2], 'index.html'), 'w', encoding='utf-8', newline='\n') as f: f.write(text)
        print('the simulated menorah:', os.path.join(sys.argv[2], 'index.html'))
    if mode == 'board':
        write(os.path.join('firmware', 'effect_starts.h'), starts())
        write(os.path.join('firmware', 'chanukah.h'), chanukah())
        write(os.path.join('firmware', 'license_text.h'), license())
        write('menorah_page.h', board())
