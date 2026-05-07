#include <iostream>
#include <vector>

#include "HttpRequestParser.hpp"
static const char* METHODS[] = {"GET", "POST", "DELETE"};
static const int METHODS_COUNT = 3;

void HttpRequestParser::parse_METHOD()
{
	//TODO: this is shit
	size_t spacePos = tmpToken.find(' ');
	if (spacePos == std::string::npos) return;

	for (size_t i = 0; i < METHODS_COUNT; ++i)
	{
		if (consumeToken(METHODS[i]) == MACTCHED)
		{
			req.method = METHODS[i];
			phase = PS_REQUEST_TARGET;
			return;
		}
	}
	return setError(SC_BAD_REQUEST);
}
