#include "HttpRequestParser.hpp"

void HttpRequestParser::parse_HTTP_VERSION()
{
	static const std::string ver = "HTTP/1.0";

	consume_prefix_ows();
	switch (consumeToken(ver + CRLF))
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
			return setError(SC_BAD_REQUEST);
	}
}
