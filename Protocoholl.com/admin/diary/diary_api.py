#!/usr/bin/env python3
import sys
import os
import json
from datetime import datetime
from urllib.parse import parse_qs

sys.stdout.reconfigure(encoding='utf-8')

DIARY_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'diary.txt')

def load():
    if not os.path.exists(DIARY_FILE):
        open(DIARY_FILE, 'w', encoding='utf-8').close()
        return []
    entries = []
    with open(DIARY_FILE, 'r', encoding='utf-8') as f:
        for line in f:
            line = line.strip()
            if line:
                try:
                    entries.append(json.loads(line))
                except Exception:
                    pass
    return entries

def save(entries):
    with open(DIARY_FILE, 'w', encoding='utf-8') as f:
        for e in entries:
            f.write(json.dumps(e, ensure_ascii=False) + '\n')

def ok(**kwargs):
    print("Content-Type: application/json; charset=utf-8")
    print()
    d = {'status': 'ok'}
    d.update(kwargs)
    print(json.dumps(d, ensure_ascii=False))
    sys.exit(0)

def err(msg):
    print("Content-Type: application/json; charset=utf-8")
    print()
    print(json.dumps({'status': 'error', 'message': msg}, ensure_ascii=False))
    sys.exit(0)

method = os.environ.get('REQUEST_METHOD', 'GET')

# ── GET: 一覧取得（diary.txt がなければ生成）──
if method == 'GET':
    entries = load()
    ok(entries=entries)

# ── POST: 追加 / 編集 / 削除 ──
elif method == 'POST':
    length  = int(os.environ.get('CONTENT_LENGTH', 0))
    body    = sys.stdin.read(length) if length > 0 else ''
    params  = parse_qs(body)
    action  = params.get('action', [''])[0]
    entries = load()

    if action == 'add':
        comment = params.get('comment', [''])[0][:1000].strip()
        if not comment:
            err('コメントが空です')
        entries.append({'ts': datetime.now().strftime('%Y-%m-%d %H:%M:%S'), 'comment': comment})
        save(entries)
        ok()

    elif action == 'edit':
        try:
            idx = int(params.get('index', [''])[0])
        except ValueError:
            err('インデックスが不正です')
        comment = params.get('comment', [''])[0][:1000].strip()
        if not (0 <= idx < len(entries)):
            err('インデックスが範囲外です')
        if not comment:
            err('コメントが空です')
        entries[idx]['comment'] = comment
        save(entries)
        ok()

    elif action == 'delete':
        try:
            idx = int(params.get('index', [''])[0])
        except ValueError:
            err('インデックスが不正です')
        if not (0 <= idx < len(entries)):
            err('インデックスが範囲外です')
        entries.pop(idx)
        save(entries)
        ok()

    else:
        err('不明なアクション: ' + action)

else:
    err('Method Not Allowed')
