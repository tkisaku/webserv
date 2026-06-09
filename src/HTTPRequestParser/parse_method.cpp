#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
static const char* METHODS[] = {"GET", "POST", "DELETE"};
static const int METHODS_COUNT = 3;

void HTTPRequestParser::parse_method_and_space_()
{
	if (phase_ != PS_METHOD_AND_SP) throw HTTPError(SC_INTERNAL_SERVER_ERROR);

	int invalid_count = 0;
	for (size_t i = 0; i < METHODS_COUNT; ++i)
	{
		switch (consume_token_(std::string(METHODS[i]) + ' '))
		{
			case MACTCHED:
				req_.method = METHODS[i];
				phase_ = PS_REQUEST_TARGET_AND_SP;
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
