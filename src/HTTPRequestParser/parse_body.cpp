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

void HTTPRequestParser::parse_BODY()
{
	if (phase != PS_BODY) throw HTTPError(SC_INTERNAL_SERVER_ERROR);

	size_t remaining_body_size = contentLength - written_body_size;
	size_t write_size = std::min(tmpToken.size(), remaining_body_size);
	if (remaining_body_size + write_size > CLIENT_MAX_BODY_SIZE)
		throw HTTPError(SC_CONTENT_TOO_LARGE);
	try
	{
		req.body.append(tmpToken.c_str(), write_size);
	}
	catch (...)
	{
		Logger::error() << "HTTPRequestParser::feed: couldn't append into tmp file for body";
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
	written_body_size += write_size;
	tmpToken.erase(0, write_size);
	if (written_body_size < contentLength) return;
	phase = PS_COMPLETE;
}
