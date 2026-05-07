#ifndef HTTP_REQUEST_PARSER_HPP
#define HTTP_REQUEST_PARSER_HPP

#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HttpRequest.hpp"
#include "HttpStatusCode.hpp"
#define CRLF "\r\n"
// TODO:
// extern const std::string CRLF_;
// TODO: get, post, delete
extern const std::vector<std::string> methods;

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
		PS_BODY_START,	// phase that judge no body or not
		PS_BODY,		// count until Content-Length to determine body is fed
				  // sufficiently.
		PS_COMPLETE,
		PS_ERROR
	};

	HttpRequestParser(HttpRequest &req);
	HttpRequestParser(const HttpRequestParser &other);
	HttpRequestParser &operator=(const HttpRequestParser &other);
	~HttpRequestParser();

	PhaseState feed(const char *buf);
	PhaseState getPhase();

	private:
	enum ConsumeResult
	{
		MACTCHED,
		NEED_MORE,
		INVALID
	};

	void setError(HttpStatusCode code);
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
	HttpRequest &req;
	PhaseState phase;
	std::string tmpToken;  // temporary buffer before determination
	std::string tmpName;   // tmp buf for header. ex) Host:
	size_t contentLength;
};

#endif
