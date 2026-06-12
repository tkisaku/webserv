#include <gtest/gtest.h>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"

struct MethodParam
{
	std::string input;
	HTTPRequestParser::PhaseState expected_phase;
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

class HTTPRequestMethod : public HTTPRequestParserFixture<MethodParam>
{
};
class HTTPRequestMethodInvalid : public HTTPRequestParserFixture<InvalidMethodParam>
{
};

TEST_P(HTTPRequestMethod, Feed)
{
	const MethodParam& p = GetParam();
	AssertSet set = {p.input + " ", p.expected_phase};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.method, p.expected_result);
}

TEST_P(HTTPRequestMethodInvalid, ThrowsError)
{
	const InvalidMethodParam& p = GetParam();
	try
	{
		req_p.feed(p.input + " ");
		FAIL() << "Expected HTTPError";
	}
	catch (const HTTPError& e)
	{
		EXPECT_EQ(e.status_code(), p.expected_status_code);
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
	Valid, HTTPRequestMethod,
	::testing::Values(
		MethodParam{"GET", HTTPRequestParser::PS_REQUEST_TARGET_AND_SP, "GET"},
		MethodParam{"POST", HTTPRequestParser::PS_REQUEST_TARGET_AND_SP, "POST"},
		MethodParam{"DELETE", HTTPRequestParser::PS_REQUEST_TARGET_AND_SP, "DELETE"}),
	InputParamName<MethodParam>);

INSTANTIATE_TEST_SUITE_P(
	Invalid, HTTPRequestMethodInvalid,
	::testing::Values(
		InvalidMethodParam{"X", SC_BAD_REQUEST, "SingleChar"},
		InvalidMethodParam{"PUT", SC_BAD_REQUEST, "PUT"},
		InvalidMethodParam{"UNKOWN", SC_BAD_REQUEST, "UNKOWN"},
		InvalidMethodParam{"SOMETHING", SC_BAD_REQUEST, "SOMETHING"},
		InvalidMethodParam{" GET", SC_BAD_REQUEST, "SpaceBeforeMethod"}),
	[](const ::testing::TestParamInfo<InvalidMethodParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	Lowercase, HTTPRequestMethodInvalid,
	::testing::Values(
		InvalidMethodParam{"get", SC_BAD_REQUEST, "get"},
		InvalidMethodParam{"post", SC_BAD_REQUEST, "post"},
		InvalidMethodParam{"delete", SC_BAD_REQUEST, "delete"}),
	[](const ::testing::TestParamInfo<InvalidMethodParam>& info)
	{ return info.param.test_name; });

TEST(HTTPRequestMethod, Incomplete)
{
	HTTPRequest req;
	ServerConf conf;
	HTTPRequestParser req_p(req, conf);
	AssertSet set = {"GET", HTTPRequestParser::PS_METHOD_AND_SP};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.method, "");
}
