#include "Config.hpp"
#include "utils.hpp"

RedirectConf::RedirectConf(const JSONObject& obj)
{
	JSONNumber* code_number = dynamic_cast<JSONNumber*>(expect_key(obj, "code"));
	if (!code_number) throw std::invalid_argument("invalid value of \"code\"");
	if (!is_integer(code_number->data()) || code_number->data() < 300 || 399 < code_number->data())
		throw std::invalid_argument("invalid value of \"code\"");
	code_                  = static_cast<HTTPStatusCode>(code_number->data());
	JSONString* url_string = dynamic_cast<JSONString*>(expect_key(obj, "url"));
	if (!url_string || url_string->data().empty()) throw std::invalid_argument("invalid value of \"url\"");
	try
	{
		url_ = normalize_path(url_string->data());
	}
	catch (const std::invalid_argument& e)
	{
		throw std::invalid_argument("invalid value in array of \"url\"");
	}
}

std::ostream& operator<<(std::ostream& os, const RedirectConf& redirect_conf)
{
	os << "{";
	os << "code:" << redirect_conf.code() << ", ";
	os << "url:" << redirect_conf.url() << " ";
	os << "}";
	return (os);
}
