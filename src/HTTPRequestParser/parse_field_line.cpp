#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

void HTTPRequestParser::parse_field_line_start_()
{
	if (phase_ != PS_FIELD_LINE_START)
		throw std::logic_error(
			"HTTPRequestParser::parse_field_line_start_: state has to be "
			"PS_FIELD_LINE_START");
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

void HTTPRequestParser::parse_field_line_name_and_colon_()
{
	if (phase_ != PS_FIELD_LINE_NAME_AND_COLON)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type colon_pos = tmp_token_.find(':');
	if (colon_pos == std::string::npos) return;	 // NEED_MORE
	std::string name = tmp_token_.substr(0, colon_pos);
	tmp_token_.erase(0, colon_pos + sizeof(':'));
	tmp_name_ = toLower(name);
	if (!all_of(tmp_name_, is_token_char)) throw HTTPError(SC_BAD_REQUEST);
	phase_ = PS_FIELD_LINE_VALUE_AND_CRLF;
}

void HTTPRequestParser::parse_field_line_value_crlf_()
{
	if (phase_ != PS_FIELD_LINE_VALUE_AND_CRLF)
		throw HTTPError(SC_INTERNAL_SERVER_ERROR);
	std::string::size_type crlf_pos = tmp_token_.find(CRLF);
	if (crlf_pos == std::string::npos) return;	// NEED_MORE
	std::string value = tmp_token_.substr(0, crlf_pos);
	remove_prefix(value, is_ows);
	remove_suffix(value, is_ows);
	store_field_(tmp_name_, value);

	tmp_name_ = "";
	tmp_token_.erase(0, crlf_pos + CRLF.size());

	phase_ = PS_FIELD_LINE_START;
}

void HTTPRequestParser::store_field_(const std::string &name,
									 const std::string &value)
{
	const std::string normalized_name = toLower(name);

	written_header_size_ +=
		normalized_name.size() + 2 + value.size() + 2;	// name: value\r\n
	if (written_header_size_ > CLIENT_MAX_HEADER_SIZE)
		throw HTTPError(SC_REQUEST_HEADER_FIELDS_TOO_LARGE);
	if (normalized_name == "content-length")
		return set_content_length(req_.headers, content_length_,
								  normalized_name, value);
	if (normalized_name == "cookie")
		return set_cookie_header(req_.headers, normalized_name, value);
	if (normalized_name == "set-cookie")
		return set_set_cookie_header(req_.setCookieHeaders, normalized_name, value);
	set_normal_header(req_.headers, normalized_name, value);
}
