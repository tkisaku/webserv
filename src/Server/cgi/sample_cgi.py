#!/bin/python3
import time
import sys
import os

print("[CGI] start CGI process", file=sys.stderr)
text = text = sys.stdin.read()
time.sleep(1)
# 頭に文字列をくっつけて出力
print("[CGI] print response body to stdout", file=sys.stderr)
print(f"[CGI]{text}")
sys.stdout.flush()
# 2. 用が済んだので、低レイヤの fd (1番と2番) を /dev/null で上書きする
try:
    devnull = os.open(os.devnull, os.O_WRONLY)
    os.dup2(devnull, 1) # stdout を /dev/null に強制リダイレクト
    os.dup2(devnull, 2) # stderr も /dev/null に強制リダイレクト
except Exception:
    pass