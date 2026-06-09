#!/bin/python3
import time
import sys

print("[CGI] start CGI process", file=sys.stderr)
sys.stdout.write("Content-Type: text/plain\r\n\r\n")
sys.stdout.flush()

chunk = "A" * (1024 * 1024)  # 1MB per write
while True:
    sys.stdout.write(chunk)
    sys.stdout.flush()
    time.sleep(0.1)
