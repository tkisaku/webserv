#include "HttpRequest.hpp"

#include <gtest/gtest.h>

#include <iterator>
#include <utility>
#include <vector>

namespace
{
struct AssertSet
{
	std::string reqStr;
	HttpRequest::PhaseState idealPhase;
};
void assertFeeding(HttpRequest &req, std::string reqStr,
				   HttpRequest::PhaseState idealPhase)
{
	if ((reqStr).empty()) return;

	HttpRequest::PhaseState originPhase = req.phase();
	for (size_t i = 0; i < (reqStr).size(); i++)
	{
		HttpRequest::PhaseState currentPhase =
			req.feed(&(reqStr).c_str()[i], 1);
		if (i == (reqStr).size() - 1)
			EXPECT_EQ(currentPhase, idealPhase);
		else
			EXPECT_FALSE(currentPhase == originPhase);
	}
}
std::string crlf_str = "\r\n";
std::string space_str = " ";
}  // namespace

// GET /dummy-content.html HTTP/1.0
// key: value
// Content-Length: 4
//
// body
TEST(HttpRequestTest, Basic)
{
	HttpRequest req;

	std::string body = "body";

	assertFeeding(req, "GET", HttpRequest::PS_METHOD);
	assertFeeding(req, space_str, HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET);
	assertFeeding(req, "/dummy-content.html", HttpRequest::PS_REQUEST_TARGET);
	assertFeeding(req, space_str, HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, "HTTP/1.0", HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, crlf_str, HttpRequest::PS_REQUEST_LINE_CRLF);
	assertFeeding(req, "key", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " value", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, "Content-Length", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " 4", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_EXTRA_CRLF);
	assertFeeding(req, body, HttpRequest::PS_COMPLETE);

	EXPECT_EQ(req.method(), Method::GET);
	EXPECT_EQ(req.path(), "/dummy-content.html");
	EXPECT_EQ(req.httpVersion(), "HTTP/1.0");
	EXPECT_EQ(req.header("key"), "value");
	EXPECT_EQ(req.header("Content-Length"), "4");
	EXPECT_EQ(req.body(), body);
}

// GET /index.html HTTP/1.0
// Host: localhost
//
TEST(HttpRequestTest, GetNoBody)
{
	HttpRequest req;

	assertFeeding(req, "GET", HttpRequest::PS_METHOD);
	assertFeeding(req, space_str, HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET);
	assertFeeding(req, "/index.html", HttpRequest::PS_REQUEST_TARGET);
	assertFeeding(req, space_str, HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, "HTTP/1.0", HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, crlf_str, HttpRequest::PS_REQUEST_LINE_CRLF);
	assertFeeding(req, "Host", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " localhost", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, crlf_str, HttpRequest::PS_COMPLETE);

	EXPECT_EQ(req.method(), Method::GET);
	EXPECT_EQ(req.path(), "/index.html");
	EXPECT_EQ(req.httpVersion(), "HTTP/1.0");
	EXPECT_EQ(req.header("Host"), "localhost");
	EXPECT_EQ(req.body(), "");
}

// POST /submit HTTP/1.0
// Content-Length: 11
//
// hello=world
TEST(HttpRequestTest, PostWithBody)
{
	HttpRequest req;

	std::string body = "hello=world";

	assertFeeding(req, "POST", HttpRequest::PS_METHOD);
	assertFeeding(req, space_str, HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET);
	assertFeeding(req, "/submit", HttpRequest::PS_REQUEST_TARGET);
	assertFeeding(req, space_str, HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, "HTTP/1.0", HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, crlf_str, HttpRequest::PS_REQUEST_LINE_CRLF);
	assertFeeding(req, "Content-Length", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " 11", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_EXTRA_CRLF);
	assertFeeding(req, body, HttpRequest::PS_COMPLETE);

	EXPECT_EQ(req.method(), Method::POST);
	EXPECT_EQ(req.path(), "/submit");
	EXPECT_EQ(req.httpVersion(), "HTTP/1.0");
	EXPECT_EQ(req.header("Content-Length"), "11");
	EXPECT_EQ(req.body(), body);
}

// DELETE /resource/42 HTTP/1.0
//
TEST(HttpRequestTest, DeleteNoHeaders)
{
	HttpRequest req;

	assertFeeding(req, "DELETE", HttpRequest::PS_METHOD);
	assertFeeding(req, space_str, HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET);
	assertFeeding(req, "/resource/42", HttpRequest::PS_REQUEST_TARGET);
	assertFeeding(req, space_str, HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, "HTTP/1.0", HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, crlf_str, HttpRequest::PS_REQUEST_LINE_CRLF);
	assertFeeding(req, crlf_str, HttpRequest::PS_COMPLETE);

	EXPECT_EQ(req.method(), Method::DELETE);
	EXPECT_EQ(req.path(), "/resource/42");
	EXPECT_EQ(req.body(), "");
}

// GET /search?q=test&lang=en HTTP/1.0
//
TEST(HttpRequestTest, QueryString)
{
	HttpRequest req;

	assertFeeding(req, "GET", HttpRequest::PS_METHOD);
	assertFeeding(req, space_str, HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET);
	assertFeeding(req, "/search?q=test&lang=en",
				  HttpRequest::PS_REQUEST_TARGET);
	assertFeeding(req, space_str, HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, "HTTP/1.0", HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, crlf_str, HttpRequest::PS_REQUEST_LINE_CRLF);
	assertFeeding(req, crlf_str, HttpRequest::PS_COMPLETE);

	EXPECT_EQ(req.method(), Method::GET);
	EXPECT_EQ(req.path(), "/search");
	EXPECT_EQ(req.queryStr(), "q=test&lang=en");
}

// GET /page HTTP/1.0
// Host: example.com
// Accept: text/html
// Connection: close
//
TEST(HttpRequestTest, MultipleHeaders)
{
	HttpRequest req;

	assertFeeding(req, "GET", HttpRequest::PS_METHOD);
	assertFeeding(req, space_str, HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET);
	assertFeeding(req, "/page", HttpRequest::PS_REQUEST_TARGET);
	assertFeeding(req, space_str, HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, "HTTP/1.0", HttpRequest::PS_HTTP_VERSION);
	assertFeeding(req, crlf_str, HttpRequest::PS_REQUEST_LINE_CRLF);
	assertFeeding(req, "Host", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " example.com", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, "Accept", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " text/html", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, "Connection", HttpRequest::PS_FIELD_LINE_NAME);
	assertFeeding(req, ":", HttpRequest::PS_FIELD_LINE_COLON);
	assertFeeding(req, " close", HttpRequest::PS_FIELD_LINE_VALUE);
	assertFeeding(req, crlf_str, HttpRequest::PS_FIELD_LINE_CRLF);
	assertFeeding(req, crlf_str, HttpRequest::PS_COMPLETE);

	EXPECT_EQ(req.method(), Method::GET);
	EXPECT_EQ(req.path(), "/page");
	EXPECT_EQ(req.header("Host"), "example.com");
	EXPECT_EQ(req.header("Accept"), "text/html");
	EXPECT_EQ(req.header("Connection"), "close");
}

TEST(HttpRequestTest, InvalidMethodError)
{
	HttpRequest req;

	assertFeeding(req, "INVALID", HttpRequest::PS_ERROR);

	EXPECT_EQ(req.phase(), HttpRequest::PS_ERROR);
	EXPECT_NE(req.errorCode(), 0);
}
