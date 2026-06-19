#!/usr/bin/env python3
import sys
import os
import json
import html as html_mod
from urllib.parse import unquote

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

h = html_mod.escape

print("Content-Type: text/html; charset=utf-8")
print()

thread_file = get_cookie('thread')

if not thread_file:
    print('<div class="error-msg">スレッドが選択されていません。</div>')
    sys.exit(0)

thread_file = os.path.basename(thread_file)
thread_path = os.path.join(THREADS_DIR, thread_file)

if not os.path.isfile(thread_path):
    print('<div class="error-msg">スレッドが見つかりません。<br><a id="back-to-index" href="#">← スレ一覧に戻る</a></div>')
    sys.exit(0)

title   = thread_file  # fallback
created = ''
posts   = []
try:
    with open(thread_path, 'r', encoding='utf-8') as f:
        lines = [l.strip() for l in f if l.strip()]
    if lines:
        meta    = json.loads(lines[0])
        title   = meta.get('title', thread_file)
        created = meta.get('created', '')
        for line in lines[1:]:
            posts.append(json.loads(line))
except Exception:
    pass

print('<div class="board-view">')
print('  <div class="board-header-bar">')
print('    <a id="back-to-index" href="#" class="back-link">← スレ一覧</a>')
print('    <span class="board-title">【%s】</span>' % h(title))
print('    <span class="board-count">%d件の投稿</span>' % len(posts))
print('  </div>')
print('  <div class="board-info">')
print('    <span class="board-created">スレッド作成日時：%s</span>' % h(created))
print('  </div>')
print('  <div class="posts-container" id="posts-container">')

if posts:
    for i, post in enumerate(posts, 1):
        ts      = h(str(post.get('ts', '')))
        name    = h(str(post.get('name', '名無しさん')))
        comment = h(str(post.get('comment', ''))).replace('\n', '<br>')
        print('    <div class="post-item" id="post-%d">' % i)
        print('      <div class="post-meta">')
        print('        <span class="post-num">No.%d</span>' % i)
        print('        <span class="post-name">%s</span>' % name)
        print('        <span class="post-ts">%s</span>' % ts)
        print('      </div>')
        print('      <div class="post-body">%s</div>' % comment)
        print('    </div>')
else:
    print('    <div class="no-content">まだ投稿がありません。最初の書き込みをしてみましょう！</div>')

print('  </div>')  # posts-container
print('  <div class="post-form-box">')
print('    <div class="box-title">★ 書き込む ★</div>')
print('    <form id="post-form" class="bbs-form post-form">')
print('      <div class="form-row">')
print('        <label class="form-label">名前</label>')
print('        <input type="text" name="name" placeholder="名無しさん" maxlength="30" class="bbs-input">')
print('      </div>')
print('      <div class="form-row">')
print('        <label class="form-label">コメント</label>')
print('        <textarea name="comment" rows="4" maxlength="1000" placeholder="コメントを入力..." required class="bbs-textarea"></textarea>')
print('      </div>')
print('      <div class="form-row">')
print('        <button type="submit" class="bbs-btn">★ 書き込む ★</button>')
print('        <span id="post-msg" class="form-msg"></span>')
print('      </div>')
print('    </form>')
print('  </div>')  # post-form-box
print('</div>')    # board-view
