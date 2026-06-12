#include <gtest/gtest.h>

#include "../tests/HTTPRequestParser/test_http_request_utils.hpp"
#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPError.hpp"
#include "HTTPStatusCode.hpp"
#include "utils.hpp"

struct HTTPVersionParam
{
	std::string input;
	HTTPRequestParser::PhaseState expected_phase;
	std::string expected_version;
	const char* test_name;
};

struct HTTPVersionErrorParam
{
	std::string input;
	int expected_status_code;
	const char* test_name;
};

void PrintTo(const HTTPVersionParam& p, std::ostream* os)
{
	*os << "\"" << escape_crlf(p.input) << "\"";
}

class HTTPRequestHTTPVersionTest
	: public HTTPRequestParserFixture<HTTPVersionParam>
{
protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF);
	}
};

class HTTPRequestHTTPVersionErrorTest
	: public HTTPRequestParserFixture<HTTPVersionErrorParam>
{
protected:
	void SetUp() override
	{
		advanceTo(req_p, HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF);
	}
};

TEST_P(HTTPRequestHTTPVersionTest, Feed)
{
	const HTTPVersionParam& p = GetParam();
	EXPECT_EQ(req_p.feed(p.input), p.expected_phase);
	EXPECT_EQ(req.httpVersion, p.expected_version);
}

TEST_P(HTTPRequestHTTPVersionErrorTest, ThrowsError)
{
	const HTTPVersionErrorParam& p = GetParam();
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

INSTANTIATE_TEST_SUITE_P(
	Valid, HTTPRequestHTTPVersionTest,
	::testing::Values(
		HTTPVersionParam{"HTTP/1.0\r\n", HTTPRequestParser::PS_FIELD_LINE_START,
						 "HTTP/1.0", "HTTP10"},
		HTTPVersionParam{"HTTP/1.1\r\n", HTTPRequestParser::PS_FIELD_LINE_START,
						 "HTTP/1.0", "HTTP11"}),
	[](const ::testing::TestParamInfo<HTTPVersionParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	Incomplete, HTTPRequestHTTPVersionTest,
	::testing::Values(
		HTTPVersionParam{"HTTP/1.0", HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF, "",
						 "NoTerminator"},
		HTTPVersionParam{"HTTP/1.0\r", HTTPRequestParser::PS_HTTP_VERSION_AND_CRLF, "",
						 "PartialCRLF"}),
	[](const ::testing::TestParamInfo<HTTPVersionParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	Invalid, HTTPRequestHTTPVersionErrorTest,
	::testing::Values(
		HTTPVersionErrorParam{" HTTP/1.0\r\n", SC_BAD_REQUEST, "Additional_Space"},
		HTTPVersionErrorParam{"\tHTTP/1.0\r\n", SC_BAD_REQUEST, "Tab"},
		HTTPVersionErrorParam{"HTTP/0.9\r\n", SC_BAD_REQUEST, "Unsupported_0_9"},
		HTTPVersionErrorParam{"\r\n", SC_BAD_REQUEST, "Empty"},
		HTTPVersionErrorParam{"HTTP/2.0\r\n", SC_BAD_REQUEST, "Unsupported_2_0"},
		HTTPVersionErrorParam{"HTTP/1.0\n", SC_BAD_REQUEST, "LFOnly"},
		HTTPVersionErrorParam{"http/1.0\r\n", SC_BAD_REQUEST, "Lowercase"}),
	[](const ::testing::TestParamInfo<HTTPVersionErrorParam>& info)
	{ return info.param.test_name; });
