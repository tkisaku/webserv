#include "../HttpRequestParser/test_http_request_utils.hpp"

#include <gtest/gtest.h>

#include "HttpRequestParser.hpp"

void assertFeedingSet(HttpRequestParser& req_p, const AssertSet& set)
{
	if (set.reqStr.empty()) return;
	HttpRequestParser::PhaseState cur = req_p.feed(set.reqStr.c_str());
	SCOPED_TRACE("string: \"" + set.reqStr + "\"");
	ASSERT_EQ(cur, set.nextPhase);
}

void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps)
{
	for (const auto& step : steps)
		ASSERT_NO_FATAL_FAILURE(assertFeedingSet(req_p, step));
}
