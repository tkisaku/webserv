#include <cctype>
#include <cstring>

#include "HTTPRequestParser.hpp"
const std::string ChunkedBodyParser::PHASE_STATE_STRING[] = {"PS_CHUNK_SIZE_AND_CRLF", "PS_CHUNK_DATA_AND_CRLF", "PS_TRAILER_START",
                                                             "PS_TRAILER_AND_CRLF", "PS_COMPLETE"};
const std::string HTTPRequestParser::PHASE_STATE_STRING[] = {"PS_METHOD_AND_SP",
                                                             "PS_REQUEST_TARGET_AND_SP",
                                                             "PS_HTTP_VERSION_AND_CRLF",
                                                             "PS_FIELD_LINE_START",
                                                             "PS_FIELD_LINE_NAME_AND_COLON",
                                                             "PS_FIELD_LINE_VALUE_AND_CRLF",
                                                             "PS_BODY_START",
                                                             "PS_BODY",
                                                             "PS_COMPLETE"};

HTTPRequestParser::ConsumeResult HTTPRequestParser::consume_token_(const std::string &prefix)
{
	size_t compare_size = std::min(tmp_token_.size(), prefix.size());
	if (tmp_token_.compare(0, compare_size, prefix, 0, compare_size) != 0) return INVALID;
	if (tmp_token_.size() < prefix.size()) return NEED_MORE;
	tmp_token_.erase(0, prefix.size());
	return MACTCHED;
}

bool HTTPRequestParser::is_completed() { return phase_ == PS_COMPLETE; }

namespace
{
bool is_sub_delims(unsigned char c) { return std::strchr("!$&'()*+,;=", c) != NULL; }
bool is_unreserved(unsigned char c) { return std::isalnum(c) || (std::strchr("-._~", c) != NULL); }
bool is_pct_encoded(std::string::const_iterator it, std::string::const_iterator end)
{
	if (*it != '%') return false;
	if (std::distance(it, end) < 3) return false;
	return std::isxdigit(*(it + 1)) && std::isxdigit(*(it + 2));
}
}  // namespace

int match_path_char(std::string::const_iterator it, std::string::const_iterator end)
{
	if (it == end) return false;
	if (is_unreserved(*it) || is_sub_delims(*it) || *it == ':' || *it == '@') return 1;
	if (is_pct_encoded(it, end)) return 3;
	return 0;
}

bool is_token_char(unsigned char c) { return std::isalnum(c) || std::strchr("!#$%&'*+-.^_`|~", c) != NULL; }
