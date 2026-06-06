#!/usr/bin/env python3
import os
import sys

method = os.environ.get("REQUEST_METHOD", "GET")
query  = os.environ.get("QUERY_STRING", "")
name   = "World"

# Parse query string for ?name=xxx
for part in query.split("&"):
    if part.startswith("name="):
        name = part[5:]

# Read POST body if applicable
body_in = ""
if method == "POST":
    length = int(os.environ.get("CONTENT_LENGTH", "0") or "0")
    if length > 0:
        body_in = sys.stdin.read(length)
    for part in body_in.split("&"):
        if part.startswith("name="):
            name = part[5:]

html = """<!DOCTYPE html>
<html>
<head><title>CGI Hello</title></head>
<body>
  <h1>Hello, {name}!</h1>
  <p>METHOD: {method}</p>
  <p>QUERY_STRING: {query}</p>
  <p>REQUEST_URI: {uri}</p>
</body>
</html>""".format(
    name=name,
    method=method,
    query=query,
    uri=os.environ.get("SCRIPT_NAME", "")
)

print("Content-Type: text/html")
print("Content-Length: " + str(len(html)))
print("")
print(html, end="")
