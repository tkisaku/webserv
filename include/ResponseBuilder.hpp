#ifndef RESPONSEBUILDER_HPP
#define RESPONSEBUILDER_HPP

#include <string>

#include "Config.hpp"
#include "HttpResponse.hpp"
#include "HttpRequest.hpp"

struct Connection;

class ResponseBuilder
{
	public:
		enum Step
		{
			BI_REQUEST_CGI,
			BI_PROCESSING_CGI,
			BI_COMPLETE
		};
		ResponseBuilder(HttpResponse& res): res_(res) {}
		void	build(const HttpRequest& req, Config const& conf, int port);
		void	build_error(int error_status_code);
		void	launch_cgi(Connection* conn);
		bool	write_cgi(Connection* conn);
		bool	read_cgi(Connection* conn);
		void	kill_cgi(Connection* conn);
		Step	step(void) const { return (step_); }
	private:
		LocationConf* location_;
		std::string file_path_;

		Step				step_;

		CgiProcess cgi_;
		std::string interp_;
		HttpResponse&	res_;
};

class CgiProcess
{
	public:
		CgiProcess(void){}
		void	launch(Connection* conn, std::string const& interp, std::string const& file_path);
		bool	write(Connection* conn);
		bool	read(Connection* conn);
		void	kill(Connection* conn);
	private:
		std::string			cgi_rd_buf_;
		size_t				cgi_wt_offset_;
};

#endif
