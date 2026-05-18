#!/bin/python3
import socket
import time

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	send_request_halfway_response():
	body = b'{"name": "ikawamuk", "message": "HERE Hello webserv!!!"}'

	request = (
		b"POST /cgi/sample_cgi.py HTTP/1.0\r\n"
		b"Host: 127.0.0.1:8080\r\n"
		+ f"Content-Length: {len(body)}\r\n".encode()
		+ b"\r\n"
		+ body
	)
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.connect((HOST, PORT))
	sock.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, 1)
	sock.sendall(request)
	response = b""
	while True:
		data = sock.recv(1)
		if not len(response) >= 10:
			break
		response += data
		time.sleep(1)
	print(response.decode('utf-8', errors='ignore'))
	sock.close()

if __name__ == "__main__":
	send_request_halfway_response()
