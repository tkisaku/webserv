
#ifndef HTTP_REQUEST_HPP
#define HTTP_REQUEST_HPP
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"

typedef std::map<std::string, std::string> StrMap;

struct HTTPRequest
{
	~HTTPRequest();

	std::string method;
	std::string path;
	std::string queryStr;
	std::string httpVersion;

	StrMap headers;	 // name is going to be stored as lower case
	std::vector<std::string> setCookieHeaders;

	std::string body; // TODO: this is for test compiling
	std::string absolute_body_path;	 // not fd because cpp98 cannot construct
									 // std::fstream with fd
};

#endif
