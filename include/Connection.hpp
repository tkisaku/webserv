#ifndef CONNECTION_HPP_
#define CONNECTION_HPP_

#include "HttpRequest.hpp"
#include "HttpResponse.hpp" // TODO: this might be changed

struct Connection
{
	enum State
	{
		LISTENING_CLINENT,
		RECIEVING_REQUEST,
		SENDING_RESPONSE,
		IO_CGI
	};

	Connection(unsigned short listen_port);
	Connection(int fd, State state);
	State state;
	int sock_fd_;
	pid_t pid_;
	int cgi_write_;
	int cgi_read_;
	HttpRequest req_;
	ResponseBuilder builder_;
	HttpResponse res_;
};

#endif
