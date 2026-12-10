#!/usr/bin/env python3
"""Include-path audit for the AMPlot Linux build.

Preprocesses every original C source (every *.c file in the repository
outside linux/) with the shim's include paths, exactly as the build
gives them:

    -I linux/shim/include      <exec/types.h>, <proto/exec.h>, ...
    -I linux/shim/mylib        "mylib:...", "m:...", case aliases
    -include amiga_compat.h

and fails if any #include, at any depth, does not resolve. The original
#include lines are never changed: every Amiga header path must exist
under linux/shim/.

Each file is checked once as it is (no macros), and once more with the
SAS/C configuration switches the sources test (CONFIGS below), so headers
reached only under #ifdef FPU, LATTICE, DEMO, ... are covered too. MANX
(Aztec C, routines/GetAFile/) is not a configuration of this build and
is not checked.

Usage: check_includes.py [compiler]       (run by ctest as include_paths)
"""
import os, subprocess, sys

ROOT = os.path.realpath(os.path.join(os.path.dirname(__file__), '..', '..'))
SHIM = os.path.join(ROOT, 'linux', 'shim')

FLAGS = ['-I', os.path.join(SHIM, 'include'),
         '-I', os.path.join(SHIM, 'mylib'),
         '-include', 'amiga_compat.h']

CONFIGS = [[],
           ['-DFPU', '-DLATTICE', '-DDEBUG', '-DDEBUG2', '-DDEMO',
            '-DDEMO_VERSION', '-DLATTICE_BUG', '-DAMIGA_MEM']]


def sources():
    out = subprocess.run(['git', '-C', ROOT, 'ls-files', '*.c'],
                         capture_output=True, text=True, check=True).stdout
    return sorted(p for p in out.split('\n')
                  if p and not p.startswith('linux/'))


def deps(cc, src, config):
    """Headers src pulls in, with missing ones listed by name (-MG)."""
    cmd = [cc, '-M', '-MG', '-w'] + FLAGS + config + [src]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        return None, r.stderr.strip()
    rule = r.stdout.replace('\\\n', ' ')
    rule = rule.split(': ', 1)[1] if ': ' in rule else ''
    return rule.split(), None


def main():
    cc = sys.argv[1] if len(sys.argv) > 1 else os.environ.get('CC', 'cc')
    missing, errors, n = {}, [], 0
    for src in sources():
        for config in CONFIGS:
            hdrs, err = deps(cc, src, config)
            if err:
                errors.append('%s %s:\n  %s' % (src, ' '.join(config), err))
                continue
            for h in hdrs:
                path = h if os.path.isabs(h) else os.path.join(ROOT, h)
                if not os.path.exists(path):
                    missing.setdefault(h, set()).add(src)
        n += 1

    for h in sorted(missing):
        print('UNRESOLVED %s  (%s)' % (h, ', '.join(sorted(missing[h]))))
    for e in errors:
        print('ERROR %s' % e)
    print('%d sources, %d configurations: %d unresolved headers, %d errors'
          % (n, len(CONFIGS), len(missing), len(errors)))
    return 1 if missing or errors else 0


if __name__ == '__main__':
    sys.exit(main())
