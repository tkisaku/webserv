#!/bin/python3
import requests

PORT = 8080
BASE_URL = f"http://127.0.0.1:{PORT}"

def	send_get_request():
	url = f"{BASE_URL}/cgi/sample_cgi.py"
	params = {"name":"ikawamuk"}
	try:
		print(f"send GET request {url}")
		response = requests.get(url, params=params)
		print(f"statuc code:{response.status_code}")
		print("response content:{response.text}")
	except requests.exceptions.ConnectionError:
		print(f"Error:port:{PORT}")

if __name__ == "__main__":
	send_get_request()

