// TODO: if chunked is set, return erro because it's not supporeted
// TODO: if HTTP/1.1 is requested, procces it and response it as HTTP/1.0

#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HttpStatusCode.hpp"

typedef std::map<std::string, std::string> StrMap;
struct HttpRequest
{
	std::string method;
	std::string path;
	std::string queryStr;
	std::string httpVersion;

	StrMap headers;	 // name is going to be stored as lower case
	std::vector<std::string> setCookieHeaders;

	std::string body;

	HttpStatusCode statusCode;
};

#endif
