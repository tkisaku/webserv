#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

void HTTPRequestParser::parse_method_and_space_()
{
	if (phase_ != PS_METHOD_AND_SP)
		throw std::logic_error(
		    "HTTPRequestParser::parse_method_and_sp_: state has to be "
		    "PS_METHOD_AND_SP");
	std::string::size_type sp_pos = tmp_token_.find(' ');
	if (sp_pos == std::string::npos) return;

	std::string method = tmp_token_.substr(0, sp_pos);
	if (all_of(method, is_token_char))
	{
		req_.method = method;
		phase_      = PS_REQUEST_TARGET_AND_SP;
		tmp_token_.erase(0, sp_pos + 1);
	}
	else
		throw HTTPError(SC_BAD_REQUEST);
}
