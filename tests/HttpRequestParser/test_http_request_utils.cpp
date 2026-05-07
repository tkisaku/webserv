#include "../HttpRequestParser/test_http_request_utils.hpp"

#include <gtest/gtest.h>

#include "HttpRequestParser.hpp"

void assertFeedingByChar(HttpRequestParser& req_p, const AssertSet& set)
{
	if (set.reqStr.empty()) return;
	HttpRequestParser::PhaseState prevPhase = req_p.getPhase();
	for (size_t i = 0; i < set.reqStr.size(); i++)
	{
		SCOPED_TRACE("char[" + std::to_string(i) + "] of \"" + set.reqStr +
					 "\"");
		std::string c(1, set.reqStr[i]);
		HttpRequestParser::PhaseState cur = req_p.feed(c.c_str());
		if (i == set.reqStr.size() - 1)
			ASSERT_EQ(cur, set.nextPhase);
		else
			ASSERT_EQ(cur, prevPhase);
	}
}

void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps)
{
	for (const auto& step : steps)
	{
		SCOPED_TRACE("step: \"" + step.reqStr + "\"");
		ASSERT_NO_FATAL_FAILURE(assertFeedingByChar(req_p, step));
	}
}
