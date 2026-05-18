#!/bin/python3
import socket
import sys
import os

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	send_and_exit(content):
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.connect((HOST, PORT))
	sock.sendall(content)
	sock.close()
	exit()

body = b'{"name": "ikawamuk", "message": "HERE Hello webserv!!!"}'

request = (
	b"POST /cgi/sample_cgi.py HTTP/1.0\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	+ f"Content-Length: {len(body)}\r\n".encode()
	+ b"\r\n"
	+ body
)

if __name__ == "__main__":
	send_and_exit(request)
