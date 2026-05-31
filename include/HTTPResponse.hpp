#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <fstream>
#include <string>
#include <vector>

#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "TempFile.hpp"

struct HTTPResponse
{
	HTTPResponse() : status_code(SC_OK) {}
	HTTPStatusCode status_code;
	std::vector<std::string> headers;
	TempFile body;
	std::string to_str();
	std::string get_next_buffer(void);
};

#endif
