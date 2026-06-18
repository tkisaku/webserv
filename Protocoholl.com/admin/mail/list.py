#!/usr/bin/env python3
import os
import json
import sys

sys.stdout.reconfigure(encoding='utf-8')

MAIL_DIR = os.path.dirname(os.path.abspath(__file__))

SKIP_EXTS = {'.py', '.html', '.htm', '.php'}

def parse_mail(filepath):
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            lines = f.read().split('\n')
        from_addr = lines[0].replace('From: ', '', 1).strip() if lines else ''
        date      = lines[1].strip() if len(lines) > 1 else ''
        body      = '\n'.join(lines[3:]).strip() if len(lines) > 3 else ''
        return {'from': from_addr, 'date': date, 'body': body}
    except Exception:
        return {'from': '', 'date': '', 'body': ''}

mails = []
try:
    for fname in os.listdir(MAIL_DIR):
        if fname.startswith('.'):
            continue
        _, ext = os.path.splitext(fname)
        if ext.lower() in SKIP_EXTS:
            continue
        fpath = os.path.join(MAIL_DIR, fname)
        if not os.path.isfile(fpath):
            continue
        mtime = os.path.getmtime(fpath)
        info  = parse_mail(fpath)
        info['file']  = fname
        info['mtime'] = mtime
        mails.append(info)
    mails.sort(key=lambda m: m['mtime'], reverse=True)
    for m in mails:
        del m['mtime']
    result = {'status': 'ok', 'mails': mails}
except Exception as e:
    result = {'status': 'error', 'message': str(e)}

print('Content-Type: application/json; charset=utf-8')
print()
print(json.dumps(result, ensure_ascii=False))
