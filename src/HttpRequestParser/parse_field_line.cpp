#include <errno.h>

#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"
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

void HttpRequestParser::parse_FIELD_LINE_NAME_AND_COLON()
{
	std::string::size_type colonPos = tmpToken.find(':');
	if (colonPos == std::string::npos) return;	// NEED_MORE
	std::string name = tmpToken.substr(0, colonPos);
	tmpToken.erase(0, colonPos + sizeof(':'));
	tmpName = toLower(name);
	if (!allOf(tmpName, isTchar)) return setError(SC_BAD_REQUEST);
	phase = PS_FIELD_LINE_VALUE_AND_CRLF;
}

void HttpRequestParser::parse_FIELD_LINE_VALUE_CRLF()
{
	std::string::size_type crlfPos = tmpToken.find(CRLF);
	if (crlfPos == std::string::npos) return;  // NEED_MORE
	std::string value = tmpToken.substr(0, crlfPos);
	remove_prefix(value, isOws);
	remove_suffix(value, isOws);
	if (!allOf(value, isTchar)) return setError(SC_BAD_REQUEST);
	storeField(tmpName, value);

	if (phase == PS_ERROR) return;	// storeField signalled an error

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

// REFACT:
void HttpRequestParser::storeField(const std::string &name,
								   const std::string &value)
{
	const std::string normalizedName = toLower(name);
	if (normalizedName == "content-length")
	{
		if (req.headers.count(normalizedName))
		{
			if (req.headers.at(normalizedName) != value)
				return setError(SC_BAD_REQUEST);
			return;	 // identical duplicate – silently ignore
		}
		// TODO: error handling is shit
		if (!myStrtoul(value, contentLength)) return setError(SC_BAD_REQUEST);
		req.headers[normalizedName] = value;
		return;
	}
	else if (normalizedName == "set-cookie")
	{
		req.setCookieHeaders.push_back(value);
		return;
	}
	if (req.headers.count(normalizedName))
		req.headers[normalizedName] += "," + value;
	else
		req.headers[normalizedName] += value;
}
