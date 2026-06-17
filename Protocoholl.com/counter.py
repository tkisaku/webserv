#!/usr/bin/env python3
import os
import json

COUNTER_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "count.txt")

def read_count():
    try:
        with open(COUNTER_FILE, "r") as f:
            return int(f.read().strip())
    except Exception:
        return 0

def write_count(n):
    with open(COUNTER_FILE, "w") as f:
        f.write(str(n))

count = read_count() + 1
write_count(count)

body = json.dumps({"count": count})

print("Content-Type: application/json")
print("Content-Length: " + str(len(body)))
print("")
print(body, end="")
