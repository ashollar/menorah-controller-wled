#!/usr/bin/env python3
# Do the parts of the firmware keep to their own things? (Aharon's rule, HANDOFF.md: a part never reaches into another one, it leaves a request.) Runs before every build.
# 1. Every value in shared.h has one owner. Only that part changes it.   2. A part changes only its own variables. For anything else there is requests.h or a function.
# 3. Nobody uses a part that comes after it in menorah.cpp, so no circles. 4. Only menorah.cpp tells WLED to save.   5. Change::add() knows every value of Change.
# It reads the code as text, so it finds what is written the usual way, not everything that is possible.
import re, os, sys, functools
DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../usermods/menorah/')

# who may change what in shared.h. Not here = only apply.h. settings.h may load everything
OWNERS = {
    'alarm': 'alarm.h', 'zone clockWasSet': 'clock.h', 'homeWifi': 'home_wifi.h', 'sizeSwitch spareSwitch': 'size_switch.h', 'saveAt': 'requests.h',
    'order white skip limit stripType badLines': 'lines.h',
    'powerSwitch strips stripsSince powerCut': 'power_switch.h', 'powerSettles freshTrip': 'overcurrent.h', 'branches': 'branch_watch.h',
    'boxFlashes seen seenCount': 'errors.h', 'checkedVersion checkTries': 'self_check.h',
    'timerSince nextNightAt': 'timer.h apply.h menorah.cpp', # the timer keeps its count in there, so that it can be saved
    'started laidOut updating oneStrip bulbFirst': 'menorah.cpp', 'rebuild': 'menorah.cpp apply.h', # starting up
    'shape model': 'shared.h',        # useShape()
}
# parts that use one that comes later, and why that is all right
LATER = {('chips.h', 'findClock'), ('chips.h', 'findUv'), ('chips.h', 'findMeter')} # it finds the chips, each has its own file
# a variable that another part keeps, and why
KEEPS = {('meterLive', 'power_meter.h'), ('clockLive', 'clock.h'), ('uvLive', 'sensor.h'), # together in chips.h, so that everyone finds them
         ('pixels', 'led_map.h'), ('lineFirst', 'led_map.h'), ('fullHeight', 'led_map.h'),
         ('chipsOpen', 'chips.h')}

SET = r'(?:=(?!=)|\+=|-=|\*=|\|=|&=|\+\+|--|\.(?:start|clear|push_back|exchange|store)\()'
PART = r'(?:\[[^\]\n]*\]|\.\w+)*?'

