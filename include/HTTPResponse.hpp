#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <string>
#include <vector>

#include "HTTPStatusCode.hpp"

struct HTTPResponse
{
	HTTPResponse(): status_code(SC_OK){}
	HTTPStatusCode status_code;
	std::vector<std::string> headers;
	std::string body;
	std::string to_str();
	std::string	get_next_buffer() // 関数名は仮。
	{
		static int count = 3;

		if (count == 0)
			return ("");
		size_t block_size = body.length() / count--;
		std::string	buf = body.substr(0, block_size);
		body = body.substr(block_size);
		return (buf);
	}
};

#endif
