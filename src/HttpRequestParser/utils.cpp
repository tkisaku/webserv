#include "HttpRequestParser.hpp"

HttpRequestParser::ConsumeResult HttpRequestParser::consumeToken(
	const std::string &token)
{
	size_t compare_size = std::min(tmpToken.size(), token.size());
	if (tmpToken.compare(0, compare_size, token, 0, compare_size) != 0)
		return INVALID;
	if (tmpToken.size() < token.size()) return NEED_MORE;
	tmpToken.erase(0, token.size());
	return MACTCHED;
}

void HttpRequestParser::consume_prefix_ows()
{
	size_t i = 0;
	while (i < tmpToken.size())
	{
		if (tmpToken[i] != ' ' && tmpToken[i] != '\t') break;
		i++;
	}
	tmpToken.erase(0, i);
}

void HttpRequestParser::setError(StatusCode code)
{
	phase = PS_ERROR;
	errorCode = code;
}

HttpRequestParser::PhaseState HttpRequestParser::getPhase() { return phase; }
const HttpRequest &HttpRequestParser::getHttpRequest() const { return req; }
