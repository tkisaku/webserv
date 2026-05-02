#ifndef HTTP_REQUEST
#define HTTP_REQUEST
#include <map>
#include <ostream>
#include <string>

#include "HttpMethod.hpp"

class HttpRequest
{
	public:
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

	Method method() const { return method_; };
	const std::string &path() const { return path_; };
	const std::string &queryStr() const { return queryStr_; };
	const std::string &httpVersion() const { return httpVersion_; };
	const std::map<std::string, std::string> &headers() const;
	const std::string &header(const std::string &name) const;
	const std::string &body() const { return body_; };
	int errorCode() const { return errorCode_; };
	PhaseState phase() const { return phase_; };

	PhaseState feed(const char *buf);

	private:
	// -- Parse result -------------------------------------
	Method method_;
	std::string path_;	// Normilized path which starts from `/`
	std::string queryStr_;
	std::string httpVersion_;  // Only HTTP/1.0 is allowed here

	std::map<std::string, std::string> headers_;

	std::string body_;

	int errorCode_;

	// -- Parse process ------------------------------------
	PhaseState phase_;
	std::string tmpToken_;	// temporary buffer before determination
	std::string tmpName_;	// tmp buf for header. ex) Host:
};

std::ostream &operator<<(std::ostream &os, const HttpRequest &req);

#endif
