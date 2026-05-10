#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"
#include "HttpStatusCode.hpp"

struct HttpVersionParam
{
	std::string input;
	HttpRequestParser::PhaseState expected_phase;
	std::string expected_version;
	const char* test_name;
};

struct HttpVersionErrorParam
{
	std::string input;
	int expected_status_code;
	const char* test_name;
};

void PrintTo(const HttpVersionParam& p, std::ostream* os)
{
	*os << "\"" << escapeStr(p.input) << "\"";
}

class HttpRequestHttpVersionTest
	: public HttpRequestParserFixture<HttpVersionParam>
{
protected:
	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_HTTP_VERSION_AND_CRLF);
	}
};

class HttpRequestHttpVersionErrorTest
	: public HttpRequestParserFixture<HttpVersionErrorParam>
{
protected:
	void SetUp() override
	{
		advanceTo(req_p, HttpRequestParser::PS_HTTP_VERSION_AND_CRLF);
	}
};

TEST_P(HttpRequestHttpVersionTest, Feed)
{
	const HttpVersionParam& p = GetParam();
	EXPECT_EQ(req_p.feed(p.input.c_str()), p.expected_phase);
	EXPECT_EQ(req.httpVersion, p.expected_version);
}

TEST_P(HttpRequestHttpVersionErrorTest, ThrowsError)
{
	const HttpVersionErrorParam& p = GetParam();
	try
	{
		req_p.feed(p.input.c_str());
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
	Valid, HttpRequestHttpVersionTest,
	::testing::Values(
		HttpVersionParam{"HTTP/1.0\r\n", HttpRequestParser::PS_FIELD_LINE_START,
						 "HTTP/1.0", "HTTP10"},
		HttpVersionParam{"HTTP/1.1\r\n", HttpRequestParser::PS_FIELD_LINE_START,
						 "HTTP/1.0", "HTTP11"}),
	[](const ::testing::TestParamInfo<HttpVersionParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	Incomplete, HttpRequestHttpVersionTest,
	::testing::Values(
		HttpVersionParam{"HTTP/1.0", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "",
						 "NoTerminator"},
		HttpVersionParam{"HTTP/1.0\r", HttpRequestParser::PS_HTTP_VERSION_AND_CRLF, "",
						 "PartialCRLF"}),
	[](const ::testing::TestParamInfo<HttpVersionParam>& info)
	{ return info.param.test_name; });

INSTANTIATE_TEST_SUITE_P(
	Invalid, HttpRequestHttpVersionErrorTest,
	::testing::Values(
		HttpVersionErrorParam{" HTTP/1.0\r\n", SC_BAD_REQUEST, "Additional_Space"},
		HttpVersionErrorParam{"\tHTTP/1.0\r\n", SC_BAD_REQUEST, "Tab"},
		HttpVersionErrorParam{"HTTP/0.9\r\n", SC_BAD_REQUEST, "Unsupported_0_9"},
		HttpVersionErrorParam{"\r\n", SC_BAD_REQUEST, "Empty"},
		HttpVersionErrorParam{"HTTP/2.0\r\n", SC_BAD_REQUEST, "Unsupported_2_0"},
		HttpVersionErrorParam{"HTTP/1.0\n", SC_BAD_REQUEST, "LFOnly"},
		HttpVersionErrorParam{"http/1.0\r\n", SC_BAD_REQUEST, "Lowercase"}),
	[](const ::testing::TestParamInfo<HttpVersionErrorParam>& info)
	{ return info.param.test_name; });
