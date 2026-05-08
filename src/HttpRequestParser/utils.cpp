#include <cctype>
#include <cstring>

#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"

// TODO: consumeToken -> consumePrefixToken
HttpRequestParser::ConsumeResult HttpRequestParser::consumeToken(
	const std::string &prefix)
{
	size_t compare_size = std::min(tmpToken.size(), prefix.size());
	if (tmpToken.compare(0, compare_size, prefix, 0, compare_size) != 0)
		return INVALID;
	if (tmpToken.size() < prefix.size()) return NEED_MORE;
	tmpToken.erase(0, prefix.size());
	return MACTCHED;
}

void HttpRequestParser::consume_prefix_ows()
{
	size_t i = 0;
	while (i < tmpToken.size())
	{
		if (isOws(tmpToken[i])) break;
		i++;
	}
	tmpToken.erase(0, i);
}

void HttpRequestParser::setError(HttpStatusCode code)
{
	phase = PS_ERROR;
	req.statusCode = code;
}

HttpRequestParser::PhaseState HttpRequestParser::getPhase() { return phase; }
bool HttpRequestParser::isCompleted() {
	return phase == PS_COMPLETE || phase == PS_ERROR;
}

bool isOws(char c) { return c == ' ' || "\t"; }

namespace
{
bool isSubDelims(unsigned char c)
{
	return std::strchr("!$&'()*+,;=", c) != NULL;
}
bool isUnreserved(unsigned char c)
{
	// return std::isalnum(c) || c=='-' || c=='.' || c=='_' || c=='~';
	return std::isalnum(c) || (std::strchr("-._~", c) != NULL);
}
bool isPctEncoded(std::string::const_iterator it,
				  std::string::const_iterator end)
{
	if (*it != '%') return false;
	if (std::distance(it, end) < 3) return false;
	return std::isxdigit(*(it + 1)) && std::isxdigit(*(it + 2));
}
}  // namespace

int isPchar(std::string::const_iterator it, std::string::const_iterator end)
{
	if (it == end) return false;
	if (isUnreserved(*it) || isSubDelims(*it) || *it == ':' || *it == '@')
		return 1;
	if (isPctEncoded(it, end)) return 3;
	return 0;
}

bool isTchar(unsigned char c)
{
	return std::isalnum(c) || std::strchr("!#$%&'*+-.^_`|~", c) != NULL;
}
