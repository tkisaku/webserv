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

class HttpRequestMethodTest : public ::testing::TestWithParam<MethodParam>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};
};

TEST_P(HttpRequestMethodTest, Feed)
{
	const MethodParam& p = GetParam();
	AssertSet set = {p.input + " ", p.expected_phase};
	assertFeedingByChar(req_p, set);
	EXPECT_EQ(req.method, p.expected_result);
}

INSTANTIATE_TEST_SUITE_P(
	Valid, HttpRequestMethodTest,
	::testing::Values(
		MethodParam{"GET", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "GET"},
		MethodParam{"POST", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "POST"},
		MethodParam{"DELETE", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "DELETE"}),
	[](const ::testing::TestParamInfo<MethodParam>& info)
	{ return info.param.input; });

INSTANTIATE_TEST_SUITE_P(
	Invalid, HttpRequestMethodTest,
	::testing::Values(
		MethodParam{"X", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"PUT", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"UNKOWN", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"SOMETHING", HttpRequestParser::PS_ERROR, ""}),
	[](const ::testing::TestParamInfo<MethodParam>& info)
	{ return info.param.input; });

INSTANTIATE_TEST_SUITE_P(
	Lowercase, HttpRequestMethodTest,
	::testing::Values(
		MethodParam{"get", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"post", HttpRequestParser::PS_ERROR, ""},
		MethodParam{"delete", HttpRequestParser::PS_ERROR, ""}),
	[](const ::testing::TestParamInfo<MethodParam>& info)
	{ return info.param.input; });

TEST(HttpRequest, Method_Incomplete)
{
	HttpRequest req;
	HttpRequestParser req_p(req);
	AssertSet set = {"GET", HttpRequestParser::PS_METHOD_AND_SP};
	assertFeedingByChar(req_p, set);
	EXPECT_EQ(req.method, "");
}
