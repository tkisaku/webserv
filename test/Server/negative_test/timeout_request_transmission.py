#!/bin/python3
import socket
import time

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	send_timeout_request(content):
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.connect((HOST, PORT))
	CONTENT_LEN = len(content)
	total_send_bytes = 0
	while total_send_bytes < CONTENT_LEN:
		c = content[total_send_bytes:total_send_bytes + 18]
		print(c)
		sock.send(c)
		total_send_bytes += 18
		time.sleep(100)
	response = b""
	while True:
		data = sock.recv(4096)
		if not data:
			break
		response += data
	print(response.decode('utf-8', errors='ignore'))
	sock.close()


request = (
	b"GET / HTTP/1.1\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	b"\r\n"
)

if __name__ == "__main__":
	send_timeout_request(request)

