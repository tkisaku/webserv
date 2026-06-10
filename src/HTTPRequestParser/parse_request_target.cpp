#include <cstring>
#include <stdexcept>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

namespace
{
bool is_absolute_path(const std::string& path)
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

		int consumed = match_path_char(it, path.end());
		if (consumed == 0) return false;
		it += consumed;
	}
	return true;
}

bool is_query_str(const std::string& queryStr)
{
	std::string::const_iterator it = queryStr.begin();
	while (it != queryStr.end())
	{
		if (*it == '/' || *it == '?')
		{
			it++;
			continue;
		}

		int consumed = match_path_char(it, queryStr.end());
		if (consumed == 0) return false;
		it += consumed;
	}
	return true;
}

}  // namespace

void HTTPRequestParser::parse_request_target_and_space_()
{
	if (phase_ != PS_REQUEST_TARGET_AND_SP)
		throw std::logic_error(
			"HTTPRequestParser::parse_request_target_and_sp_: state has to be "
			"PS_REQUEST_TARGET_AND_SP");
	std::string::size_type sp_pos = tmp_token_.find(' ');
	if (sp_pos == std::string::npos) return;
	if (sp_pos > CLIENT_MAX_URI_SIZE) throw HTTPError(SC_URI_TOO_LONG);

	std::string reqTarget = tmp_token_.substr(0, sp_pos);

	std::string path, queryStr;
	std::string::size_type questionPos = reqTarget.find('?');
	if (questionPos == std::string::npos)
		path = reqTarget;
	else
	{
		path = reqTarget.substr(0, questionPos);
		queryStr = reqTarget.substr(questionPos + 1);
	}
	if (!is_absolute_path(path) || !is_query_str(queryStr))
		throw HTTPError(SC_BAD_REQUEST);

	tmp_token_.erase(0, sp_pos + 1);
	try
	{
		req_.path = normalize_path(path);
	}
	catch (std::invalid_argument& e)
	{
		throw HTTPError(SC_BAD_REQUEST);
	}
	req_.queryStr = queryStr;
	phase_ = PS_HTTP_VERSION_AND_CRLF;
}
