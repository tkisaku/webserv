#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP
#include <map>
#include <ostream>
#include <string>

struct HttpRequest
{
	std::string method;
	std::string path;
	std::string queryStr;
	// TODO:mighe be deleted for YAGNI!!!
	std::string httpVersion;  // Only HTTP/1.0 is allowed here

	std::map<std::string, std::string>
		headers;  // name is going to be stored as lower case

	std::string body;
};

#endif
