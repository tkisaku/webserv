"""
It's not for MockParser
"""

#!/bin/python3
import socket

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

request_header = (
	b"POST /cgi/sample_cgi.py HTTP/1.0\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	b"Content-Length: 1000\r\n"
	b"\r\n"
	b"body:"
)

def	send_endless_request_body():
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.connect((HOST, PORT))
	content = request_header
	while True:
		sock.send(content)
		content = b"z"


if __name__ == "__main__":
	send_endless_request_body()