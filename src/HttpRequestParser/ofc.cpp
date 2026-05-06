#include "HttpRequestParser.hpp"

HttpRequestParser::HttpRequestParser()
	: req(), errorCode(0), phase(PS_METHOD), tmpToken(), tmpName(), contentLength(0)
{
}

HttpRequestParser::HttpRequestParser(const HttpRequestParser &other)
	: req(other.req),
	  errorCode(other.errorCode),
	  phase(other.phase),
	  tmpToken(other.tmpToken),
	  tmpName(other.tmpName),
	  contentLength(other.contentLength)
{
}

HttpRequestParser &HttpRequestParser::operator=(const HttpRequestParser &other)
{
	if (this == &other)
		return *this;
	req = other.req;
	errorCode = other.errorCode;
	phase = other.phase;
	tmpToken = other.tmpToken;
	tmpName = other.tmpName;
	contentLength = other.contentLength;
	return *this;
}

HttpRequestParser::~HttpRequestParser()
{
}
