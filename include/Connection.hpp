#ifndef CONNECTION
# define CONNECTION

#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"
#include "HTTPRequestParser.hpp"
#include "ResponseBuilder.hpp"

struct Connection
{
	public:
		enum State
		{
			RECIEVING_REQUEST,
			BUILDING_RESPONSE,
			IO_CGI,
			SENDING_RESPONSE
		};
		Connection(int fd): state(RECIEVING_REQUEST), sock_fd(fd), req_parser(req), res_builder(res) {}
		~Connection();
		State	state;
		int		sock_fd;
		pid_t	cgi_pid;
		int		cgi_write;
		int		cgi_read;
		HTTPRequest		req;
		HTTPResponse	res;
		HTTPRequestParser	req_parser;
		ResponseBuilder	res_builder;
		size_t				sending_offset;
};

#endif;