#include "HttpRequestParser.hpp"

HttpRequestParser::PhaseState HttpRequestParser::feed(const char *buf)
{
	HttpRequestParser::PhaseState prevPhase;

	tmpToken += buf;

	while (phase != HttpRequestParser::PS_COMPLETE &&
		   phase != HttpRequestParser::PS_ERROR && !tmpToken.empty())
	{
		prevPhase = phase;
		switch (phase)
		{
			case PS_METHOD:
				parse_METHOD();
				break;
			case PS_REQUEST_TARGET:
				parse_REQUEST_TARGET();
				break;
			case PS_HTTP_VERSION:
				parse_HTTP_VERSION();
				break;
			case PS_FIELD_LINE_START:  // phase that judge no field line or not
				parse_FIELD_LINE_START();
				break;
			case PS_FIELD_LINE_NAME:
				parse_FIELD_LINE_NAME();
				break;
			case PS_FIELD_LINE_VALUE:
				parse_FIELD_LINE_VALUE();
				break;
				// case PS_FIELD_LINE_EXTRA_CRLF: // TODO:
				// 	parse_FIELD_LINE_EXTRA_CRLF();
				break;
			case PS_BODY_START:	 // phase that judge no body or not
				parse_BODY_START();
				break;
			case PS_BODY:  // count until Content-Length to determine body is
						   // fed
				parse_BODY();
				break;
			default:
				break;
		}
		if (phase == prevPhase) break;
	}
	return phase;
}
