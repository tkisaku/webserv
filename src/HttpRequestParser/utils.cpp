#include "HttpRequestParser.hpp"
namespace
{
bool starts_with(const std::string &str, const std::string &prefix)
{
	return str.size() >= prefix.size() &&
		   str.compare(0, prefix.size(), prefix) == 0;
}

}  // namespace

HttpRequestParser::ConsumeResult HttpRequestParser::consumeToken(
	const std::string &token)
{
	if (tmpToken.size() < token.size()) return NEED_MORE;
	if (!starts_with(tmpToken, token)) return INVALID;
	tmpToken.erase(0, token.size());
	return MACTCHED;
}
void HttpRequestParser::setError(StatusCode code)
{
	phase = PS_ERROR;
	errorCode = code;
}

HttpRequestParser::PhaseState HttpRequestParser::getPhase() { return phase; }
const HttpRequest &HttpRequestParser::getHttpRequest() const { return req; }
