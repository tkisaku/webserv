#!/bin/python3
import socket
import sys
import os

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	send_halfway_request():
	content = (
		b"GET / HTTP/1.1\r\n"
		b"Host: 127.0."
	)
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.connect((HOST, PORT))
	sock.sendall(content)
	response = b""
	while True:
		data = sock.recv(4096)
		if not data:
			break
		response += data
	print(response.decode('utf-8', errors='ignore'))
	sock.close()


if __name__ == "__main__":
	send_halfway_request()
