"""Joins the parts in page/ into one page.

  python make_page.py          writes homepage.html, the preview
  python make_page.py board    also packs it into menorah_page.h, for the board. Run it before every build
  python make_page.py check    writes nothing, only says whether both files are up to date
"""
import gzip, json, os, re, sys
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
for what, L in (('number', [e['no'] for e in effects]), ('id', [e['id'] for e in effects]), ('text', [w[0] for w in words])):
    twice = {x for x in L if L.count(x) > 1}
    if twice: sys.exit(f'The same {what} is there twice: {twice}')
assert page.count('const DEV=0;') == 1 and ' include ' not in re.sub(r'[^/<]*', '', page)

def board():
    table = re.search(r'EFFECTS\[\] = \{(.*?)\n\};', read('firmware', 'effect_table.h'), re.S)[1]
    ids = [int(n) for n in re.findall(r'\{(\d+), mode_', table)]    # the effects this firmware has
    gone = sorted(set(ids) - {e['no'] for e in effects})
    if gone: sys.exit(f'Not packed: the firmware still has effects {gone}, and the homepage does not. Bring the firmware up to date first.')
    data = gzip.compress(page.replace('const DEV=0;', 'const DEV=[' + ','.join(map(str, ids)) + '];').encode(), 9, mtime=0)
    out = ['// Made by make_page.py from page/. Do not edit.\n#pragma once\n',
           f'constexpr size_t PAGE_MENORAH_LENGTH = {len(data)};\nstatic const uint8_t PAGE_MENORAH[] PROGMEM = {{\n']
    out += [','.join(map(str, data[i:i + 32])) + ',\n' for i in range(0, len(data), 32)]
    print(len(ids), 'effects on the board,', len(data), 'bytes')
    return ''.join(out) + '};\n'

def write(name, text):
    with open(os.path.join(here, name), 'w', encoding='utf-8', newline='\n') as f: f.write(text)

mode = sys.argv[1] if len(sys.argv) > 1 else ''
if mode == 'check':
    if read('homepage.html') != page: sys.exit('homepage.html is out of date. Run make_page.py')
    print('homepage.html is up to date')
    if read('menorah_page.h') != board(): sys.exit('menorah_page.h is out of date. Run make_page.py board')
    print('menorah_page.h is up to date')
else:
    write('homepage.html', page)
    print(len(effects), 'effects,', len(page.encode()), 'bytes')
    if mode == 'board': write('menorah_page.h', board())
