#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <unistd.h>
#include <vector>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"
#include "utils.hpp"


// POST /dummy-content.html HTTP/1.0
// key: value
// Content-Length: 4
//
// body
TEST(HttpRequestIntegration, Basic)
{
	HttpRequest req;
	HttpRequestParser req_p(req);

	assertFeedingSets(
		req_p,
		{
			// request-line
			{"POST ", HttpRequestParser::PS_REQUEST_TARGET_AND_SP},
			{"/dummy-content.html?q=running+shoes&color=red&size=10 ",
			 HttpRequestParser::PS_HTTP_VERSION_AND_CRLF},
			{"HTTP/1.0\r\n", HttpRequestParser::PS_FIELD_LINE_START},
			// field-line
			{"k", HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
			{"ey:", HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
			{" value\r\n", HttpRequestParser::PS_FIELD_LINE_START},
			{"C", HttpRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
			{"ontent-Length:", HttpRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
			{" 4\r\n", HttpRequestParser::PS_FIELD_LINE_START},
			{"\r\n", HttpRequestParser::PS_BODY_START},
			// body
			{"b", HttpRequestParser::PS_BODY},
			{"ody", HttpRequestParser::PS_COMPLETE},
		});

	EXPECT_EQ(req.method, "POST");
	EXPECT_EQ(req.path, "/dummy-content.html");
	EXPECT_EQ(req.queryStr, "q=running+shoes&color=red&size=10");
	EXPECT_EQ(req.httpVersion, "HTTP/1.0");
	EXPECT_EQ(req.headers.at("key"), "value");
	EXPECT_EQ(req.headers.at(toLower("Content-Length")), "4");
	EXPECT_EQ(readBodyFile(req.absolute_body_path), "body");

	unlink(req.absolute_body_path.c_str());
};
