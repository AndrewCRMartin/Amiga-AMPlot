#!/usr/bin/env python3
"""64-bit truncation audit for the MoG Linux build.

Recompiles every translation unit in <build>/compile_commands.json with
-fsyntax-only plus extra warnings and -aux-info, and fails if any of these
are found:

  1. -Wpointer-to-int-cast, -Wint-to-pointer-cast, -Wint-conversion:
     a pointer cast or converted to/from a narrower integer.
  2. -Wconversion from a 64-bit type (long, BPTR, intptr_t, size_t, ...)
     to a narrower one.
  3. Across translation units: a function whose definition returns a
     pointer or 64-bit value (or takes one) but which is declared, or
     called with no declaration, as returning/taking a 32-bit int. The
     compiler cannot see this; it is how InitDBuff() broke.

Known, accepted cases are listed in ALLOWED and ALLOWED_LINES with the
reason. Narrowing a size_t from strlen() is accepted (reported as
"allowed"): the strings are short UI texts and file names, and the
original kept lengths in int/SHORT on a 32-bit size_t, so the results are
the same.

Usage: check64.py <build-dir>          (run by ctest as check64)
"""
import collections, glob, json, os, re, shlex, subprocess, sys, tempfile

ROOT = os.path.realpath(os.path.join(os.path.dirname(__file__), '..', '..'))

# (kind, function, file containing the declaration or call)
ALLOWED = {
    ('RETURN', 'Open', 'routines/iff.c'):
        'iff.c calls Open() unprototyped and keeps the BPTR in a LONG; safe '
        'because shim BPTRs are below 0x7FFF (asserted in shim_dos.c)',
}

# Single warnings in original files, by (file, line), with the reason.
# The originals never change, so the line numbers stay valid.
_GF = 'routines/GetAFile/getfile.c'
ALLOWED_LINES = {
    (_GF, 251): 'centring offset of the prompt: a short text, under 320',
    (_GF, 338): 'pdir holds a BPTR as struct FileLock *, as on the Amiga: '
                'pointer and BPTR are both 64 bits, so it round-trips',
    (_GF, 361): 'pdir: BPTR kept in a struct FileLock * (see line 338)',
    (_GF, 381): 'pdir: BPTR kept in a struct FileLock * (see line 338)',
    (_GF, 385): 'end-of-buffer test on pointers cast to ULONG: both sides '
                'lose the same high bits, so the worst case (buffer across '
                'a 4 GB boundary) is an early "Directory Truncated!", '
                'never an overrun',
    (_GF, 386): 'second half of the test at line 385',
    (_GF, 416): '(char *)(more = (long)NL): always NULL',
    (_GF, 466): 'y coordinate of a list row, under 120',
    (_GF, 470): 'y coordinate of a list row, under 120',
    (_GF, 471): 'y coordinate of a list row, under 120',
    (_GF, 476): 'RectFill coordinates within the 320x120 requester',
    (_GF, 512): 'AutoRequest width: a short message plus 50',
    # CPK (rt/current), with rt/rt_compat.h forced in
    ('rt/current/rou2.c', 128): '(int)fgets(): fgets is rt_fgets, which '
                                'returns NULL or (char *)1',
    ('rt/current/rou2.c', 308): '(int)fgets(): see rou2.c:128',
    ('rt/current/rou2.c', 361): '(int)fgets(): see rou2.c:128',
    ('rt/current/rou2.c', 86):  'Close() of a BPTR kept in a struct '
                                'FileHandle *: both 64 bits, round-trips',
    ('rt/current/main.c', 362): 'Close() of a BPTR kept in a struct '
                                'FileHandle * (see rou2.c:86)',
    ('rt/current/main.c', 429): 'Close() of a BPTR kept in a struct '
                                'FileHandle * (see rou2.c:86)',
}

EXTRA = ['-fsyntax-only', '-Wpointer-to-int-cast', '-Wint-to-pointer-cast',
         '-Wint-conversion', '-Wimplicit-function-declaration',
         '-Wconversion', '-Wno-sign-conversion', '-Wno-float-conversion',
         '-Wno-arith-conversion']

WIDE_TYPE = r"(long( unsigned)? int|long long[^’]*|BPTR|BSTR|intptr_t|uintptr_t|size_t|ssize_t|off_t)"


def wide(t):
    return ('*' in t or '[' in t or
            re.search(r'\b(BPTR|BSTR|APTR|STRPTR|CPTR|intptr_t|uintptr_t|size_t|long)\b', t))


def rel(path):
    path = os.path.realpath(path)
    return path[len(ROOT) + 1:] if path.startswith(ROOT + '/') else path


def compile_all(build, auxdir):
    log = []
    with open(os.path.join(build, 'compile_commands.json')) as f:
        entries = json.load(f)
    for n, e in enumerate(entries):
        toks, out, skip = shlex.split(e['command']), [], False
        for t in toks:
            if skip:
                skip = False
            elif t == '-o':
                skip = True
            elif t != '-c':
                out.append(t)
        out += EXTRA + ['-aux-info', os.path.join(auxdir, 'tu%d.aux' % n)]
        r = subprocess.run(out, cwd=e['directory'], capture_output=True,
                           text=True)
        log.append(r.stderr)
    return len(entries), '\n'.join(log)


def source_line(path, line):
    try:
        with open(path, errors='replace') as f:
            for i, text in enumerate(f, 1):
                if i == line:
                    return text
    except OSError:
        pass
    return ''


