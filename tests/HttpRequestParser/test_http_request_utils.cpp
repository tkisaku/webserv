#include "../HttpRequestParser/test_http_request_utils.hpp"

#include <gtest/gtest.h>

#include "HttpRequestParser.hpp"
void assertFeedingByChar(HttpRequestParser &req_p, const AssertSet &set)
{
	if ((set.reqStr).empty()) return;
	HttpRequestParser::PhaseState prevPhase = req_p.getPhase();
	for (size_t i = 0; i < (set.reqStr).size(); i++)
	{
		std::string c(1, set.reqStr[i]);
		HttpRequestParser::PhaseState currentPhase = req_p.feed(c.c_str());
		if (i == (set.reqStr).size() - 1)
			EXPECT_EQ(currentPhase, set.nextPhase)
				<< "failed at char[" << i << "] of input: \"" << set.reqStr
				<< "\"";
		else
			EXPECT_EQ(currentPhase, prevPhase)
				<< "failed at char[" << i << "] of input: \"" << set.reqStr
				<< "\"";
	}
}

void assertFeedingSets(HttpRequestParser &req_p, std::vector<AssertSet> steps)
{
	for (const auto &step : steps) assertFeedingByChar(req_p, step);
}
