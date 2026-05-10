#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"

HttpRequestParser::PhaseState HttpRequestParser::feed(const char* buf)
{
	try
	{
		HttpRequestParser::PhaseState prevPhase;

		tmpToken += buf;

		while (phase != HttpRequestParser::PS_COMPLETE && !tmpToken.empty())
		{
			prevPhase = phase;
			switch (phase)
			{
				case PS_METHOD_AND_SP:
					parse_METHOD_AND_SP();
					break;
				case PS_REQUEST_TARGET_AND_SP:
					parse_REQUEST_TARGET_AND_SP();
					break;
				case PS_HTTP_VERSION_AND_CRLF:
					parse_HTTP_VERSION_AND_CRLF();
					break;
				case PS_FIELD_LINE_START:  // phase that judge no field line or
										   // not
					parse_FIELD_LINE_START();
					break;
				case PS_FIELD_LINE_NAME_AND_COLON:
					parse_FIELD_LINE_NAME_AND_COLON();
					break;
				case PS_FIELD_LINE_VALUE_AND_CRLF:
					parse_FIELD_LINE_VALUE_CRLF();
					break;
				case PS_BODY_START:	 // phase that judge no body or not
					parse_BODY_START();
					break;
				case PS_BODY:  // count until Content-Length to determine body
							   // is fed
					parse_BODY();
					break;
				default:
					break;
			}
			if (phase == prevPhase) break;
		}
		return phase;
	}
	catch (const HttpRequestParser::Error& e)
	{
		throw;
	}
	catch (const std::exception& e)
	{
		throw Error(SC_INTERNAL_SERVER_ERROR);
	}
}
