#!/usr/bin/env python3
import sys
import os
import json
import html as html_mod

sys.stdout.reconfigure(encoding='utf-8')

THREADS_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'threads')

def read_threads():
    threads = []
    if not os.path.isdir(THREADS_DIR):
        os.makedirs(THREADS_DIR)
        return threads
    entries = []
    for fname in os.listdir(THREADS_DIR):
        if fname.startswith('.'):
            continue
        fpath = os.path.join(THREADS_DIR, fname)
        if os.path.isfile(fpath):
            entries.append((os.path.getmtime(fpath), fname, fpath))
    entries.sort(reverse=True)
    for _, fname, fpath in entries:
        title   = fname  # fallback
        created = ''
        count   = 0
        latest  = ''
        try:
            with open(fpath, 'r', encoding='utf-8') as f:
                lines = [l.strip() for l in f if l.strip()]
            if not lines:
                continue
            # 1行目はメタデータ（title, created を含む）
            meta = json.loads(lines[0])
            title   = meta.get('title', fname)
            created = meta.get('created', '')
            # 投稿は2行目以降
            posts = lines[1:]
            count = len(posts)
            if posts:
                d = json.loads(posts[-1])
                latest = '%s: %s' % (d.get('name', '?'), d.get('comment', '')[:40])
        except Exception:
            pass
        threads.append({'file': fname, 'title': title, 'created': created, 'count': count, 'latest': latest})
    return threads

threads = read_threads()
h = html_mod.escape

print("Content-Type: text/html; charset=utf-8")
print()

print('<div class="bbs-view">')
print('  <div class="bbs-section-title">★ スレッド一覧 ★</div>')
print('  <div class="thread-list">')

if threads:
    for t in threads:
        preview = h(t['latest']) if t['latest'] else '（まだ投稿がありません）'
        print('    <div class="thread-item" data-thread="%s">' % h(t['file']))
        print('      <div class="thread-item-header">')
        print('        <span class="thread-name">【%s】</span>' % h(t['title']))
        print('        <div class="thread-item-actions">')
        print('          <span class="thread-count">%d件</span>' % t['count'])
        print('          <button class="thread-delete-btn" data-file="%s">削除</button>' % h(t['file']))
        print('          <span class="thread-delete-msg"></span>')
        print('        </div>')
        print('      </div>')
        print('      <div class="thread-meta-info">%s</div>' % h(t['created']))
        print('      <div class="thread-preview">%s</div>' % preview)
        print('    </div>')
else:
    print('    <div class="no-content">まだスレッドがありません。最初のスレッドを作りましょう！</div>')

print('  </div>')
print('  <div class="new-thread-box">')
print('    <div class="box-title">☆ 新しいスレッドを作成 ☆</div>')
print('    <form id="new-thread-form" class="bbs-form">')
print('      <input type="text" name="title" placeholder="スレッドタイトルを入力してください..." maxlength="50" required class="bbs-input">')
print('      <button type="submit" class="bbs-btn">★ 作成 ★</button>')
print('    </form>')
print('    <div id="new-thread-msg" class="form-msg"></div>')
print('  </div>')
print('</div>')
