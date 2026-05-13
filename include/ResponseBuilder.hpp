#ifndef RESPONSEBUILDER_HPP
#define RESPONSEBUILDER_HPP

#include <exception>
#include <string>

// #include "Config.hpp"
#include "HttpResponse.hpp"
#include "HttpRequest.hpp"
struct Connection;

class ResponseBuilder
{
	public:
	ResponseBuilder(void);
	~ResponseBuilder();

	void build_response(HttpResponse& res, const HttpRequest& req);
	void launch_cgi(Connection* conn);
	bool write_cgi(Connection* conn);
	bool read_cgi(Connection* conn);
	void close_cgi(Connection* conn);

	class CgiLaunchException : public std::exception
	{
		public:
		const char* what() const throw();
	};

	class CgiWriteException : public std::exception
	{
		public:
		const char* what() const throw();
	};

	class CgiReadException : public std::exception
	{
		public:
		const char* what() const throw();
	};

	private:
	std::string file_path_;
	std::string interp_;
	// Location* location_;
	
	bool is_cgi_;
	std::string cgi_body_;
	size_t cgi_writeOffset_;
};

#endif
