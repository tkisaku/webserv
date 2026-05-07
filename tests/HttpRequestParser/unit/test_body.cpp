#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

// BodyFixture owns req and req_p.  Each test advances to the required phase
// itself because the starting state differs (advanceTo vs advanceToBody(N)).
class BodyFixture : public ::testing::Test
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};
};

TEST_F(BodyFixture, Body_NoContentLength)
{
	// Without a Content-Length header the request is complete after headers
	advanceTo(req_p, HttpRequestParser::PS_BODY_START);
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "");
}

TEST_F(BodyFixture, Body_Complete)
{
	// Exactly Content-Length bytes → PS_COMPLETE, body set verbatim
	advanceToBody(req_p, 5);
	EXPECT_EQ(req_p.feed("hello"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "hello");
}

TEST_F(BodyFixture, Body_Incomplete)
{
	// Fewer bytes than Content-Length → stays in PS_BODY waiting for more
	advanceToBody(req_p, 5);
	AssertSet set = {"hel", HttpRequestParser::PS_BODY};
	assertFeedingByChar(req_p, set);
	EXPECT_EQ(req.body, "");
}

TEST_F(BodyFixture, Body_FedInChunks)
{
	// Body arriving in multiple feed() calls must assemble correctly
	advanceToBody(req_p, 5);
	req_p.feed("he");
	req_p.feed("ll");
	EXPECT_EQ(req_p.feed("o"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "hello");
}

TEST_F(BodyFixture, Body_ExactLength_Trimmed)
{
	// Only the first Content-Length bytes are captured; any surplus is ignored
	advanceToBody(req_p, 3);
	EXPECT_EQ(req_p.feed("helloworld"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, "hel");
}

TEST_F(BodyFixture, Body_NonPrintable)
{
	// Body may contain non-printable bytes as long as there is no NUL
	advanceToBody(req_p, 4);
	const char data[] = {'\xFF', '\xFE', '\x0D', '\x0A'};
	std::string bin(data, sizeof(data));
	EXPECT_EQ(req_p.feed(bin.c_str()), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(req.body, bin);
}

TEST_F(BodyFixture, Body_ZeroContentLength)
{
	// Content-Length: 0 is parsed without error at field-line level but
	// parse_BODY_START treats contentLength == 0 as an error (current behaviour)
	advanceTo(req_p, HttpRequestParser::PS_FIELD_LINE_START);
	req_p.feed("Content-Length: 0\r\n");
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_ERROR);
}
