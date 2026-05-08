#include <iostream>

#include "HttpRequestParser.hpp"
#include "utils.hpp"

void HttpRequestParser::parse_BODY_START()
{
	if (contentLength == 0)
	{
		phase = PS_COMPLETE;
		return;
	}
	phase = PS_BODY;
}

void HttpRequestParser::parse_BODY()
{
	if (tmpToken.size() < contentLength) return;
	req.body = tmpToken.substr(0, contentLength);
	tmpToken.erase(0, contentLength);
	phase = PS_COMPLETE;
	req.statusCode = SC_OK;
}
