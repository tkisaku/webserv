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
		void	parse(const std::string& message);
		Step	step(void) const { return (step_); }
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
		MockResponseBuilder(MockHttpResponse& res): res_(res) {}
		void	build(const MockHttpRequest& req);
		Step	step(void) const { return (step_); }
	private:
		Step				step_;
		MockHttpResponse&	res_;
};

class Connection
{
	public:
		enum State
		{
			RECIEVING_REQUEST,
			BUILDING_RESPONSE,
			IO_CGI,
			SENDING_RESPONSE,
		};
		Connection(int fd): state_(RECIEVING_REQUEST), sock_fd_(fd), req_parser_(req_), res_builder_(res_) {}
		void	parse_request(const std::string& message)
		{
			req_parser_.parse(message);
		}
		void	build_response(const MockHttpRequest& req)
		{
			res_builder_.build(req);
		}
		int		sock_fd(void) const { return (sock_fd_); }
		State	state(void) const { return (state_); }
		const MockHttpRequest&	req(void) const { return (req_); }
		size_t					sending_offset(void) const { return (sending_offset_); }
		void					update_sending_offset(size_t offset) { sending_offset_ += offset; }
		bool					is_parse_coomplete(void) const { return (req_parser_.step() == MockRequestParser::PS_COMPLETE); }
		bool					is_cgi(void) const { return (res_builder_.step() == MockResponseBuilder::BI_REQUEST_CGI); }
		void					process_state(void)
		{
			if (state_ == )
		}
	private:
		State	state_;
		int		sock_fd_;
		size_t	sending_offset_;
		pid_t	pid_;
		int		cgi_write_;
		int		cgi_read_;
		MockHttpRequest		req_;
		MockRequestParser	req_parser_;
		MockHttpResponse	res_;
		MockResponseBuilder	res_builder_;
};


#endif
