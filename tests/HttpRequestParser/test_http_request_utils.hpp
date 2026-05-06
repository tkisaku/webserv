#ifndef __TEST_HTTP_REQUEST_UTILS_HPP__
#define __TEST_HTTP_REQUEST_UTILS_HPP__

#include <vector>

#include "HttpRequestParser.hpp"

struct AssertSet
{
	std::string reqStr;
	HttpRequestParser::PhaseState nextPhase;
};
void assertFeedingByChar(HttpRequestParser &req_p, std::string reqStr,
						 HttpRequestParser::PhaseState nextPhase);

void assertFeeding(HttpRequestParser &req_p, std::vector<AssertSet> steps);

#endif
