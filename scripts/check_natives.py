#!/usr/bin/env python3
"""Cross-check every native hash used in src/nat.h against a natives.h
(Script Hook V SDK) and, optionally, hashes collected from the original DLL.
Usage: python check_natives.py [path/to/natives.h]"""
import re, sys, os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
nat = open(os.path.join(root, 'src', 'nat.h')).read()
sdk_path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, 'sdk', 'inc', 'natives.h')
sdk = open(sdk_path).read()
names = {}
for m in re.finditer(r'static \S+\*? (\w+)\([^)]*\).*?// (0x[0-9A-Fa-f]{16})', sdk):
    names.setdefault(int(m.group(2), 16), m.group(1))
used = sorted(set(int(h, 16) for h in re.findall(r'0x([0-9A-Fa-f]{12,16})ULL', nat)))
miss = [h for h in used if h not in names]
for h in used:
    if h in names: print('OK   %016X  %s' % (h, names[h]))
for h in miss: print('NOT IN SDK  %016X  (verified only against the original DLL, or from memory)' % h)
print('\n%d hashes, %d found in natives.h, %d not' % (len(used), len(used) - len(miss), len(miss)))
