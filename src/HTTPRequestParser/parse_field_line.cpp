#include <errno.h>
#include <string.h>

#include <stdexcept>
#include <vector>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "utils.hpp"

void HTTPRequestParser::parse_FIELD_LINE_START()
{
	if (phase != PS_FIELD_LINE_START) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	switch (consumeToken(CRLF))
	{
		case MACTCHED:
			phase = PS_BODY_START;
			return;
		case NEED_MORE:
			return;
		case INVALID:
			phase = PS_FIELD_LINE_NAME_AND_COLON;
			return;
	}
}

static bool allOf(const std::string &s, bool (*pred)(unsigned char))
{
	for (size_t i = 0; i < s.size(); i++)
		if (!pred(static_cast<unsigned char>(s[i]))) return false;
	return true;
}

template <typename Pred>
void remove_prefix(std::string &s, Pred target)
{
	std::string::size_type removeSize = 0;
	while (removeSize < s.size() && target(s[removeSize])) removeSize++;
	s.erase(0, removeSize);
}
template <typename Pred>
void remove_suffix(std::string &s, Pred target)
{
	std::string::size_type pos = s.size();

	while (pos > 0 && target(s[pos - 1])) --pos;

	s.erase(pos);
}

void HTTPRequestParser::parse_FIELD_LINE_NAME_AND_COLON()
{
	if (phase != PS_FIELD_LINE_NAME_AND_COLON)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type colonPos = tmpToken.find(':');
	if (colonPos == std::string::npos) return;	// NEED_MORE
	std::string name = tmpToken.substr(0, colonPos);
	tmpToken.erase(0, colonPos + sizeof(':'));
	tmpName = toLower(name);
	if (!allOf(tmpName, isTchar)) throw HTTPError(SC_BAD_REQUEST);
	phase = PS_FIELD_LINE_VALUE_AND_CRLF;
}

void HTTPRequestParser::parse_FIELD_LINE_VALUE_CRLF()
{
	if (phase != PS_FIELD_LINE_VALUE_AND_CRLF)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type crlfPos = tmpToken.find(CRLF);
	if (crlfPos == std::string::npos) return;  // NEED_MORE
	std::string value = tmpToken.substr(0, crlfPos);
	remove_prefix(value, isOws);
	remove_suffix(value, isOws);
	storeField(tmpName, value);

	tmpName = "";
	tmpToken.erase(0, crlfPos + sizeof(CRLF) - 1);

	phase = PS_FIELD_LINE_START;
}

namespace
{
size_t myStrtoul(const std::string &dst)
{
	if (dst.empty()) return 0;
	if (dst.size() > 1 && dst[0] == '0') throw HTTPError(SC_BAD_REQUEST);

	char *end;
	unsigned long n = std::strtoul(dst.c_str(), &end, 10);

	if (*end != '\0') throw HTTPError(SC_BAD_REQUEST);
	if (errno == ERANGE)
	{
		Logger::error() << "write failed: " << strerror(errno);
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	}

	return static_cast<size_t>(n);
}
void set_normal(StrMap &headers, const std::string &name,
				const std::string &value)
{
	if (headers.count(name))
		headers[name] += "," + value;
	else
		headers[name] += value;
}
void set_content_length(StrMap &headers, size_t &content_length,
						const std::string &name, const std::string &value)
{
	if (headers.count(name))
	{
		if (headers.at(name) != value) throw HTTPError(SC_BAD_REQUEST);
		return;
	}
	content_length = myStrtoul(value);
	headers[name] = value;
}

void set_cookie_header(std::vector<std::string> &cookie_headers,
					   const std::string &name, const std::string &value)
{
	cookie_headers.push_back(name + ": " + value);
}

}  // namespace

// REFACT:
void HTTPRequestParser::storeField(const std::string &name,
								   const std::string &value)
{
	const std::string normalizedName = toLower(name);

	written_header_size +=
		normalizedName.size() + 2 + value.size() + 2;  // name: value\r\n
	if (written_header_size > CLIENT_MAX_HEADER_SIZE)
		throw HTTPError(SC_REQUEST_HEADER_FIELDS_TOO_LARGE);
	if (normalizedName == "content-length")
		return set_content_length(req.headers, contentLength, normalizedName,
								  value);
	if (normalizedName == "set-cookie")
		return set_cookie_header(req.setCookieHeaders, normalizedName, value);

	set_normal(req.headers, normalizedName, value);
}
