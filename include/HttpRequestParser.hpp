#ifndef HTTP_REQUEST_PARSER_HPP
#define HTTP_REQUEST_PARSER_HPP

#include <map>
#include <ostream>
#include <string>

#include "HttpRequest.hpp"
#define CRLF "\r\n"

class HttpRequestParser
{
	public:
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
	enum StatusCode
	{
		OK = 200,
		BAD_REQUEST = 400,
		NOT_FOUND = 404,
		REQUEST_ENTITY_TOO_LARGE = 413
		// and so on... ...
	};

	HttpRequestParser();
	HttpRequestParser(const HttpRequestParser &other);
	HttpRequestParser &operator=(const HttpRequestParser &other);
	~HttpRequestParser();

	PhaseState feed(const char *buf);
	PhaseState getPhase();
	const HttpRequest &getHttpRequest() const;

	private:
	enum ConsumeResult
	{
		MACTCHED,
		NEED_MORE,
		INVALID
	};

	void setError(StatusCode code);
	ConsumeResult consumeToken(const std::string &token);
	void consume_prefix_ows();
	void storeField(const std::string &name, const std::string &value);

	void parse_METHOD();
	void parse_REQUEST_TARGET();
	void parse_HTTP_VERSION();
	void parse_FIELD_LINE_START();
	void parse_FIELD_LINE_NAME();
	void parse_FIELD_LINE_VALUE();
	void parse_BODY_START();
	void parse_BODY();

	// TODO
	// HttpRequest req&;
	HttpRequest req;
	int errorCode;
	PhaseState phase;
	std::string tmpToken;  // temporary buffer before determination
	std::string tmpName;   // tmp buf for header. ex) Host:
	size_t contentLength;
};

#endif
