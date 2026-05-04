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

void assertFeedingByChar(HttpRequest &req, std::string reqStr,
						 HttpRequest::PhaseState nextPhase)
{
	if ((reqStr).empty()) return;
	HttpRequest::PhaseState prevPhase = req.phase;
	for (size_t i = 0; i < (reqStr).size(); i++)
	{
		std::string c(1, reqStr[i]);
		HttpRequest::PhaseState currentPhase = feed(req, c.c_str());
		if (i == (reqStr).size() - 1)
			EXPECT_EQ(currentPhase, nextPhase)
				<< "failed at char[" << i << "] of input: \"" << reqStr << "\"";
		else
			EXPECT_EQ(currentPhase, prevPhase)
				<< "failed at char[" << i << "] of input: \"" << reqStr << "\"";
	}
}

void assertFeeding(HttpRequest &req, std::vector<AssertSet> steps)
{
	for (const auto &step : steps)
		assertFeedingByChar(req, step.reqStr, step.nextPhase);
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

	assertFeeding(
		req,
		{
			{"GET", HttpRequest::PS_SPACEPS_BEFORE_REQ_TARGET},
			{" ", HttpRequest::PS_REQUEST_TARGET},
			{"/dummy-content.html", HttpRequest::PS_HTTP_VERSION},
			{" HTTP/1.0", HttpRequest::PS_REQUEST_LINE_CRLF},
			{"\r\n", HttpRequest::PS_FIELD_LINE_START},
			{"key: value\r\n", HttpRequest::PS_FIELD_LINE_CRLF},
			{"Content-Length: 4\r\n", HttpRequest::PS_FIELD_LINE_EXTRA_CRLF},
			{"\r\n", HttpRequest::PS_BODY_START},
			{body, HttpRequest::PS_COMPLETE},
		});

	EXPECT_EQ(req.method, Method::GET);
	EXPECT_EQ(req.path, "/dummy-content.html");
	EXPECT_EQ(req.httpVersion, "HTTP/1.0");
	EXPECT_EQ(getHeader(req, "key"), "value");
	EXPECT_EQ(getHeader(req, "Content-Length"), "4");
	EXPECT_EQ(req.body, body);
}
