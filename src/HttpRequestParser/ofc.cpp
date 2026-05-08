#include "HttpRequestParser.hpp"

HttpRequestParser::HttpRequestParser(HttpRequest &req)
	: req(req), phase(PS_METHOD_AND_SP), tmpToken(), tmpName(), contentLength(0)
{
}

HttpRequestParser::HttpRequestParser(const HttpRequestParser &other)
	: req(other.req),
	  phase(other.phase),
	  tmpToken(other.tmpToken),
	  tmpName(other.tmpName),
	  contentLength(other.contentLength)
{
}

HttpRequestParser &HttpRequestParser::operator=(const HttpRequestParser &other)
{
	if (this == &other) return *this;
	req = other.req;
	phase = other.phase;
	tmpToken = other.tmpToken;
	tmpName = other.tmpName;
	contentLength = other.contentLength;
	return *this;
}

HttpRequestParser::~HttpRequestParser() {}
