#include "HttpRequestParser.hpp"

#include <gtest/gtest.h>

#include <vector>

#include "utils.hpp"

namespace
{
struct AssertSet
{
	std::string reqStr;
	HttpRequestParser::PhaseState nextPhase;
};

void assertFeedingByChar(HttpRequestParser &req_p, std::string reqStr,
						 HttpRequestParser::PhaseState nextPhase)
{
	if ((reqStr).empty()) return;
	HttpRequestParser::PhaseState prevPhase = req_p.getPhase();
	for (size_t i = 0; i < (reqStr).size(); i++)
	{
		std::string c(1, reqStr[i]);
		HttpRequestParser::PhaseState currentPhase = req_p.feed(c.c_str());
		if (i == (reqStr).size() - 1)
			EXPECT_EQ(currentPhase, nextPhase)
				<< "failed at char[" << i << "] of input: \"" << reqStr << "\"";
		else
			EXPECT_EQ(currentPhase, prevPhase)
				<< "failed at char[" << i << "] of input: \"" << reqStr << "\"";
	}
}

void assertFeeding(HttpRequestParser &req_p, std::vector<AssertSet> steps)
{
	for (const auto &step : steps)
		assertFeedingByChar(req_p, step.reqStr, step.nextPhase);
}

}  // namespace

// GET /dummy-content.html HTTP/1.0
// key: value
// Content-Length: 4
//
// body
TEST(HttpRequest, Basic)
{
	HttpRequestParser req_p;
	std::string body = "body";

	assertFeeding(req_p,
				  {
					  // request-line
					  {"GET ", HttpRequestParser::PS_REQUEST_TARGET},
					  {"/dummy-content.html?q=running+shoes&color=red&size=10 ",
					   HttpRequestParser::PS_HTTP_VERSION},
					  {"HTTP/1.0\r\n", HttpRequestParser::PS_FIELD_LINE_START},
					  // field-line
					  {"ke", HttpRequestParser::PS_FIELD_LINE_NAME},
					  {"y:", HttpRequestParser::PS_FIELD_LINE_VALUE},
					  {" value\r\n", HttpRequestParser::PS_FIELD_LINE_START},
					  {"Co", HttpRequestParser::PS_FIELD_LINE_NAME},
					  {"ntent-Length:", HttpRequestParser::PS_FIELD_LINE_VALUE},
					  {" 4\r\n", HttpRequestParser::PS_FIELD_LINE_START},
					  {"\r\n", HttpRequestParser::PS_BODY_START},
					  // body
					  {body, HttpRequestParser::PS_COMPLETE},
				  });

	const HttpRequest req = req_p.getHttpRequest();
	EXPECT_EQ(req.method, "GET");
	EXPECT_EQ(req.path, "/dummy-content.html");
	EXPECT_EQ(req.queryStr, "q=running+shoes&color=red&size=10");
	EXPECT_EQ(req.httpVersion, "HTTP/1.0");
	EXPECT_EQ(req.headers.at("key"), "value");
	EXPECT_EQ(req.headers.at(toLower("Content-Length")), "4");
	EXPECT_EQ(req.body, body);
};
