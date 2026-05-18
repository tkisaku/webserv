
#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"

typedef std::map<std::string, std::string> StrMap;

class FileStream
{
	public:
	int fd() const { return fd_; }

	private:
	int fd_;
};

struct HTTPRequest
{
	// ~HTTPRequest();

	std::string method;
	std::string path;
	std::string queryStr;
	std::string httpVersion;

	StrMap headers;	 // name is going to be stored as lower case
	std::vector<std::string> setCookieHeaders;

	FileStream body;
};

#endif
