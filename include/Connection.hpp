#define CONNECTION
#ifndef CONNECTION
# define CONNECTION

# include "HTTPRequest.hpp"
# include "HTTPResponse.hpp"
# include "HTTPRequestParser.hpp"
# include "ResponseBuilder.hpp"
# include <ctime>

struct Connection
{
	public:
		enum State
		{
			RECIEVING_REQUEST,
			READING_CGI,
			SENDING_RESPONSE
		};
		Connection(int fd, int port_num): state(RECIEVING_REQUEST), sock_fd(fd), port_number(port_num), req_parser(req), res_builder(res) {}
		~Connection();
		State	state;
		int		sock_fd;
		int		port_number;
		pid_t	cgi_pid;
		int		cgi_read;
		HTTPRequest			req;
		HTTPResponse		res;
		HTTPRequestParser	req_parser;
		ResponseBuilder		res_builder;
		std::string			sending_buf;
		size_t				sending_offset;
		std::time_t			last_fired_time;
};

#endif
