#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"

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
	: public HttpRequestParserFixture<RequestTargetParam>
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET_AND_SP);
	}
};

TEST_P(HttpRequestRequestTargetTest, Feed)
{
	const RequestTargetParam& p = GetParam();
	AssertSet set = {p.input, p.expected_phase};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.path, p.expected_path);
	EXPECT_EQ(req.queryStr, p.expected_query);
}

INSTANTIATE_TEST_SUITE_P(
	Basic, HttpRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/", HttpRequestParser::PS_REQUEST_TARGET_AND_SP, "",
						   "", "IncompleteRoot"},
		RequestTargetParam{"/ ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/", "", "Root"},
		RequestTargetParam{"/dummy.html ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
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
		RequestTargetParam{"/path?a=1&b=2 ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/path",
						   "a=1&b=2", "MultiParam"},
		RequestTargetParam{"/? ", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/", "", "EmptyQuery"},
		RequestTargetParam{"/?search ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "/",
						   "search", "KeyOnly"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	PctEncoded, HttpRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/path%20name ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/path%20name", "", "PathEncoded"},
		RequestTargetParam{"/search?q=hello%20world ",
						   HttpRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/search", "q=hello%20world", "QueryEncoded"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

// ── error cases ──────────────────────────────────────────────────────────────

struct RequestTargetErrorParam
{
	std::string input;
	int expected_status_code;
	const char* test_name;
};

class HttpRequestRequestTargetErrorTest
	: public HttpRequestParserFixture<RequestTargetErrorParam>
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET_AND_SP);
	}
};

TEST_P(HttpRequestRequestTargetErrorTest, ThrowsError)
{
	const RequestTargetErrorParam& p = GetParam();
	try
	{
		req_p.feed(p.input);
		FAIL() << "Expected HttpError";
	}
	catch (const HttpError& e)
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

// ── limit tests ──────────────────────────────────────────────────────────────

TEST(HttpRequestRequestTargetLimit, AtLimit)
{
	HttpRequest req;
	HttpRequestParser req_p(req);
	advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET_AND_SP);

	const std::string target =
		"/" + std::string(CLIENT_MAX_URI_SIZE - 1, 'a') + " ";
	EXPECT_EQ(req_p.feed(target), HttpRequestParser::PS_HTTP_VERSION_AND_CRLF);
}

TEST(HttpRequestRequestTargetLimit, OneOverLimit)
{
	HttpRequest req;
	HttpRequestParser req_p(req);
	advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET_AND_SP);

	const std::string target =
		"/" + std::string(CLIENT_MAX_URI_SIZE, 'a') + " ";
	try
	{
		req_p.feed(target);
		FAIL() << "Expected HttpError";
	}
	catch (const HttpError& e)
	{
		EXPECT_EQ(e.status_code, SC_URI_TOO_LONG);
	}
}

INSTANTIATE_TEST_SUITE_P(
	Error, HttpRequestRequestTargetErrorTest,
	::testing::Values(
		RequestTargetErrorParam{" / ", SC_BAD_REQUEST, "Root_Space"},
		RequestTargetErrorParam{"dummy.html ", SC_BAD_REQUEST,
								"NoLeadingSlash"},
		RequestTargetErrorParam{"/path%GG ", SC_BAD_REQUEST,
								"PctEncoded_InvalidHex"},
		RequestTargetErrorParam{"/path%2 ", SC_BAD_REQUEST,
								"PctEncoded_Incomplete"},
		RequestTargetErrorParam{"/" + std::string(8192, 'a') + " ",
								SC_URI_TOO_LONG, "TooLong"},
		RequestTargetErrorParam{"/path#fragment ", SC_BAD_REQUEST, "Fragment"},
		RequestTargetErrorParam{"/path[0] ", SC_BAD_REQUEST, "SquareBracket"},
		RequestTargetErrorParam{"/path] ", SC_BAD_REQUEST,
								"SquareBracketClose"},
		RequestTargetErrorParam{"/path\\file ", SC_BAD_REQUEST, "Backslash"},
		RequestTargetErrorParam{"/path<tag> ", SC_BAD_REQUEST, "AngleBracket"},
		RequestTargetErrorParam{"/path{var} ", SC_BAD_REQUEST, "CurlyBrace"},
		RequestTargetErrorParam{"/path|pipe ", SC_BAD_REQUEST, "Pipe"},
		RequestTargetErrorParam{"/path^caret ", SC_BAD_REQUEST, "Caret"},
		RequestTargetErrorParam{"/path`tick ", SC_BAD_REQUEST, "Backtick"},
		RequestTargetErrorParam{"/path?q=val#anchor ", SC_BAD_REQUEST,
								"QueryFragment"},
		RequestTargetErrorParam{"/path?q=val[0] ", SC_BAD_REQUEST,
								"QuerySquareBracket"},
		RequestTargetErrorParam{"/path?q=val\\ue ", SC_BAD_REQUEST,
								"QueryBackslash"}),
	[](const ::testing::TestParamInfo<RequestTargetErrorParam>& info)
	{ return info.param.test_name; });
