#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#include <iostream>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "ServerExcept.hpp"
#include "utils.hpp"

void HTTPRequestParser::parse_BODY_START()
{
	if (phase != PS_BODY_START) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	if (contentLength == 0 || req.method != "POST")
	{
		phase = PS_COMPLETE;
		return;
	}
	if (contentLength > CLIENT_MAX_BODY_SIZE)
		throw HTTPError(SC_CONTENT_TOO_LARGE);
	phase = PS_BODY;
}

namespace
{
// REFACT: refact: /tmp/webserv is better, but now simpler is better
// INFO: next code is not thread safe, mktmp is better but forbitten
static const std::string CLIENT_BODY_TEMP_PATH = "/tmp";
std::string create_tmp_path()
{
	char path[64];
	int fd = -1;
	static size_t counter = 0;

	while (true)
	{
		std::sprintf(path, (CLIENT_BODY_TEMP_PATH + "/webserv_%d").c_str(),
					 counter++);
		fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
		if (fd >= 0) break;
		if (errno != EEXIST)
		{
			Logger::error() << strerror(errno);
			throw HTTPError(SC_INTERNAL_SERVER_ERROR);
		}
	}
	close(fd);
	return std::string(path);
}
}  // namespace

void HTTPRequestParser::parse_BODY()
{
	if (phase != PS_BODY) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	if (req.absolute_body_path.empty())
		req.absolute_body_path = create_tmp_path();
	if (!ofs.is_open())
		ofs.open(req.absolute_body_path.c_str(), std::ios::binary);

	size_t remaining_body_size = contentLength - written_body_size;
	size_t write_size = std::min(tmpToken.size(), remaining_body_size);
	if (remaining_body_size + write_size > CLIENT_MAX_BODY_SIZE)
	{
		ofs.close();
		throw HTTPError(SC_CONTENT_TOO_LARGE);
	}
	ofs.write(tmpToken.c_str(), write_size);
	if (ofs.fail())
	{
		ofs.close();
		Logger::error() << "write failed: " << strerror(errno);
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	written_body_size += write_size;
	tmpToken.erase(0, write_size);

	if (written_body_size < contentLength) return;
	ofs.close();
	phase = PS_COMPLETE;
}
