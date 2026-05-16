#include "HTTPRequestParser.hpp"

HTTPRequestParser::HTTPRequestParser(HTTPRequest &req)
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

HTTPRequestParser::~HTTPRequestParser() {
}
