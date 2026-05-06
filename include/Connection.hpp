#ifndef CONNECTION_HPP_
#define CONNECTION_HPP_

//#include "HTTP.hpp"
//#include "ResponseBuilder.hpp"
#include <sys/types.h>

struct Connection
{
	Connection(int fd): state(RECIEVING_REQUEST), sock_fd(fd) {}
	enum State
	{
		RECIEVING_REQUEST,
		SENDING_RESPONSE,
		IO_CGI
	}		state;
	int		sock_fd;
	size_t	sending_offset;
	pid_t	pid;
	int		cgi_write;
	int		cgi_read;
	//HttpRequest		req;
	//RequestParser		req_parser;
	//HttpResponse		res;
	//ResponseBuilder	res_builder;
};


//struct Connection
//{
//	enum State
//	{
//		LISTENING_CLINENT,
//		RECIEVING_REQUEST,
//		SENDING_RESPONSE,
//		IO_CGI
//	};

//	Connection(unsigned short listen_port);
//	Connection(int fd, State state);
//	State state;
//	int sock_fd_;
//	pid_t pid_;
//	int cgi_write_;
//	int cgi_read_;
//	HttpRequest req_;
//	ResponseBuilder builder_;
//	HttpResponse res_;
//};

#endif
