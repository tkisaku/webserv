#include "HttpRequest.hpp"

#include <gtest/gtest.h>

#include <vector>

#include "utils.hpp"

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

	assertFeeding(req,
				  {
					  {"GET ", HttpRequest::PS_REQUEST_TARGET},
					  {"/dummy-content.html?q=running+shoes&color=red&size=10 ",
					   HttpRequest::PS_HTTP_VERSION},
					  {"HTTP/1.0\r\n", HttpRequest::PS_FIELD_LINE_START},
					  {"ke", HttpRequest::PS_FIELD_LINE_NAME},
					  {"y:", HttpRequest::PS_FIELD_LINE_VALUE},
					  {" value\r\n", HttpRequest::PS_FIELD_LINE_START},
					  {"Co", HttpRequest::PS_FIELD_LINE_NAME},
					  {"ntent-Length:", HttpRequest::PS_FIELD_LINE_VALUE},
					  {" 4\r\n", HttpRequest::PS_FIELD_LINE_START},
					  {"\r\n", HttpRequest::PS_BODY_START},
					  {body, HttpRequest::PS_COMPLETE},
				  });

	EXPECT_EQ(req.method, "GET");
	EXPECT_EQ(req.path, "/dummy-content.html");
	EXPECT_EQ(req.queryStr, "q=running+shoes&color=red&size=10");
	EXPECT_EQ(req.httpVersion, "HTTP/1.0");
	EXPECT_EQ(req.headers["key"], "value");
	EXPECT_EQ(req.headers[toLower("Content-Length")], "4");
	EXPECT_EQ(req.body, body);
}
