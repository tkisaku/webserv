#include "HttpRequestParser.hpp"
#include "utils.hpp"

void HttpRequestParser::parse_BODY_START()
{
	switch (consumeToken(CRLF))
	{
		case MACTCHED:
			phase = PS_COMPLETE;
			return;
		case NEED_MORE:
			return;
		case INVALID:
			phase = PS_BODY;
			return;
	}
}
void HttpRequestParser::parse_BODY()
{
	if (req.headers[toLower("content-length")].empty())
	{
		phase = PS_COMPLETE;
		return;
	}
	if (tmpToken.size() < contentLength)  // NEED_MORE
		return;
	req.body = tmpToken.substr(0, contentLength);
	tmpToken.erase(0, contentLength);
	phase = PS_COMPLETE;
	errorCode = 200;
}
