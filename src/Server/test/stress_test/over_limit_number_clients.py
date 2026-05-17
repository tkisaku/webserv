#!/bin/python3
import sys
from pathlib import Path

sys.path.append(str(Path(__file__).resolve().parents[1] / "positive_test"))

body = b'{"name": "ikawamuk", "message": "HERE Hello webserv!!!"}'

request = (
	b"POST /cgi/sample_cgi.py HTTP/1.0\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	+ f"Content-Length: {len(body)}\r\n".encode()
	+ b"\r\n"
	+ body
)

import socket
import time

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	many_sock_send_request(content):
	sockets = []
	for _ in range(2000):
		s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
		try:
			s.connect((HOST, PORT))
		except BlockingIOError:
			pass
		sockets.append(s)
	for s in sockets:
		s.sendall(content)
	time.sleep(100000)


import threading

if __name__ == "__main__":
	threads = []
	for _ in range(100):
		t = threading.Thread(
			target=many_sock_send_request,
			args=(request,)
		)
		t.start()
		threads.append(t)

	for t in threads:
		t.join()
