#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

struct MethodParam
{
	std::string input;
	HttpRequestParser::PhaseState expected_phase;
	std::string expected_result;
};

void PrintTo(const MethodParam& p, std::ostream* os)
{
	*os << "\"" << p.input << "\"";
}

class HttpRequestMethod : public ::testing::TestWithParam<MethodParam>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};
};

TEST_P(HttpRequestMethod, Feed)
{
	const MethodParam& p = GetParam();
	AssertSet set = {p.input + " ", p.expected_phase};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.method, p.expected_result);
}

INSTANTIATE_TEST_SUITE_P(
	Valid, HttpRequestMethod,
	::testing::Values(
		MethodParam{"GET", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "GET"},
		MethodParam{"POST", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "POST"},
		MethodParam{"DELETE", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "DELETE"}),
	[](const ::testing::TestParamInfo<MethodParam>& info)
	{ return info.param.input; });

INSTANTIATE_TEST_SUITE_P(
	Invalid, HttpRequestMethod,
	::testing::Values(
		MethodParam{"X", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"PUT", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"UNKOWN", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"SOMETHING", HttpRequestParser::PS_ERROR, ""}),
	[](const ::testing::TestParamInfo<MethodParam>& info)
	{ return info.param.input; });

INSTANTIATE_TEST_SUITE_P(
	Lowercase, HttpRequestMethod,
	::testing::Values(
		MethodParam{"get", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"post", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"delete", HttpRequestParser::PS_ERROR, ""}),
	[](const ::testing::TestParamInfo<MethodParam>& info)
	{ return info.param.input; });

TEST(HttpRequestMethod, Incomplete)
{
	HttpRequest req;
	HttpRequestParser req_p(req);
	AssertSet set = {"GET", HttpRequestParser::PS_METHOD_AND_SP};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.method, "");
}