LOC = re.compile(r'^(.*?):(\d+):\d+: ')


def strlen_narrowing(warning):
    """size_t -> narrower conversion whose source line (or, inside a macro,
    the line the macro is expanded on) takes a strlen()."""
    line, locations = warning
    if 'conversion from ‘size_t’' not in line:
        return False
    return any('strlen(' in source_line(p, n) for p, n in locations)


def warnings(log):
    """[(warning line, [(path, line) of the warning and of each macro
    expansion it came through])]"""
    found, lines = {}, log.splitlines()
    for i, line in enumerate(lines):
        if ' warning: ' not in line:
            continue
        keep = False
        if re.search(r'\[-W(pointer-to-int-cast|int-to-pointer-cast|int-conversion)\]', line):
            keep = True
        elif '[-Wconversion]' in line and re.search("‘" + WIDE_TYPE + "’ .*to ‘", line):
            m = re.search("to ‘([^’]+)’", line)
            keep = bool(m) and not re.fullmatch(WIDE_TYPE + "|double|long double", m.group(1))
        if not keep:
            continue
        locs = []
        m = LOC.match(line)
        if m:
            locs.append((m.group(1), int(m.group(2))))
        for note in lines[i + 1:]:
            if ' warning: ' in note or ' error: ' in note:
                break
            m = LOC.match(note)
            if m and 'in expansion of macro' in note:
                locs.append((m.group(1), int(m.group(2))))
        key = (line, tuple(locs))
        found[key] = (line, locs)
    return [found[k] for k in sorted(found)]


AUX = re.compile(r'^/\* (?P<path>[^:]+):(?P<line>\d+):(?P<fl>[NOI][CF]) \*/ '
                 r'(?P<decl>.*?);')


def parse_aux(auxdir):
    defs, decls = {}, collections.defaultdict(list)
    for f in glob.glob(os.path.join(auxdir, '*.aux')):
        for l in open(f, errors='replace'):
            m = AUX.match(l)
            if not m or m.group('path').startswith('/usr/'):
                continue
            decl = m.group('decl')
            static = decl.startswith('static')
            decl = re.sub(r'^(extern|static)\s+', '', decl)
            d = re.match(r'^(?P<ret>.*?)\b(?P<name>[A-Za-z_]\w*)\s*\((?P<p>.*)\)\s*$', decl)
            if not d or '(*' in d.group('ret'):
                continue
            item = (re.sub(r'\s+', ' ', d.group('ret')).strip(), d.group('p').strip(),
                    rel(m.group('path')), m.group('line'), m.group('fl'))
            if m.group('fl')[1] == 'F':
                if not static:
                    defs[d.group('name')] = item
            else:
                decls[d.group('name')].append(item)
    return defs, decls


def params(p):
    p = re.sub(r'/\*.*?\*/', '', p).strip()
    return None if p in ('', 'void') else [x.strip() for x in p.split(',')]


def cross_check(defs, decls):
    problems = []
    for name, (dret, dpar, dfile, dline, _) in sorted(defs.items()):
        for ret, par, file, line, fl in decls.get(name, []):
            how = 'called with no declaration' if fl[0] == 'I' else 'declared'
            if bool(wide(dret)) != bool(wide(ret)):
                problems.append(('RETURN', name, file,
                    '%s:%s: %s returns %s (%s:%s) but is %s returning %s'
                    % (file, line, name, dret, dfile, dline, how, ret)))
            a, b = params(par), params(dpar)
            if a and b and len(a) == len(b):
                for i, (x, y) in enumerate(zip(a, b)):
                    if bool(wide(x)) != bool(wide(y)):
                        problems.append(('PARAM', name, file,
                            '%s:%s: %s argument %d is %s (%s:%s) but declared %s'
                            % (file, line, name, i + 1, y, dfile, dline, x)))
    return problems


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    with tempfile.TemporaryDirectory() as auxdir:
        n, log = compile_all(sys.argv[1], auxdir)
        defs, decls = parse_aux(auxdir)
    bad = 0
    print('check64: %d translation units, %d functions defined' % (n, len(defs)))
    allowed_strlen = 0
    allowed_lines = set()
    for w in warnings(log):
        if strlen_narrowing(w):
            allowed_strlen += 1
            continue
        text = w[0]
        m = re.match(r'([^:]+):(\d+):', text)
        why = m and ALLOWED_LINES.get((rel(m.group(1)), int(m.group(2))))
        if why:
            allowed_lines.add('%s:%s (%s)' % (rel(m.group(1)), m.group(2), why))
            continue
        if w[1][1:]:
            text += ' (via macro at %s)' % ', '.join(
                '%s:%d' % (rel(p), n) for p, n in w[1][1:])
        print('WARNING ' + rel(text.split(':')[0]) + ':' + text.split(':', 1)[1])
        bad += 1
    for a in sorted(allowed_lines):
        print('allowed ' + a)
    if allowed_strlen:
        print('allowed %d strlen() results kept in int/SHORT/ULONG (short '
              'strings; same as with the Amiga\'s 32-bit size_t)' % allowed_strlen)
    for kind, name, file, text in cross_check(defs, decls):
        why = ALLOWED.get((kind, name, file))
        if why:
            print('allowed ' + text + '\n        (' + why + ')')
        else:
            print(kind + ' ' + text)
            bad += 1
    print('check64: %s' % ('%d problem(s)' % bad if bad else 'no 64-bit truncation found'))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
