#include <cstring>
#include <vector>

#include "HttpRequestParser.hpp"

namespace
{
// TODO: there should be better logic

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

}  // namespace

// TODO: implement later
// INFO: only implement origin-form, no absolute-form
void HttpRequestParser::parse_REQUEST_TARGET()
{
	consume_prefix_ows();
	const size_t CLIENT_MAX_URI_SIZE =
		8192;  // TODO: add client_max_uri_size for ideal config
	if (tmpToken.size() > CLIENT_MAX_URI_SIZE)
		return setError(REQUEST_ENTITY_TOO_LARGE);
	std::string::size_type spPos = tmpToken.find(' ');
	if (spPos == std::string::npos) return;

	std::string reqTarget = tmpToken.substr(0, spPos);
	tmpToken.erase(0, spPos + 1);  // TODO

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
		return setError(BAD_REQUEST);

	req.path = path;
	req.queryStr = queryStr;
	phase = PS_HTTP_VERSION;
}
