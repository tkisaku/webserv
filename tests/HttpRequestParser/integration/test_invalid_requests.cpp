#include <gtest/gtest.h>

#include <vector>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"
#include "utils.hpp"

// GET /dummy-content.html HTTP/1.0
// key: value
//  Host:
TEST(HttpRequestIntegration, Invalid)
{
	HttpRequest req;
	HttpRequestParser req_p(req);

	assertFeedingSets(
		req_p, {
				   // request-line
				   {"GET ", HttpRequestParser::PS_REQUEST_TARGET_AND_SP},
				   {"/dummy-content.html?q=running+shoes&color=red&size=10 ",
					HttpRequestParser::PS_HTTP_VERSION_AND_CRLF},
				   {"HTTP/1.0\r\n", HttpRequestParser::PS_FIELD_LINE_START},
				   // field-line
				   {"k", HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
				   {"ey:", HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
				   {" value\r\n", HttpRequestParser::PS_FIELD_LINE_START},
			   });
	try
	{
		req_p.feed(" Host:");
	}
	catch (HttpRequestParser::Error &e)
	{
		EXPECT_EQ(e.status_code, SC_BAD_REQUEST);
	}
};
