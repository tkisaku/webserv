#!/bin/python3
import sys
import os

print("[CGI] start CGI process", file=sys.stderr)
sys.stdin.read()

size = 100 * 1024 * 1024 + 1  # 100MB + 1 byte
body = "A" * size

print("[CGI] sending huge body to stdout", file=sys.stderr)
sys.stdout.write("Content-Type: text/plain\r\n\r\n")
sys.stdout.write(body)
sys.stdout.flush()
print("[CGI] done", file=sys.stderr)
