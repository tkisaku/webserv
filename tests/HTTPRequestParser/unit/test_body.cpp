#include <gtest/gtest.h>
#include <unistd.h>

#include <fstream>
#include <sstream>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPError.hpp"
#include "HTTPRequestParser.hpp"

// HTTPRequest destructor deletes the tmp file — no TearDown needed.
class HTTPRequestBody : public HTTPRequestParserBase
{
};

TEST_F(HTTPRequestBody, NoBodyForGet)
{
	advanceTo(req_p, HTTPRequestParser::PS_FIELD_LINE_VALUE_AND_CRLF);
	EXPECT_EQ(req_p.feed("\r\n\r\n"), HTTPRequestParser::PS_COMPLETE);
	EXPECT_TRUE(req.body.file_path().empty());
}

TEST_F(HTTPRequestBody, ZeroContentLength)
{
	req_p.feed("POST / HTTP/1.0\r\n");
	req_p.feed("Content-Length: 0\r\n");
	req_p.feed(
		"\r\n");  // consumes blank line → PS_BODY_START; tmpToken now empty
	EXPECT_EQ(req_p.feed("\r\n"), HTTPRequestParser::PS_COMPLETE);
	EXPECT_TRUE(req.body.file_path().empty());
}

TEST_F(HTTPRequestBody, Complete)
{
	advanceToBody(req_p, 5);
	EXPECT_EQ(req_p.feed("hello"), HTTPRequestParser::PS_COMPLETE);
	EXPECT_FALSE(req.body.file_path().empty());
	EXPECT_EQ(readBodyFile(req.body.file_path()), "hello");
}

TEST_F(HTTPRequestBody, Incomplete)
{
	advanceToBody(req_p, 5);
	AssertSet set = {"hel", HTTPRequestParser::PS_BODY};
	assertFeedingSet(req_p, set);
	EXPECT_FALSE(req.body.file_path().empty());
}

TEST_F(HTTPRequestBody, FedInChunks)
{
	advanceToBody(req_p, 5);
	req_p.feed("he");
	req_p.feed("ll");
	EXPECT_EQ(req_p.feed("o"), HTTPRequestParser::PS_COMPLETE);
	EXPECT_EQ(readBodyFile(req.body.file_path()), "hello");
}

TEST_F(HTTPRequestBody, ExactLengthTrimmed)
{
	advanceToBody(req_p, 3);
	EXPECT_EQ(req_p.feed("helloworld"), HTTPRequestParser::PS_COMPLETE);
	EXPECT_EQ(readBodyFile(req.body.file_path()), "hel");
}

// Binary data including a null byte is stored verbatim (would silently
// truncate if feed() used const char* instead of std::string)
TEST_F(HTTPRequestBody, NonPrintable)
{
	const char data[] = {'\xFF', '\x00', '\xFE', '\x0A'};
	std::string bin(data, sizeof(data));
	advanceToBody(req_p, bin.size());
	EXPECT_EQ(req_p.feed(bin), HTTPRequestParser::PS_COMPLETE);
	EXPECT_EQ(readBodyFile(req.body.file_path()), bin);
}

TEST_F(HTTPRequestBody, TmpFileExistsOnDisk)
{
	advanceToBody(req_p, 5);
	req_p.feed("hello");
	EXPECT_EQ(access(req.body.file_path().c_str(), F_OK), 0);
}

TEST_F(HTTPRequestBody, UniqueTmpPaths)
{
	HTTPRequest req2;
	ServerConf conf2;
	HTTPRequestParser req_p2(req2, conf2);

	advanceToBody(req_p, 3);
	req_p.feed("aaa");

	advanceToBody(req_p2, 3);
	req_p2.feed("bbb");

	EXPECT_NE(req.body.file_path(), req2.body.file_path());
	EXPECT_EQ(readBodyFile(req.body.file_path()), "aaa");
	EXPECT_EQ(readBodyFile(req2.body.file_path()), "bbb");
}

TEST_F(HTTPRequestBody, ExceedsMaxBodySize)
{
	std::ostringstream oss;
	oss << "POST / HTTP/1.0\r\nContent-Length: " << (MAX_CLIENT_MAX_BODY_SIZE + 1)
		<< "\r\n\r\n";
	EXPECT_THROW(req_p.feed(oss.str()), HTTPError);
}
