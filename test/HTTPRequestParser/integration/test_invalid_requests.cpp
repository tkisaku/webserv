#include <gtest/gtest.h>

#include <vector>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

// GET /dummy-content.html HTTP/1.0
// key: value
//  Host:
TEST(HTTPRequestIntegration, Invalid)
{
	HTTPRequest req;
	ServerConf conf;
	HTTPRequestParser req_p(req, conf);

	assertFeedingSets(
		req_p, {
				   // request-line
				   {"GET ", HTTPRequestParser::PS_REQUEST_TARGET_AND_SP},
				   {"/dummy-content.html?q=running+shoes&color=red&size=10 ",
					HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF},
				   {"HTTP/1.0\r\n", HTTPRequestParser::PS_FIELD_LINE_START},
				   // field-line
				   {"k", HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
				   {"ey:", HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
				   {" value\r\n", HTTPRequestParser::PS_FIELD_LINE_START},
			   });
	try
	{
		req_p.feed(std::string(" Host:"));
	}
	catch (HTTPError &e)
	{
		EXPECT_EQ(e.status_code(), SC_BAD_REQUEST);
	}
};
