#!/bin/python3
import socket
import sys
import os

HOST = "127.0.0.1"
PORT = 8080
MAX_BUF = 4092

def	send_request(content):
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
	#sys.stdout.flush()
	#try:
	#	devnull = os.open(os.devnull, os.O_WRONLY)
	#	os.dup2(devnull, 1) # stdout を /dev/null に強制リダイレクト
	#	os.dup2(devnull, 2) # stderr も /dev/null に強制リダイレクト
	#except Exception:
	#	pass

def	happy_client(filename):
	try:
		with open(filename, 'rb') as f:
			content = f.read()
	except FileNotFoundError:
		print(f"Error: File '{filename}' not found.", file=sys.stderr)
		sys.exit(1)
	except Exception as e:
		print(f"Error: {e}", file=sys.stderr)
		sys.exit(1)
	send_request(content)

def	main():
	if len(sys.argv) < 2:
		print(f"Usage: python3 {sys.argv[0]} <filename>", file=sys.stderr)
		sys.exit(1)
	happy_client(sys.argv[1])

if __name__ == "__main__":
	main()
