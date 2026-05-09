#!/bin/python3
import socket

def main():
	target_host = "127.0.0.1"
	target_port = 8080
	
	client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	print(f"[*] Connecting to server: {target_host}:{target_port}")
	
	try:
		client.connect((target_host, target_port))
		total_sent = 0
		# 2. 合計10文字送るまで入力を繰り返す
		while total_sent < 10:
			needed = 10 - total_sent
			prompt = f"({total_sent}/10) Input message (max {needed} chars): "
			
			try:
				line = input(prompt)
			except EOFError:
				print("\n[*] Closing connection...")
				return
			
			chunk = line[:needed]
			if not chunk:
				continue
			
			print(f"[*] Sending chunk: {chunk}")
			client.send(chunk.encode("utf-8"))
			total_sent += len(chunk.encode("utf-8")) # バイト数でカウント

		# 3. 10文字送りきったらレスポンスを1回受け取る
		print(f"[*] Sent 10 characters. Waiting for response...")
		response = client.recv(4096)
		if not response:
			raise RuntimeError("[!] Server closed the connection")
		print(f"[*] Received: {response.decode('utf-8')}")
	except Exception as e:
		print(f"[!] Error: {e}")
	finally:
		client.close()

if __name__ == "__main__":
	main()