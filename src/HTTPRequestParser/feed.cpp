#include <pthread.h>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"

HTTPRequestParser::PhaseState HTTPRequestParser::feed(const std::string& data)
{
	try
	{
		if (data.empty() && phase != PS_COMPLETE)
			throw HTTPError(SC_BAD_REQUEST);
		tmpToken += data;

		HTTPRequestParser::PhaseState prevPhase;
		while (phase != HTTPRequestParser::PS_COMPLETE)
		{
			// && !tmpToken.empty() ??????????
			//Logger::debug() << "Parser:Phase before procsss:" << PhaseStateString[phase];
			//Logger::debug() << "Parser:tmpToken before procsss:" << tmpToken;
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
			//Logger::debug() << "Parser:Phase after procsss:" << PhaseStateString[phase];
			//Logger::debug() << "Parser:tmpToken after procsss:" << tmpToken;
		}
		return phase;
	}
	catch (const HTTPError& e)
	{
		throw;
	}
	catch (const std::exception& e)
	{
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}
}
