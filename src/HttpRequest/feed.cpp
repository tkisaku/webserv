#include <cstring>
#include <iostream>

#include "HttpMethod.hpp"
#include "HttpRequest.hpp"

// -- Parser -------------------------------------------------------------------
namespace
{
bool starts_with(const std::string &str, const std::string &prefix)
{
	return str.size() >= prefix.size() &&
		   str.compare(0, prefix.size(), prefix) == 0;
}

bool consumeToken(std::string &buf, const std::string &token)
{
	if (!starts_with(buf, token)) return false;
	buf.erase(0, token.size());
	return true;
}

void parse_METHOD(HttpRequest &req)
{
	for (size_t i = 0; i < method_table_size; ++i)
	{
		if (consumeToken(req.tmpToken, method_table[i].name))
		{
			req.method = method_table[i].value;
			req.phase = HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET;
			return;
		}
	}
	if (req.tmpToken.size() == get_max_method_length())
	{
		req.phase = HttpRequest::PS_ERROR;
		return;
	}
}

void parse_SPACEPS_BEFORE_REQ_TARGET(HttpRequest &req)
{
	if (consumeToken(req.tmpToken, " "))
	{
		req.phase = HttpRequest::PS_REQUEST_TARGET;
		return;
	};
}
void parse_REQUEST_TARGET(HttpRequest &req) {

}

}  // namespace

namespace
{
typedef void (*ParseFn)(HttpRequest &);

}  // namespace

HttpRequest::PhaseState feed(HttpRequest &req, const char *buf)
{
	req.tmpToken += buf;
	static const ParseFn kPhaseHandlers[] = {
		parse_METHOD,					  // PS_METHOD = 0
		parse_SPACEPS_BEFORE_REQ_TARGET,  // PS_SPACE_BEFORE_REQ_TARGET = 1
										  // parse_REQUEST_TARGET, //
										  // PS_REQUEST_TARGET = 2
										  // parseHttpVersion,    //
										  // PS_HTTP_VERSION = 3 parseCRLF, //
										  // PS_REQUEST_LINE_CRLF = 4
										  // parseFieldStart,     //
										  // PS_FIELD_LINE_START = 5
										  // parseFieldName,      //
										  // PS_FIELD_LINE_NAME = 6
										  // parseFieldColon,     //
										  // PS_FIELD_LINE_COLON = 7
										  // parseFieldValue,     //
										  // PS_FIELD_LINE_VALUE = 8 parseCRLF,
										  // // PS_FIELD_LINE_CRLF = 9
										  // parseCRLF,           //
										  // PS_FIELD_LINE_EXTRA_CRLF = 10
										  // parseBodyStart,      //
										  // PS_BODY_START = 11 parseBody, //
										  // PS_BODY = 12
	};
	const size_t kPhaseHandlerCount =
		sizeof(kPhaseHandlers) / sizeof(kPhaseHandlers[0]);

	while (req.phase != HttpRequest::PS_COMPLETE &&
		   req.phase != HttpRequest::PS_ERROR && !req.tmpToken.empty())
	{
		// TODO: delete below later
		if (req.phase >= kPhaseHandlerCount) break;
		HttpRequest::PhaseState prev = req.phase;
		kPhaseHandlers[req.phase](req);
		if (req.phase == prev) break;
	}
	return req.phase;
}
