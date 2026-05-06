#include "HttpRequestParser.hpp"

void HttpRequestParser::parse_HTTP_VERSION()
{
	static const std::string ver = "HTTP/1.0";

	consume_prefix_ows();
	switch (consumeToken("HTTP/1.0\r\n"))
	{
		case MACTCHED:
		{
			req.httpVersion = ver;
			phase = PS_FIELD_LINE_START;
			break;
		};
		case NEED_MORE:
			break;
		case INVALID:
			return setError(BAD_REQUEST);
	}
}
