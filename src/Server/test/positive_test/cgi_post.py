#!/bin/python3
import happy_client

body = b'{"name": "ikawamuk", "message": "HERE Hello webserv!!!"}'

request = (
	b"POST /cgi/sample_cgi.py HTTP/1.0\r\n"
	b"Host: 127.0.0.1:8080\r\n"
	+ f"Content-Length: {len(body)}\r\n".encode()
	+ b"\r\n"
	+ body
)

if __name__ == "__main__":
	happy_client.send_request(request)
