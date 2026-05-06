#include "HttpRequestParser.hpp"
#include "utils.hpp"

void HttpRequestParser::parse_BODY_START()
{
	if (req.headers[toLower("content-length")].empty())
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
	errorCode = 200;
}
