#ifndef HTTP_RESPONSE
#define HTTP_RESPONSE
#include <fstream>
#include <string>
#include <vector>

#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "Logger.hpp"
#include "TempFile.hpp"

class HTTPResponse
{
public:
	HTTPResponse() : status_code(SC_OK), is_sent_before_body_(false), body_ifs_() {}
	HTTPStatusCode           status_code;
	std::vector<std::string> headers;
	TempFile                 body;
	std::string              get_next_buffer(void);

private:
	bool          is_sent_before_body_;
	std::ifstream body_ifs_;
};

#endif
