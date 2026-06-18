#!/usr/bin/env python3
import sys
import os
import json
from datetime import datetime
from urllib.parse import unquote, parse_qs

sys.stdout.reconfigure(encoding='utf-8')

THREADS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'threads')

def get_cookie(name):
    for part in os.environ.get('HTTP_COOKIE', '').split(';'):
        part = part.strip()
        if '=' in part:
            k, v = part.split('=', 1)
            if k.strip() == name:
                return unquote(v.strip())
    return None

def respond(status, message=''):
    print("Content-Type: application/json; charset=utf-8")
    print()
    print(json.dumps({'status': status, 'message': message}, ensure_ascii=False))
    sys.exit(0)

if os.environ.get('REQUEST_METHOD') != 'POST':
    respond('error', 'Method Not Allowed')

content_length = int(os.environ.get('CONTENT_LENGTH', 0))
if content_length <= 0:
    respond('error', '投稿内容がありません')

body = sys.stdin.read(content_length)
try:
    params = parse_qs(body)
    name    = params.get('name', ['名無しさん'])[0][:30].strip() or '名無しさん'
    comment = params.get('comment', [''])[0][:1000].strip()
except Exception:
    respond('error', 'パースエラー')

if not comment:
    respond('error', 'コメントが空です')

thread_file = get_cookie('thread')
if not thread_file:
    respond('error', 'スレッドが選択されていません')

thread_file = os.path.basename(thread_file)
thread_path = os.path.join(THREADS_DIR, thread_file)

if not os.path.isfile(thread_path):
    respond('error', 'スレッドが見つかりません: ' + thread_file)

post = {
    'ts':      datetime.now().strftime('%Y-%m-%d %H:%M:%S'),
    'name':    name,
    'comment': comment,
}

try:
    with open(thread_path, 'a', encoding='utf-8') as f:
        f.write(json.dumps(post, ensure_ascii=False) + '\n')
except Exception as e:
    respond('error', '書き込みエラー: ' + str(e))

respond('ok')
