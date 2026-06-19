#include <cstring>
#include <stdexcept>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

namespace
{
bool is_query_str(const std::string& query_str)
{
	std::string::const_iterator it = query_str.begin();
	while (it != query_str.end())
	{
		if (*it == '/' || *it == '?')
		{
			it++;
			continue;
		}

		int consumed = match_path_char(it, query_str.end());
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

	std::string req_target = tmp_token_.substr(0, sp_pos);

	std::string            path, query_str;
	std::string::size_type question_pos = req_target.find('?');
	if (question_pos == std::string::npos)
		path = req_target;
	else
	{
		path      = req_target.substr(0, question_pos);
		query_str = req_target.substr(question_pos + 1);
	}
	if (!is_absolute_path(path) || !is_query_str(query_str)) throw HTTPError(SC_BAD_REQUEST);

	tmp_token_.erase(0, sp_pos + 1);
	try
	{
		req_.path = normalize_path(path);
	}
	catch (std::invalid_argument& e)
	{
		throw HTTPError(SC_BAD_REQUEST);
	}
	req_.query_str = query_str;
	phase_         = PS_HTTP_VERSION_AND_CRLF;

	location_conf_ = detect_location(server_config_, req_.path);
	if (location_conf_ == NULL) throw HTTPError(SC_NOT_FOUND);
	chunked_body_parser_.set_location_conf(location_conf_);
}
