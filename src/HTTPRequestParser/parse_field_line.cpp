#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

void HTTPRequestParser::parse_field_line_start_()
{
	if (phase_ != PS_FIELD_LINE_START) throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	switch (consume_token_(CRLF))
	{
		case MACTCHED:
			phase_ = PS_BODY_START;
			return;
		case NEED_MORE:
			return;
		case INVALID:
			phase_ = PS_FIELD_LINE_NAME_AND_COLON;
			return;
	}
}

static bool allOf(const std::string &s, bool (*pred)(unsigned char))
{
	for (size_t i = 0; i < s.size(); i++)
		if (!pred(static_cast<unsigned char>(s[i]))) return false;
	return true;
}

void HTTPRequestParser::parse_field_line_name_and_colon_()
{
	if (phase_ != PS_FIELD_LINE_NAME_AND_COLON)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type colonPos = tmp_token_.find(':');
	if (colonPos == std::string::npos) return;	// NEED_MORE
	std::string name = tmp_token_.substr(0, colonPos);
	tmp_token_.erase(0, colonPos + sizeof(':'));
	tmp_name_ = toLower(name);
	if (!allOf(tmp_name_, is_token_char)) throw HTTPError(SC_BAD_REQUEST);
	phase_ = PS_FIELD_LINE_VALUE_AND_CRLF;
}

void HTTPRequestParser::parse_field_line_value_crlf_()
{
	if (phase_ != PS_FIELD_LINE_VALUE_AND_CRLF)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type crlfPos = tmp_token_.find(CRLF);
	if (crlfPos == std::string::npos) return;  // NEED_MORE
	std::string value = tmp_token_.substr(0, crlfPos);
	remove_prefix(value, is_ows);
	remove_suffix(value, is_ows);
	store_field_(tmp_name_, value);

	tmp_name_ = "";
	tmp_token_.erase(0, crlfPos + sizeof(CRLF) - 1);

	phase_ = PS_FIELD_LINE_START;
}

void HTTPRequestParser::store_field_(const std::string &name,
								   const std::string &value)
{
	const std::string normalizedName = toLower(name);

	written_header_size_ +=
		normalizedName.size() + 2 + value.size() + 2;  // name: value\r\n
	if (written_header_size_ > CLIENT_MAX_HEADER_SIZE)
		throw HTTPError(SC_REQUEST_HEADER_FIELDS_TOO_LARGE);
	if (normalizedName == "content-length")
		return set_content_length(req_.headers, content_length_, normalizedName,
								  value);
	if (normalizedName == "set-cookie")
		return set_cookie_header(req_.setCookieHeaders, normalizedName, value);

	set_normal(req_.headers, normalizedName, value);
}
