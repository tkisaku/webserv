#include "HttpRequest.hpp"

#include <cstring>

#include "HttpMethod.hpp"

// -- Orthodox Canonical Form --------------------------------------------------

HttpRequest::HttpRequest()
	: method(UNKNOWN),
	  path(""),
	  queryStr(""),
	  httpVersion(""),
	  body(""),
	  errorCode(0),
	  phase(PS_METHOD),
	  tmpToken(""),
	  tmpName("")
{
}

HttpRequest::~HttpRequest() {}

HttpRequest::HttpRequest(const HttpRequest &copy)
	: method(copy.method),
	  path(copy.path),
	  queryStr(copy.queryStr),
	  httpVersion(copy.httpVersion),
	  headers(copy.headers),
	  body(copy.body),
	  errorCode(copy.errorCode),
	  phase(copy.phase),
	  tmpToken(copy.tmpToken),
	  tmpName(copy.tmpName)
{
}

HttpRequest &HttpRequest::operator=(const HttpRequest &copy)
{
	if (this == &copy) return *this;
	method = copy.method;
	path = copy.path;
	queryStr = copy.queryStr;
	httpVersion = copy.httpVersion;
	headers = copy.headers;
	body = copy.body;
	errorCode = copy.errorCode;
	phase = copy.phase;
	tmpToken = copy.tmpToken;
	tmpName = copy.tmpName;
	return *this;
}

const std::string &getHeader(const HttpRequest &req, const std::string &name)
{
	static const std::string empty;

	std::map<std::string, std::string>::const_iterator it =
		req.headers.find(name);
	if (it == req.headers.end()) return empty;
	return it->second;
}

// -- Stream operator ----------------------------------------------------------

std::ostream &operator<<(std::ostream &os, const HttpRequest &req)
{
	os << get_method_str(req.method) << " " << req.path;
	if (!req.queryStr.empty()) os << "?" << req.queryStr;
	os << " " << req.httpVersion << "\r\n";

	const std::map<std::string, std::string> &hdrs = req.headers;
	for (std::map<std::string, std::string>::const_iterator it = hdrs.begin();
		 it != hdrs.end(); ++it)
		os << it->first << ": " << it->second << "\r\n";

	os << "\r\n";
	if (!req.body.empty()) os << req.body;

	return os;
}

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
