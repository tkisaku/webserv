#include "HttpRequest.hpp"

#include <cstring>

#include "HttpMethod.hpp"

// -- Parser -------------------------------------------------------------------
namespace
{
bool starts_with(const std::string &str, const std::string &prefix)
{
	return str.size() >= prefix.size() &&
		   str.compare(0, prefix.size(), prefix) == 0;
}

HttpRequest::PhaseState parseMethod(Method &method, std::string &token)
{
	for (size_t i = 0; i < method_table_size; ++i)
	{
		if (starts_with(token, method_table[i].name))
		{
			method = method_table[i].value;
			token.erase(0, std::strlen(method_table[i].name));
			return HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET;
		}
	}
	if (token.size() == get_max_method_length()) return HttpRequest::PS_ERROR;
	return HttpRequest::PS_METHOD;
}
}  // namespace

HttpRequest::PhaseState feed(HttpRequest &req, const char *buf)
{
	req.tmpToken += buf;
	switch (req.phase)
	{
		case HttpRequest::PS_METHOD:
		{
			req.phase = parseMethod(req.method, req.tmpToken);
			if (req.phase == HttpRequest::PS_METHOD) break;
		}
		case HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET:
			break;
		case HttpRequest::PS_REQUEST_TARGET:
			break;
		case HttpRequest::PS_HTTP_VERSION:
			break;
		case HttpRequest::PS_REQUEST_LINE_CRLF:
			break;
		case HttpRequest::PS_FIELD_LINE_START:
			break;
		case HttpRequest::PS_FIELD_LINE_NAME:
			break;
		case HttpRequest::PS_FIELD_LINE_COLON:
			break;
		case HttpRequest::PS_FIELD_LINE_VALUE:
			break;
		case HttpRequest::PS_FIELD_LINE_CRLF:
			break;
		case HttpRequest::PS_FIELD_LINE_EXTRA_CRLF:
			break;
		case HttpRequest::PS_BODY_START:
			break;
		case HttpRequest::PS_BODY:
			break;
		case HttpRequest::PS_COMPLETE:
			break;
		case HttpRequest::PS_ERROR:
			break;
	};

	return req.phase;
}
