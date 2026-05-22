#!/bin/python3
import socket
import time
import errno

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	idle_client():
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.setblocking(False)
	try:
		sock.connect((HOST, PORT))
	except BlockingIOError as e:
		if e.errno == errno.EINPROGRESS:
			print('success to connect')
		else:
			raise
	while True:
		print("nothing to do...")
		time.sleep(1)
		try:
			data = sock.recv(MAX_BUF)
			if (data == b''):
				print('Server close socket')
				break
		except BlockingIOError:
			continue
		except ConnectionResetError:
			print('Server RST')
			break
	sock.close()


if __name__ == "__main__":
	idle_client()