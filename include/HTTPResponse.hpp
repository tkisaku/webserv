#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <string>
#include <vector>
#include <fstream>

#include "HTTPStatusCode.hpp"
#include "HTTPError.hpp"
#include "Logger.hpp"
#include "TempFile.hpp"

struct HTTPResponse
{
	HTTPResponse(): status_code(SC_OK){}
	HTTPStatusCode status_code;
	std::vector<std::string> headers;
	TempFile body;
	std::string to_str();
	std::string	get_next_buffer(void)
	{
		static std::ifstream		ifs(body.file_path().c_str());
		static const std::size_t	BUF_SIZE = 100;
		char						buf[BUF_SIZE];
		if (!ifs.is_open())
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		ifs.read(buf, BUF_SIZE);
		if (ifs.bad())
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		return (std::string(buf, ifs.gcount()));
	}
};

#endif
