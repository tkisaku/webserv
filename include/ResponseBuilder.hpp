#ifndef RESPONSEBUILDER_HPP
#define RESPONSEBUILDER_HPP

#include <exception>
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

	class CgiLaunchException : public std::exception
	{
		public:
		const char* what() const throw();
	};

	private:
	std::string file_path_;
	std::string interp_;
	Location& _location;

	bool is_cgi_;
};

#endif
