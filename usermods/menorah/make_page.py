"""Packs the homepage into menorah_page.h. Run: python3 make_page.py path/to/index.html"""
import gzip, os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
page = open(sys.argv[1], encoding='utf-8').read()
code = open(os.path.join(here, 'menorah.cpp'), encoding='utf-8').read()
ids = re.findall(r'\{(\d+), mode_\w+, _data_', code)      # the effects this firmware has
assert page.count('const DEV=0;') == 1 and len(ids) > 1
data = gzip.compress(page.replace('const DEV=0;', 'const DEV=[' + ','.join(ids) + '];').encode(), 9, mtime=0)
with open(os.path.join(here, 'menorah_page.h'), 'w') as f:
    f.write('// Made by make_page.py from the homepage. Do not edit.\n#pragma once\n')
    f.write(f'constexpr size_t PAGE_MENORAH_LENGTH = {len(data)};\nstatic const uint8_t PAGE_MENORAH[] PROGMEM = {{\n')
    for i in range(0, len(data), 32): f.write(','.join(map(str, data[i:i+32])) + ',\n')
    f.write('};\n')
print(len(ids), 'effects,', len(data), 'bytes')
