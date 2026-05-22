#ifndef MOCKCONNECTION_HPP_
# define MOCKCONNECTION_HPP_

# include <string>
# include <stdexcept>
# include <sys/types.h>
# include <sys/wait.h>
# include <unistd.h>
# include <ctime>

# include "HTTPRequest.hpp"
# include "HTTPRequestParser.hpp"
# include "ServerExcept.hpp"
# include "HTTPResponse.hpp"
# include "Config.hpp"

struct MockHTTPRequest
{
	std::string	body;
	MockHTTPRequest(void):body() {}
};

class MockRequestParser
{
	public:
		enum Step
		{
			_PS_IN_PROGESS_,
			PS_COMPLETE
		};
		MockRequestParser(MockHTTPRequest& req): step_(_PS_IN_PROGESS_), req_(req) {}
		void	parse(const std::string& message);
		Step	step(void) const { return (step_); }
	private:
		Step				step_;
		MockHTTPRequest&	req_;
};

struct MockHTTPResponse
{
	const std::string&	to_str(void) const { return (body); }
	std::string	body;
};

struct Connection;

class MockResponseBuilder
{
	public:
		enum Step
		{
			BI_REQUEST_CGI,
			BI_PROCESSING_CGI,
			BI_COMPLETE
		};
		MockResponseBuilder(HTTPResponse& res): res_(res) {}
		void	build(const HTTPRequest& req, Config const& conf, int port);
		void	build_error(const std::map<int, std::string>& error_pages, const ProtcolError& e);
		void	build_cgi(void);
		void	launch_cgi(Connection* conn);
		bool	write_cgi(Connection* conn);
		bool	read_cgi(Connection* conn);
		void	kill_cgi(Connection* conn);
		Step	step(void) const { return (step_); }
	private:
		Step			step_;
		std::string		cgi_rd_buf_;
		size_t			cgi_wt_offset_;
		HTTPResponse&	res_;
};

struct Connection
{
	public:
		enum State
		{
			RECIEVING_REQUEST,
			IO_CGI,
			SENDING_RESPONSE
		};
		Connection(int fd, int port_num): state(RECIEVING_REQUEST), sock_fd(fd), port_number(port_num), cgi_write(-1), cgi_read(-1), req_parser(req), res_builder(res) {}
		State	state;
		int		sock_fd;
		int		port_number;
		pid_t	cgi_pid;
		int		cgi_write;
		int		cgi_read;
		HTTPRequest			req;
		HTTPResponse		res;
		HTTPRequestParser	req_parser;
		MockResponseBuilder	res_builder;
		size_t				sending_offset;
		std::time_t			last_fired_time;
};

#endif
