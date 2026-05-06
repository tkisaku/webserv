// #include <gtest/gtest.h>

// #include <vector>

// #include "../tests/HttpRequestParser/test_http_request_utils.hpp"
// #include "HttpRequestParser.hpp"

// namespace
// {
// void validate(const std::string& token,
// 			  HttpRequestParser::PhaseState expected_phase,
// 			  const std::string& expected_path,
// 			  const std::string& expected_query)
// {
// 	HttpRequestParser req_p;

// 	advanceTo(req_p, HttpRequestParser::PS_HTTP_VERSION);
// 	AssertSet set = {token, expected_phase};
// 	assertFeedingByChar(req_p, set);

// 	const HttpRequest req = req_p.getHttpRequest();
// 	EXPECT_EQ(req.path, expected_path);
// 	EXPECT_EQ(req.queryStr, expected_query);
// }
// }  // namespace

// TEST(HttpRequest, RequestTarget)
// {
// 	// std::string path;
// 	// path = "";
// 	validate("/", HttpRequestParser::PS_HTTP_VERSION, "/", "");
// 	validate("/dummy.html", HttpRequestParser::PS_HTTP_VERSION, "/", "");
// }
