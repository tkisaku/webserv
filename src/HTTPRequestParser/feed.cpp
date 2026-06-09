#include <pthread.h>
#include <stdexcept>

#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

HTTPRequestParser::PhaseState HTTPRequestParser::feed(const std::string& data, const Config& conf, int port)
{
	if (data.empty() && phase_ != PS_COMPLETE) throw HTTPError(SC_BAD_REQUEST);
	tmp_token_ += data;
	if(server_conf_ == NULL)
	{
		server_conf_ = detect_server(conf, port);
		if(server_conf_ == NULL)
		throw std::logic_error("HTTPRequestParser::feed: couldn't find server config");
	}

	HTTPRequestParser::PhaseState prevPhase;
	while (phase_ != HTTPRequestParser::PS_COMPLETE)
	{
		prevPhase = phase_;
		switch (phase_)
		{
			case PS_METHOD_AND_SP:
				parse_method_and_space_();
				break;
			case PS_REQUEST_TARGET_AND_SP:
				parse_request_target_and_space_();
				break;
			case PS_HTTP_VERSION_AND_CRLF:
				parse_http_version_and_crlf_();
				break;
			case PS_FIELD_LINE_START:  // phase that judge no field line or not
				parse_field_line_start_();
				break;
			case PS_FIELD_LINE_NAME_AND_COLON:
				parse_field_line_name_and_colon_();
				break;
			case PS_FIELD_LINE_VALUE_AND_CRLF:
				parse_field_line_value_crlf_();
				break;
			case PS_BODY_START:	 // phase that judge no body or not
				parse_body_start_();
				break;
			case PS_BODY:  // count until Content-Length to determine body is
						   // fed
				parse_body_();
				break;
			default:
				break;
		}
		if (phase_ == prevPhase) break;
	}
	return phase_;
}
