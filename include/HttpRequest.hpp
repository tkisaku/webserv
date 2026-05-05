#ifndef HTTP_REQUEST
#define HTTP_REQUEST
#include <map>
#include <ostream>
#include <string>

struct HttpRequest
{
	HttpRequest();
	~HttpRequest();
	HttpRequest(const HttpRequest &copy);
	HttpRequest &operator=(const HttpRequest &copy);

	enum PhaseState
	{
		PS_METHOD,
		PS_REQUEST_TARGET,
		PS_HTTP_VERSION,
		PS_FIELD_LINE_START,  // phase that judge no field line or not
		PS_FIELD_LINE_NAME,
		PS_FIELD_LINE_VALUE,
		PS_FIELD_LINE_EXTRA_CRLF,
		PS_BODY_START,	// phase that judge no body or not
		PS_BODY,		// count until Content-Length to determine body is fed
				  // sufficiently.
		PS_COMPLETE,
		PS_ERROR
	};

	// -- Parse result -------------------------------------
	std::string method;
	std::string path;
	std::string queryStr;
	// TODO:mighe be deleted for YAGNI!!!
	std::string httpVersion;  // Only HTTP/1.0 is allowed here

	std::map<std::string, std::string>
		headers;  // name is going to be stored as lower case

	std::string body;

	int errorCode;

	// -- Parse process ------------------------------------
	// TODO:might be private:
	PhaseState phase;
	std::string tmpToken;  // temporary buffer before determination
	std::string tmpName;   // tmp buf for header. ex) Host:
	size_t contentLength;
};

HttpRequest::PhaseState feed(HttpRequest &req, const char *buf);
std::ostream &operator<<(std::ostream &os, const HttpRequest &req);

#endif
