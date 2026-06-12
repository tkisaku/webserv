#ifndef CONNECTION
# define CONNECTION

# include "HTTPRequest.hpp"
# include "HTTPResponse.hpp"
# include "HTTPRequestParser.hpp"
# include "HTTPResponseBuilder.hpp"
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
		Connection(int fd, int port_num, const std::string& ip, const ServerConf& conf)
		: state(RECIEVING_REQUEST), sock_fd(fd), port_number(port_num), client_ip(ip), cgi_pid(-1), cgi_read(-1), req_parser(req, conf), res_builder(res, conf) {}
		~Connection();
		State	state;
		int		sock_fd;
		int		port_number;
		std::string	client_ip;
		pid_t	cgi_pid;
		int		cgi_read;
		HTTPRequest			req;
		HTTPResponse		res;
		HTTPRequestParser	req_parser;
		HTTPResponseBuilder	res_builder;
		std::string			sending_buf;
		size_t				sending_offset;
		std::time_t			last_fired_time;
};

#endif
