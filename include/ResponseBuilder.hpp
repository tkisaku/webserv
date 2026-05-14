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
		void	build(const HttpRequest& req);
		void	build_error(int error_status_code);
		void	launch_cgi(Connection* conn);
		bool	write_cgi(Connection* conn);
		bool	read_cgi(Connection* conn);
		void	kill_cgi(Connection* conn);
		Step	step(void) const { return (step_); }
	private:
		LocationConf* location_;
		std::string file_path_;
		std::string interp_;
		Step				step_;

		std::string			cgi_rd_buf_;
		size_t				cgi_wt_offset_;
		HttpResponse&	res_;
};

#endif
