#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

// ── valid cases ──────────────────────────────────────────────────────────────

struct RequestTargetParam
{
	std::string input;
	HttpRequestParser::PhaseState expected_phase;
	std::string expected_path;
	std::string expected_query;
	const char* test_name;
};

void PrintTo(const RequestTargetParam& p, std::ostream* os)
{
	*os << "\"" << p.input << "\"";
}

class HttpRequestRequestTargetTest
	: public ::testing::TestWithParam<RequestTargetParam>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};

	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET_AND_SP);
	}
};

TEST_P(HttpRequestRequestTargetTest, Feed)
{
	const RequestTargetParam& p = GetParam();
	AssertSet set = {p.input, p.expected_phase};
	assertFeedingByChar(req_p, set);
	EXPECT_EQ(req.path, p.expected_path);
	EXPECT_EQ(req.queryStr, p.expected_query);
}

INSTANTIATE_TEST_SUITE_P(
	Basic, HttpRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "", "",
						   "IncompleteRoot"},
		RequestTargetParam{"/ ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/", "",
						   "Root"},
		RequestTargetParam{" / ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/", "",
						   "Root_OWS"},
		RequestTargetParam{"   / ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/", "",
						   "Root_MultiOWS"},
		RequestTargetParam{"/dummy.html ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/dummy.html", "", "File"},
		RequestTargetParam{"/dummy.com/fire.html ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/dummy.com/fire.html", "", "NestedPath"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	QueryString, HttpRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/path?key=value ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/path",
						   "key=value", "SingleParam"},
		RequestTargetParam{"/path?a=1&b=2 ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/path", "a=1&b=2", "MultiParam"},
		RequestTargetParam{"/? ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/", "",
						   "EmptyQuery"},
		RequestTargetParam{"/?search ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/",
						   "search", "KeyOnly"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	PctEncoded, HttpRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/path%20name ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/path%20name",
						   "", "PathEncoded"},
		RequestTargetParam{"/search?q=hello%20world ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/search",
						   "q=hello%20world", "QueryEncoded"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

// ── error cases ──────────────────────────────────────────────────────────────

class HttpRequestRequestTargetErrorTest
	: public ::testing::TestWithParam<std::pair<std::string, std::string>>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};

	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET_AND_SP);
	}
};

TEST_P(HttpRequestRequestTargetErrorTest, Feed)
{
	EXPECT_EQ(req_p.feed(GetParam().first.c_str()),
			  HttpRequestParser::PS_ERROR);
	EXPECT_EQ(req.path, "");
	EXPECT_EQ(req.queryStr, "");
}

INSTANTIATE_TEST_SUITE_P(
	Error, HttpRequestRequestTargetErrorTest,
	::testing::Values(
		std::make_pair("dummy.html ", "NoLeadingSlash"),
		std::make_pair("/path%GG ", "PctEncoded_InvalidHex"),
		std::make_pair("/path%2 ", "PctEncoded_Incomplete"),
		std::make_pair("/" + std::string(8192, 'a') + " ", "TooLong"),
		std::make_pair("/path#fragment ", "Fragment"),
		std::make_pair("/path[0] ", "SquareBracket"),
		std::make_pair("/path] ", "SquareBracketClose"),
		std::make_pair("/path\\file ", "Backslash"),
		std::make_pair("/path<tag> ", "AngleBracket"),
		std::make_pair("/path{var} ", "CurlyBrace"),
		std::make_pair("/path|pipe ", "Pipe"),
		std::make_pair("/path^caret ", "Caret"),
		std::make_pair("/path`tick ", "Backtick"),
		std::make_pair("/path?q=val#anchor ", "QueryFragment"),
		std::make_pair("/path?q=val[0] ", "QuerySquareBracket"),
		std::make_pair("/path?q=val\\ue ", "QueryBackslash")),
	[](const ::testing::TestParamInfo<std::pair<std::string, std::string>>&
		   info) { return info.param.second; });
