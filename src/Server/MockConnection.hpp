#ifndef MOCKCONNECTION_HPP_
# define MOCKCONNECTION_HPP_

# include <string>
# include <stdexcept>
# include <sys/types.h>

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
		void	parse(const std::string& message)
		{
			req_.body += message;
			if (req_.body.length() >= 10)
				step_ = PS_COMPLETE;
		}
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
		void	build(const MockHttpRequest& req)
		{
			res_.body = req.body;
			step_ = BI_COMPLETE;
		}
		Step	step(void) const { return (step_); }
	private:
		Step				step_;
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
		Connection(int fd): state(RECIEVING_REQUEST), sock_fd(fd), req_parser_(req), res_builder_(res) {}
		State	state;
		int		sock_fd;
		pid_t	pid;
		int		cgi_write;
		int		cgi_read;
		MockHttpRequest		req;
		MockHttpResponse	res;
		MockRequestParser	req_parser_;
		MockResponseBuilder	res_builder_;
		size_t				sending_offset;
};

#endif
