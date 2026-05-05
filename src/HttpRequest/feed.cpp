#include <errno.h>

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <string>

#include "HttpMethod.hpp"
#include "HttpRequest.hpp"

// TODO: merge this later
// TODO: refer to 1 source
enum StatusCode
{
	OK = 200,
	BAD_REQUEST = 400,
	NOT_FOUND = 404,
	REQUEST_ENTITY_TOO_LARGE = 413
	// and so on... ...
};

// TODO: validation is shit!!

namespace
{
std::string crlf = "\r\n";
bool starts_with(const std::string &str, const std::string &prefix)
{
	return str.size() >= prefix.size() &&
		   str.compare(0, prefix.size(), prefix) == 0;
}

enum ConsumeResult
{
	MACTCHED,
	NEED_MORE,
	INVALID
};

ConsumeResult consumeToken(std::string &buf, const std::string &token)
{
	if (buf.size() < token.size()) return NEED_MORE;
	if (!starts_with(buf, token)) return INVALID;
	buf.erase(0, token.size());
	return MACTCHED;
}

void setError(HttpRequest &req, StatusCode code)
{
	req.phase = HttpRequest::PS_ERROR;
	req.errorCode = code;
}

// TODO: there should be better logic
void parse_METHOD(HttpRequest &req)
{
	size_t spacePos = req.tmpToken.find(' ');
	if (spacePos == std::string::npos) return;

	for (size_t i = 0; i < method_table_size; ++i)
	{
		if (consumeToken(req.tmpToken, method_table[i].name) == MACTCHED)
		{
			req.tmpToken.erase(0,
							   1);	// TODO: this is for a space, refactor this
			req.method = method_table[i].value;
			req.phase = HttpRequest::PS_REQUEST_TARGET;
			return;
		}
	}
	return setError(req, BAD_REQUEST);
}

bool isPctEncoded(const std::string &s, size_t i)
{
	return s[i] == '%' && i + 2 < s.size() &&
		   std::isxdigit((unsigned char)s[i + 1]) &&
		   std::isxdigit((unsigned char)s[i + 2]);
}

bool isUnreserved(unsigned char c)
{
	// return std::isalnum(c) || c=='-' || c=='.' || c=='_' || c=='~';
	return std::isalnum(c) || (std::strchr("-._~", c) != NULL);
}

bool isSubDelims(unsigned char c)
{
	return std::strchr("!$&'()*+,;=", c) != NULL;
}

bool isPchar(const std::string &s, size_t i, size_t &advance)
{
	if (isPctEncoded(s, i))
	{
		advance = 3;
		return true;
	}

	unsigned char c = s[i];
	if (isUnreserved(c) || isSubDelims(c) || c == ':' || c == '@')
	{
		advance = 1;
		return true;
	}
	return false;
}

bool validateAbsolutePath(const std::string &path)
{
	if (path.empty() || path[0] != '/') return false;
	size_t i = 0;
	while (i < path.size())
	{
		if (path[i] == '/')
		{
			i++;
			continue;
		}
		size_t advance;
		if (isPchar(path, i, advance))	// TODO: feel like this is shit
		{
			i += advance;
			continue;
		};
		return false;
	}
	return true;
}

bool validateQueryStr(const std::string &queryStr)
{
	size_t i = 0;
	while (i < queryStr.size())
	{
		if (queryStr[i] == '/' || queryStr[i] == '?')
		{
			i++;
			continue;
		}
		size_t advance;
		if (isPchar(queryStr, i, advance))	// TODO: feel like this is shit
		{
			i += advance;
			continue;
		};
		return false;
	}
	return true;
}

// TODO: implement later
// INFO: only implement origin-form, no absolute-form
void parse_REQUEST_TARGET(HttpRequest &req)
{
	const size_t CLIENT_MAX_URI_SIZE =
		8192;  // TODO: add client_max_uri_size for ideal config
	if (req.tmpToken.size() > CLIENT_MAX_URI_SIZE)
		return setError(req, REQUEST_ENTITY_TOO_LARGE);
	std::string::size_type spPos = req.tmpToken.find(' ');
	if (spPos == std::string::npos) return;

	std::string reqTarget = req.tmpToken.substr(0, spPos);
	req.tmpToken.erase(0, spPos + 1);  // TODO

	std::string path, queryStr;
	std::string::size_type questionPos = reqTarget.find('?');
	if (questionPos == std::string::npos)
		path = reqTarget;
	else
	{
		path = reqTarget.substr(0, questionPos);
		queryStr = reqTarget.substr(questionPos + 1);
	}
	if (!validateAbsolutePath(path) || !validateQueryStr(queryStr))
		return setError(req, BAD_REQUEST);

	req.path = path;
	req.queryStr = queryStr;
	req.phase = HttpRequest::PS_HTTP_VERSION;
}

void parse_HTTP_VERSION(HttpRequest &req)
{
	std::string ver = "HTTP/1.0";

	switch (consumeToken(req.tmpToken, "HTTP/1.0\r\n"))
	{
		case MACTCHED:
		{
			req.httpVersion = ver;
			req.phase = HttpRequest::PS_FIELD_LINE_START;
			break;
		};
		case NEED_MORE:
			break;
		case INVALID:
			return setError(req, BAD_REQUEST);
	}
}

void parse_FIELD_LINE_START(HttpRequest &req)
{
	switch (consumeToken(req.tmpToken, crlf))
	{
		case MACTCHED:
			req.phase = HttpRequest::PS_BODY_START;
			return;
		case NEED_MORE:
			return;
		case INVALID:
			req.phase = HttpRequest::PS_FIELD_LINE_NAME;
			return;
	}
}

std::string toLower(const std::string &input)
{
	std::string result = input;

	std::transform(result.begin(), result.end(), result.begin(), ::tolower);

	return result;
}
void parse_PS_FIELD_LINE_NAME(HttpRequest &req)
{
	std::string::size_type colonPos = req.tmpToken.find(':');
	if (colonPos == std::string::npos) return;	// NEED_MORE
	std::string name = req.tmpToken.substr(0, colonPos);
	req.tmpToken.erase(0, colonPos + 1);
	req.tmpName = toLower(name);
	req.phase = HttpRequest::PS_FIELD_LINE_VALUE;
}

bool parseContentLength(const std::string &value, size_t &out)
{
	if (value.empty()) return false;
	if (value.size() > 1 && value[0] == '0') return false;

	char *end;
	unsigned long n = std::strtoul(value.c_str(), &end, 10);

	if (*end != '\0') return false;
	if (errno == ERANGE) return false;

	out = static_cast<size_t>(n);
	return true;
}

void storeField(HttpRequest &req, const std::string &name,
				const std::string &value)
{
	if (name == "content-length")
	{
		if (req.headers.count(name)) return setError(req, BAD_REQUEST);
		if (!parseContentLength(value, req.contentLength))
			return setError(req, BAD_REQUEST);
	}
	req.headers[name] += value;
}

void parse_PS_FIELD_LINE_VALUE(HttpRequest &req)
{
	if (req.tmpToken[0] != ' ') return setError(req, BAD_REQUEST);
	std::string::size_type crlfPos = req.tmpToken.find(crlf);
	if (crlfPos == std::string::npos) return;  // NEED_MORE
	std::string value = req.tmpToken.substr(
		1, crlfPos - 1);  // TODO: there should be simpler code
	storeField(req, req.tmpName, value);

	req.tmpName = "";
	req.tmpToken.erase(0, crlfPos + crlf.size());

	req.phase = HttpRequest::PS_FIELD_LINE_START;
}

void parse_BODY_START(HttpRequest &req)
{
	switch (consumeToken(req.tmpToken, crlf))
	{
		case MACTCHED:
			req.phase = HttpRequest::PS_COMPLETE;
			return;
		case NEED_MORE:
			return;
		case INVALID:
			req.phase = HttpRequest::PS_BODY;
			return;
	}
}
void parse_BODY(HttpRequest &req)
{
	if (getHeader(req, "content-length").empty())
	{
		req.phase = HttpRequest::PS_COMPLETE;
		return;
	}
	if (req.tmpToken.size() < req.contentLength)  // NEED_MORE
		return;
	req.body = req.tmpToken.substr(0, req.contentLength);
	req.tmpToken.erase(0, req.contentLength);
	req.phase = HttpRequest::PS_COMPLETE;
	req.errorCode = 200;
}

}  // namespace

namespace
{
typedef void (*ParseFn)(HttpRequest &);

}  // namespace

HttpRequest::PhaseState feed(HttpRequest &req, const char *buf)
{
	req.tmpToken += buf;
	static const ParseFn kPhaseHandlers[] = {parse_METHOD,
											 parse_REQUEST_TARGET,
											 parse_HTTP_VERSION,
											 parse_FIELD_LINE_START,
											 parse_PS_FIELD_LINE_NAME,
											 parse_PS_FIELD_LINE_VALUE,
											 parse_BODY_START,
											 parse_BODY};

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
