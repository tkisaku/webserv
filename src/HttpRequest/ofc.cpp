#include "HttpRequest.hpp"

HttpRequest::HttpRequest()
	: method(UNKNOWN),
	  path(""),
	  queryStr(""),
	  httpVersion(""),
	  body(""),
	  errorCode(0),
	  phase(PS_METHOD),
	  tmpToken(""),
	  tmpName("")
{
}

HttpRequest::~HttpRequest() {}

HttpRequest::HttpRequest(const HttpRequest &copy)
	: method(copy.method),
	  path(copy.path),
	  queryStr(copy.queryStr),
	  httpVersion(copy.httpVersion),
	  headers(copy.headers),
	  body(copy.body),
	  errorCode(copy.errorCode),
	  phase(copy.phase),
	  tmpToken(copy.tmpToken),
	  tmpName(copy.tmpName)
{
}

HttpRequest &HttpRequest::operator=(const HttpRequest &copy)
{
	if (this == &copy) return *this;
	method = copy.method;
	path = copy.path;
	queryStr = copy.queryStr;
	httpVersion = copy.httpVersion;
	headers = copy.headers;
	body = copy.body;
	errorCode = copy.errorCode;
	phase = copy.phase;
	tmpToken = copy.tmpToken;
	tmpName = copy.tmpName;
	return *this;
}