@functools.lru_cache(None)
def plain(text): # without comments and texts
    return re.sub(r'"(?:\\.|[^"\\\n])*"|/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m.group()), text, flags=re.S)

@functools.lru_cache(None)
def changes(name, text): # the places where it is changed
    return [m.start() for m in re.finditer(rf'(?<![\w.>:])(?:(?:\+\+|--){name}\b|{name}\b{PART}\s*{SET}|(?:memcpy|memset|strlcpy|strcpy|std::swap)\(&?{name}\b)', text)]

def check(files): # files = name: text
    code = {f: plain(t) for f, t in files.items()}
    wrong = []
    say = lambda f, at, what: wrong.append(f'{f}:{code[f].count(chr(10), 0, at) + 1}: {what}')
    owners = {v: o.split() for vs, o in OWNERS.items() for v in vs.split()}
    # 1
    fields = set(re.findall(r'^  (?:volatile )?[\w:<>]+ +(\w+)', re.search(r'^struct Shared \{.*?^\};', code['shared.h'], re.S | re.M)[0], re.M))
    for v in owners: assert v in fields, f'rules.py: {v} is not in shared.h anymore'
    for f, t in code.items():
        if f == 'settings.h': continue
        for v in fields & set(re.findall(r'\bshared\.(\w+)', t)):
            who = owners.get(v, ['apply.h'])
            if f in who or f == 'shared.h': continue
            for at in changes(r'shared\.' + v, t): say(f, at, f'changes shared.{v}, that belongs to {" and ".join(who)}. Leave a request, see requests.h')
            for m in re.finditer(rf'&\s*(\w+)\s*=\s*shared\.{v}\b', t):
                if not re.search(rf'const [\w<>]+\s*$', t[:m.start()]): say(f, m.start(), f'takes shared.{v} to change it, that belongs to {" and ".join(who)}')
    # 2 and 3
    variables, functions = {}, {}
    for f, t in code.items():
        for m in re.finditer(r'^(?:RTC_NOINIT_ATTR )?static (?!const\b|constexpr\b|inline\b|struct\b|Shared\b)(?:volatile )?[\w:]+(?:<[^;\n]*?>)?[ *&]+([^;\n{(]*[;={\[])', t, re.M):
            for v in re.findall(r'(?:^|, *)\*?(\w+)', re.sub(r'\[[^\]]*\]|=[^,;]*', '', m[1])): variables.setdefault(v, f)
        for m in re.finditer(r'^(?:template *<[^\n]*> *)?static (?:inline )?(?:const )?[\w:<>]+[ *&]+(\w+)\([^;\n]*\)(?: const)? *\{', t, re.M): functions.setdefault(f, set()).add(m[1])
    here = lambda name, t: re.search(rf'(?:\b(?!return\b|else\b|case\b)[A-Za-z_][\w:]*(?:<[^;\n]*?>)?[ *&]+|, *){name}\b *(?:[=;,)\[({{]|:(?!:))', t) # it has its own thing of that name
    for f, t in code.items():
        words = set(re.findall(r'\w+', t))
        for v, home in variables.items():
            if home == f or (v, f) in KEEPS or v not in words: continue
            for at in changes(v, t) if changes(v, t) and not here(v, t) else []: say(f, at, f'changes {v}, that belongs to {home}')
        for m in re.finditer(r'\bconfigNeedsWrite\s*=(?!=)', t): # 4
            if f != 'menorah.cpp': say(f, m.start(), 'tells WLED to save. Use saveSoon(), it waits while a tool is on')
        for m in re.finditer(r'^static [^{}()=;]*?\w+\([^;{}]*\);', t, re.M): # 3: without a line like this the compiler refuses it already
            for name in re.findall(r'(\w+)\(', m[0]):
                if name not in functions.get(f, ()) and (f, name) not in LATER: say(f, m.start(), f'uses {name}() from a part that comes later. Leave a request or put it in shared.h')
    # 5
    body = re.search(r'^struct Change \{(.*?)^  void add\(const Change& c\) \{(.*?)^  \}', code['requests.h'], re.S | re.M)
    for line in body[1].split('\n'):
        m = re.match(r'  (?:u?int\d+_t|bool|char|Schedule|Battery|Paired|Shape|Adjust) +([^;]+);', line)
        for v in re.findall(r'(?:^|, )(\w+)', re.sub(r'\[[^\]]*\]|=[^,;]*', '', m[1])) if m else []:
            if not re.search(rf'\bc\.{v}\b', body[2]): wrong.append(f'requests.h: Change::add() forgets {v}')
    return sorted(set(wrong))

def load():
    main = open(DIR + 'menorah.cpp').read()
    parts = [f[len('firmware/'):] for f in re.findall(r'#include "(firmware/[\w/]+\.h)"', main)]
    return {f: open(DIR + 'firmware/' + f).read() for f in parts} | {'menorah.cpp': main}

if __name__ == '__main__':
    files = load()
    wrong = check(files)
    if wrong: print('\n'.join(wrong)); sys.exit(f'{len(wrong)} places break the rules')
    # and does it still find them?
    for f, bad, says in (('web.h', 'static void x() { shared.night = 3; }', 'shared.night'), ('demo.h', 'static void x() { change.size = 1; }', 'changes change'),
                         ('clock.h', 'static void x() { configNeedsWrite = true; }', 'saveSoon'), ('power_checks.h', 'static void sayIt();', 'comes later'),
                         ('overcurrent.h', 'static void x() { shared.branches.gone |= 1; }', 'shared.branches'), ('apply.h', 'static void x() { wasOff = true; }', 'wasOff')):
        found = check(files | {f: files[f] + '\n' + bad + '\n'})
        assert len(found) == 1 and says in found[0], (bad, found)
    late = files | {'requests.h': files['requests.h'].replace('  int8_t   alarm = -1;', '  int8_t   alarm = -1, extra = -1;')}
    assert check(late) == ['requests.h: Change::add() forgets extra'], check(late)
    # every error code is in the readme's table and in docs/error-codes.md
    codes = re.findall(r'\{(\d{3}), \w+_ERROR|\{(\d{3}), APP_ONLY', files['errors.h'])
    codes = [a or b for a, b in codes]
    assert len(codes) >= 20, codes
    for doc in ('../../readme.md', '../../docs/error-codes.md'):
        text = open(DIR + doc).read()
        missing = [c for c in codes if f'| E{c} |' not in text]
        assert not missing, f'{doc} has no row for ' + ', '.join(missing)
    print('RULES OK')
