#!/usr/bin/env python3
import sys
import os
import json

sys.stdout.reconfigure(encoding='utf-8')

CGI_DIR = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../cgi'))

scripts = []
try:
    for fname in sorted(os.listdir(CGI_DIR)):
        if fname.startswith('.'):
            continue
        _, ext = os.path.splitext(fname)
        if ext in ('.py', '.php'):
            fpath = os.path.join(CGI_DIR, fname)
            scripts.append({'name': fname, 'ext': ext, 'size': os.path.getsize(fpath)})
except Exception as e:
    pass

print("Content-Type: application/json; charset=utf-8")
print()
print(json.dumps(scripts, ensure_ascii=False))
