#ifndef HTTP_REQUEST
#define HTTP_REQUEST
#include <map>
#include <ostream>
#include <string>

#include "HttpMethod.hpp"

struct HttpRequest
{
	HttpRequest();
	~HttpRequest();
	HttpRequest(const HttpRequest &copy);
	HttpRequest &operator=(const HttpRequest &copy);

	enum PhaseState
	{
		PS_METHOD,
		PS_SPACEPS_BEFORE_REQ_TARGET,
		PS_REQUEST_TARGET,
		PS_HTTP_VERSION,
		PS_REQUEST_LINE_CRLF,
		PS_FIELD_LINE_START,  // phase that judge no field line or not
		PS_FIELD_LINE_NAME,
		PS_FIELD_LINE_COLON,
		PS_FIELD_LINE_VALUE,
		PS_FIELD_LINE_CRLF,	 // back to PS_FIELD_LINE_START
		PS_FIELD_LINE_EXTRA_CRLF,
		PS_BODY_START,	// phase that judge no body or not
		PS_BODY,		// count until Content-Length to determine body is fed
				  // sufficiently.
		PS_COMPLETE,
		PS_ERROR
	};

	// -- Parse result -------------------------------------
	Method method;
	std::string path;  // Normilized path which starts from `/`
	std::string queryStr;
	std::string httpVersion;  // Only HTTP/1.0 is allowed here

	std::map<std::string, std::string> headers;

	std::string body;

	int errorCode;

	// -- Parse process ------------------------------------
	PhaseState phase;
	std::string tmpToken;  // temporary buffer before determination
	std::string tmpName;   // tmp buf for header. ex) Host:
};

HttpRequest::PhaseState feed(HttpRequest &req, const char *buf);
const std::string &getHeader(const HttpRequest &req, const std::string &name);

std::ostream &operator<<(std::ostream &os, const HttpRequest &req);

#endif
