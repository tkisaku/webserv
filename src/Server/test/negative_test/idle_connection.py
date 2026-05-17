#!/bin/python3
import socket
import time

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	idle_client():
	sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	sock.connect((HOST, PORT))
	while True:
		print("nothing to do...")
		time.sleep(1)


if __name__ == "__main__":
	idle_client()