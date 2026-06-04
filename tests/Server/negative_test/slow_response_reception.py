#!/bin/python3

"""
なんかうまい具合にテスト作れなかった。
カーネルバッファを小さく仕様としてもOSが勝手に数KBにしてしまうよう
"""

import socket
import time

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	send_request_slow_recieving_response(content):
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 1)

	sock.connect((HOST, PORT))
	sock.sendall(content)
	response = b""
	while True:
		data = sock.recv(10000)
		if not data:
			break
		response += data
		time.sleep(1)
	print(response.decode('utf-8', errors='ignore'))
	sock.close()

body = b'{"name": "ikawamuk", "message": "HERE Hello webserv!!!"}'

request = (
	b"POST /cgi/sample_cgi.py HTTP/1.0\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	+ f"Content-Length: {len(body)}\r\n".encode()
	+ b"\r\n"
	+ body
)

if __name__ == "__main__":
	send_request_slow_recieving_response(request)
