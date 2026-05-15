#include "HttpRequestParser.hpp"

HttpRequestParser::HttpRequestParser(HttpRequest &req)
	: req(req),
	  phase(PS_METHOD_AND_SP),
	  tmpToken(),
	  tmpName(),
	  ofs(),
	  contentLength(0)
{
}

// TODO: destroy ofs
HttpRequestParser::~HttpRequestParser() {}
