#ifndef MOCKCONNECTION_HPP_
# define MOCKCONNECTION_HPP_

# include <string>
# include <stdexcept>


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
		Step	parse(const std::string& message);
	private:
		Step				step_;
		MockHttpRequest&	req_;
};

struct MockHttpResponse
{
	const std::string&	to_str(void) const { return ("MockHttpResponse"); }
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
		Step	build();
};

struct Connection
{
	Connection(int fd): state(RECIEVE_REQUEST), sock_fd(fd), req_parser(req) {}
	enum State
	{
		RECIEVE_REQUEST,
		BUILD_RESPONSE,
		IO_CGI,
		SENDING_RESPONSE,
	}		state;
	int		sock_fd;
	size_t	sending_offset;
	pid_t	pid;
	int		cgi_write;
	int		cgi_read;
	MockHttpRequest		req;
	MockRequestParser	req_parser;
	State	parse_request(const std::string& message)
	{
		switch (req_parser.parse(message))
		{
			case (MockRequestParser::_PS_IN_PROGESS_):
				state = RECIEVE_REQUEST;
				break ;
			case (MockRequestParser::PS_COMPLETE):
				state = BUILD_RESPONSE;
				break ;
			default :
				throw (std::logic_error("undefined state"));
		}
	}
	MockHttpResponse	res;
	MockResponseBuilder	res_builder;
	State	build_response(const std::string& message)
	{
		switch (res_builder.build())
		{
			case (MockResponseBuilder::BI_COMPLETE):
				state = SENDING_RESPONSE;
				break ;
			default :
				throw (std::logic_error("undefined state"));
		}
	}
};


#endif
