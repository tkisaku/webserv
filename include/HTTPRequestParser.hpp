#ifndef HTTP_REQUEST_PARSER_HPP
#define HTTP_REQUEST_PARSER_HPP

#include <fstream>
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "HTTPError.hpp"
#include "HTTPRequest.hpp"
#include "HTTPStatusCode.hpp"
#define CRLF "\r\n"

const size_t CLIENT_MAX_URI_SIZE = 8 * 1024;			// 8KB
const size_t CLIENT_MAX_HEADER_SIZE = 8 * 1024;			// 8KB
const size_t CLIENT_MAX_BODY_SIZE = 100 * 1024 * 1024;	// 100MB

static const std::string	PhaseStateString[] = {
	"PS_METHOD_AND_SP",
	"PS_REQUEST_TARGET_AND_SP",
	"PS_HTTP_VERSION_AND_CRLF",
	"PS_FIELD_LINE_START",
	"PS_FIELD_LINE_NAME_AND_COLON",
	"PS_FIELD_LINE_VALUE_AND_CRLF",
	"PS_BODY_START",
	"PS_BODY",
	"PS_COMPLETE"
};

class HTTPRequestParser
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
	

	HTTPRequestParser(HTTPRequest &req);
	~HTTPRequestParser();

	PhaseState feed(const std::string &data);
	bool isCompleted();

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

	HTTPRequest &req;
	PhaseState phase;
	std::string tmpToken;  // temporary buffer before determination
	std::string tmpName;   // tmp buf for header. ex) Host:

	// field-line
	size_t written_header_size;
	 
	// body
	std::ofstream ofs;
	size_t written_body_size;
	size_t contentLength;
};

bool isOws(char c);
int isPchar(std::string::const_iterator it, std::string::const_iterator end);
bool isTchar(unsigned char c);

#endif
