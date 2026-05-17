#!/bin/python3
import requests

PORT = 8080
BASE_URL = f"http://127.0.0.1:{PORT}"

def	send_post_request():
	url = f"{BASE_URL}/cgi/sample_cgi.py"
	payload = {"name":"ikawamuk", "message":"HERE Hello webserv!!!"}
	try:
		print(f"sending post request {url}")
		response = requests.post(url, json=payload)
		print(f"statuc code:{response.status_code}")
		print("response content:{response.text}")
	except requests.exceptions.ConnectionError:
		print(f"Error:port:{PORT}")

if __name__ == "__main__":
	send_post_request()
