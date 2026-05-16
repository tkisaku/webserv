#include "HttpRequestParser.hpp"

HttpRequestParser::HttpRequestParser(HttpRequest &req)
	: req(req),
	  phase(PS_METHOD_AND_SP),
	  tmpToken(),
	  tmpName(),
	  written_header_size(0),
	  ofs(),
	  written_body_size(0),
	  contentLength(0)
{
}

HttpRequestParser::~HttpRequestParser() {
}
