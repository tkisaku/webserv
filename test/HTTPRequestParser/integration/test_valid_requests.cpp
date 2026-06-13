#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <vector>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"
#include "utils.hpp"

// POST /dummy-content.html HTTP/1.0
// key: value
// Content-Length: 4
//
// body
TEST(HTTPRequestIntegration, Basic)
{
	HTTPRequest req;
	ServerConf conf;
	HTTPRequestParser req_p(req, conf);

	assertFeedingSets(
		req_p,
		{
			// request-line
			{"POST ", HTTPRequestParser::PS_REQUEST_TARGET_AND_SP},
			{"/dummy-content.html?q=running+shoes&color=red&size=10 ",
			 HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF},
			{"HTTP/1.0\r\n", HTTPRequestParser::PS_FIELD_LINE_START},
			// field-line
			{"k", HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
			{"ey:", HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
			{" value\r\n", HTTPRequestParser::PS_FIELD_LINE_START},
			{"C", HTTPRequestParser::PS_FIELD_LINE_NAME_AND_COLON},
			{"ontent-Length:", HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF},
			{" 4\r\n", HTTPRequestParser::PS_FIELD_LINE_START},
			{"\r\n", HTTPRequestParser::PS_BODY},
			// body
			{"b", HTTPRequestParser::PS_BODY},
			{"ody", HTTPRequestParser::PS_COMPLETE},
		});

	EXPECT_EQ(req.method, "POST");
	EXPECT_EQ(req.path, "/dummy-content.html");
	EXPECT_EQ(req.query_str, "q=running+shoes&color=red&size=10");
	EXPECT_EQ(req.http_version, "HTTP/1.0");
	EXPECT_EQ(req.headers.at("key"), "value");
	EXPECT_EQ(req.headers.at(toLower("Content-Length")), "4");
	EXPECT_EQ(readBodyFile(req.body.file_path()), "body");
	// req destructor deletes the tmp file
};
