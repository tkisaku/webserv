#include "HTTPRequestParser.hpp"
#include "HTTPError.hpp"

static const char* VERSIONS[] = {"HTTP/1.0", "HTTP/1.1"};
static const int VERSIONS_COUNT = 2;

void HTTPRequestParser::parse_HTTP_VERSION_AND_CRLF()
{
	if (phase != PS_HTTP_VERSION_AND_CRLF)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);

	int invalid_count = 0;

	for (size_t i = 0; i < VERSIONS_COUNT; ++i)
	{
		switch (consumeToken(std::string(VERSIONS[i]) + CRLF))
		{
			case MACTCHED:
				req.httpVersion = VERSIONS[0];
				phase = PS_FIELD_LINE_START;
				return;
			case NEED_MORE:
				break;
			case INVALID:
				invalid_count++;
				break;
		}
	}
	if (invalid_count == VERSIONS_COUNT) throw HTTPError(SC_BAD_REQUEST);
}
