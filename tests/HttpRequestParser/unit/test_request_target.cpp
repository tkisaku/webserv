#include <gtest/gtest.h>

#include <vector>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"

namespace
{
void validate(const std::string& token,
			  HttpRequestParser::PhaseState expected_phase,
			  const std::string& expected_path,
			  const std::string& expected_query)
{
	HttpRequestParser req_p;

	advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET);
	AssertSet set = {token, expected_phase};
	assertFeedingByChar(req_p, set);

	const HttpRequest req = req_p.getHttpRequest();
	EXPECT_EQ(req.path, expected_path);
	EXPECT_EQ(req.queryStr, expected_query);
}

void validate_error(const std::string& token)
{
	HttpRequestParser req_p;

	advanceTo(req_p, HttpRequestParser::PS_REQUEST_TARGET);
	EXPECT_EQ(req_p.feed(token.c_str()), HttpRequestParser::PS_ERROR);
	const HttpRequest req = req_p.getHttpRequest();
	EXPECT_EQ(req.path, "");
	EXPECT_EQ(req.queryStr, "");
}

}  // namespace

TEST(HttpRequest, RequestTarget)
{
	static const std::string sp = " ";
	// std::string path;
	// path = "";
	validate("/", HttpRequestParser::PS_REQUEST_TARGET, "",
			 "");  // will not process
	// space
	validate("/" + sp, HttpRequestParser::PS_HTTP_VERSION, "/", "");
	validate(" /" + sp, HttpRequestParser::PS_HTTP_VERSION, "/", "");
	validate("   /" + sp, HttpRequestParser::PS_HTTP_VERSION, "/", "");
	// with path
	validate("/dummy.html" + sp, HttpRequestParser::PS_HTTP_VERSION,
			 "/dummy.html", "");
	validate("/dummy.com/fire.html" + sp, HttpRequestParser::PS_HTTP_VERSION,
			 "/dummy.com/fire.html", "");

	validate_error("dummy.html" + sp);
}
