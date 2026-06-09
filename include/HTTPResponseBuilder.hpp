#ifndef RESPONSEBUILDER_HPP
#define RESPONSEBUILDER_HPP

#include <string>

#include "Config.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"
#include "ServerExcept.hpp"
#include "strMap.hpp"

const size_t CGI_RD_MAX_SIZE = 100 * 1024 * 1024;	// 100MB

struct Connection;

class CgiProcess
{
	public:
	CgiProcess(void): cgi_rd_size_(0) {}
	void launch(Connection* conn, std::string const& interp,
				std::string const& file_path);
	bool read(Connection* conn);
	void kill(Connection* conn);
	void build(HTTPResponse* res);

	private:
	std::vector<std::string> env_str_;
	TempFile cgi_rd_buf_;
	size_t cgi_rd_size_;
	StrMap cgi_headers_;
	std::vector<std::string> cgi_cookie_headers_;
};

class HTTPResponseBuilder
{
	public:
	enum Step
	{
		BI_REQUEST_CGI,
		BI_PROCESSING_CGI,
		BI_COMPLETE
	};
	HTTPResponseBuilder(HTTPResponse& res, const Config& conf) : cgi_(NULL),  res_(res), config_(conf) {}
	~HTTPResponseBuilder();
	void build(HTTPRequest const& req, int port);
	void build_error(const std::map<int, std::string>& error_pages, const ProtcolError& e);
	void launch_cgi(Connection* conn);
	bool read_cgi(Connection* conn);
	void kill_cgi(Connection* conn);
	void build_cgi(HTTPResponse* res);
	Step step(void) const { return (step_); }

	private:
	const LocationConf* location_;
	Step step_;

	void get_handler(HTTPRequest const& req);
	void post_handler(HTTPRequest const& req);
	void delete_handler(HTTPRequest const& req);

	bool detect_cgi_(std::string const& file_path);
	CgiProcess* cgi_;
	std::string cgi_path_;
	std::string interp_;
	HTTPResponse& res_;
	private:
		const Config& config_;
};

#endif
