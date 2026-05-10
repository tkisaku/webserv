#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

// HttpRequestBody owns req and req_p.  Each test advances to the required phase
// itself because the starting state differs (advanceTo vs advanceToBody(N)).
class HttpRequestBody : public HttpRequestParserBase
{
};

TEST_F(HttpRequestBody, NoContentLength)
{
	advanceTo(req_p, HttpRequestParser::PS_BODY_START);
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "");
}

TEST_F(HttpRequestBody, Complete)
{
	advanceToBody(req_p, 5);
	EXPECT_EQ(req_p.feed("hello"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "hello");
}

TEST_F(HttpRequestBody, Incomplete)
{
	advanceToBody(req_p, 5);
	AssertSet set = {"hel", HttpRequestParser::PS_BODY};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.body, "");
}

TEST_F(HttpRequestBody, FedInChunks)
{
	advanceToBody(req_p, 5);
	req_p.feed("he");
	req_p.feed("ll");
	EXPECT_EQ(req_p.feed("o"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "hello");
}

TEST_F(HttpRequestBody, ExactLengthTrimmed)
{
	advanceToBody(req_p, 3);
	EXPECT_EQ(req_p.feed("helloworld"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "hel");
}

TEST_F(HttpRequestBody, NonPrintable)
{
	advanceToBody(req_p, 4);
	const char data[] = {'\xFF', '\xFE', '\x0D', '\x0A'};
	std::string bin(data, sizeof(data));
	EXPECT_EQ(req_p.feed(bin.c_str()), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, bin);
}

TEST_F(HttpRequestBody, ZeroContentLength)
{
	advanceTo(req_p, HttpRequestParser::PS_FIELD_LINE_START);
	req_p.feed("Content-Length: 0\r\n");
	req_p.feed("\r\n");
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_COMPLETE);
}
