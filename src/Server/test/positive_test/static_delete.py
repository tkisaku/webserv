#!/bin/python3
import requests

PORT = 8080
BASE_URL = f"http://127.0.0.1:{PORT}"

def	send_delete_request():
	url = f"{BASE_URL}/var/target_data"
	try:
		print(f"send DELETE request {url}")
		response = requests.delete(url)
		print(f"statuc code:{response.status_code}")
		print("response content:{response.text}")
	except requests.exceptions.ConnectionError:
		print(f"Error:port:{PORT}")

if __name__ == "__main__":
	send_delete_request()

