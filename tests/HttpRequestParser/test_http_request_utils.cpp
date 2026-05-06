#include "HttpRequestParser.hpp"
#include "../HttpRequestParser/test_http_request_utils.hpp"
#include <gtest/gtest.h>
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
