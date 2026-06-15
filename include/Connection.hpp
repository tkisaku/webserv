#ifndef CONNECTION
#define CONNECTION

#include <ctime>

#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPResponse.hpp"
#include "HTTPResponseBuilder.hpp"

struct Connection
{
public:
	enum State
	{
		RECIEVING_REQUEST,
		READING_CGI,
		SENDING_RESPONSE
	};
	Connection(int fd, const std::string& sock_addr, const ServerConf& conf)
	    : state(RECIEVING_REQUEST),
	      sock_fd(fd),
	      server_conf(conf),
	      socket_address(sock_addr),
	      cgi_pid(-1),
	      cgi_read(-1),
	      req_parser(req, conf),
	      res_builder(res, conf)
	{
	}
	~Connection();
	State               state;
	int                 sock_fd;
	const ServerConf&   server_conf;
	std::string         socket_address;
	pid_t               cgi_pid;
	int                 cgi_read;
	HTTPRequest         req;
	HTTPResponse        res;
	HTTPRequestParser   req_parser;
	HTTPResponseBuilder res_builder;
	std::string         sending_buf;
	size_t              sending_offset;
	std::time_t         last_fired_time;
};

#endif
