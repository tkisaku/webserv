#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "TempFile.hpp"

struct HTTPResponse
{
	HTTPResponse(): status_code(SC_OK){}
	HTTPStatusCode status_code;
	std::vector<std::string> headers;
	TempFile body;
	std::string to_str();
	std::string	get_next_buffer() // 関数は仮。
	{
		// static int count = 3;

		// Logger::debug() << "body:" << body;
		// if (count == 0)
		// {
		// 	count = 3;
		// 	return ("");
		// }
		// size_t block_size = body.length() / count--;
		// std::string	buf = body.substr(0, block_size);
		// std::string next_body = body.substr(block_size);
		// body = next_body;
		// return (buf);
		return "";
	}
};

#endif
