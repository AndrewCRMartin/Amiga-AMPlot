#!/usr/bin/env python3
"""Compiler launcher for the original sources (linux/CMakeLists.txt).

Runs the compile command it is given, then removes from its dependency
file (-MF) every dependency whose path contains a colon.

Why: the original sources include AmigaDOS volume names, such as
"mylib:general.h" and "M:AmigaSupp.h", which the shim provides as files
of those names in linux/shim/mylib/. GCC lists them in the .d file, and
make reads a colon there as rule syntax ("multiple target patterns"),
so every build after the first would fail. Only the colon-named wrappers
are dropped: the original headers they include (routines/general.h,
...) are separate entries and stay, so editing those still rebuilds what
depends on them. Editing a wrapper itself does not; reconfigure or clean
after changing one.

Usage (CMake C_COMPILER_LAUNCHER): depfile_nocolon.py <compiler> <args...>
"""
import re
import subprocess
import sys


def filter_depfile(path):
    try:
        with open(path) as f:
            text = f.read()
    except FileNotFoundError:
        return
    text = text.replace('\\\n', ' ')
    out = []
    for rule in text.split('\n'):
        if not rule.strip():
            continue
        # "target: dep dep ..."; the target is an object in the build tree.
        target, sep, deps = rule.partition(': ')
        if not sep:
            out.append(rule)
            continue
        kept = [d for d in re.split(r'(?<!\\)\s+', deps.strip())
                if d and ':' not in d]
        out.append(target + ':' + ''.join(' \\\n  ' + d for d in kept))
    with open(path, 'w') as f:
        f.write('\n'.join(out) + '\n')


def main():
    args = sys.argv[1:]
    status = subprocess.call(args)
    # Filter even when the compile failed: GCC can leave a .d file behind
    # then, and make would choke on it in the next build.
    if '-MF' in args:
        filter_depfile(args[args.index('-MF') + 1])
    return status


if __name__ == '__main__':
    sys.exit(main())
