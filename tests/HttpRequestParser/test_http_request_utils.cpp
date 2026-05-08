#include "../HttpRequestParser/test_http_request_utils.hpp"

#include <gtest/gtest.h>

#include "HttpRequestParser.hpp"

std::string escapeStr(const std::string& s)
{
	std::string out;
	for (size_t i = 0; i < s.size(); i++)
	{
		if (s[i] == '\r') out += "\\r";
		else if (s[i] == '\n') out += "\\n";
		else if (s[i] == '\t') out += "\\t";
		else out += s[i];
	}
	return out;
}

void assertFeedingSet(HttpRequestParser& req_p, const AssertSet& set)
{
	if (set.reqStr.empty()) return;
	HttpRequestParser::PhaseState cur = req_p.feed(set.reqStr.c_str());
	SCOPED_TRACE("string: \"" + escapeStr(set.reqStr) + "\"");
	ASSERT_EQ(cur, set.nextPhase);
}

void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps)
{
	for (const auto& step : steps)
		ASSERT_NO_FATAL_FAILURE(assertFeedingSet(req_p, step));
}
