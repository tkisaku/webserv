#include <errno.h>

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
	remove_prefix(value, is_ows);
	remove_suffix(value, is_ows);
	storeField(tmpName, value);

	tmpName = "";
	tmpToken.erase(0, crlfPos + sizeof(CRLF) - 1);

	phase = PS_FIELD_LINE_START;
}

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
