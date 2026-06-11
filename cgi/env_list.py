#!/usr/bin/env python3
import os

rows = "".join(
    "  <tr><td>{}</td><td>{}</td></tr>\n".format(k, v)
    for k, v in sorted(os.environ.items())
)

html = """<!DOCTYPE html>
<html>
<head><title>CGI Environment Variables</title></head>
<body>
  <h1>Environment Variables</h1>
  <table border="1" cellpadding="4" cellspacing="0">
    <tr><th>Name</th><th>Value</th></tr>
{rows}  </table>
</body>
</html>""".format(rows=rows)

print("Content-Type: text/html")
print("Content-Length: " + str(len(html)))
print("")
print(html, end="")
