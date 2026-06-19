#!/usr/bin/env python3
import sys
import os
import json
import html as html_mod

sys.stdout.reconfigure(encoding='utf-8')

DIARY_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../admin/diary/diary.txt')
h = html_mod.escape

print("Content-Type: text/html; charset=utf-8")
print()

entries = []
try:
    with open(DIARY_FILE, 'r', encoding='utf-8') as f:
        for line in f:
            line = line.strip()
            if line:
                entries.append(json.loads(line))
except FileNotFoundError:
    pass

# 新しい順に表示
entries.reverse()

print('<div class="diary-view">')

if entries:
    for entry in entries:
        ts      = h(str(entry.get('ts', '')))
        comment = h(str(entry.get('comment', ''))).replace('\n', '<br>')
        # 日付と時刻を分けて表示
        parts   = ts.split(' ', 1)
        date    = parts[0] if len(parts) > 0 else ts
        time_   = parts[1] if len(parts) > 1 else ''
        print('  <div class="diary-entry">')
        print('    <div class="diary-date-bar">')
        print('      <span class="diary-date">📅 %s</span>' % date)
        print('      <span class="diary-time">%s</span>' % time_)
        print('    </div>')
        print('    <div class="diary-body">%s</div>' % comment)
        print('  </div>')
else:
    print('  <div class="diary-empty">まだ日記がありません。</div>')

print('</div>')
