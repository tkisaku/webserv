#include "HttpRequestParser.hpp"
#include "utils.hpp"

#include <iostream>

void HttpRequestParser::parse_BODY_START()
{
	
	if (contentLength == 0)
	{
		phase = PS_COMPLETE;
		return;
	}
	if (contentLength > 0)
	{
		phase = PS_BODY;
		return;
	}
	// TODO: this is unhappy path
	phase = PS_ERROR;
}
void HttpRequestParser::parse_BODY()
{
	if (tmpToken.size() < contentLength)  // NEED_MORE
		return;
	req.body = tmpToken.substr(0, contentLength);
	tmpToken.erase(0, contentLength);
	phase = PS_COMPLETE;
	req.statusCode = SC_OK;
}
