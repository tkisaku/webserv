#include <gtest/gtest.h>

#include <vector>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

namespace
{
void validate(const std::string& token,
			  HttpRequestParser::PhaseState expected_phase,
			  const std::string& expected_result)
{
	HttpRequestParser req_p;
	advanceTo(req_p, HttpRequestParser::PS_HTTP_VERSION);

	EXPECT_EQ(req_p.feed(token.c_str()), expected_phase);
	const HttpRequest req = req_p.getHttpRequest();
	EXPECT_EQ(req.httpVersion, expected_result);
}
}  // namespace

TEST(HttpRequest, HttpVersion)
{
	validate("HTTP/1.0\r\n", HttpRequestParser::PS_FIELD_LINE_START,
			 "HTTP/1.0");
	validate("HTTP/1.0", HttpRequestParser::PS_HTTP_VERSION, "");
	validate("HTTP/1.1\r\n", HttpRequestParser::PS_ERROR, "");
	validate("HTTP/0.9\r\n", HttpRequestParser::PS_ERROR, "");
	validate("\r\n", HttpRequestParser::PS_ERROR, "");
}
