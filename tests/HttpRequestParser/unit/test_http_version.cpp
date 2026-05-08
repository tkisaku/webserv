#include <gtest/gtest.h>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"

struct HttpVersionParam
{
	std::string input;
	HttpRequestParser::PhaseState expected_phase;
	std::string expected_version;
	const char* test_name;
};

void PrintTo(const HttpVersionParam& p, std::ostream* os)
{
	*os << "\"" << escapeStr(p.input) << "\"";
}

class HttpRequestHttpVersionTest
	: public ::testing::TestWithParam<HttpVersionParam>
{
protected:
	HttpRequest req;
	HttpRequestParser req_p{req};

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

INSTANTIATE_TEST_SUITE_P(
	Valid, HttpRequestHttpVersionTest,
	::testing::Values(
		HttpVersionParam{"HTTP/1.0\r\n", HttpRequestParser::PS_FIELD_LINE_START,
						 "HTTP/1.0", "HTTP10"},
		HttpVersionParam{" HTTP/1.0\r\n",
						 HttpRequestParser::PS_FIELD_LINE_START, "HTTP/1.0",
						 "OWS_Space"},
		HttpVersionParam{"\tHTTP/1.0\r\n",
						 HttpRequestParser::PS_FIELD_LINE_START, "HTTP/1.0",
						 "OWS_Tab"}),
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
	Invalid, HttpRequestHttpVersionTest,
	::testing::Values(
		HttpVersionParam{"HTTP/1.1\r\n", HttpRequestParser::PS_ERROR, "",
						 "Unsupported_1_1"},
		HttpVersionParam{"HTTP/0.9\r\n", HttpRequestParser::PS_ERROR, "",
						 "Unsupported_0_9"},
		HttpVersionParam{"\r\n", HttpRequestParser::PS_ERROR, "", "Empty"},
		HttpVersionParam{"HTTP/2.0\r\n", HttpRequestParser::PS_ERROR, "",
						 "Unsupported_2_0"},
		HttpVersionParam{"HTTP/1.0\n", HttpRequestParser::PS_ERROR, "",
						 "LFOnly"},
		HttpVersionParam{"http/1.0\r\n", HttpRequestParser::PS_ERROR, "",
						 "Lowercase"}),
	[](const ::testing::TestParamInfo<HttpVersionParam>& info)
	{ return info.param.test_name; });
