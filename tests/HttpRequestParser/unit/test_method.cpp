#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"

struct MethodParam
{
	std::string input;
	HttpRequestParser::PhaseState expected_phase;
	std::string expected_result;
};

struct InvalidMethodParam
{
	std::string input;
	int expected_status_code;
	const char* test_name;
};

template <typename T>
std::string InputParamName(const ::testing::TestParamInfo<T>& info)
{
	return info.param.input;
}

void PrintTo(const MethodParam& p, std::ostream* os)
{
	*os << "\"" << p.input << "\"";
}

void PrintTo(const InvalidMethodParam& p, std::ostream* os)
{
	*os << "\"" << p.input << "\"";
}

class HttpRequestMethod : public HttpRequestParserFixture<MethodParam>
{
};
class HttpRequestMethodInvalid : public HttpRequestParserFixture<InvalidMethodParam>
{
};

TEST_P(HttpRequestMethod, Feed)
{
	const MethodParam& p = GetParam();
	AssertSet set = {p.input + " ", p.expected_phase};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.method, p.expected_result);
}

TEST_P(HttpRequestMethodInvalid, ThrowsError)
{
	const InvalidMethodParam& p = GetParam();
	try
	{
		req_p.feed((p.input + " ").c_str());
		FAIL() << "Expected HttpRequestParser::Error";
	}
	catch (const HttpRequestParser::Error& e)
	{
		EXPECT_EQ(e.status_code, p.expected_status_code);
	}
	catch (const std::exception& e)
	{
		FAIL() << "Internal error: " << e.what();
	}
	catch (...)
	{
		FAIL() << "Internal error: unknown exception";
	}
}

INSTANTIATE_TEST_SUITE_P(
	Valid, HttpRequestMethod,
	::testing::Values(
		MethodParam{"GET", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "GET"},
		MethodParam{"POST", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "POST"},
		MethodParam{"DELETE", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "DELETE"}),
	InputParamName<MethodParam>);

INSTANTIATE_TEST_SUITE_P(
	Invalid, HttpRequestMethodInvalid,
	::testing::Values(
		InvalidMethodParam{"X", SC_BAD_REQUEST, "SingleChar"},
		InvalidMethodParam{"PUT", SC_BAD_REQUEST, "PUT"},
		InvalidMethodParam{"UNKOWN", SC_BAD_REQUEST, "UNKOWN"},
		InvalidMethodParam{"SOMETHING", SC_BAD_REQUEST, "SOMETHING"},
		InvalidMethodParam{" GET", SC_BAD_REQUEST, "SpaceBeforeMethod"}),
	[](const ::testing::TestParamInfo<InvalidMethodParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	Lowercase, HttpRequestMethodInvalid,
	::testing::Values(
		InvalidMethodParam{"get", SC_BAD_REQUEST, "get"},
		InvalidMethodParam{"post", SC_BAD_REQUEST, "post"},
		InvalidMethodParam{"delete", SC_BAD_REQUEST, "delete"}),
	[](const ::testing::TestParamInfo<InvalidMethodParam>& info)
	{ return info.param.test_name; });

TEST(HttpRequestMethod, Incomplete)
{
	HttpRequest req;
	HttpRequestParser req_p(req);
	AssertSet set = {"GET", HttpRequestParser::PS_METHOD_AND_SP};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.method, "");
}
