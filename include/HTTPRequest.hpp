
#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP
#include <string>
#include <vector>

#include "TempFile.hpp"
#include "strMap.hpp"

struct HTTPRequest
{
	std::string method;
	std::string path;
	std::string queryStr;
	std::string httpVersion;

	StrMap headers;	 // name is going to be stored as lower case
	std::vector<std::string> setCookieHeaders;

	TempFile body;
};

#endif
