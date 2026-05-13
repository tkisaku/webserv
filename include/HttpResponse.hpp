#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <string>
#include <vector>

#include "HttpStatusCode.hpp"

struct HttpResponse
{
	HttpStatusCode status_code;
	std::vector<std::string> headers;
	std::string body;
	std::string to_str();
};

#endif
