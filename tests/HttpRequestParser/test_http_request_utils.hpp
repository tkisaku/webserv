#ifndef __TEST_HTTP_REQUEST_UTILS_HPP__
#define __TEST_HTTP_REQUEST_UTILS_HPP__

#include <gtest/gtest.h>

#include <ostream>
#include <vector>

#include "HttpRequestParser.hpp"

struct AssertSet
{
	std::string reqStr;
	HttpRequestParser::PhaseState nextPhase;
};
void assertFeedingByChar(HttpRequestParser& req_p, const AssertSet& set);

void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps);

inline void advanceTo(HttpRequestParser& p,
					  HttpRequestParser::PhaseState target)
{
	struct Step
	{
		HttpRequestParser::PhaseState phase;
		const char* input;
	};

	static const Step steps[] = {
		{HttpRequestParser::PS_REQUEST_TARGET, "GET "},
		{HttpRequestParser::PS_HTTP_VERSION, "/ "},
		{HttpRequestParser::PS_FIELD_LINE_START, "HTTP/1.0\r\n"},
		{HttpRequestParser::PS_FIELD_LINE_NAME, "A"},
		{HttpRequestParser::PS_FIELD_LINE_VALUE, "Host: "},
		{HttpRequestParser::PS_BODY_START, "x\r\n\r\n"},
		{HttpRequestParser::PS_BODY, NULL},
	};

	for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++)
	{
		if (steps[i].phase > target) break;
		if (steps[i].input == NULL)
		{
			FAIL() << "advanceTo(PS_BODY) is not supported. "
					  "Use advanceToBody(p, contentLength) instead.";
			return;
		}
		p.feed(steps[i].input);
	}
}

inline void advanceToBody(HttpRequestParser& p, size_t contentLength)
{
	p.feed("GET / HTTP/1.0\r\n");

	std::ostringstream oss;
	oss << "Content-Length: " << contentLength << "\r\n\r\n";
	p.feed(oss.str().c_str());
}

#endif
