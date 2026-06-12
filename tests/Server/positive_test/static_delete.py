#!/bin/python3
import happy_client

request = (
	b"DELETE /var/target_data?name=ikawamuk HTTP/1.0\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	b"\r\n"
)

if __name__ == "__main__":
	happy_client.send_request(request)
