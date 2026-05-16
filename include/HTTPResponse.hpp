#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"

struct HTTPResponse
{
	HTTPStatusCode status_code;
	std::vector<std::string> headers;
	std::string body;
	std::string to_str();
};

#endif
