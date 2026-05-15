#include <gtest/gtest.h>
#include <unistd.h>

#include <fstream>
#include <sstream>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpError.hpp"
#include "HttpRequestParser.hpp"

class HttpRequestBody : public HttpRequestParserBase
{
	protected:
	void TearDown()
	{
		if (!req.absolute_body_path.empty())
			unlink(req.absolute_body_path.c_str());
	}
};

TEST_F(HttpRequestBody, NoBodyForGet)
{
	advanceTo(req_p, HttpRequestParser::PS_BODY_START);
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_COMPLETE);
	EXPECT_TRUE(req.absolute_body_path.empty());
}

TEST_F(HttpRequestBody, ZeroContentLength)
{
	req_p.feed("POST / HTTP/1.0\r\n");
	req_p.feed("Content-Length: 0\r\n");
	req_p.feed(
		"\r\n");  // consumes blank line → PS_BODY_START; tmpToken now empty
	EXPECT_EQ(req_p.feed("\r\n"), HttpRequestParser::PS_COMPLETE);
	EXPECT_TRUE(req.absolute_body_path.empty());
}

TEST_F(HttpRequestBody, Complete)
{
	advanceToBody(req_p, 5);
	EXPECT_EQ(req_p.feed("hello"), HttpRequestParser::PS_COMPLETE);
	EXPECT_FALSE(req.absolute_body_path.empty());
	EXPECT_EQ(readBodyFile(req.absolute_body_path), "hello");
}

TEST_F(HttpRequestBody, Incomplete)
{
	advanceToBody(req_p, 5);
	AssertSet set = {"hel", HttpRequestParser::PS_BODY};
	assertFeedingSet(req_p, set);
	EXPECT_FALSE(req.absolute_body_path.empty());
}

TEST_F(HttpRequestBody, FedInChunks)
{
	advanceToBody(req_p, 5);
	req_p.feed("he");
	req_p.feed("ll");
	EXPECT_EQ(req_p.feed("o"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(readBodyFile(req.absolute_body_path), "hello");
}

TEST_F(HttpRequestBody, ExactLengthTrimmed)
{
	advanceToBody(req_p, 3);
	EXPECT_EQ(req_p.feed("helloworld"), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(readBodyFile(req.absolute_body_path), "hel");
}

// Binary data including a null byte is stored verbatim (would silently
// truncate if feed() used const char* instead of std::string)
TEST_F(HttpRequestBody, NonPrintable)
{
	const char data[] = {'\xFF', '\x00', '\xFE', '\x0A'};
	std::string bin(data, sizeof(data));
	advanceToBody(req_p, bin.size());
	EXPECT_EQ(req_p.feed(bin), HttpRequestParser::PS_COMPLETE);
	EXPECT_EQ(readBodyFile(req.absolute_body_path), bin);
}

TEST_F(HttpRequestBody, TmpFileExistsOnDisk)
{
	advanceToBody(req_p, 5);
	req_p.feed("hello");
	EXPECT_EQ(access(req.absolute_body_path.c_str(), F_OK), 0);
}

TEST_F(HttpRequestBody, UniqueTmpPaths)
{
	HttpRequest req2;
	HttpRequestParser req_p2(req2);

	advanceToBody(req_p, 3);
	req_p.feed("aaa");

	advanceToBody(req_p2, 3);
	req_p2.feed("bbb");

	EXPECT_NE(req.absolute_body_path, req2.absolute_body_path);
	EXPECT_EQ(readBodyFile(req.absolute_body_path), "aaa");
	EXPECT_EQ(readBodyFile(req2.absolute_body_path), "bbb");

	unlink(req2.absolute_body_path.c_str());
}

TEST_F(HttpRequestBody, ExceedsMaxBodySize)
{
	std::ostringstream oss;
	oss << "POST / HTTP/1.0\r\nContent-Length: " << (CLIENT_MAX_BODY_SIZE + 1)
		<< "\r\n\r\n";
	req_p.feed(oss.str());
	EXPECT_THROW(req_p.feed("x"), HttpError);
}
