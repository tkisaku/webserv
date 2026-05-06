#include <gtest/gtest.h>

#include <vector>

#include "../tests/HttpRequestParser/test_http_request_utils.hpp"
#include "HttpRequestParser.hpp"
static const char* METHODS[] = {"GET", "POST", "DELETE"};
static const int METHODS_COUNT = 3;

namespace
{
void validateMethod(const std::string& method,
					HttpRequestParser::PhaseState expected_phase,
					const std::string& expected_method_result)
{
	HttpRequestParser req_p;

	AssertSet set = {method + " ", expected_phase};
	assertFeedingByChar(req_p, set);

	const HttpRequest req = req_p.getHttpRequest();
	EXPECT_EQ(req.method, expected_method_result);
}
}  // namespace

TEST(HttpRequest, Method_Valid)
{
	for (size_t i = 0; i < METHODS_COUNT; i++)
		validateMethod(METHODS[i], HttpRequestParser::PS_REQUEST_TARGET,
					   METHODS[i]);
}

TEST(HttpRequest, Method_Invalid)
{
	static const char* INVALID_METHODS[] = {"X", "PUT", "UNKOWN", "SOMETHING"};
	static const int INVALID_METHODS_COUNT = 4;

	for (size_t i = 0; i < INVALID_METHODS_COUNT; i++)
		validateMethod(INVALID_METHODS[i], HttpRequestParser::PS_ERROR, "");
}
