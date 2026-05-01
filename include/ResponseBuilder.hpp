#ifndef RESPONSEBUILDER_HPP
#define RESPONSEBUILDER_HPP

#include <string>

#include "Config.hpp"
#include "Connection.hpp"

class ResponseBuilder
{
	public:
	ResponseBuilder(/* args */);
	~ResponseBuilder();

	void build_response(HttpResponse& res, const HttpRequest& req);
	void launch_cgi(Connection* conn);

	private:
	std::string file_path_;
	std::string interp_;
	Location& _location;

	bool is_cgi_;
};

#endif
