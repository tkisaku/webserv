import os
import sys
import urllib.parse

name = "POST Request"
method = os.environ.get("REQUEST_METHOD", "POST")

body_in = ""
if method == "POST":
    length = int(os.environ.get("CONTENT_LENGTH", "0") or "0")
    if length > 0:
        body_in = sys.stdin.read(length)
parsed_body = urllib.parse.parse_qs(body_in)
message = "(メッセージは空です。)"
if "message" in parsed_body:
        message = parsed_body["message"][0]

html = """<!DOCTYPE html>
<html>
<head><title>CGI Hello</title></head>
<body>
  <h1>Hello, {name}!</h1>
  <p>METHOD: {method}</p>
  <p>POSTED_MESSAGE: {message}</p>
  <p>REQUEST_URI: {uri}</p>
  <hr>
  <a href="/">[戻る]</a>
</body>
</html>""".format(
    name=name,
    method=method,
    message=message,
    uri=os.environ.get("SCRIPT_NAME", "")
)

html_bytes = html.encode("utf-8")

sys.stdout.buffer.write(b"Content-Type: text/html; charset=utf-8\r\n")
sys.stdout.buffer.write(b"file-name: sample_post.txt\r\n")
sys.stdout.buffer.write(b"\r\n")
sys.stdout.buffer.write(html_bytes)
sys.stdout.buffer.flush()
