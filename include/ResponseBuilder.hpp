#ifndef RESPONSEBUILDER_HPP
#define RESPONSEBUILDER_HPP

#include <string>

#include "Config.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"
#include "ServerExcept.hpp"
#include "strMap.hpp"

struct Connection;

class CgiProcess
{
	public:
	CgiProcess(void): cgi_content_length_(0) {}
	void launch(Connection* conn, std::string const& interp,
				std::string const& file_path);
	bool read(Connection* conn);
	void kill(Connection* conn);
	void build(HTTPResponse* res);

	private:
	std::vector<std::string> env_str_;
	std::string cgi_rd_buf_;
	StrMap cgi_headers_;
	std::vector<std::string> cgi_cookie_headers_;
	size_t cgi_content_length_;
};

class ResponseBuilder
{
	public:
	enum Step
	{
		BI_REQUEST_CGI,
		BI_PROCESSING_CGI,
		BI_COMPLETE
	};
	ResponseBuilder(HTTPResponse& res) : res_(res) {}
	void build(HTTPRequest const& req , Config const& conf, int port);
	void build_error(const std::map<int, std::string>& error_pages, const ProtcolError& e);
	void launch_cgi(Connection* conn);
	bool read_cgi(Connection* conn);
	void kill_cgi(Connection* conn);
	void build_cgi(HTTPResponse* res);
	Step step(void) const { return (step_); }

	private:
	const LocationConf* location_;
	std::string file_path_; // TODO: rename this member because this could be dir path as well
	Step step_;

	void get_handler(HTTPRequest const& req);
	void post_handler(HTTPRequest const& req);
	void delete_handler(HTTPRequest const& req);
	void build_redirect(const LocationConf& location);
	CgiProcess cgi_;
	std::string interp_;
	HTTPResponse& res_;
};

#endif
