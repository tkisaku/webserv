#ifndef MOCKCONNECTION_HPP_
# define MOCKCONNECTION_HPP_

# include <string>
# include <stdexcept>
# include <sys/types.h>
# include <sys/wait.h>
# include <unistd.h>
# include <ctime>

# include "HttpRequest.hpp"
# include "HttpRequestParser.hpp"
# include "ServerExcept.hpp"

struct MockHttpRequest
{
	std::string	body;
	MockHttpRequest(void):body() {}
};

class MockRequestParser
{
	public:
		enum Step
		{
			_PS_IN_PROGESS_,
			PS_COMPLETE
		};
		MockRequestParser(MockHttpRequest& req): step_(_PS_IN_PROGESS_), req_(req) {}
		void	parse(const std::string& message);
		Step	step(void) const { return (step_); }
	private:
		Step				step_;
		MockHttpRequest&	req_;
};

struct MockHttpResponse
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
		MockResponseBuilder(MockHttpResponse& res): res_(res) {}
		void	build(const HttpRequest& req);
		void	build_error(const ProtcolError& e);
		void	launch_cgi(Connection* conn);
		bool	write_cgi(Connection* conn);
		bool	read_cgi(Connection* conn);
		void	kill_cgi(Connection* conn);
		Step	step(void) const { return (step_); }
	private:
		Step				step_;
		std::string			cgi_rd_buf_;
		size_t				cgi_wt_offset_;
		MockHttpResponse&	res_;
};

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
		State	state;
		int		sock_fd;
		pid_t	cgi_pid;
		int		cgi_write;
		int		cgi_read;
		HttpRequest			req;
		MockHttpResponse	res;
		HttpRequestParser	req_parser;
		MockResponseBuilder	res_builder;
		size_t				sending_offset;
		std::time_t			last_fired_time;
};

#endif
