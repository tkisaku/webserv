#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"

HTTPRequestParser::PhaseState HTTPRequestParser::feed(const std::string& data)
{
	Logger::Indent indent;
	if (data.empty() && phase_ != PS_COMPLETE) throw HTTPError(SC_BAD_REQUEST);
	tmp_token_ += data;

	HTTPRequestParser::PhaseState prev_phase;
	while (phase_ != HTTPRequestParser::PS_COMPLETE)
	{
		Logger::debug() << HTTPRequestParser::PHASE_STATE_STRING[phase_];
		prev_phase = phase_;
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
			case PS_BODY_START:  // phase that judge no body or not
				parse_body_start_();
				break;
			case PS_BODY:
				parse_body_();
				break;
			case PS_CHUNKED_BODY:
				parse_chunked_body_();
				break;
			case PS_COMPLETE:
				break;
		}
		if (phase_ == prev_phase) break;
	}
	return phase_;
}
