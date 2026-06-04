#include <cstring>
#include <stdexcept>
#include <vector>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

namespace
{
bool isAbsolutePath(const std::string& path)
{
	if (path.empty() || path[0] != '/') return false;

	std::string::const_iterator it = path.begin() + 1;

	while (it != path.end())
	{
		if (*it == '/')
		{
			++it;
			continue;
		}

		int consumed = isPchar(it, path.end());
		if (consumed == 0) return false;
		it += consumed;
	}
	return true;
}

bool isQueryStr(const std::string& queryStr)
{
	std::string::const_iterator it = queryStr.begin();
	while (it != queryStr.end())
	{
		if (*it == '/' || *it == '?')
		{
			it++;
			continue;
		}

		int consumed = isPchar(it, queryStr.end());
		if (consumed == 0) return false;
		it += consumed;
	}
	return true;
}

}  // namespace

void HTTPRequestParser::parse_REQUEST_TARGET_AND_SP()
{
	if (phase != PS_REQUEST_TARGET_AND_SP) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type sp_pos = tmpToken.find(' ');
	if (sp_pos == std::string::npos) return;
	if (sp_pos > CLIENT_MAX_URI_SIZE) throw HTTPError(SC_URI_TOO_LONG);

	std::string reqTarget = tmpToken.substr(0, sp_pos);

	std::string path, queryStr;
	std::string::size_type questionPos = reqTarget.find('?');
	if (questionPos == std::string::npos)
		path = reqTarget;
	else
	{
		path = reqTarget.substr(0, questionPos);
		queryStr = reqTarget.substr(questionPos + 1);
	}
	if (!isAbsolutePath(path) || !isQueryStr(queryStr))
		throw HTTPError(SC_BAD_REQUEST);

	tmpToken.erase(0, sp_pos + 1);
	try
	{
		req.path = normalize_path(path);
	}
	catch (std::invalid_argument& e)
	{
		throw HTTPError(SC_BAD_REQUEST);
	}
	req.queryStr = queryStr;
	phase = PS_HTTP_VERSION_AND_CRLF;
}
