#include <gtest/gtest.h>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"

// ── valid cases ──────────────────────────────────────────────────────────────

struct RequestTargetParam
{
	std::string input;
	HTTPRequestParser::PhaseState expected_phase;
	std::string expected_path;
	std::string expected_query;
	const char* test_name;
};

void PrintTo(const RequestTargetParam& p, std::ostream* os)
{
	*os << "\"" << p.input << "\"";
}

class HTTPRequestRequestTargetTest
	: public HTTPRequestParserFixture<RequestTargetParam>
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_REQUEST_TARGET_AND_SP);
	}
};

TEST_P(HTTPRequestRequestTargetTest, Feed)
{
	const RequestTargetParam& p = GetParam();
	AssertSet set = {p.input, p.expected_phase};
	assertFeedingSet(req_p, set);
	EXPECT_EQ(req.path, p.expected_path);
	EXPECT_EQ(req.queryStr, p.expected_query);
}

INSTANTIATE_TEST_SUITE_P(
	Basic, HTTPRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/", HTTPRequestParser::PS_REQUEST_TARGET_AND_SP, "",
						   "", "IncompleteRoot"},
		RequestTargetParam{"/ ", HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/", "", "Root"},
		RequestTargetParam{"/dummy.html ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/dummy.html", "", "File"},
		RequestTargetParam{"/dummy.com/fire.html ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/dummy.com/fire.html", "", "NestedPath"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	QueryString, HTTPRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/path?key=value ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF, "/path",
						   "key=value", "SingleParam"},
		RequestTargetParam{"/path?a=1&b=2 ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF, "/path",
						   "a=1&b=2", "MultiParam"},
		RequestTargetParam{"/? ", HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/", "", "EmptyQuery"},
		RequestTargetParam{"/?search ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF, "/",
						   "search", "KeyOnly"}),
	[](const ::testing::TestParamInfo<RequestTargetParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	PctEncoded, HTTPRequestRequestTargetTest,
	::testing::Values(
		RequestTargetParam{"/path%20name ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF,
						   "/path%20name", "", "PathEncoded"},
		RequestTargetParam{"/search?q=hello%20world ",
						   HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF,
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

class HTTPRequestRequestTargetErrorTest
	: public HTTPRequestParserFixture<RequestTargetErrorParam>
{
	protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_REQUEST_TARGET_AND_SP);
	}
};

TEST_P(HTTPRequestRequestTargetErrorTest, ThrowsError)
{
	const RequestTargetErrorParam& p = GetParam();
	try
	{
		req_p.feed(p.input);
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

// ── limit tests ──────────────────────────────────────────────────────────────

TEST(HTTPRequestRequestTargetLimit, AtLimit)
{
	HTTPRequest req;
	ServerConf conf;
	HTTPRequestParser req_p(req, conf);
	advanceTo(req_p, HTTPRequestParser::PS_REQUEST_TARGET_AND_SP);

	const std::string target =
		"/" + std::string(CLIENT_MAX_URI_SIZE - 1, 'a') + " ";
	EXPECT_EQ(req_p.feed(target), HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF);
}

TEST(HTTPRequestRequestTargetLimit, OneOverLimit)
{
	HTTPRequest req;
	ServerConf conf;
	HTTPRequestParser req_p(req, conf);
	advanceTo(req_p, HTTPRequestParser::PS_REQUEST_TARGET_AND_SP);

	const std::string target =
		"/" + std::string(CLIENT_MAX_URI_SIZE, 'a') + " ";
	try
	{
		req_p.feed(target);
		FAIL() << "Expected HTTPError";
	}
	catch (const HTTPError& e)
	{
		EXPECT_EQ(e.status_code(), SC_URI_TOO_LONG);
	}
}

INSTANTIATE_TEST_SUITE_P(
	Error, HTTPRequestRequestTargetErrorTest,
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
