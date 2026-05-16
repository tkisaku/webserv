#ifndef __TEST_HTTP_REQUEST_UTILS_HPP__
#define __TEST_HTTP_REQUEST_UTILS_HPP__

#include <gtest/gtest.h>

#include <ostream>
#include <vector>

#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"

struct AssertSet
{
	std::string reqStr;
	HTTPRequestParser::PhaseState nextPhase;
};

class HTTPRequestParserBase : public ::testing::Test
{
	protected:
	HTTPRequest req;
	HTTPRequestParser req_p{req};
};

template <typename T>
class HTTPRequestParserFixture : public ::testing::TestWithParam<T>
{
	protected:
	HTTPRequest req;
	HTTPRequestParser req_p{req};
};

std::string escapeStr(const std::string& s);
void assertFeedingSet(HTTPRequestParser& req_p, const AssertSet& set);
void assertFeedingSets(HTTPRequestParser& req_p, std::vector<AssertSet> steps);

void advanceTo(HTTPRequestParser& p, HTTPRequestParser::PhaseState target);

void advanceToBody(HTTPRequestParser& p, size_t contentLength);

std::string readBodyFile(const std::string& path);

#endif
