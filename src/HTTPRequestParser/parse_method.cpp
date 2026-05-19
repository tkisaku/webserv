#include <iostream>
#include <vector>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
static const char* METHODS[] = {"GET", "POST", "DELETE"};
static const int METHODS_COUNT = 3;

void HTTPRequestParser::parse_METHOD_AND_SP()
{
	if (phase != PS_METHOD_AND_SP) throw HTTPError(SC_INTERNAL_SERVER_ERROR);

	int invalid_count = 0;
	for (size_t i = 0; i < METHODS_COUNT; ++i)
	{
		switch (consumeToken(std::string(METHODS[i]) + ' '))
		{
			case MACTCHED:
				req.method = METHODS[i];
				phase = PS_REQUEST_TARGET_AND_SP;
				return;
			case NEED_MORE:
				break;
			case INVALID:
				invalid_count++;
				break;
		}
	}
	if (invalid_count == METHODS_COUNT) throw HTTPError(SC_BAD_REQUEST);
}
