#include "HttpRequest.hpp"

#include <gtest/gtest.h>

#include <vector>

namespace
{
struct AssertSet
{
	std::string reqStr;
	HttpRequest::PhaseState nextPhase;
};

void assertFeeding(HttpRequest &req, std::string reqStr,
				   HttpRequest::PhaseState nextPhase)
{
	if ((reqStr).empty()) return;
	HttpRequest::PhaseState originPhase = req.phase();
	for (size_t i = 0; i < (reqStr).size(); i++)
	{
		HttpRequest::PhaseState currentPhase = req.feed(&(reqStr).c_str()[i]);
		if (i == (reqStr).size() - 1)
			EXPECT_EQ(currentPhase, nextPhase)
				<< "failed at char[" << i << "] of input: \"" << reqStr << "\"";
		else
			EXPECT_FALSE(currentPhase == originPhase)
				<< "failed at char[" << i << "] of input: \"" << reqStr << "\"";
	}
}

void feedByChar(HttpRequest &req, std::vector<AssertSet> steps)
{
	for (const auto &step : steps)
		assertFeeding(req, step.reqStr, step.nextPhase);
}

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

	feedByChar(req, {
						{"GET", HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET},
						{" ", HttpRequest::PS_REQUEST_TARGET},
						{"/dummy-content.html", HttpRequest::PS_HTTP_VERSION},
						{" HTTP/1.0", HttpRequest::PS_REQUEST_LINE_CRLF},
						{"\r\n", HttpRequest::PS_FIELD_LINE_START},
						{"key: value\r\n", HttpRequest::PS_FIELD_LINE_CRLF},
						{"Content-Length: 4\r\n",
						 HttpRequest::PS_FIELD_LINE_EXTRA_CRLF},
						{"\r\n", HttpRequest::PS_BODY_START},
						{body, HttpRequest::PS_COMPLETE},
					});

	EXPECT_EQ(req.method(), Method::GET);
	EXPECT_EQ(req.path(), "/dummy-content.html");
	EXPECT_EQ(req.httpVersion(), "HTTP/1.0");
	EXPECT_EQ(req.header("key"), "value");
	EXPECT_EQ(req.header("Content-Length"), "4");
	EXPECT_EQ(req.body(), body);
}
