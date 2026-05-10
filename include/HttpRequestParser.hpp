// TODO: test: unit test needs more, interation should be more

#ifndef HTTP_REQUEST_PARSER_HPP
#define HTTP_REQUEST_PARSER_HPP

#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HttpRequest.hpp"
#include "HttpStatusCode.hpp"
#define CRLF "\r\n"

class HttpRequestParser
{
	public:
	enum PhaseState
	{
		PS_METHOD_AND_SP,
		PS_REQUEST_TARGET_AND_SP,
		PS_HTTP_VERSION_AND_CRLF,
		PS_FIELD_LINE_START,  // phase that judge no field line or not
		PS_FIELD_LINE_NAME_AND_COLON,
		PS_FIELD_LINE_VALUE_AND_CRLF,
		PS_BODY_START,	// phase that judge no body or not
		PS_BODY,		// count until Content-Length to determine body is fed
				  // sufficiently.
		PS_COMPLETE
	};

	HttpRequestParser(HttpRequest &req);
	HttpRequestParser(const HttpRequestParser &other);
	HttpRequestParser &operator=(const HttpRequestParser &other);
	~HttpRequestParser();

	PhaseState feed(const char *buf);
	bool isCompleted();

	class SyntaxError : public std::runtime_error
	{
		public:
		int status_code;
		SyntaxError(HttpStatusCode status_code)
			: std::runtime_error(getStatusMessage(status_code)),
			  status_code(status_code)
		{
		}
	};

	private:
	enum ConsumeResult
	{
		MACTCHED,
		NEED_MORE,
		INVALID
	};

	ConsumeResult consumeToken(const std::string &token);
	void storeField(const std::string &name, const std::string &value);

	void parse_METHOD_AND_SP();
	void parse_REQUEST_TARGET_AND_SP();
	void parse_HTTP_VERSION_AND_CRLF();
	void parse_FIELD_LINE_START();
	void parse_FIELD_LINE_NAME_AND_COLON();
	void parse_FIELD_LINE_VALUE_CRLF();
	void parse_BODY_START();
	void parse_BODY();

	HttpRequest &req;
	PhaseState phase;
	std::string tmpToken;  // temporary buffer before determination
	std::string tmpName;   // tmp buf for header. ex) Host:
	size_t contentLength;
};

bool isOws(char c);
int isPchar(std::string::const_iterator it, std::string::const_iterator end);

bool isTchar(unsigned char c);

#endif
