#include <errno.h>

#include "HttpRequestParser.hpp"
#include "utils.hpp"

void HttpRequestParser::parse_FIELD_LINE_START()
{
	switch (consumeToken(CRLF))
	{
		case MACTCHED:
			phase = PS_BODY_START;
			return;
		case NEED_MORE:
			return;
		case INVALID:
			phase = PS_FIELD_LINE_NAME;
			return;
	}
}

void HttpRequestParser::parse_FIELD_LINE_NAME()
{
	std::string::size_type colonPos = tmpToken.find(':');
	if (colonPos == std::string::npos) return;	// NEED_MORE
	std::string name = tmpToken.substr(0, colonPos);
	tmpToken.erase(0, colonPos + 1);
	tmpName = toLower(name);
	phase = PS_FIELD_LINE_VALUE;
}
void HttpRequestParser::parse_FIELD_LINE_VALUE()
{
	if (tmpToken[0] != ' ') return setError(BAD_REQUEST);
	std::string::size_type crlfPos = tmpToken.find(CRLF);
	if (crlfPos == std::string::npos) return;  // NEED_MORE
	std::string value =
		tmpToken.substr(1, crlfPos - 1);  // TODO: there should be simpler code
	storeField(tmpName, value);

	tmpName = "";
	tmpToken.erase(0, crlfPos + sizeof(CRLF));

	phase = PS_FIELD_LINE_START;
}

namespace
{
bool myStrtoul(const std::string &value, size_t &out)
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
}  // namespace

void HttpRequestParser::storeField(const std::string &name,
								   const std::string &value)
{
	if (name == "content-length")
	{
		if (req.headers.count(name)) return setError(BAD_REQUEST);
		if (!myStrtoul(value, contentLength)) return setError(BAD_REQUEST);
	}
	req.headers[name] += value;
}
