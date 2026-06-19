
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
	std::string query_str;
	std::string http_version;

	StrMap                   headers;  // name is going to be stored as lower case
	std::vector<std::string> set_cookie_headers;

	TempFile body;
};

#endif
