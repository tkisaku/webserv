#ifndef __TEST_HTTP_REQUEST_UTILS_HPP__
#define __TEST_HTTP_REQUEST_UTILS_HPP__

#include <gtest/gtest.h>

#include <ostream>
#include <vector>

#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"

struct AssertSet
{
	std::string reqStr;
	HttpRequestParser::PhaseState nextPhase;
};

class HttpRequestParserBase : public ::testing::Test
{
	protected:
	HttpRequest req;
	HttpRequestParser req_p{req};
};

template <typename T>
class HttpRequestParserFixture : public ::testing::TestWithParam<T>
{
	protected:
	HttpRequest req;
	HttpRequestParser req_p{req};
};

std::string escapeStr(const std::string& s);
void assertFeedingSet(HttpRequestParser& req_p, const AssertSet& set);
void assertFeedingSets(HttpRequestParser& req_p, std::vector<AssertSet> steps);

void advanceTo(HttpRequestParser& p, HttpRequestParser::PhaseState target);

void advanceToBody(HttpRequestParser& p, size_t contentLength);

std::string readBodyFile(const std::string& path);

#endif
